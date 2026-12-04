#include "updatepackage.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLockFile>
#include <QTemporaryDir>

#include <archive.h>
#include <archive_entry.h>
#include <algorithm>
#include <array>
#include <cstdio>
#include <fcntl.h>
#include <memory>
#include <unistd.h>

namespace WidgetUpdate
{
namespace
{
constexpr qint64 MaxPackageBytes = 512 * 1024 * 1024;
using Archive = std::unique_ptr<archive, decltype(&archive_read_free)>;

QString entryPath(archive_entry *entry)
{
    const auto path = QString::fromUtf8(archive_entry_pathname(entry));
    if (path.split(u'/').contains(QStringLiteral(".."))) {
        return {};
    }

    const auto clean = QDir::cleanPath(path);
    return clean.section(u'/', 0, 0) == QLatin1String(PackageId) ? clean : QString{};
}

bool writeFile(archive *source, archive_entry *entry, const QFileInfo &destination)
{
    QFile file(destination.absoluteFilePath());
    if (!QDir().mkpath(destination.absolutePath()) || !file.open(QIODevice::WriteOnly | QIODevice::NewOnly)) {
        return false;
    }
    auto permissions = QFile::ReadOwner | QFile::WriteOwner | QFile::ReadGroup | QFile::ReadOther;
    if (archive_entry_perm(entry) & 0100) {
        permissions |= QFile::ExeOwner | QFile::ExeGroup | QFile::ExeOther;
    }
    return archive_read_data_into_fd(source, file.handle()) == ARCHIVE_OK && file.flush()
        && file.setPermissions(permissions);
}

bool plainEntry(archive_entry *entry)
{
    return !archive_entry_hardlink(entry) && archive_entry_sparse_count(entry) == 0;
}

bool unpackEntry(archive *source, archive_entry *entry, const QDir &target)
{
    const auto path = entryPath(entry);
    if (path.isEmpty() || !plainEntry(entry)) {
        return false;
    }
    if (archive_entry_filetype(entry) == AE_IFDIR) {
        return target.mkpath(path);
    }
    return archive_entry_filetype(entry) == AE_IFREG && writeFile(source, entry, QFileInfo(target, path));
}

bool openArchive(archive *reader, QFile &file)
{
    return archive_read_support_filter_gzip(reader) == ARCHIVE_OK
        && archive_read_support_format_tar(reader) == ARCHIVE_OK
        && archive_read_open_fd(reader, file.handle(), 64 * 1024) == ARCHIVE_OK;
}

bool unpackEntries(archive *reader, const QDir &target)
{
    qint64 remaining = MaxPackageBytes;
    archive_entry *entry = nullptr;
    int status;
    while ((status = archive_read_next_header(reader, &entry)) == ARCHIVE_OK) {
        const auto size = archive_entry_size(entry);
        if (size < 0 || size > remaining) {
            return false;
        }
        if (!unpackEntry(reader, entry, target)) {
            return false;
        }
        remaining -= size;
    }
    return status == ARCHIVE_EOF && archive_read_close(reader) == ARCHIVE_OK;
}

bool unpackPackage(QFile &file, const QDir &target)
{
    Archive reader(archive_read_new(), archive_read_free);
    return reader && openArchive(reader.get(), file) && unpackEntries(reader.get(), target);
}

bool hasRuntimeFiles(const QString &path)
{
    static constexpr std::array files{
        "contents/ui/main.qml",
        "contents/qml/io/github/lucenx9/milkdrop/audio/qmldir",
        "contents/qml/io/github/lucenx9/milkdrop/audio/libmilkdropaudio.so",
        "contents/shaders/warp.frag.qsb",
        "contents/shaders/comp.frag.qsb",
        "contents/bin/milkdrop-preset-renderer",
    };
    const QDir package(path);
    const auto filesPresent = std::ranges::all_of(files, [&package](const char *name) {
        return QFileInfo(package, QLatin1String(name)).isFile();
    });
    return filesPresent
        && QFileInfo(package, QStringLiteral("contents/bin/milkdrop-preset-renderer")).isExecutable();
}

bool verifiedArchive(QFile &file, const ReleaseAsset &asset)
{
    if (!file.open(QIODevice::ReadOnly) || file.size() != asset.size) {
        return false;
    }
    QCryptographicHash hash(QCryptographicHash::Sha256);
    return hash.addData(&file) && hash.result() == asset.sha256 && file.seek(0);
}

bool syncPackage(const QString &directory)
{
    const int fd = open(QFile::encodeName(directory).constData(), O_DIRECTORY | O_RDONLY | O_CLOEXEC);
    if (fd < 0) {
        return false;
    }
    const bool success = syncfs(fd) == 0;
    close(fd);
    return success;
}

bool exchangeDirectories(const QString &first, const QString &second)
{
    if (QFileInfo(first).isSymLink() || QFileInfo(second).isSymLink()) {
        return false;
    }
    return renameat2(AT_FDCWD, QFile::encodeName(first).constData(),
                     AT_FDCWD, QFile::encodeName(second).constData(), RENAME_EXCHANGE) == 0;
}
bool publishPackage(const QString &candidate, const QString &stagedPath, const QVersionNumber &version)
{
    QLockFile lock(stagedPath + QStringLiteral(".lock"));
    if (!lock.tryLock(0)) {
        return false;
    }
    if (completePackageVersion(stagedPath) >= version) {
        return true;
    }
    if (QFileInfo::exists(stagedPath)) {
        return exchangeDirectories(candidate, stagedPath);
    }
    return QDir().rename(candidate, stagedPath);
}
}

QVersionNumber completePackageVersion(const QString &path)
{
    return hasRuntimeFiles(path) ? packageVersion(path) : QVersionNumber{};
}

bool stagePackage(const QString &archivePath, const ReleaseAsset &asset, const QString &stagedPath)
{
    QFile file(archivePath);
    if (!verifiedArchive(file, asset)) {
        return false;
    }

    const QDir workspace(QFileInfo(stagedPath).absolutePath());
    QTemporaryDir directory(workspace.filePath(QStringLiteral("unpack-XXXXXX")));
    if (!directory.isValid()) {
        return false;
    }
    const QDir unpacked(directory.path());
    if (!unpackPackage(file, unpacked)) {
        return false;
    }

    const auto candidate = unpacked.filePath(QLatin1String(PackageId));
    if (completePackageVersion(candidate) != asset.version) {
        return false;
    }
    return syncPackage(candidate) && publishPackage(candidate, stagedPath, asset.version);
}

bool activatePackage(const QString &installedPath, const QString &stagedPath, const QVersionNumber &running)
{
    QLockFile lock(stagedPath + QStringLiteral(".lock"));
    if (!lock.tryLock(0)) {
        return false;
    }
    return !running.isNull() && packageVersion(installedPath) == running && completePackageVersion(stagedPath) > running
        && exchangeDirectories(installedPath, stagedPath);
}
}
