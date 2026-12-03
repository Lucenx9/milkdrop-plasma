#pragma once

#include <QDataStream>
#include <QPointF>
#include <QSize>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

namespace FrameProtocol
{
constexpr int Fps = 30;
constexpr int MaximumFps = 1000;
constexpr int MaximumWidth = 1280;
constexpr int MaximumHeight = 720;
constexpr qsizetype BytesPerPixel = 4;
constexpr qsizetype MaximumFrameBytes = MaximumWidth * MaximumHeight * BytesPerPixel;
constexpr int AudioChannels = 2;
enum Result : quint8 { Frame, ApproximateFrame, PresetError, EngineError };

class SharedFrame
{
public:
    static int createFile()
    {
        const int fd = memfd_create("milkdrop-frame", MFD_CLOEXEC);
        if (fd < 0) {
            return -1;
        }
        if (fd <= STDERR_FILENO || ftruncate(fd, MaximumFrameBytes) != 0) {
            close(fd);
            return -1;
        }
        return fd;
    }

    explicit SharedFrame(int fd) : m_fd(fd)
    {
        struct stat info;
        if (fd < 0 || fstat(fd, &info) != 0) {
            return;
        }
        if (info.st_size >= MaximumFrameBytes) {
            m_mapping = mmap(nullptr, MaximumFrameBytes, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        }
    }

    ~SharedFrame() { reset(); }
    Q_DISABLE_COPY_MOVE(SharedFrame)

    int handle() const { return m_fd; }
    uchar *pixels() const { return m_mapping == MAP_FAILED ? nullptr : static_cast<uchar *>(m_mapping); }

    void reset()
    {
        if (m_mapping != MAP_FAILED) {
            munmap(m_mapping, MaximumFrameBytes);
            m_mapping = MAP_FAILED;
        }
        if (m_fd >= 0) {
            close(m_fd);
            m_fd = -1;
        }
    }

private:
    int m_fd;
    void *m_mapping = MAP_FAILED;
};

inline qsizetype frameBytes(QSize size)
{
    const QSize maximum(MaximumWidth, MaximumHeight);
    if (size.isEmpty() || size.boundedTo(maximum) != size) {
        return 0;
    }
    return size.width() * size.height() * BytesPerPixel;
}

inline int effectiveFps(int target, double refreshRate)
{
    if (target == 0) {
        return std::isfinite(refreshRate) && refreshRate > 0
            ? qRound(std::clamp(refreshRate, 1.0, double(MaximumFps))) : Fps;
    }
    return std::clamp(target, 1, MaximumFps);
}

inline std::chrono::nanoseconds nextFrameDelay(int fps, std::chrono::nanoseconds elapsed)
{
    using namespace std::chrono;
    const auto period = duration_cast<nanoseconds>(seconds(1)) / fps;
    return std::max(nanoseconds::zero(), period - elapsed);
}

struct Request {
    QSize size;
    QString preset;
    QString collection;
    double blend = 0;
    QByteArray pcm;
    double gain = 1;
    bool synthetic = true;
    QPointF mouse;
    bool mouseInside = false;
    bool mousePressed = false;
    int fps = Fps;

    bool isValid() const
    {
        return frameBytes(size) && fps >= 1 && fps <= MaximumFps
            && pcm.size() % (AudioChannels * sizeof(float)) == 0;
    }
};

// An in-place install can pair an older plugin in Plasma with the new renderer at 30 fps.
constexpr qint32 FpsPrefix = -2;

inline QDataStream &operator<<(QDataStream &out, const Request &request)
{
    if (request.fps != Fps || request.size.width() == FpsPrefix) {
        out << FpsPrefix << qint32(request.fps);
    }
    return out << request.size << request.preset << request.collection << request.blend
               << request.pcm << request.gain << request.synthetic
               << request.mouse << request.mouseInside << request.mousePressed;
}

inline QDataStream &operator>>(QDataStream &in, Request &request)
{
    qint32 width, height;
    in >> width;
    request.fps = Fps;
    if (width == FpsPrefix) {
        in >> request.fps >> width;
    }
    in >> height;
    request.size = QSize(width, height);
    return in >> request.preset >> request.collection >> request.blend
              >> request.pcm >> request.gain >> request.synthetic
              >> request.mouse >> request.mouseInside >> request.mousePressed;
}

inline bool isFrame(Result result)
{
    return result == Frame || result == ApproximateFrame;
}

struct Response {
    Result result = EngineError;
    quint32 length = 0;
    static constexpr int HeaderBytes = sizeof(quint8) + sizeof(quint32);

    bool isValid(QSize size) const
    {
        if (isFrame(result)) {
            return length > 0 && length == frameBytes(size);
        }
        return (result == PresetError || result == EngineError) && length == 0;
    }
};

inline QDataStream &operator<<(QDataStream &out, const Response &response)
{
    return out << quint8(response.result) << response.length;
}

inline QDataStream &operator>>(QDataStream &in, Response &response)
{
    quint8 result;
    in >> result >> response.length;
    response.result = Result(result);
    return in;
}
}
