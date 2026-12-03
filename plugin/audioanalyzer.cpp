#include "audioanalyzer.h"

#include <pipewire/pipewire.h>
#include <spa/param/audio/format-utils.h>
#include <spa/utils/result.h>
#include <spa/utils/string.h>

#include <algorithm>
#include <array>
#include <cerrno>
#include <chrono>
#include <cmath>
#include <cstring>
#include <map>
#include <mutex>
#include <utility>

using namespace std::chrono_literals;

namespace
{
constexpr auto BufferTimeout = 250ms;
constexpr auto MaximumRetryDelay = 10000ms;
constexpr auto ActiveInterval = 17ms;
constexpr auto IdleInterval = 250ms;

QString pipeWireError(const char *action, int result)
{
    return QStringLiteral("PipeWire %1: %2").arg(QString::fromLatin1(action), QString::fromLocal8Bit(spa_strerror(result)));
}
}

struct AudioAnalyzer::Capture {
    struct Link {
        Link(pw_registry *registry, uint32_t id, uint32_t version)
            : proxy(static_cast<pw_link *>(pw_registry_bind(registry, id, PW_TYPE_INTERFACE_Link,
                                                           std::min(version, uint32_t{PW_VERSION_LINK}), 0)))
        {
            if (proxy) {
                static const pw_link_events events = {
                    .version = PW_VERSION_LINK_EVENTS,
                    .info = onInfo,
                };
                pw_link_add_listener(proxy, &listener, &events, this);
            }
        }

        ~Link()
        {
            if (proxy) {
                pw_proxy_destroy(reinterpret_cast<pw_proxy *>(proxy));
            }
        }

        Link(const Link &) = delete;
        Link &operator=(const Link &) = delete;

        static void onInfo(void *data, const pw_link_info *info)
        {
            static_cast<Link *>(data)->ready = info->state == PW_LINK_STATE_PAUSED || info->state == PW_LINK_STATE_ACTIVE;
        }

        pw_link *proxy;
        spa_hook listener{};
        bool ready = false;
    };

    explicit Capture(AudioAnalyzer &analyzer)
        : owner(analyzer)
    {
    }

    ~Capture()
    {
        if (running) {
            pw_thread_loop_lock(loop);
            links.clear();
            if (registry) {
                pw_proxy_destroy(reinterpret_cast<pw_proxy *>(registry));
            }
            if (stream) {
                pw_stream_destroy(stream);
            }
            pw_thread_loop_unlock(loop);
            pw_thread_loop_stop(loop);
        }
        if (loop) {
            pw_thread_loop_destroy(loop);
        }
    }

    QString start()
    {
        static std::once_flag initialization;
        std::call_once(initialization, [] { pw_init(nullptr, nullptr); });

        loop = pw_thread_loop_new("milkdrop-audio", nullptr);
        if (!loop) {
            return pipeWireError("cannot make the loop", -errno);
        }
        const int startResult = pw_thread_loop_start(loop);
        if (startResult < 0) {
            return pipeWireError("cannot start the loop", startResult);
        }
        running = true;

        static const pw_stream_events events = {
            .version = PW_VERSION_STREAM_EVENTS,
            .state_changed = onStateChanged,
            .process = onProcess,
        };
        pw_thread_loop_lock(loop);
        auto *properties = pw_properties_new(PW_KEY_MEDIA_TYPE, "Audio",
                                             PW_KEY_MEDIA_CATEGORY, "Capture",
                                             PW_KEY_MEDIA_ROLE, "Music",
                                             PW_KEY_STREAM_CAPTURE_SINK, "true",
                                             // A passive link does not keep an idle sink awake.
                                             PW_KEY_NODE_PASSIVE, "true",
                                             nullptr);
        stream = pw_stream_new_simple(pw_thread_loop_get_loop(loop), "MilkDrop Playback Monitor", properties, &events, this);
        int result = -errno;
        if (stream) {
            spa_audio_info_raw format{};
            format.format = SPA_AUDIO_FORMAT_F32;
            format.rate = AudioDsp::SampleRate;
            format.channels = 2;
            format.position[0] = SPA_AUDIO_CHANNEL_FL;
            format.position[1] = SPA_AUDIO_CHANNEL_FR;
            alignas(8) std::array<std::byte, 256> storage;
            spa_pod_builder builder = SPA_POD_BUILDER_INIT(storage.data(), storage.size());
            const spa_pod *params[] = {spa_format_audio_raw_build(&builder, SPA_PARAM_EnumFormat, &format)};
            // Do the work on the loop thread. Therefore, the loop lock also protects the sample ring.
            const auto flags = static_cast<pw_stream_flags>(PW_STREAM_FLAG_AUTOCONNECT | PW_STREAM_FLAG_MAP_BUFFERS);
            result = pw_stream_connect(stream, PW_DIRECTION_INPUT, PW_ID_ANY, flags, params, 1);
            if (result >= 0) {
                watchLinks();
            }
        }
        pw_thread_loop_unlock(loop);
        return result < 0 ? pipeWireError("cannot connect the capture", result) : QString{};
    }

    struct Snapshot {
        bool linked;
        bool available;
        QString error;
        double level;
        // The number of frames to analyze, or 0 during silence.
        std::size_t frames;
    };

    bool hasRecentAudio() const
    {
        return streaming && error.isEmpty() && std::chrono::steady_clock::now() - lastBuffer < BufferTimeout;
    }

    void copyNewest(void *output, std::size_t size) const
    {
        const auto first = (next + ring.size() - size) % ring.size();
        const auto tail = std::min(size, ring.size() - first);
        const auto tailBytes = tail * sizeof(AudioDsp::StereoFrame);
        std::memcpy(output, ring.data() + first, tailBytes);
        std::memcpy(static_cast<char *>(output) + tailBytes, ring.data(), (size - tail) * sizeof(AudioDsp::StereoFrame));
    }

    // Copies enough whole windows to include all audio since the last analysis. Zeros fill the start.
    std::size_t copyWindows(std::span<AudioDsp::StereoFrame> output)
    {
        constexpr auto windowSize = AudioDsp::WindowSize;
        const auto newWindows = (std::exchange(pending, 0) + windowSize - 1) / windowSize;
        const auto frames = std::clamp(newWindows, std::size_t{1}, output.size() / windowSize) * windowSize;
        const auto size = std::min(count, frames);
        std::fill_n(output.begin(), frames - size, AudioDsp::StereoFrame{});
        copyNewest(output.data() + frames - size, size);
        return frames;
    }

    Snapshot snapshot(std::span<AudioDsp::StereoFrame> output, double previousLevel)
    {
        pw_thread_loop_lock(loop);
        const bool available = count != 0 && hasRecentAudio();
        const double level = std::exchange(loudest, 0.0);
        // The last analysis window can still contain sound after the capture level resets.
        const bool analyze = pacing.needsAnalysis(available, std::max(level, previousLevel), std::chrono::steady_clock::now());
        notifyOnSound = !analyze;
        const std::size_t frames = analyze ? copyWindows(output) : 0;
        const bool linked = available || std::ranges::any_of(links, [](const auto &link) { return link.second.ready; });
        const Snapshot result{linked, available, error, level, frames};
        pw_thread_loop_unlock(loop);
        return result;
    }

    void setGain(double value)
    {
        pw_thread_loop_lock(loop);
        gain = value;
        pw_thread_loop_unlock(loop);
    }

    QByteArray takePresetAudio()
    {
        QByteArray pcm;
        pw_thread_loop_lock(loop);
        const auto size = std::exchange(unread, 0);
        if (size != 0 && hasRecentAudio()) {
            pcm.resize(size * sizeof(AudioDsp::StereoFrame));
            copyNewest(pcm.data(), size);
        }
        pw_thread_loop_unlock(loop);
        return pcm;
    }

    static void onStateChanged(void *data, pw_stream_state previous, pw_stream_state state, const char *message)
    {
        auto &capture = *static_cast<Capture *>(data);
        capture.streaming = state == PW_STREAM_STATE_STREAMING;
        if (!capture.streaming) {
            capture.resetCounts();
        }
        if (state == PW_STREAM_STATE_ERROR) {
            capture.error = QStringLiteral("PipeWire capture failed: %1").arg(QString::fromUtf8(message ? message : "no message"));
        } else if (state == PW_STREAM_STATE_UNCONNECTED && previous != PW_STREAM_STATE_UNCONNECTED && capture.error.isEmpty()) {
            capture.error = QStringLiteral("PipeWire capture disconnected");
        }
    }

    void watchLinks()
    {
        static const pw_registry_events events = {
            .version = PW_VERSION_REGISTRY_EVENTS,
            .global = [](void *data, uint32_t id, uint32_t, const char *type, uint32_t version, const spa_dict *props) {
                if (props && std::strcmp(type, PW_TYPE_INTERFACE_Link) == 0) {
                    static_cast<Capture *>(data)->watchLink(id, version, *props);
                }
            },
            .global_remove = onGlobalRemove,
        };
        registry = pw_core_get_registry(pw_stream_get_core(stream), PW_VERSION_REGISTRY, 0);
        if (registry) {
            pw_registry_add_listener(registry, &registryListener, &events, this);
        }
    }

    void watchLink(uint32_t id, uint32_t version, const spa_dict &properties)
    {
        uint32_t inputNode;
        if (spa_atou32(spa_dict_lookup(&properties, PW_KEY_LINK_INPUT_NODE), &inputNode, 10)
            && inputNode == pw_stream_get_node_id(stream)) {
            links.try_emplace(id, registry, id, version);
        }
    }

    static void onGlobalRemove(void *data, uint32_t id)
    {
        static_cast<Capture *>(data)->links.erase(id);
    }

    static void onProcess(void *data)
    {
        auto &capture = *static_cast<Capture *>(data);
        auto *buffer = pw_stream_dequeue_buffer(capture.stream);
        if (!buffer) {
            return;
        }
        if (buffer->buffer->n_datas != 0) {
            capture.append(buffer->buffer->datas[0]);
        }
        pw_stream_queue_buffer(capture.stream, buffer);
    }

    // The byte step between two frames, or 0 if the buffer cannot hold F32 stereo frames.
    static std::size_t frameStride(const spa_data &data)
    {
        constexpr std::size_t frameSize = sizeof(AudioDsp::StereoFrame);
        if (!data.data || !data.chunk) {
            return 0;
        }
        if (data.maxsize < frameSize || (data.chunk->flags & SPA_CHUNK_FLAG_CORRUPTED)) {
            return 0;
        }
        const auto stride = data.chunk->stride > 0 ? static_cast<std::size_t>(data.chunk->stride) : frameSize;
        return stride < frameSize ? 0 : stride;
    }

    void appendSilence(std::size_t frames)
    {
        const auto size = std::min(frames, ring.size());
        const auto tail = std::min(size, ring.size() - next);
        std::fill_n(ring.begin() + next, tail, AudioDsp::StereoFrame{});
        std::fill_n(ring.begin(), size - tail, AudioDsp::StereoFrame{});
        next = (next + frames) % ring.size();
    }

    void appendFrames(std::size_t frames, auto read)
    {
        AudioDsp::LevelMeter meter;
        for (std::size_t i = 0; i < frames; ++i) {
            const auto frame = read(i);
            meter.add(AudioDsp::applyGain(frame, gain));
            ring[next] = frame;
            next = (next + 1) % ring.size();
        }
        // Each buffer has its own level. Thus, earlier silence cannot hide a short beat, and dither does not wake the analysis.
        const double level = meter.rms();
        loudest = std::max(loudest, level);
        if (notifyOnSound && level > AudioDsp::SilenceThreshold) {
            notifyOnSound = false;
            QMetaObject::invokeMethod(&owner, &AudioAnalyzer::wakeOnSound, Qt::QueuedConnection);
        }
    }

    void appendSamples(const spa_data &data, std::size_t stride, std::size_t frames)
    {
        const auto *bytes = static_cast<const std::byte *>(data.data);
        const auto offset = data.chunk->offset % data.maxsize;
        if (stride == sizeof(AudioDsp::StereoFrame) && frames * stride <= data.maxsize - offset) {
            appendFrames(frames, [=](std::size_t i) {
                AudioDsp::StereoFrame frame;
                std::memcpy(&frame, bytes + offset + i * stride, sizeof(frame));
                return frame;
            });
        } else {
            appendFrames(frames, [&](std::size_t i) { return AudioDsp::readFrame(bytes, data.maxsize, offset + i * stride); });
        }
    }

    void append(const spa_data &data)
    {
        const auto stride = frameStride(data);
        if (stride == 0) {
            return;
        }
        const auto frames = std::min(data.chunk->size, data.maxsize) / stride;
        if (frames == 0) {
            return;
        }
        if (data.chunk->flags & SPA_CHUNK_FLAG_EMPTY) {
            appendSilence(frames);
        } else {
            appendSamples(data, stride, frames);
        }
        markBuffer(frames);
    }

    void markBuffer(std::size_t frames)
    {
        const auto now = std::chrono::steady_clock::now();
        if (now - lastBuffer >= BufferTimeout) {
            resetCounts();
        }
        count = std::min(count + frames, ring.size());
        unread = std::min(unread + frames, ring.size());
        pending = std::min(pending + frames, ring.size());
        lastBuffer = now;
    }

    void resetCounts()
    {
        count = 0;
        unread = 0;
        pending = 0;
    }

    AudioAnalyzer &owner;
    AudioDsp::AnalysisPacing pacing;
    bool notifyOnSound = false;
    pw_thread_loop *loop = nullptr;
    pw_stream *stream = nullptr;
    pw_registry *registry = nullptr;
    spa_hook registryListener{};
    std::map<uint32_t, Link> links;
    bool running = false;
    bool streaming = false;
    QString error;
    double gain = 1;
    // The highest buffer RMS since the last snapshot.
    double loudest = 0;
    std::array<AudioDsp::StereoFrame, 4096> ring{};
    static_assert(AudioDsp::MaxWindows * AudioDsp::WindowSize <= std::tuple_size_v<decltype(ring)>);
    std::size_t next = 0;
    std::size_t count = 0;
    // The frames for takePresetAudio().
    std::size_t unread = 0;
    // The frames since the last analysis.
    std::size_t pending = 0;
    std::chrono::steady_clock::time_point lastBuffer;
};

AudioAnalyzer::AudioAnalyzer(QObject *parent)
    : QObject(parent)
{
    connect(&m_analysisTimer, &QTimer::timeout, this, &AudioAnalyzer::analyze);
    m_retryTimer.setTimerType(Qt::CoarseTimer);
    m_retryTimer.setSingleShot(true);
    connect(&m_retryTimer, &QTimer::timeout, this, &AudioAnalyzer::openCapture);
}

AudioAnalyzer::~AudioAnalyzer() = default;

QByteArray AudioAnalyzer::takePresetAudio()
{
    return m_capture ? m_capture->takePresetAudio() : QByteArray{};
}

void AudioAnalyzer::setActive(bool active)
{
    if (m_active == active) {
        return;
    }
    m_active = active;
    if (active) {
        openCapture();
    } else {
        m_retryTimer.stop();
        m_retryDelay = InitialRetryDelay;
        m_analysisTimer.stop();
        m_capture.reset();
        m_analyzer = {};
        m_result = {};
        m_skippedSilence = 0;
        setCaptureStatus(false, {});
    }
    Q_EMIT activeChanged();
    if (!active) {
        Q_EMIT updated();
    }
}

void AudioAnalyzer::openCapture()
{
    m_capture = std::make_unique<Capture>(*this);
    m_capture->gain = m_sensitivity;
    const QString error = m_capture->start();
    if (!error.isEmpty()) {
        retryCapture(error);
        return;
    }

    m_elapsed.start();
    setAnalysisInterval(true);
    m_analysisTimer.start();
}

void AudioAnalyzer::retryCapture(const QString &error)
{
    m_analysisTimer.stop();
    m_capture.reset();
    m_retryTimer.start(m_retryDelay);
    m_retryDelay = std::min(m_retryDelay * 2, MaximumRetryDelay);

    const bool firstFailure = m_errorString.isEmpty();
    if (firstFailure) {
        m_analyzer = {};
        m_result = {};
        m_skippedSilence = 0;
    }
    setCaptureStatus(false, error);
    if (firstFailure) {
        Q_EMIT updated();
    }
}

void AudioAnalyzer::setSensitivity(qreal sensitivity)
{
    if (!std::isfinite(sensitivity)) {
        return;
    }
    sensitivity = std::max(qreal(0), sensitivity);
    if (m_sensitivity != sensitivity) {
        m_sensitivity = sensitivity;
        if (m_capture) {
            m_capture->setGain(sensitivity);
        }
        Q_EMIT sensitivityChanged();
    }
}

QList<qreal> AudioAnalyzer::waveformLeft() const
{
    return {m_result.waveformLeft.begin(), m_result.waveformLeft.end()};
}

QList<qreal> AudioAnalyzer::waveformRight() const
{
    return {m_result.waveformRight.begin(), m_result.waveformRight.end()};
}

QList<qreal> AudioAnalyzer::spectrum() const
{
    return {m_result.spectrum.begin(), m_result.spectrum.end()};
}

void AudioAnalyzer::setAnalysisInterval(bool active)
{
    const auto interval = active ? ActiveInterval : IdleInterval;
    if (m_analysisTimer.intervalAsDuration() != interval) {
        m_analysisTimer.setTimerType(active ? Qt::PreciseTimer : Qt::CoarseTimer);
        m_analysisTimer.setInterval(interval);
    }
}

void AudioAnalyzer::wakeOnSound()
{
    if (m_analysisTimer.isActive() && m_analysisTimer.intervalAsDuration() == IdleInterval) {
        analyze();
    }
}

AudioDsp::Result AudioAnalyzer::runAnalysis(std::span<const AudioDsp::StereoFrame> frames, double elapsedSeconds)
{
    const double skipped = std::exchange(m_skippedSilence, 0.0);
    if (skipped > 0) {
        const double activeStep = std::chrono::duration<double>(ActiveInterval).count();
        const double step = std::min(elapsedSeconds, activeStep);
        m_analyzer.decaySilence(skipped + (elapsedSeconds - step));
        return m_analyzer.analyze(frames, m_sensitivity, step);
    }
    return m_analyzer.analyze(frames, m_sensitivity, elapsedSeconds);
}

void AudioAnalyzer::analyze()
{
    const auto [linked, available, error, level, frames] = m_capture->snapshot(m_frames, m_result.level);
    const bool analyzeWindow = frames != 0;
    if (!error.isEmpty()) {
        retryCapture(error);
        return;
    }
    const double elapsedSeconds = m_elapsed.restart() / 1000.0;
    setAnalysisInterval(analyzeWindow);
    if (!linked && !m_errorString.isEmpty()) {
        return;
    }
    if (available) {
        m_retryDelay = InitialRetryDelay;
    }
    // During silence, the result is neutral. The level is not above SilenceThreshold, so it shows as 0.
    AudioDsp::Result result;
    if (analyzeWindow) {
        result = runAnalysis(std::span(m_frames).first(frames), elapsedSeconds);
        result.level = std::max(result.level, level);
    } else {
        m_skippedSilence += available ? elapsedSeconds : 0.0;
    }
    const bool changed = result != m_result;
    m_result = result;
    setCaptureStatus(available, {});
    if (changed) {
        Q_EMIT updated();
    }
}

void AudioAnalyzer::setCaptureStatus(bool available, const QString &error)
{
    const bool availabilityChanged = m_available != available;
    const bool errorChanged = m_errorString != error;
    m_available = available;
    m_errorString = error;
    if (availabilityChanged) {
        Q_EMIT availableChanged();
    }
    if (errorChanged) {
        Q_EMIT errorStringChanged();
    }
}
