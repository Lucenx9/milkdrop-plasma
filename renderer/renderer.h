#pragma once

#include "frameprotocol.h"
#include "lactea.h"

#include <QElapsedTimer>
#include <atomic>
#include <memory>
#include <vector>

class Renderer
{
public:
    ~Renderer();
    FrameProtocol::Result render(const FrameProtocol::Request &request, uchar *pixels);

private:
    bool load(const FrameProtocol::Request &request);
    bool setTextureFolder(const QString &path);
    bool pushAudio(const FrameProtocol::Request &request);
    bool setFps(int fps);
    bool prepareSize(const QSize &size);
    bool createEngine(const QSize &size);
    std::unique_ptr<LacteaEngine, decltype(&lactea_destroy)> m_engine{nullptr, lactea_destroy};
    QString m_preset;
    QString m_textures;
    QSize m_size;
    QElapsedTimer m_clock;
    double m_blendUntil = 0;
    std::atomic_bool m_shaderFallback = false;
    std::vector<float> m_samples;
    quint64 m_syntheticSample = 0;
    int m_fps = FrameProtocol::Fps;
    quint32 m_frame = 0;
    bool m_approximate = false;
};
