#include "updatepackage.h"
#include "widgetupdates.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTimer>

#include <archive.h>
#include <archive_entry.h>
#include <array>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <sys/file.h>

namespace
{
void expect(bool success, const char *message)
{
    if (!success) {
        throw std::runtime_error(message);
    }
}

void checksDistributionSupport()
{
    using WidgetUpdate::supportsDistribution;
    expect(supportsDistribution("fedora", "44", {}), "Fedora 44 lost update support.");
    expect(supportsDistribution("fedora", "45", {}), "Fedora 45 has no update support.");
    expect(supportsDistribution("arch", "", {}), "Arch Linux has no update support.");
    expect(supportsDistribution("cachyos", "", {"arch"}), "CachyOS has no update support.");
    expect(supportsDistribution("custom", "1", {"other", "fedora"}), "The updater ignored a parent distribution.");
    expect(supportsDistribution("custom", "1", {"ubuntu", "debian"}), "The updater rejected an Ubuntu derivative.");
    expect(supportsDistribution("custom", "1", {"debian"}), "The updater rejected a Debian derivative.");
    expect(!supportsDistribution("custom", "1", {}), "The updater accepted a derivative without a release plugin or parent ID.");
    expect(!supportsDistribution("ubuntu", "22.04", {"debian"}), "The updater accepted an unsupported Ubuntu version.");
    expect(!supportsDistribution("other", "45", {"archived"}), "The updater accepted an unrelated distribution.");
}

QJsonObject releaseAsset(qint64 size, const QByteArray &sha256)
{
    const auto download = QStringLiteral(
        "https://github.com/Lucenx9/milkdrop-plasma/releases/download/v1.10.0/milkdrop-plasma-x86_64.tar.gz");
    return {
        {QStringLiteral("name"), QStringLiteral("milkdrop-plasma-x86_64.tar.gz")},
        {QStringLiteral("state"), QStringLiteral("uploaded")},
        {QStringLiteral("size"), size},
        {QStringLiteral("browser_download_url"), download},
        {QStringLiteral("digest"), QStringLiteral("sha256:") + QString::fromLatin1(sha256.toHex())},
    };
}

QJsonObject stableRelease()
{
    return {
        {QStringLiteral("tag_name"), QStringLiteral("v1.10.0")},
        {QStringLiteral("draft"), false},
        {QStringLiteral("prerelease"), false},
    };
}

void selectsOnlyNewCompatibleReleases()
{
    const QTemporaryDir directory;
    expect(directory.isValid(), "Cannot create the test directory.");
    auto release = stableRelease();
    auto asset = releaseAsset(100, QByteArray(32, '\xaa'));
    const auto download = asset.value(QStringLiteral("browser_download_url")).toString();
    const auto select = [&](const QVersionNumber &installed) {
        release.insert(QStringLiteral("assets"), QJsonArray{asset});
        return WidgetUpdate::availableAsset(QJsonDocument(release).toJson(), installed, directory.path());
    };
    const auto candidate = select({1, 9, 0});
    expect(candidate.has_value(), "The stable update is missing.");
    expect(candidate->version == QVersionNumber(1, 10, 0), "The update has the wrong version.");
    expect(candidate->url == QUrl(download), "The update has the wrong URL.");
    expect(candidate->sha256 == QByteArray(32, '\xaa'), "The update has the wrong digest.");
    expect(!select({1, 10, 0}), "The selector accepted the installed version.");
    expect(!select({2, 0, 0}), "The selector accepted an older version.");

    release.insert(QStringLiteral("prerelease"), true);
    expect(!select({1, 9, 0}), "The selector accepted a prerelease.");
    release.insert(QStringLiteral("prerelease"), false);
    asset.insert(QStringLiteral("browser_download_url"), QStringLiteral("https://example.org/update.tar.gz"));
    expect(!select({1, 9, 0}), "The selector accepted an external URL.");
    asset.insert(QStringLiteral("browser_download_url"), download);
    asset.remove(QStringLiteral("digest"));
    expect(!select({1, 9, 0}), "The selector accepted a release without a digest.");
}

QByteArray metadata(const QByteArray &version)
{
    return QByteArrayLiteral(R"({"KPackageStructure":"Plasma/Applet","KPlugin":{"Id":"io.github.lucenx9.milkdrop","Version":")")
        + version + QByteArrayLiteral(R"("}})");
}

bool addFile(archive *writer, const QByteArray &path, const QByteArray &contents, int mode = 0644)
{
    const auto name = QByteArray(WidgetUpdate::PackageId) + '/' + path;
    const std::unique_ptr<archive_entry, decltype(&archive_entry_free)> entry(archive_entry_new(), archive_entry_free);
    archive_entry_set_pathname(entry.get(), name.constData());
    archive_entry_set_filetype(entry.get(), AE_IFREG);
    archive_entry_set_perm(entry.get(), mode);
    archive_entry_set_size(entry.get(), contents.size());
    return archive_write_header(writer, entry.get()) == ARCHIVE_OK
        && archive_write_data(writer, contents.constData(), contents.size()) == contents.size();
}

void writeArchive(const QString &path, bool traversal = false)
{
    const std::unique_ptr<archive, decltype(&archive_write_free)> writer(archive_write_new(), archive_write_free);
    expect(archive_write_add_filter_gzip(writer.get()) == ARCHIVE_OK, "Cannot set the archive filter.");
    expect(archive_write_set_format_pax_restricted(writer.get()) == ARCHIVE_OK, "Cannot set the archive format.");
    expect(archive_write_open_filename(writer.get(), QFile::encodeName(path).constData()) == ARCHIVE_OK,
           "Cannot open the archive.");
    expect(addFile(writer.get(), "metadata.json", metadata("1.10.0")), "Cannot add the metadata.");
    constexpr std::array paths{
        "contents/ui/main.qml",
        "contents/qml/io/github/lucenx9/milkdrop/audio/qmldir",
        "contents/qml/io/github/lucenx9/milkdrop/audio/libmilkdropaudio.so",
        "contents/shaders/warp.frag.qsb",
        "contents/shaders/comp.frag.qsb",
    };
    for (const auto *name : paths) {
        expect(addFile(writer.get(), name, "fixture"), "Cannot add a package file.");
    }
    expect(addFile(writer.get(), "contents/bin/milkdrop-preset-renderer", "fixture", 0755), "Cannot add the renderer.");
    if (traversal) {
        expect(addFile(writer.get(), "../outside", "fixture"), "Cannot add an invalid path.");
    }
    expect(archive_write_close(writer.get()) == ARCHIVE_OK, "Cannot close the archive.");
}

WidgetUpdate::ReleaseAsset readAsset(const QString &path, const QVersionNumber &version)
{
    QFile file(path);
    QCryptographicHash hash(QCryptographicHash::Sha256);
    expect(file.open(QIODevice::ReadOnly), "Cannot open the update file.");
    expect(hash.addData(&file), "Cannot read the update file.");
    return {version, {}, hash.result(), file.size()};
}

void recoversIncompleteUpdates()
{
    const QTemporaryDir directory;
    expect(directory.isValid(), "Cannot create the test directory.");
    const auto staged = directory.filePath(QStringLiteral("staged"));
    const auto bundle = directory.filePath(QStringLiteral("update.tar.gz"));
    writeArchive(bundle);
    const auto asset = readAsset(bundle, {1, 10, 0});
    expect(WidgetUpdate::stagePackage(bundle, asset, staged), "Cannot prepare the update.");

    auto release = stableRelease();
    release.insert(QStringLiteral("assets"), QJsonArray{releaseAsset(asset.size, asset.sha256)});
    const auto json = QJsonDocument(release).toJson();
    const QVersionNumber installed(1, 9, 0);
    expect(!WidgetUpdate::availableAsset(json, installed, staged), "The updater requested a complete package again.");
    const auto shader = QDir(staged).filePath(QStringLiteral("contents/shaders/warp.frag.qsb"));
    expect(QFile::remove(shader), "Cannot remove the test shader.");
    const auto replacement = WidgetUpdate::availableAsset(json, installed, staged);
    expect(replacement.has_value(), "The updater skipped an incomplete package.");
    expect(WidgetUpdate::stagePackage(bundle, *replacement, staged), "The updater did not prepare the package again.");
    expect(QFileInfo::exists(shader), "The updater did not restore the shader.");
}

void stagesAndActivatesOnlyValidPackages()
{
    const QTemporaryDir directory;
    const auto installed = directory.filePath(QStringLiteral("installed"));
    const auto staged = directory.filePath(QStringLiteral("staged"));
    const auto bundle = directory.filePath(QStringLiteral("update.tar.gz"));
    const QVersionNumber current(1, 9, 0);
    const QVersionNumber next(1, 10, 0);
    expect(directory.isValid(), "Cannot create the test directory.");
    expect(QDir().mkdir(installed), "Cannot create the package directory.");
    writeArchive(bundle);

    QFile file(QDir(installed).filePath(QStringLiteral("metadata.json")));
    const auto installedMetadata = metadata("1.9.0");
    expect(file.open(QIODevice::WriteOnly), "Cannot open the installed metadata.");
    expect(file.write(installedMetadata) == installedMetadata.size(), "Cannot write the installed metadata.");
    file.close();

    const auto asset = readAsset(bundle, next);
    auto invalidAsset = asset;
    invalidAsset.sha256 = QByteArray(32, '\0');
    expect(!WidgetUpdate::stagePackage(bundle, invalidAsset, staged), "The updater accepted a bad digest.");
    expect(!QFileInfo::exists(staged), "The updater prepared a package with a bad digest.");
    expect(WidgetUpdate::stagePackage(bundle, asset, staged), "The updater rejected a valid package.");
    expect(WidgetUpdate::packageVersion(installed) == current, "Preparation changed the installed package.");
    expect(WidgetUpdate::packageVersion(staged) == next, "The prepared package has the wrong version.");

    writeArchive(bundle, true);
    expect(!WidgetUpdate::stagePackage(bundle, readAsset(bundle, next), staged), "The updater accepted an invalid path.");
    expect(WidgetUpdate::activatePackage(installed, staged, current), "The updater did not activate the prepared package.");
    expect(WidgetUpdate::packageVersion(installed) == next, "The installed package has the wrong version.");
    expect(WidgetUpdate::packageVersion(staged) == current, "The updater did not keep the previous package.");
    expect(!WidgetUpdate::activatePackage(installed, staged, next), "The updater accepted a downgrade.");
}

void checksReleaseArchive(const QString &bundle, const QString &install)
{
    const QTemporaryDir directory;
    expect(directory.isValid(), "Cannot create the test directory.");
    const auto version = WidgetUpdate::packageVersion(install);
    expect(!version.isNull(), "The release has invalid package metadata.");
    const auto staged = directory.filePath(QStringLiteral("staged"));
    expect(WidgetUpdate::stagePackage(bundle, readAsset(bundle, version), staged), "The updater rejected the release archive.");
}

void startAndQuit(QCoreApplication &app)
{
    QTimer::singleShot(std::chrono::milliseconds(25), &app, &QCoreApplication::quit);
    app.exec();
}

void checksUpdateOnQuit(QCoreApplication &app)
{
    const QTemporaryDir directory;
    expect(directory.isValid(), "Cannot create the test directory.");
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, directory.filePath(QStringLiteral("config")));
    QSettings settings(QSettings::IniFormat, QSettings::UserScope, QStringLiteral("milkdrop-plasma"), QStringLiteral("updates"));
    const auto checkedAt = QDateTime::currentMSecsSinceEpoch();
    settings.setValue(QStringLiteral("lastCheck"), checkedAt);
    settings.sync();

    const auto workspace = directory.filePath(QStringLiteral(".milkdrop-update"));
    const auto installed = directory.filePath(QStringLiteral("installed"));
    const auto staged = QDir(workspace).filePath(QLatin1String(WidgetUpdate::PackageId));
    const auto bundle = directory.filePath(QStringLiteral("update.tar.gz"));
    const QVersionNumber current(1, 9, 0);
    const QVersionNumber next(1, 10, 0);
    expect(QDir().mkdir(installed), "Cannot create the package directory.");
    QFile file(QDir(installed).filePath(QStringLiteral("metadata.json")));
    expect(file.open(QIODevice::WriteOnly), "Cannot open the installed metadata.");
    expect(file.write(metadata("1.9.0")) > 0, "Cannot write the installed metadata.");
    file.close();

    WidgetUpdateService service(installed, &app);
    expect(service.available(), "The updater did not start.");
    expect(service.enabled(), "Automatic updates are off by default.");
    writeArchive(bundle);
    expect(WidgetUpdate::stagePackage(bundle, readAsset(bundle, next), staged), "The updater rejected the new version.");
    service.setEnabled(false);
    startAndQuit(app);
    expect(WidgetUpdate::packageVersion(installed) == current, "The updater installed a package after updates stopped.");

    service.setEnabled(true);
    QFile otherSession(QDir(workspace).filePath(QStringLiteral("session.lock")));
    expect(otherSession.open(QIODevice::ReadWrite), "Cannot open the session lock.");
    expect(flock(otherSession.handle(), LOCK_SH | LOCK_NB) == 0, "Cannot lock the session.");
    startAndQuit(app);
    expect(WidgetUpdate::packageVersion(installed) == current, "The updater replaced a package in use.");
    otherSession.close();
    startAndQuit(app);
    expect(WidgetUpdate::packageVersion(installed) == next, "The updater did not install the package on exit.");
    settings.sync();
    expect(settings.value(QStringLiteral("lastCheck")).toLongLong() == checkedAt, "The updater checked again on the same day.");
}
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    try {
        if (argc == 3) {
            checksReleaseArchive(QString::fromLocal8Bit(argv[1]), QString::fromLocal8Bit(argv[2]));
        } else {
            checksDistributionSupport();
            selectsOnlyNewCompatibleReleases();
            recoversIncompleteUpdates();
            stagesAndActivatesOnlyValidPackages();
            checksUpdateOnQuit(app);
        }
    } catch (const std::runtime_error &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
