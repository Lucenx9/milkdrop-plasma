#include <QCoreApplication>
#include <QFile>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QTemporaryDir>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QTemporaryDir directory;
    const auto writePreset = [&](const QString &name, const QByteArray &settings) {
        QFile file(directory.filePath(name));
        return file.open(QIODevice::WriteOnly) && file.write(settings) == settings.size();
    };
    if (!writePreset("quiet.milk", "[preset00]\nfDecay=0.99\nrot=0\nwave_r=1\nwave_b=0\n")
        || !writePreset("bright.milk2", "blending_progress=0\n[PRESET1_BEGIN]\nNAME=Bright\n[preset00]\n"
                        "rot=0.1\nwarp=1.5\nfDecay=0.82\nwave_r=0\nwave_b=1\n[PRESET1_END]\n"
                        "[PRESET2_BEGIN]\nNAME=Quiet\n[preset00]\nrot=0\nwarp=0\nfDecay=0.99\nwave_r=1\nwave_b=0\n[PRESET2_END]\n")) {
        return 2;
    }
    QFile largePreset(directory.filePath("large.milk"));
    if (!writePreset("empty.milk", {}) || !largePreset.open(QIODevice::WriteOnly) || !largePreset.resize(32 * 1024 * 1024 + 1)) {
        return 2;
    }
    largePreset.close();
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("folderPath", directory.path());
    QObject::connect(&engine, &QQmlApplicationEngine::exit, &app, &QCoreApplication::exit);
    engine.load(QUrl::fromLocalFile(app.arguments().at(1)));
    return engine.rootObjects().isEmpty() ? 2 : app.exec();
}
