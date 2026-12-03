#include "renderer.h"
#include "collectionimport.h"

#include <QCoreApplication>

#include <QFile>
#include <csignal>
#include <sys/prctl.h>
#include <unistd.h>

namespace
{
using namespace FrameProtocol;

bool importParentIsAlive()
{
    const auto parent = qEnvironmentVariableIntValue("MILKDROP_IMPORT_PARENT_PID");
    if (parent == 0) {
        return true;
    }
    return prctl(PR_SET_PDEATHSIG, SIGKILL, 0L, 0L, 0L) == 0 && getppid() == parent;
}

int run(QFile &input, QFile &output)
{
    QDataStream requests(&input);
    QDataStream responses(&output);
    Renderer renderer;
    Request request;
    while ((requests >> request).status() == QDataStream::Ok) {
        const auto result = request.isValid() ? renderer.render(request) : EngineError;
        responses << quint8(result) << quint32(isFrame(result) ? renderer.pixels.size() : 0);
        if (isFrame(result)) {
            responses.writeRawData(renderer.pixels.constData(), renderer.pixels.size());
        }
        if (responses.status() != QDataStream::Ok || !output.flush()) {
            return 1;
        }
    }
    return requests.atEnd() ? 0 : 1;
}
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    const auto arguments = app.arguments();
    if (arguments.value(1) == QStringLiteral("import")) {
        return importParentIsAlive() ? importCollection(arguments.mid(2)) : 1;
    }
    lactea_set_log_level(LACTEA_LOG_LEVEL_WARN);
    QFile input;
    QFile output;
    const int pipe = dup(STDOUT_FILENO);
    if (pipe < 0 || !output.open(pipe, QIODevice::WriteOnly, QFileDevice::AutoCloseHandle)) {
        return 1;
    }
    // Read only the requested bytes. The parent waits for a reply before it sends more data.
    if (dup2(STDERR_FILENO, STDOUT_FILENO) < 0
        || !input.open(STDIN_FILENO, QIODevice::ReadOnly | QIODevice::Unbuffered)) {
        return 1;
    }
    return run(input, output);
}
