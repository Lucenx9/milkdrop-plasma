#include "updatepackage.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>

namespace WidgetUpdate
{
namespace
{
constexpr auto ArchiveName = "milkdrop-plasma-x86_64.tar.gz";
constexpr qint64 MaxAssetBytes = 128 * 1024 * 1024;

QVersionNumber stableVersion(const QString &text)
{
    static const QRegularExpression format(QStringLiteral("\\A(0|[1-9][0-9]*)\\.(0|[1-9][0-9]*)\\.(0|[1-9][0-9]*)\\z"));
    qsizetype end = 0;
    const auto version = QVersionNumber::fromString(text, &end);
    return end == text.size() && format.match(text).hasMatch() ? version : QVersionNumber{};
}

QByteArray assetDigest(const QString &text)
{
    static const QRegularExpression format(QStringLiteral("\\Asha256:[0-9a-f]{64}\\z"));
    return format.match(text).hasMatch() ? QByteArray::fromHex(text.sliced(7).toLatin1()) : QByteArray{};
}

bool stableRelease(const QJsonObject &release)
{
    return !release.value(QStringLiteral("draft")).toBool(true)
        && !release.value(QStringLiteral("prerelease")).toBool(true);
}

bool matchesAsset(const QJsonObject &asset, const QString &url)
{
    return asset.value(QStringLiteral("name")).toString() == QLatin1String(ArchiveName)
        && asset.value(QStringLiteral("state")).toString() == QStringLiteral("uploaded")
        && asset.value(QStringLiteral("browser_download_url")).toString() == url;
}

std::optional<ReleaseAsset> parseAsset(const QJsonObject &asset, const QVersionNumber &version, const QString &url)
{
    if (!matchesAsset(asset, url)) {
        return std::nullopt;
    }
    const auto size = asset.value(QStringLiteral("size")).toInteger();
    if (size <= 0 || size > MaxAssetBytes) {
        return std::nullopt;
    }
    const auto hash = assetDigest(asset.value(QStringLiteral("digest")).toString());
    if (hash.isEmpty()) {
        return std::nullopt;
    }
    return ReleaseAsset{version, QUrl(url), hash, size};
}
}

QVersionNumber packageVersion(const QString &path)
{
    QFile file(QDir(path).filePath(QStringLiteral("metadata.json")));
    if (!file.open(QIODevice::ReadOnly) || file.size() > 64 * 1024) {
        return {};
    }

    const auto metadata = QJsonDocument::fromJson(file.readAll()).object();
    const auto plugin = metadata.value(QStringLiteral("KPlugin")).toObject();
    if (plugin.value(QStringLiteral("Id")).toString() != QLatin1String(PackageId)
        || metadata.value(QStringLiteral("KPackageStructure")).toString() != QStringLiteral("Plasma/Applet")) {
        return {};
    }
    return stableVersion(plugin.value(QStringLiteral("Version")).toString());
}

std::optional<ReleaseAsset> availableAsset(const QByteArray &json, const QVersionNumber &installed, const QString &stagedPath)
{
    if (installed.isNull()) {
        return std::nullopt;
    }

    const auto release = QJsonDocument::fromJson(json).object();
    if (!stableRelease(release)) {
        return std::nullopt;
    }
    const auto tag = release.value(QStringLiteral("tag_name")).toString();
    const auto version = tag.startsWith(u'v') ? stableVersion(tag.sliced(1)) : QVersionNumber{};
    if (version <= installed || version <= completePackageVersion(stagedPath)) {
        return std::nullopt;
    }

    const auto expectedUrl = QStringLiteral("https://github.com/Lucenx9/milkdrop-plasma/releases/download/%1/%2")
                                 .arg(tag, QLatin1String(ArchiveName));
    const auto assets = release.value(QStringLiteral("assets")).toArray();
    for (const auto &value : assets) {
        if (const auto asset = parseAsset(value.toObject(), version, expectedUrl)) {
            return asset;
        }
    }
    return std::nullopt;
}
}
