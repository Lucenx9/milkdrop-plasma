#include "widgetupdates.h"

#include <KOSRelease>
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QHash>
#include <QLockFile>
#include <QNetworkReply>
#include <QStandardPaths>
#include <QSysInfo>
#include <QTemporaryFile>
#include <QtConcurrentRun>

#include <algorithm>
#include <memory>
#include <sys/file.h>
#include <sys/timerfd.h>
#include <unistd.h>

using namespace std::chrono_literals;

namespace
{
constexpr auto DailyCheck = std::chrono::milliseconds(24h);
constexpr auto RetryDelay = std::chrono::milliseconds(1h);
constexpr qint64 MaxReleaseBytes = 1024 * 1024;
constexpr auto EnabledKey = "enabled";
constexpr auto LastCheckKey = "lastCheck";
constexpr auto RetryKey = "retry";

QNetworkRequest requestFor(const QUrl &url)
{
    QNetworkRequest request(url);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    return request;
}

bool userPackage(const QFileInfo &installed, const QString &source)
{
    return !source.isEmpty() && source == installed.canonicalFilePath()
        && !installed.isSymLink() && installed.isWritable();
}

bool lockSession(QFile &file)
{
    if (!file.open(QIODevice::ReadWrite)) {
        return false;
    }
    if (flock(file.handle(), LOCK_SH | LOCK_NB) == 0) {
        return true;
    }
    file.close();
    return false;
}
}

bool WidgetUpdate::supportsDistribution(const QString &id, const QString &version, const QStringList &parents)
{
    static const QHash<QString, QStringList> releases{
        {QStringLiteral("arch"), {}},
        {QStringLiteral("debian"), {QStringLiteral("13")}},
        {QStringLiteral("fedora"), {QStringLiteral("44"), QStringLiteral("45")}},
        {QStringLiteral("ubuntu"), {QStringLiteral("26.04")}},
    };
    const auto system = releases.constFind(id);
    if (system != releases.cend()) {
        return system->isEmpty() || system->contains(version);
    }
    // A derivative can use a version number that differs from its parent.
    return std::any_of(parents.cbegin(), parents.cend(), [](const QString &parent) { return releases.contains(parent); });
}

WidgetUpdateService::WidgetUpdateService(const QString &packagePath, QObject *parent)
    : QObject(parent)
    , m_packagePath(packagePath)
    , m_workspace(QFileInfo(packagePath).absolutePath() + QStringLiteral("/.milkdrop-update"))
    , m_stagedPath(QDir(m_workspace).filePath(QLatin1String(WidgetUpdate::PackageId)))
    , m_runningVersion(WidgetUpdate::packageVersion(packagePath))
    , m_sessionLock(QDir(m_workspace).filePath(QStringLiteral("session.lock")))
    , m_settings(QSettings::IniFormat, QSettings::UserScope, QStringLiteral("milkdrop-plasma"), QStringLiteral("updates"))
{
    m_network.setTransferTimeout(30s);
    if (m_runningVersion.isNull() || !QDir().mkpath(m_workspace)) {
        return;
    }
    if (!lockSession(m_sessionLock)) {
        return;
    }

    connect(QCoreApplication::instance(), &QCoreApplication::aboutToQuit, this, &WidgetUpdateService::activate);
    startTimer();
}

void WidgetUpdateService::startTimer()
{
    const int fd = timerfd_create(CLOCK_BOOTTIME, TFD_CLOEXEC | TFD_NONBLOCK);
    if (fd < 0) {
        return;
    }
    if (!m_clock.open(fd, QIODevice::ReadOnly, QFileDevice::AutoCloseHandle)) {
        close(fd);
        return;
    }

    m_timer.setSocket(fd);
    connect(&m_timer, &QSocketNotifier::activated, this, [this] {
        quint64 expirations = 0;
        if (read(m_clock.handle(), &expirations, sizeof(expirations)) == sizeof(expirations)) {
            check();
        }
    });
    m_timer.setEnabled(true);
    if (enabled()) {
        scheduleCheck(1ms);
    }
}

void WidgetUpdateService::scheduleCheck(std::chrono::milliseconds delay)
{
    if (!m_clock.isOpen()) {
        return;
    }
    const auto seconds = std::chrono::duration_cast<std::chrono::seconds>(delay);
    const auto remainder = std::chrono::duration_cast<std::chrono::nanoseconds>(delay - seconds);
    const itimerspec timer{{}, {seconds.count(), remainder.count()}};
    timerfd_settime(m_clock.handle(), 0, &timer, nullptr);
}

bool WidgetUpdateService::enabled() const
{
    return m_settings.value(QLatin1String(EnabledKey), true).toBool();
}

void WidgetUpdateService::setEnabled(bool enable)
{
    if (enabled() == enable) {
        return;
    }
    m_settings.setValue(QLatin1String(EnabledKey), enable);
    m_settings.sync();
    if (enable) {
        scheduleCheck(1ms);
    } else {
        scheduleCheck(0ms);
        if (m_reply) {
            m_reply->abort();
        }
    }
    emit enabledChanged();
}

void WidgetUpdateService::check()
{
    if (m_reply) {
        scheduleCheck(1min);
        return;
    }

    QLockFile lock(QDir(m_workspace).filePath(QStringLiteral("check.lock")));
    if (!lock.tryLock(0)) {
        scheduleCheck(1min);
        return;
    }
    m_settings.sync();
    if (!enabled()) {
        return;
    }

    const auto now = QDateTime::currentMSecsSinceEpoch();
    const auto sinceLastCheck = std::chrono::milliseconds(now - m_settings.value(QLatin1String(LastCheckKey)).toLongLong());
    const auto interval = m_settings.value(QLatin1String(RetryKey), false).toBool() ? RetryDelay : DailyCheck;
    if (sinceLastCheck >= 0ms && sinceLastCheck < interval) {
        scheduleCheck(interval - sinceLastCheck);
        return;
    }
    m_settings.setValue(QLatin1String(LastCheckKey), now);
    m_settings.remove(QLatin1String(RetryKey));
    m_settings.sync();
    scheduleCheck(DailyCheck);
    if (m_settings.status() == QSettings::NoError) {
        fetchRelease();
    }
}

void WidgetUpdateService::fetchRelease()
{
    auto request = requestFor(QUrl(QLatin1String(WidgetUpdate::ReleaseApi)));
    request.setRawHeader("Accept", "application/vnd.github+json");
    request.setRawHeader("User-Agent", "Milkdrop-Plasma");
    auto *reply = m_network.get(request);
    m_reply = reply;
    auto json = std::make_shared<QByteArray>();
    connect(reply, &QNetworkReply::readyRead, this, [reply, json] {
        if (reply->bytesAvailable() > MaxReleaseBytes - json->size()) {
            reply->abort();
            return;
        }
        json->append(reply->readAll());
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply, json] { readRelease(reply, *json); });
}

bool WidgetUpdateService::finishReply(QNetworkReply *reply)
{
    m_reply.clear();
    reply->deleteLater();
    m_settings.sync();
    if (!enabled()) {
        return false;
    }
    const auto error = reply->error();
    if (error == QNetworkReply::NoError) {
        return true;
    }
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const bool clientError = status >= 400 && status < 500;
    if (!clientError && error != QNetworkReply::OperationCanceledError) {
        m_settings.setValue(QLatin1String(RetryKey), true);
        m_settings.sync();
        scheduleCheck(RetryDelay);
    }
    return false;
}

void WidgetUpdateService::readRelease(QNetworkReply *reply, const QByteArray &json)
{
    if (!finishReply(reply)) {
        return;
    }
    const auto asset = WidgetUpdate::availableAsset(json, m_runningVersion);
    if (asset && asset->version > WidgetUpdate::packageVersion(m_stagedPath)) {
        download(*asset);
    }
}

void WidgetUpdateService::download(const WidgetUpdate::ReleaseAsset &asset)
{
    auto file = std::make_shared<QTemporaryFile>(QDir(m_workspace).filePath(QStringLiteral("download-XXXXXX")));
    if (!file->open()) {
        return;
    }
    auto *reply = m_network.get(requestFor(asset.url));
    m_reply = reply;
    connect(reply, &QNetworkReply::readyRead, this, [reply, file, size = asset.size] {
        if (reply->bytesAvailable() > size - file->size()) {
            reply->abort();
            return;
        }
        const auto data = reply->readAll();
        if (file->write(data) != data.size()) {
            reply->abort();
        }
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply, file, asset] {
        prepareDownload(reply, *file, asset);
    });
}

void WidgetUpdateService::prepareDownload(QNetworkReply *reply, QTemporaryFile &file, const WidgetUpdate::ReleaseAsset &asset)
{
    if (!finishReply(reply)) {
        return;
    }
    if (!file.flush()) {
        return;
    }
    const auto path = file.fileName();
    file.setAutoRemove(false);
    file.close();
    static_cast<void>(QtConcurrent::run([path, asset, stagedPath = m_stagedPath] {
        if (!WidgetUpdate::stagePackage(path, asset, stagedPath)) {
            qWarning("milkdrop: Cannot prepare the widget update.");
        }
        QFile::remove(path);
    }));
}

void WidgetUpdateService::activate()
{
    m_settings.sync();
    if (!enabled() || WidgetUpdate::packageVersion(m_stagedPath) <= m_runningVersion) {
        return;
    }
    // Keep the installed files if another Plasma process still uses the widget.
    if (flock(m_sessionLock.handle(), LOCK_EX | LOCK_NB) != 0) {
        return;
    }
    if (WidgetUpdate::activatePackage(m_packagePath, m_stagedPath, m_runningVersion)) {
        qInfo("milkdrop: The widget update is ready for the next Plasma session.");
    }
}

QObject *WidgetUpdates::forPackage(const QUrl &package) const
{
    if (!package.isLocalFile() || QSysInfo::buildCpuArchitecture() != QStringLiteral("x86_64")) {
        return nullptr;
    }
    static const KOSRelease system;
    // A local build can load on a derivative that cannot load the release binary.
#ifdef MILKDROP_RELEASE_PACKAGE
    const auto parents = system.idLike();
#else
    const QStringList parents;
#endif
    if (!WidgetUpdate::supportsDistribution(system.id(), system.versionId(), parents)) {
        return nullptr;
    }
    const auto dataPath = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    const auto installPath = QDir(dataPath).filePath(QStringLiteral("plasma/plasmoids/") + QLatin1String(WidgetUpdate::PackageId));
    const auto source = QFileInfo(package.toLocalFile()).canonicalFilePath();
    if (!userPackage(QFileInfo(installPath), source)) {
        return nullptr;
    }
    static auto *service = new WidgetUpdateService(source, QCoreApplication::instance());
    return service->available() ? service : nullptr;
}
