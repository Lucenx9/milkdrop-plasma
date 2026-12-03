#pragma once

#include "frameprotocol.h"
#include "lactea.h"

#include <QElapsedTimer>
#include <atomic>
#include <memory>

class Renderer
{
public:
    ~Renderer();
    FrameProtocol::Result render(const FrameProtocol::Request &request);
    QByteArray pixels;

private:
    bool load(const FrameProtocol::Request &request);
    bool setTextureFolder(const QString &path);
    bool pushAudio(const FrameProtocol::Request &request);
    bool prepareSize(const QSize &size);
    bool createEngine(const QSize &size);
    std::unique_ptr<LacteaEngine, decltype(&lactea_destroy)> m_engine{nullptr, lactea_destroy};
    QString m_preset;
    QString m_textures;
    QSize m_size;
    QElapsedTimer m_clock;
    double m_blendUntil = 0;
    std::atomic_bool m_shaderFallback = false;
    quint32 m_frame = 0;
    bool m_approximate = false;
};
