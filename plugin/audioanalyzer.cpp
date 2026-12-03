#include "audioanalyzer.h"

#include <pipewire/pipewire.h>
#include <spa/param/audio/format-utils.h>
#include <spa/utils/result.h>

#include <algorithm>
#include <array>
#include <cerrno>
#include <chrono>
#include <cmath>
#include <cstring>
#include <mutex>

using namespace std::chrono_literals;

namespace
{
constexpr auto BufferTimeout = 250ms;
constexpr auto MaximumRetryDelay = 10000ms;
constexpr auto ActiveInterval = 17ms;
constexpr auto IdleInterval = 250ms; // without samples, a slow check is sufficient to find new audio

QString pipeWireError(const char *action, int result)
{
    return QStringLiteral("PipeWire %1: %2").arg(QString::fromLatin1(action), QString::fromLocal8Bit(spa_strerror(result)));
}
}

struct AudioAnalyzer::Capture {
    ~Capture()
    {
        if (running) {
            pw_thread_loop_lock(loop);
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
        }
        pw_thread_loop_unlock(loop);
        return result < 0 ? pipeWireError("cannot connect the capture", result) : QString{};
    }

    struct Snapshot {
        bool connected;
        bool available;
        QString error;
    };

    Snapshot snapshot(AudioDsp::Samples &samples)
    {
        pw_thread_loop_lock(loop);
        const bool connected = state == PW_STREAM_STATE_PAUSED || state == PW_STREAM_STATE_STREAMING;
        const bool available = error.isEmpty() && state == PW_STREAM_STATE_STREAMING && count != 0
            && std::chrono::steady_clock::now() - lastBuffer < BufferTimeout;
        if (available) {
            const auto first = (next + ring.size() - count) % ring.size();
            const auto tail = std::min(count, ring.size() - first);
            const auto output = samples.end() - count;
            std::copy_n(ring.begin() + first, tail, output);
            std::copy_n(ring.begin(), count - tail, output + tail);
        }
        const Snapshot result{connected, available, error};
        pw_thread_loop_unlock(loop);
        return result;
    }

    static void onStateChanged(void *data, pw_stream_state previous, pw_stream_state state, const char *message)
    {
        auto &capture = *static_cast<Capture *>(data);
        capture.state = state;
        if (state != PW_STREAM_STATE_STREAMING) {
            capture.count = 0;
        }
        if (state == PW_STREAM_STATE_ERROR) {
            capture.error = QStringLiteral("PipeWire capture failed: %1").arg(QString::fromUtf8(message ? message : "no message"));
        } else if (state == PW_STREAM_STATE_UNCONNECTED && previous != PW_STREAM_STATE_UNCONNECTED && capture.error.isEmpty()) {
            capture.error = QStringLiteral("PipeWire capture disconnected");
        }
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

    // The chunk offset is modulo maxsize. Therefore, the valid data can continue at the start of the memory.
    void append(const spa_data &data)
    {
        const auto stride = frameStride(data);
        if (stride == 0) {
            return;
        }
        const auto frames = std::min(data.chunk->size, data.maxsize) / stride;
        const auto *bytes = static_cast<const std::byte *>(data.data);
        const bool silence = data.chunk->flags & SPA_CHUNK_FLAG_EMPTY;
        for (std::size_t i = frames - std::min(frames, ring.size()); i < frames; ++i) {
            const auto at = data.chunk->offset + i * stride;
            ring[next] = silence ? AudioDsp::StereoFrame{} : AudioDsp::readFrame(bytes, data.maxsize, at);
            next = (next + 1) % ring.size();
        }
        if (frames != 0) {
            markBuffer(frames);
        }
    }

    void markBuffer(std::size_t frames)
    {
        const auto now = std::chrono::steady_clock::now();
        if (now - lastBuffer >= BufferTimeout) {
            count = 0;
        }
        count = std::min(count + frames, ring.size());
        lastBuffer = now;
    }

    pw_thread_loop *loop = nullptr;
    pw_stream *stream = nullptr;
    bool running = false;
    pw_stream_state state = PW_STREAM_STATE_UNCONNECTED;
    QString error;
    AudioDsp::Samples ring{};
    std::size_t next = 0;
    std::size_t count = 0;
    std::chrono::steady_clock::time_point lastBuffer;
};

AudioAnalyzer::AudioAnalyzer(QObject *parent)
    : QObject(parent)
{
    m_analysisTimer.setTimerType(Qt::PreciseTimer);
    connect(&m_analysisTimer, &QTimer::timeout, this, &AudioAnalyzer::analyze);
    m_retryTimer.setTimerType(Qt::PreciseTimer);
    m_retryTimer.setSingleShot(true);
    connect(&m_retryTimer, &QTimer::timeout, this, &AudioAnalyzer::openCapture);
}

AudioAnalyzer::~AudioAnalyzer() = default;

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
        setCaptureStatus(false, {});
    }
    Q_EMIT activeChanged();
    if (!active) {
        Q_EMIT updated();
    }
}

void AudioAnalyzer::openCapture()
{
    m_capture = std::make_unique<Capture>();
    const QString error = m_capture->start();
    if (!error.isEmpty()) {
        retryCapture(error);
        return;
    }

    m_elapsed.start();
    m_analysisTimer.start(ActiveInterval);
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

void AudioAnalyzer::analyze()
{
    AudioDsp::Samples samples{};
    const auto [connected, available, error] = m_capture->snapshot(samples);
    if (!error.isEmpty()) {
        retryCapture(error);
        return;
    }
    const double elapsedSeconds = m_elapsed.restart() / 1000.0;
    if (!connected && !m_errorString.isEmpty()) {
        m_analysisTimer.setInterval(IdleInterval);
        return;
    }
    if (available) {
        m_retryDelay = InitialRetryDelay;
    }
    m_analysisTimer.setInterval(available ? ActiveInterval : IdleInterval);
    m_result = available ? m_analyzer.analyze(samples, m_sensitivity, elapsedSeconds) : AudioDsp::Result{};
    setCaptureStatus(available, {});
    Q_EMIT updated();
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
