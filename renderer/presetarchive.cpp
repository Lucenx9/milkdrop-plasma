#include "presetarchive.h"
#include "embeddedzip.h"
#include "presetassets.h"

#include <QFile>
#include <archive.h>
#include <archive_entry.h>
#include <memory>

namespace
{
using Reader = std::unique_ptr<archive, decltype(&archive_read_free)>;

Reader zipReader()
{
    Reader reader(archive_read_new(), archive_read_free);
    archive_read_support_format_zip(reader.get());
    return reader;
}

QString safePath(archive_entry *entry)
{
    const auto name = QString::fromUtf8(archive_entry_pathname(entry));
    const bool containsParent = name.split(u'/').contains(QStringLiteral(".."));
    const bool isRelative = !QDir::isAbsolutePath(name) && !name.contains(u'\\');
    return containsParent || !isRelative ? QString{} : QDir::cleanPath(name);
}

QString extractPath(archive_entry *entry, bool texturesOnly)
{
    if (archive_entry_filetype(entry) != AE_IFREG || archive_entry_hardlink(entry)) {
        return {};
    }
    const auto path = safePath(entry);
    if (texturesOnly) {
        return PresetAssets::isTexture(path) ? QFileInfo(path).fileName() : QString{};
    }
    return PresetAssets::isAsset(path) ? path : QString{};
}

bool writeFile(archive *reader, const QFileInfo &destination)
{
    QFile file(destination.absoluteFilePath());
    if (!QDir().mkpath(destination.absolutePath()) || !file.open(QIODevice::WriteOnly)) {
        return false;
    }
    return archive_read_data_into_fd(reader, file.handle()) == ARCHIVE_OK && file.flush();
}

bool writeEntries(archive *reader, const QDir &target, bool texturesOnly)
{
    archive_entry *entry = nullptr;
    int status;
    while ((status = archive_read_next_header(reader, &entry)) == ARCHIVE_OK) {
        const auto path = extractPath(entry, texturesOnly);
        if (!path.isEmpty() && !writeFile(reader, QFileInfo(target, path))) {
            return false;
        }
    }
    return status == ARCHIVE_EOF;
}

bool unpackWindowsPackage(QFile &file, const QDir &target)
{
    const auto zips = embeddedZips(file);
    for (const auto zip : zips) {
        auto reader = zipReader();
        const int opened = archive_read_open_memory(reader.get(), zip.data(), zip.size());
        if (opened != ARCHIVE_OK || !writeEntries(reader.get(), target, false)) {
            return false;
        }
    }
    return !zips.isEmpty();
}

bool unpack(const QString &source, const QDir &target, bool texturesOnly)
{
    QFile file(source);
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }
    if (!texturesOnly && file.peek(2) == QByteArrayLiteral("MZ")) {
        return unpackWindowsPackage(file, target);
    }
    if (!file.seek(0)) {
        return false;
    }
    auto reader = zipReader();
    const int opened = archive_read_open_fd(reader.get(), file.handle(), 64 * 1024);
    return opened == ARCHIVE_OK && writeEntries(reader.get(), target, texturesOnly);
}
}

bool unpackPresets(const QString &source, const QDir &target)
{
    return unpack(source, target, false);
}

bool unpackTextures(const QString &source, const QDir &target)
{
    return unpack(source, target, true);
}
