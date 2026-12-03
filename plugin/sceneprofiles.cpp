#include "sceneprofiles.h"
#include "presetassets.h"

#include <QFile>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QtConcurrentRun>
#include <algorithm>
#include <cmath>

namespace
{
constexpr qsizetype ProfileBytes = 32768;

QVariantMap settings(const QByteArray &header)
{
    const auto lines = header.split('\n');
    static const QList<QByteArray> fields{"rot", "warp", "fdecay", "wave_r", "wave_b", "blending_progress"};
    QVariantMap profile;
    for (const auto &line : lines) {
        const auto split = line.indexOf('=');
        const auto key = line.left(split).trimmed().toLower();
        if (!fields.contains(key)) {
            continue;
        }
        bool ok = false;
        const double value = line.sliced(split + 1).trimmed().toDouble(&ok);
        if (ok && std::isfinite(value)) {
            profile.insert(QString::fromLatin1(key), value);
        }
    }
    profile.insert(QStringLiteral("available"), true);
    return profile;
}

QVariantMap readProfile(const QString &path)
{
    QFile file(path);
    if (!QFileInfo(path).isFile() || !file.open(QIODevice::ReadOnly)) {
        return {};
    }
    const auto header = file.read(ProfileBytes);
    const auto remaining = file.bytesAvailable();
    if (header.isEmpty() || remaining > PresetAssets::MaximumPresetBytes - header.size()) {
        return {};
    }
    constexpr auto first = "[PRESET1_BEGIN]";
    constexpr auto second = "[PRESET2_BEGIN]";
    const auto start = header.indexOf(first);
    if (!path.endsWith(QStringLiteral(".milk2"), Qt::CaseInsensitive) || start < 0) {
        return settings(header);
    }
    const auto progress = settings(header.first(start)).value("blending_progress", 1.0).toDouble();
    // The shaders in the first half can extend beyond the initial settings.
    const auto data = header + file.read(remaining);
    const auto split = data.indexOf(second, start);
    if (split < 0) {
        return settings(header);
    }
    auto profile = settings(data.mid(start, std::min(ProfileBytes, split - start)));
    profile.insert("second", settings(data.mid(split, ProfileBytes)));
    profile.insert("progress", std::clamp(progress, 0.0, 1.0));
    return profile;
}

QVariantMap readFiles(const QStringList &files)
{
    QVariantMap profiles;
    for (const auto &file : files) {
        const auto profile = readProfile(file);
        if (!profile.isEmpty()) {
            profiles.insert(file, profile);
        }
    }
    return profiles;
}
}

void SceneProfiles::read(const QStringList &files, int request)
{
    auto *watcher = new QFutureWatcher<QVariantMap>(this);
    connect(watcher, &QFutureWatcherBase::finished, this, [this, watcher, request] {
        watcher->deleteLater();
        emit ready(request, watcher->result());
    });
    watcher->setFuture(QtConcurrent::run(readFiles, files));
}
