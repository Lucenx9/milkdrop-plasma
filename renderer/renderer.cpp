#include "renderer.h"
#include "audiodsp.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <numbers>

namespace
{
using namespace FrameProtocol;
constexpr qsizetype MaximumPresetBytes = 32 * 1024 * 1024;

QString textureFolder(const QString &preset, const QString &collection)
{
    const auto collectionPath = QFileInfo(collection).canonicalFilePath();
    const auto presetPath = QFileInfo(preset).canonicalPath();
    const QDir root(collectionPath);
    for (auto directory = QDir(presetPath); !root.relativeFilePath(directory.absolutePath()).startsWith(QStringLiteral(".."));) {
        const QString path = directory.filePath(QStringLiteral("textures"));
        if (QFileInfo(path).isDir()) {
            return path;
        }
        if (directory == root || !directory.cdUp()) {
            break;
        }
    }
    return presetPath;
}

QByteArray readPreset(const QString &preset)
{
    QFile file(preset);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    auto data = file.read(MaximumPresetBytes + 1);
    return data.size() <= MaximumPresetBytes ? data : QByteArray{};
}

void syntheticAudio(std::vector<float> &samples, qint64 firstSample, int count)
{
    samples.resize(count * AudioChannels);
    for (int i = 0; i < count; ++i) {
        const double t = double(firstSample + i) / AudioDsp::SampleRate;
        const double beatTime = t - 0.4 * std::floor(t / 0.4);
        const double kick = 0.3 * std::exp(-11 * beatTime) * std::sin(164 * std::numbers::pi * t);
        samples[AudioChannels * i] = kick + 0.07 * std::sin(1740 * std::numbers::pi * t);
        samples[AudioChannels * i + 1] = kick + 0.08 * std::sin(4740 * std::numbers::pi * t);
    }
}
}

using namespace FrameProtocol;

Renderer::~Renderer()
{
    lactea_set_log_callback(nullptr, nullptr);
}

bool Renderer::setTextureFolder(const QString &path)
{
    if (path == m_textures) {
        return true;
    }
    if (lactea_set_texture_dir(m_engine.get(), path.toUtf8().constData()) != LACTEA_STATUS_OK) {
        return false;
    }
    m_textures = path;
    return true;
}

bool Renderer::load(const Request &request)
{
    if (request.preset == m_preset) {
        return true;
    }
    const auto data = readPreset(request.preset);
    if (data.isEmpty() || !setTextureFolder(textureFolder(request.preset, request.collection))) {
        return false;
    }
    const auto *bytes = reinterpret_cast<const uint8_t *>(data.constData());
    const double now = m_clock.elapsed() / 1000.0;
    const double blend = m_preset.isEmpty() || now < m_blendUntil ? 0 : request.blend;
    m_shaderFallback = false;
    if (lactea_load_preset_ex(m_engine.get(), bytes, data.size(), request.preset.toUtf8().constData(), blend) != LACTEA_STATUS_OK) {
        return false;
    }
    static const QRegularExpression shaderHandle(QStringLiteral("(?mi)^MD3[12]=\\h*\\+?0*[1-9]"));
    m_approximate = m_shaderFallback || shaderHandle.match(QString::fromLatin1(data)).hasMatch();
    m_blendUntil = m_clock.elapsed() / 1000.0 + blend;
    m_preset = request.preset;
    return true;
}

bool Renderer::pushAudio(const Request &request, double now, double elapsed)
{
    if (request.synthetic) {
        const auto end = qRound64(now * AudioDsp::SampleRate);
        const auto start = qRound64((now - std::clamp(elapsed, 0.001, 0.1)) * AudioDsp::SampleRate);
        syntheticAudio(m_samples, start, end - start);
    } else {
        if (request.pcm.isEmpty()) {
            return true;
        }
        m_samples.resize(request.pcm.size() / sizeof(float));
        std::memcpy(m_samples.data(), request.pcm.constData(), request.pcm.size());
        std::ranges::transform(m_samples, m_samples.begin(), [gain = request.gain](float sample) {
            return std::isfinite(sample) ? float(std::clamp(sample * gain, -1.0, 1.0)) : 0.0f;
        });
    }
    return lactea_push_pcm_f32(m_engine.get(), m_samples.data(), m_samples.size() / AudioChannels, AudioChannels) == LACTEA_STATUS_OK;
}

bool Renderer::setFps(int fps)
{
    if (fps == m_fps) {
        return true;
    }
    if (lactea_set_fps(m_engine.get(), fps) != LACTEA_STATUS_OK) {
        return false;
    }
    m_fps = fps;
    return true;
}

bool Renderer::prepareSize(const QSize &size, int initialFps)
{
    if (size == m_size) {
        return true;
    }
    const bool ready = m_engine
        ? lactea_resize(m_engine.get(), size.width(), size.height()) == LACTEA_STATUS_OK
        : createEngine(size, initialFps);
    if (ready) {
        m_size = size;
    }
    return ready;
}

bool Renderer::createEngine(const QSize &size, int initialFps)
{
    lactea_set_log_callback([](LacteaLogLevel, const char *message, void *target) {
        if (std::strstr(message, "shader fallback:") || std::strstr(message, "shader rejected by the device:")) {
            *static_cast<std::atomic_bool *>(target) = true;
        }
    }, &m_shaderFallback);
    LacteaConfig config;
    lactea_config_default(&config);
    config.width = size.width();
    config.height = size.height();
    config.fps = initialFps;
    config.sample_rate = AudioDsp::SampleRate;
    config.compat = LACTEA_COMPAT_AUTO;
    m_engine.reset(lactea_create(&config));
    m_fps = initialFps;
    m_averagePeriod = 1.0 / initialFps;
    m_clock.start();
    return bool(m_engine);
}

Result Renderer::render(const Request &request, uchar *pixels)
{
    if (!prepareSize(request.size, request.fps)) {
        return EngineError;
    }
    if (!load(request)) {
        return PresetError;
    }
    const double now = m_clock.nsecsElapsed() * 1e-9;
    const double elapsed = m_frame == 0 ? m_averagePeriod : now - m_previousFrameTime;
    m_previousFrameTime = now;
    m_averagePeriod = std::lerp(m_averagePeriod, std::clamp(elapsed, 1.0 / MaximumFps, 1.0), 0.1);
    lactea_set_mouse(m_engine.get(), request.mouse.x(), request.mouse.y(), request.mouseInside, request.mousePressed);
    if (!setFps(qRound(1.0 / m_averagePeriod)) || !pushAudio(request, now, elapsed)) {
        return EngineError;
    }
    if (lactea_render_to_buffer(m_engine.get(), now, m_frame, pixels, frameBytes(request.size)) != LACTEA_STATUS_OK) {
        return EngineError;
    }
    ++m_frame;
    return m_approximate ? ApproximateFrame : Frame;
}
