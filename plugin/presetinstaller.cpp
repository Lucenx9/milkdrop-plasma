#include "presetinstaller.h"
#include "presetcollection.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QQmlEngine>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QThreadPool>
#include <QUuid>
#include <utility>

namespace
{
bool containsPath(const QString &directory, const QString &path)
{
    return !directory.isEmpty() && (path == directory || path.startsWith(directory + u'/'));
}

void removeWorkspaces(const QStringList &paths)
{
    QThreadPool::globalInstance()->start([paths] {
        for (const auto &path : paths) {
            QDir(path).removeRecursively();
        }
    });
}
}

PresetInstaller::PresetInstaller(QObject *parent, const QUrl &program)
    : QObject(parent)
    , m_program(program)
{
    connect(&m_process, &QProcess::finished, this, [this](int code, QProcess::ExitStatus exit) {
        finish(code == 0 && exit == QProcess::NormalExit);
    });
    connect(&m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            finish(false);
        }
    });
    connect(&m_process, &QProcess::started, this, [this] {
        if (m_cancelled) {
            m_process.kill();
        }
    });
}

PresetInstaller::~PresetInstaller()
{
    if (m_reply) {
        m_reply->disconnect(this);
        m_reply->abort();
    }
    m_process.disconnect(this);
    if (m_process.state() != QProcess::NotRunning) {
        m_process.kill();
        m_process.waitForFinished(1000);
    }
    if (m_process.state() == QProcess::NotRunning) {
        releaseWork();
    }
}

QUrl PresetInstaller::library() const
{
    const auto data = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    return QUrl::fromLocalFile(QDir(data).filePath(QStringLiteral("milkdrop-plasma/presets")));
}

QVariantMap PresetInstaller::presetLocation(const QString &key) const
{
    if (!key.startsWith(QStringLiteral("file:"))) {
        return {};
    }
    const auto relative = key.sliced(5);
    if (QDir::isAbsolutePath(relative) || relative != QDir::cleanPath(relative)) {
        return {};
    }
    const QDir root(library().toLocalFile());
    const QFileInfo file(root.filePath(relative));
    const auto canonicalRoot = QFileInfo(root.path()).canonicalFilePath();
    if (!file.isFile() || !containsPath(canonicalRoot, file.canonicalPath())) {
        return {};
    }
    const auto separator = relative.indexOf(u'/');
    const auto folder = separator < 0 ? root.path() : root.filePath(relative.first(separator));
    return {
        {QStringLiteral("folder"), QUrl::fromLocalFile(folder)},
        {QStringLiteral("file"), file.filePath()},
        {QStringLiteral("title"), file.completeBaseName()},
    };
}

QString PresetInstaller::presetKey(const QString &file) const
{
    const auto root = library().toLocalFile() + u'/';
    return file.startsWith(root) ? QStringLiteral("file:") + file.sliced(root.size()) : QString{};
}

QUrl PresetInstaller::collectionFolder(const QString &name) const
{
    return QUrl::fromLocalFile(PresetCollection::packFolder(QDir(library().toLocalFile()), name));
}

QString PresetInstaller::libraryRelativePath(const QUrl &folder) const
{
    const auto root = library().toLocalFile() + u'/';
    const auto path = QDir::cleanPath(folder.toLocalFile());
    return path.startsWith(root) ? path.sliced(root.size()) : QString{};
}

bool PresetInstaller::selectRotation(const QUrl &folder, const QStringList &packs)
{
    if (packs.isEmpty()) {
        emit rotationRequested(folder, {});
        return true;
    }
    if (folder != library()) {
        return false;
    }
    auto available = packs;
    available.removeIf([this](const QString &name) { return collectionFolder(name).isEmpty(); });
    if (available.isEmpty()) {
        return false;
    }
    emit rotationRequested(folder, available);
    return true;
}

bool PresetInstaller::busy() const
{
    return m_state == Downloading || m_state == Installing;
}

QString PresetInstaller::destination(const QString &name) const
{
    const QDir root(library().toLocalFile());
    return root.filePath(name);
}

bool PresetInstaller::prepareWork()
{
    const QDir root(library().toLocalFile());
    const auto work = root.filePath(QStringLiteral(".work"));
    if (QFileInfo(work).isSymLink() || !root.mkpath(work)) {
        setState(Failed);
        return false;
    }
    auto lock = std::make_unique<QLockFile>(root.filePath(QStringLiteral(".import.lock")));
    lock->setStaleLockTime(0);
    if (!lock->tryLock(0)) {
        setState(lock->error() == QLockFile::LockFailedError ? BusyElsewhere : Failed);
        return false;
    }

    const QDir directory(work);
    QStringList abandoned;
    const auto jobs = directory.entryList({QStringLiteral("job-*")}, QDir::Dirs | QDir::NoSymLinks);
    for (const auto &job : jobs) {
        abandoned.append(directory.filePath(job));
    }
    removeWorkspaces(abandoned);

    const auto name = QStringLiteral("job-%1-XXXXXX").arg(QUuid::createUuid().toString(QUuid::WithoutBraces));
    QTemporaryDir workspace(directory.filePath(name));
    if (!workspace.isValid()) {
        setState(Failed);
        return false;
    }
    workspace.setAutoRemove(false);
    m_workspace = workspace.path();
    m_lock = std::move(lock);
    m_cancelled = false;
    return true;
}

void PresetInstaller::releaseWork()
{
    m_files.clear();
    if (!m_workspace.isEmpty()) {
        removeWorkspaces({std::exchange(m_workspace, {})});
    }
    m_lock.reset();
}

void PresetInstaller::importFolder(const QUrl &folder)
{
    if (busy()) {
        return;
    }
    const auto source = QFileInfo(folder.toLocalFile()).canonicalFilePath();
    if (source.isEmpty()) {
        setState(Failed);
        return;
    }
    const auto libraryPath = library().toLocalFile();
    const auto root = QFileInfo(libraryPath).canonicalFilePath();
    if (containsPath(root, source)) {
        setState(Idle);
        emit installed(QUrl::fromLocalFile(libraryPath + source.sliced(root.size())));
        return;
    }
    if (!prepareWork()) {
        return;
    }
    const auto base = QFileInfo(source).fileName();
    const auto name = base.isEmpty() ? QStringLiteral("Presets") : base;
    m_target = destination(name);
    for (int copy = 2; QFileInfo::exists(m_target); ++copy) {
        m_target = destination(QStringLiteral("%1 (%2)").arg(name).arg(copy));
    }
    startInstall({source});
}

void PresetInstaller::download(const QString &name, const QUrl &archive, const QUrl &textures)
{
    if (busy() || archive.scheme() != QStringLiteral("https")) {
        return;
    }
    m_target = destination(QFileInfo(name).fileName());
    if (QFileInfo(m_target).isDir()) {
        setState(Idle);
        emit installed(QUrl::fromLocalFile(m_target));
        return;
    }
    if (!prepareWork()) {
        return;
    }
    m_urls.enqueue(archive);
    if (textures.scheme() == QStringLiteral("https")) {
        m_urls.enqueue(textures);
    }
    setState(Downloading);
    downloadNext();
}

void PresetInstaller::downloadNext()
{
    auto file = std::make_unique<QTemporaryFile>(QDir(m_workspace).filePath(QStringLiteral("download-XXXXXX")));
    if (!file->open()) {
        finish(false);
        return;
    }
    m_files.push_back(std::move(file));
    setProgress(-1);
    QNetworkRequest request(m_urls.dequeue());
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout();
    m_reply = m_network.get(request);
    connect(m_reply, &QNetworkReply::readyRead, this, &PresetInstaller::saveDownload);
    connect(m_reply, &QNetworkReply::finished, this, &PresetInstaller::finishDownload);
    connect(m_reply, &QNetworkReply::downloadProgress, this, [this](qint64 received, qint64 total) {
        setProgress(total > 0 ? 100.0 * received / total : -1);
    });
}

void PresetInstaller::saveDownload()
{
    const QByteArray data = m_reply->readAll();
    if (m_files.back()->write(data) != data.size()) {
        m_reply->abort();
    }
}

void PresetInstaller::finishDownload()
{
    auto reply = std::exchange(m_reply, nullptr);
    reply->deleteLater();
    auto &file = *m_files.back();
    const auto remaining = reply->readAll();
    const bool downloaded = reply->error() == QNetworkReply::NoError;
    const bool saved = file.write(remaining) == remaining.size() && file.flush();
    if (!downloaded || !saved) {
        finish(false);
        return;
    }
    file.close();
    if (!m_urls.isEmpty()) {
        downloadNext();
        return;
    }
    QStringList sources;
    for (const auto &archive : m_files) {
        sources.append(archive->fileName());
    }
    startInstall(sources);
}

void PresetInstaller::startInstall(const QStringList &sources)
{
    const auto staging = QDir(m_workspace).filePath(QStringLiteral("presets"));
    if (!QDir().mkdir(staging)) {
        finish(false);
        return;
    }
    setState(Installing);
    auto environment = QProcessEnvironment::systemEnvironment();
    environment.insert(QStringLiteral("MILKDROP_IMPORT_PARENT_PID"), QString::number(QCoreApplication::applicationPid()));
    m_process.setProcessEnvironment(environment);
    auto args = QStringList{QStringLiteral("import"), sources.first(), m_target, staging};
    args.append(sources.mid(1));
    m_process.start(m_program.toLocalFile(), args);
}

void PresetInstaller::cancel()
{
    m_cancelled = true;
    if (m_reply) {
        m_reply->abort();
    }
    if (m_process.state() != QProcess::NotRunning) {
        m_process.kill();
    }
}

void PresetInstaller::dismissError()
{
    if (!busy()) {
        setState(Idle);
    }
}

void PresetInstaller::finish(bool success)
{
    const auto folder = QUrl::fromLocalFile(m_target);
    const bool activate = success && !m_cancelled;
    m_urls.clear();
    releaseWork();
    setState(success || m_cancelled ? Idle : Failed);
    if (activate) {
        emit installed(folder);
    }
}

void PresetInstaller::setState(State state)
{
    if (std::exchange(m_state, state) != state) {
        emit stateChanged();
    }
}

void PresetInstaller::setProgress(int progress)
{
    if (std::exchange(m_progress, progress) != progress) {
        emit progressChanged();
    }
}

PresetInstaller *PresetInstallers::forApplet(QObject *applet, const QUrl &program) const
{
    if (!applet) {
        return nullptr;
    }
    if (auto *installer = applet->findChild<PresetInstaller *>(Qt::FindDirectChildrenOnly)) {
        return installer;
    }
    const QFileInfo renderer(program.toLocalFile());
    if (!renderer.isFile() || !renderer.isExecutable()) {
        return nullptr;
    }
    auto *installer = new PresetInstaller(applet, program);
    QQmlEngine::setObjectOwnership(installer, QQmlEngine::CppOwnership);
    return installer;
}
