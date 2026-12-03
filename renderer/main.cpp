#include "renderer.h"
#include "collectionimport.h"

#include <QCoreApplication>

#include <QFile>
#include <csignal>
#include <cstdio>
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

bool readRequest(QDataStream &stream, QFile &input, Request &request)
{
    // A pipe can split a request at any byte, including inside the audio samples.
    do {
        stream.startTransaction();
        stream >> request;
        if (stream.commitTransaction()) {
            return true;
        }
        if (stream.status() != QDataStream::ReadPastEnd) {
            return false;
        }
    } while (!std::feof(stdin) && input.error() == QFileDevice::NoError);
    return false;
}

Result renderFrame(Renderer &renderer, const Request &request, uchar *sharedPixels, QByteArray &pipePixels)
{
    if (!request.isValid()) {
        return EngineError;
    }
    if (sharedPixels) {
        return renderer.render(request, sharedPixels);
    }
    pipePixels.resizeForOverwrite(frameBytes(request.size));
    return renderer.render(request, reinterpret_cast<uchar *>(pipePixels.data()));
}

bool writeResponse(QDataStream &output, Response response, const QByteArray &pipePixels)
{
    output << response;
    if (!pipePixels.isEmpty()) {
        output.writeRawData(pipePixels.constData(), response.length);
    }
    return output.status() == QDataStream::Ok;
}

int run(QFile &input, QFile &output, uchar *sharedPixels)
{
    QDataStream requests(&input);
    QDataStream responses(&output);
    Renderer renderer;
    QByteArray pipePixels;
    Request request;
    char firstByte;
    while (input.peek(&firstByte, 1) == 1) {
        if (!readRequest(requests, input, request)) {
            return 1;
        }
        const auto result = renderFrame(renderer, request, sharedPixels, pipePixels);
        const quint32 length = isFrame(result) ? frameBytes(request.size) : 0;
        if (!writeResponse(responses, {result, length}, pipePixels) || !output.flush()) {
            return 1;
        }
    }
    return input.error() == QFileDevice::NoError ? 0 : 1;
}

int runRenderer(uchar *sharedPixels)
{
    QFile input;
    QFile output;
    const int pipe = dup(STDOUT_FILENO);
    if (pipe < 0 || !output.open(pipe, QIODevice::WriteOnly, QFileDevice::AutoCloseHandle)) {
        return 1;
    }
    // The FILE overload permits a short buffered read from a pipe.
    if (dup2(STDERR_FILENO, STDOUT_FILENO) < 0
        || !input.open(stdin, QIODevice::ReadOnly)) {
        return 1;
    }
    return run(input, output, sharedPixels);
}

int runSharedRenderer(const QString &descriptor)
{
    const int fd = descriptor.toInt();
    if (fd <= STDERR_FILENO) {
        return 1;
    }
    SharedFrame frame(fd);
    return frame.pixels() ? runRenderer(frame.pixels()) : 1;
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
    if (arguments.value(1) == QStringLiteral("--shm-fd")) {
        return runSharedRenderer(arguments.value(2));
    }
    return runRenderer(nullptr);
}
