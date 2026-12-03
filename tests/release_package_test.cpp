#include "frameprotocol.h"

#include <QCoreApplication>
#include <QFile>
#include <QProcess>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QStandardPaths>
#include <QSysInfo>
#include <QTemporaryDir>
#include <memory>
#include <stdexcept>

namespace
{
void check(bool valid, const char *message)
{
    if (!valid) {
        throw std::runtime_error(message);
    }
}

std::unique_ptr<QObject> loadComponent(QQmlEngine &engine, const QString &path)
{
    QQmlComponent component(&engine, QUrl::fromLocalFile(path));
    std::unique_ptr<QObject> object(component.create());
    if (!object) {
        throw std::runtime_error(component.errorString().toStdString());
    }
    return object;
}

void checkPlugins(const QDir &package)
{
    QQmlEngine engine;
    const auto audio = loadComponent(engine, package.filePath(QStringLiteral("contents/ui/AudioSource.qml")));
    check(audio->property("active").toBool(), "The audio component is inactive.");
    const auto updates = loadComponent(engine, package.filePath(QStringLiteral("contents/ui/WidgetUpdate.qml")));
    const auto *controller = updates->property("controller").value<QObject *>();
    check(controller && controller->property("enabled").toBool(), "The update service did not start.");
}

QByteArray renderFrame(const QString &rendererPath, const FrameProtocol::Request &request)
{
    QByteArray bytes;
    QDataStream writer(&bytes, QIODevice::WriteOnly);
    writer << request;
    QProcess renderer;
    renderer.setProcessChannelMode(QProcess::ForwardedErrorChannel);
    renderer.start(rendererPath, {});
    check(renderer.waitForStarted(), "The preset renderer did not start.");
    check(renderer.write(bytes) == bytes.size(), "Cannot send the frame request.");
    renderer.closeWriteChannel();
    check(renderer.waitForFinished(60000), "The preset renderer did not finish in one minute.");
    check(renderer.exitStatus() == QProcess::NormalExit && renderer.exitCode() == 0, "The preset renderer failed.");
    return renderer.readAllStandardOutput();
}

void checkRenderer(const QDir &package)
{
    QTemporaryDir directory;
    QFile preset(directory.filePath(QStringLiteral("sample.milk")));
    check(preset.open(QIODevice::WriteOnly), "Cannot create the test preset.");
    const QByteArray contents("[preset00]\nfDecay=0.99\nwave_r=1\nwave_g=0.5\n");
    check(preset.write(contents) == contents.size(), "Cannot write the test preset.");
    preset.close();

    FrameProtocol::Request request;
    request.size = QSize(64, 48);
    request.preset = preset.fileName();
    request.collection = directory.path();
    const auto bytes = renderFrame(package.filePath(QStringLiteral("contents/bin/milkdrop-preset-renderer")), request);
    QDataStream reader(bytes);
    FrameProtocol::Response response;
    reader >> response;
    check(FrameProtocol::isFrame(response.result) && response.isValid(request.size), "The renderer did not return a frame.");
    check(bytes.size() == FrameProtocol::Response::HeaderBytes + response.length, "The frame has the wrong length.");
}
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    qInfo() << QSysInfo::prettyProductName() << QSysInfo::currentCpuArchitecture() << "Qt" << qVersion();
    const QDir data(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation));
    const QDir package(data.filePath(QStringLiteral("plasma/plasmoids/io.github.lucenx9.milkdrop")));
    try {
        checkPlugins(package);
        checkRenderer(package);
    } catch (const std::exception &error) {
        qCritical() << error.what();
        return 1;
    }
    return 0;
}
