#pragma once

#include <QFileInfo>
#include <QStringList>

namespace PresetAssets
{
inline constexpr qsizetype MaximumPresetBytes = 32 * 1024 * 1024;

inline bool isPreset(const QString &path)
{
    const auto suffix = QFileInfo(path).suffix().toLower();
    return suffix == QStringLiteral("milk") || suffix == QStringLiteral("milk2");
}

inline bool isTexture(const QString &path)
{
    static const QStringList extensions{
        QStringLiteral("bmp"), QStringLiteral("dds"), QStringLiteral("dib"), QStringLiteral("gif"),
        QStringLiteral("jfif"), QStringLiteral("jpeg"), QStringLiteral("jpg"), QStringLiteral("png"), QStringLiteral("tga")
    };
    return extensions.contains(QFileInfo(path).suffix().toLower());
}

inline bool isAsset(const QString &path)
{
    return isPreset(path) || isTexture(path);
}
}
