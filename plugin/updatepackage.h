#pragma once

#include <QByteArray>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <QVersionNumber>

#include <optional>

namespace WidgetUpdate
{
inline constexpr auto PackageId = "io.github.lucenx9.milkdrop";
inline constexpr auto ReleaseApi = "https://api.github.com/repos/Lucenx9/milkdrop-plasma/releases/latest";

struct ReleaseAsset
{
    QVersionNumber version;
    QUrl url;
    QByteArray sha256;
    qint64 size;
};

bool supportsDistribution(const QString &id, const QString &version, const QStringList &parents);
std::optional<ReleaseAsset> availableAsset(const QByteArray &json, const QVersionNumber &installed, const QString &stagedPath);
QVersionNumber packageVersion(const QString &path);
QVersionNumber completePackageVersion(const QString &path);
bool stagePackage(const QString &archivePath, const ReleaseAsset &asset, const QString &stagedPath);
bool activatePackage(const QString &installedPath, const QString &stagedPath, const QVersionNumber &running);
}
