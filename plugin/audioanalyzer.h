#pragma once

#include "audiodsp.h"

#include <QByteArray>
#include <QElapsedTimer>
#include <QList>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QtQml/qqmlregistration.h>
#include <array>
#include <chrono>
#include <memory>
#include <span>

class AudioAnalyzer : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged)
    Q_PROPERTY(bool available READ available NOTIFY availableChanged)
    Q_PROPERTY(QString errorString READ errorString NOTIFY errorStringChanged)
    Q_PROPERTY(qreal bass READ bass NOTIFY updated)
    Q_PROPERTY(qreal mid READ mid NOTIFY updated)
    Q_PROPERTY(qreal treb READ treb NOTIFY updated)
    Q_PROPERTY(qreal bassAtt READ bassAtt NOTIFY updated)
    Q_PROPERTY(qreal midAtt READ midAtt NOTIFY updated)
    Q_PROPERTY(qreal trebAtt READ trebAtt NOTIFY updated)
    Q_PROPERTY(qreal level READ level NOTIFY updated)
    Q_PROPERTY(QList<qreal> waveformLeft READ waveformLeft NOTIFY updated)
    Q_PROPERTY(QList<qreal> waveformRight READ waveformRight NOTIFY updated)
    Q_PROPERTY(QList<qreal> spectrum READ spectrum NOTIFY updated)
    Q_PROPERTY(qreal sensitivity READ sensitivity WRITE setSensitivity NOTIFY sensitivityChanged)

public:
    explicit AudioAnalyzer(QObject *parent = nullptr);
    ~AudioAnalyzer() override;

    bool active() const { return m_active; }
    void setActive(bool active);
    bool available() const { return m_available; }
    QString errorString() const { return m_errorString; }
    qreal bass() const { return m_result.bands[0]; }
    qreal mid() const { return m_result.bands[1]; }
    qreal treb() const { return m_result.bands[2]; }
    qreal bassAtt() const { return m_result.attenuated[0]; }
    qreal midAtt() const { return m_result.attenuated[1]; }
    qreal trebAtt() const { return m_result.attenuated[2]; }
    qreal level() const { return m_result.level; }
    // Each point is the average of four filtered samples from one channel.
    QList<qreal> waveformLeft() const;
    QList<qreal> waveformRight() const;
    QList<qreal> spectrum() const;
    qreal sensitivity() const { return m_sensitivity; }
    void setSensitivity(qreal sensitivity);
    QByteArray takePresetAudio();

Q_SIGNALS:
    void activeChanged();
    void availableChanged();
    void errorStringChanged();
    void sensitivityChanged();
    void updated();

private:
    struct Capture;
    void openCapture();
    void retryCapture(const QString &error);
    void analyze();
    AudioDsp::Result runAnalysis(std::span<const AudioDsp::StereoFrame> frames, double elapsedSeconds);
    void wakeOnSound();
    void setAnalysisInterval(bool active);
    void setCaptureStatus(bool available, const QString &error);

    static constexpr std::chrono::milliseconds InitialRetryDelay{1000};
    bool m_active = false;
    bool m_available = false;
    QString m_errorString;
    qreal m_sensitivity = 1;
    AudioDsp::Analyzer m_analyzer;
    AudioDsp::Result m_result;
    std::unique_ptr<Capture> m_capture;
    QElapsedTimer m_elapsed;
    QTimer m_analysisTimer;
    QTimer m_retryTimer;
    std::chrono::milliseconds m_retryDelay = InitialRetryDelay;
    double m_skippedSilence = 0;
    std::array<AudioDsp::StereoFrame, AudioDsp::analysisFrames(AudioDsp::CaptureCapacity)> m_frames{};
};
