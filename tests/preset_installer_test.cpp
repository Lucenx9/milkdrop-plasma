#include "presetinstaller.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    const QTemporaryDir directory;
    if (!directory.isValid()) {
        qCritical("Cannot make the test directory.");
        return 1;
    }
    const auto dataPath = directory.filePath(QStringLiteral("data"));
    const auto linkPath = directory.filePath(QStringLiteral("link"));
    if (!QDir().mkdir(dataPath) || !QFile::link(dataPath, linkPath)) {
        qCritical("Cannot make the test data directory.");
        return 1;
    }
    qputenv("XDG_DATA_HOME", QFile::encodeName(linkPath));

    PresetInstaller installer(nullptr, {});
    const auto collection = QDir(installer.library().toLocalFile()).filePath(QStringLiteral("Pack"));
    if (!QDir().mkpath(collection)) {
        qCritical("Cannot make the test collection.");
        return 1;
    }

    QUrl selected;
    QObject::connect(&installer, &PresetInstaller::installed, &app, [&](const QUrl &folder) { selected = folder; });
    const auto folder = QUrl::fromLocalFile(collection);
    installer.importFolder(folder);
    if (installer.state() != PresetInstaller::Idle || selected != folder) {
        qCritical("The installer must select the existing collection through the configured library path.");
        return 1;
    }
}
