#include "collectionimport.h"
#include "presetarchive.h"
#include "presetassets.h"

#include <QDirListing>
#include <QFile>

namespace
{
bool childPath(const QDir &parent, const QString &path)
{
    const auto relative = parent.relativeFilePath(path);
    return relative != QStringLiteral("..") && !relative.startsWith(QStringLiteral("../"));
}

bool copyFile(const QString &source, const QFileInfo &target)
{
    return QDir().mkpath(target.absolutePath()) && QFile::copy(source, target.absoluteFilePath());
}

bool copyCollection(const QDir &source, const QDir &target)
{
    if (childPath(source, target.absolutePath())) {
        return false;
    }
    using Flag = QDirListing::IteratorFlag;
    const QDirListing entries(source.absolutePath(), Flag::FilesOnly | Flag::Recursive);
    for (const auto &entry : entries) {
        if (entry.isSymLink() || !PresetAssets::isAsset(entry.filePath())) {
            continue;
        }
        const auto relative = source.relativeFilePath(entry.filePath());
        if (!copyFile(entry.filePath(), QFileInfo(target, relative))) {
            return false;
        }
    }
    return true;
}

bool hasPresets(const QDir &folder)
{
    using Flag = QDirListing::IteratorFlag;
    const QDirListing entries(folder.absolutePath(), {QStringLiteral("*.milk"), QStringLiteral("*.milk2")},
                              Flag::Recursive | Flag::FilesOnly);
    return entries.begin() != entries.end();
}

bool copyPresets(const QFileInfo &source, const QDir &target)
{
    const bool copied = source.isDir() ? copyCollection(QDir(source.canonicalFilePath()), target)
                                      : unpackPresets(source.absoluteFilePath(), target);
    return copied && hasPresets(target);
}

bool validTarget(const QFileInfo &target, const QFileInfo &staging)
{
    const QFileInfo job(staging.absolutePath());
    const auto work = QDir(target.absolutePath()).filePath(QStringLiteral(".work"));
    const bool inWork = job.absolutePath() == work && !job.isSymLink();
    const bool stagingName = job.fileName().startsWith(QStringLiteral("job-"));
    const bool stagingDirectory = staging.isDir() && !staging.isSymLink();
    return inWork && stagingName && stagingDirectory;
}
}

int importCollection(const QStringList &arguments)
{
    if (arguments.size() < 3 || arguments.size() > 4) {
        return 1;
    }
    const QFileInfo target(arguments[1]);
    const QFileInfo staging(arguments[2]);
    if (!validTarget(target, staging)) {
        return 1;
    }
    const auto textures = arguments.value(3);
    const QDir folder(staging.absoluteFilePath());
    if (!copyPresets(QFileInfo(arguments[0]), folder)) {
        return 1;
    }
    if (!textures.isEmpty() && !unpackTextures(textures, QDir(folder.filePath(QStringLiteral("textures"))))) {
        return 1;
    }
    return QDir().rename(staging.absoluteFilePath(), target.absoluteFilePath()) ? 0 : 1;
}
