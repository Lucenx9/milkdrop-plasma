#include "frameprotocol.h"

#include <QIODevice>
#include <cstdlib>
#include <iostream>
#include <limits>

namespace
{
using namespace FrameProtocol;

void check(bool valid, const char *description)
{
    if (!valid) {
        std::cerr << description << '\n';
        std::exit(EXIT_FAILURE);
    }
}

QByteArray legacyRequest(const Request &source)
{
    QByteArray bytes;
    QDataStream out(&bytes, QIODevice::WriteOnly);
    out << source.size << source.preset << source.collection << source.blend
        << source.pcm << source.gain << source.synthetic
        << source.mouse << source.mouseInside << source.mousePressed;
    return bytes;
}

void checkRequest(QDataStream &in, const Request &source, Request &request)
{
    in >> request;
    check(in.status() == QDataStream::Ok && request.isValid(), "The request is incomplete or invalid.");
    check(request.fps == source.fps && request.size == source.size, "The frame settings changed.");
    check(request.preset == source.preset && request.collection == source.collection, "The preset paths changed.");
    check(request.blend == source.blend && request.pcm == source.pcm, "The blend or audio samples changed.");
    check(request.gain == source.gain && request.synthetic == source.synthetic, "The audio settings changed.");
    check(request.mouse == source.mouse && request.mouseInside && request.mousePressed, "The mouse settings changed.");
}

void requestRoundTrip()
{
    Request source{QSize(120, 40), QStringLiteral("A.milk"), QStringLiteral("/collection"),
                   1.5, QByteArray(16, 'x'), 0.5, false, QPointF(0.1, 0.9), true, true, 120};
    QByteArray bytes;
    QDataStream out(&bytes, QIODevice::WriteOnly);
    out << source;
    const auto legacy = legacyRequest(source);
    QDataStream prefix(bytes);
    qint32 marker, fps;
    prefix >> marker >> fps;
    check(marker == FpsPrefix && fps == source.fps, "The frame rate prefix changed.");
    bytes.append(legacy);
    QDataStream in(bytes);
    Request request;
    checkRequest(in, source, request);
    source.fps = Fps;
    checkRequest(in, source, request);
    check(in.atEnd(), "The request length changed.");
    QByteArray current;
    QDataStream writer(&current, QIODevice::WriteOnly);
    writer << source;
    check(current == legacy, "The default request format changed.");
}

void requestBounds()
{
    Request request;
    request.size = QSize(MaximumWidth, MaximumHeight);
    check(request.isValid(), "The maximum frame size failed.");
    request.fps = MaximumFps + 1;
    check(!request.isValid(), "The rate exceeds the maximum.");
    request.fps = 0;
    check(!request.isValid(), "The renderer accepted a zero rate.");
    request.fps = Fps;
    request.pcm = QByteArray(4, 'x');
    check(!request.isValid(), "The renderer accepted a partial stereo sample.");
    check(frameBytes(QSize(1, MaximumHeight + 1)) == 0, "The height exceeds the maximum.");
    check(frameBytes(QSize(std::numeric_limits<int>::max(), 2)) == 0, "The width exceeds the maximum.");
}

void responseBounds()
{
    const QSize size(MaximumWidth, MaximumHeight);
    const Response frame{ApproximateFrame, MaximumFrameBytes};
    QByteArray bytes;
    QDataStream out(&bytes, QIODevice::WriteOnly);
    out << frame;
    check(bytes.size() == 5, "The response header length changed.");
    QDataStream in(bytes);
    Response response;
    in >> response;
    check(response.result == frame.result && response.isValid(size), "The response changed.");
    check(!response.isValid(QSize(30, 30)), "The pixel count differs from the requested size.");
    check(!Response{Frame, MaximumFrameBytes + 1}.isValid(size), "The pixel count exceeds the shared memory size.");
    check(!Response{Frame, 0}.isValid(QSize()), "The frame has no pixels.");
    check(Response{PresetError, 0}.isValid(size), "The preset error failed.");
    check(!Response{EngineError, 4}.isValid(size), "The error contains pixels.");
    check(!Response{Result(255), 0}.isValid(size), "The response code is unknown.");
}

void sharedFrameBounds()
{
    SharedFrame parent(SharedFrame::createFile());
    check(parent.pixels(), "Cannot create the frame buffer.");
    SharedFrame child(dup(parent.handle()));
    check(child.pixels(), "Cannot map the frame buffer.");
    child.pixels()[MaximumFrameBytes - 1] = 123;
    check(parent.pixels()[MaximumFrameBytes - 1] == 123, "The processes cannot share the last pixel.");

    const int fd = SharedFrame::createFile();
    check(ftruncate(fd, MaximumFrameBytes - 1) == 0, "Cannot resize the test buffer.");
    SharedFrame shortFile(fd);
    check(!shortFile.pixels(), "The mapping exceeds the file size.");
}

void frameTiming()
{
    using namespace std::chrono_literals;
    check(effectiveFps(0, 144) == 144, "The automatic rate differs from a 144 Hz screen.");
    check(effectiveFps(0, 360) == 360, "The automatic rate differs from a 360 Hz screen.");
    check(effectiveFps(0, 2000) == MaximumFps, "The automatic rate exceeds the maximum.");
    check(effectiveFps(0, 47.95) == 48, "The automatic rate differs from the screen rate.");
    check(effectiveFps(0, 0) == Fps, "The default screen rate changed.");
    check(effectiveFps(-1, 60) == 1 && effectiveFps(2000, 60) == MaximumFps, "The explicit rate exceeds its limits.");
    check(effectiveFps(90, 60) == 90, "The explicit rate changed.");
    check(nextFrameDelay(30, 20ms) == 13333333ns, "The delay includes the rendering time.");
    check(nextFrameDelay(30, 34ms) == 0ns, "A late frame waits for another period.");
    check(nextFrameDelay(120, 0ns) == 8333333ns, "The timer ignored the selected rate.");
}
}

int main()
{
    requestRoundTrip();
    requestBounds();
    responseBounds();
    sharedFrameBounds();
    frameTiming();
}
