#pragma once

#include <QDataStream>
#include <QPointF>
#include <QSize>

namespace FrameProtocol
{
constexpr int Fps = 30;
constexpr int MaximumWidth = 1280;
constexpr int MaximumHeight = 720;
constexpr qsizetype BytesPerPixel = 4;
constexpr int AudioChannels = 2;
enum Result : quint8 { Frame, ApproximateFrame, PresetError, EngineError };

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

    bool isValid() const
    {
        const QSize maximum(MaximumWidth, MaximumHeight);
        const bool validDimensions = !size.isEmpty() && size.boundedTo(maximum) == size;
        return validDimensions && pcm.size() % (AudioChannels * sizeof(float)) == 0;
    }
};

inline QDataStream &operator<<(QDataStream &out, const Request &request)
{
    return out << request.size << request.preset << request.collection << request.blend
               << request.pcm << request.gain << request.synthetic
               << request.mouse << request.mouseInside << request.mousePressed;
}

inline QDataStream &operator>>(QDataStream &in, Request &request)
{
    return in >> request.size >> request.preset >> request.collection >> request.blend
              >> request.pcm >> request.gain >> request.synthetic
              >> request.mouse >> request.mouseInside >> request.mousePressed;
}

inline bool isFrame(Result result)
{
    return result == Frame || result == ApproximateFrame;
}
}
