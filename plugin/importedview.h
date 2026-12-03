#pragma once

#include "audioanalyzer.h"
#include "frameprotocol.h"

#include <QChronoTimer>
#include <QElapsedTimer>
#include <QImage>
#include <QPointer>
#include <QProcess>
#include <QQuickItem>
#include <QTimer>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

class ImportedView : public QQuickItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QUrl program MEMBER m_program)
    Q_PROPERTY(QUrl folder MEMBER m_folder)
    Q_PROPERTY(QString preset MEMBER m_preset NOTIFY presetChanged)
    Q_PROPERTY(AudioAnalyzer *analyzer MEMBER m_analyzer)
    Q_PROPERTY(bool idle MEMBER m_idle)
    Q_PROPERTY(double renderScale MEMBER m_scale)
    Q_PROPERTY(double blendSeconds MEMBER m_blend)
    Q_PROPERTY(QPointF mouse MEMBER m_mouse)
    Q_PROPERTY(bool mouseInside MEMBER m_mouseInside)
    Q_PROPERTY(bool mousePressed MEMBER m_mousePressed)
    Q_PROPERTY(int targetFps READ targetFps WRITE setTargetFps NOTIFY targetFpsChanged)
    Q_PROPERTY(Status status READ status NOTIFY statusChanged)

public:
    enum Status { Loading, Ready, Approximate, PresetFailed, RendererFailed };
    Q_ENUM(Status)

    explicit ImportedView(QQuickItem *parent = nullptr);
    ~ImportedView() override;
    Status status() const { return m_status; }
    int targetFps() const { return m_targetFps; }
    void setTargetFps(int target);

signals:
    void presetChanged();
    void statusChanged();
    void targetFpsChanged();

protected:
    void componentComplete() override;
    QSGNode *updatePaintNode(QSGNode *oldNode, UpdatePaintNodeData *) override;

private:
    void wakeForSurface();
    void finishFrame();
    int frameRate() const;
    void requestFrame();
    void scheduleFrame(std::chrono::nanoseconds delay = {});
    bool processReady();
    QSize renderSize() const;
    QByteArray frameRequest() const;
    void receiveFrame();
    bool receiveHeader();
    bool readPixels();
    void setStatus(Status status);
    void fail();
    void stop();

    QProcess *m_process = new QProcess(this);
    QDataStream m_response{m_process};
    QChronoTimer m_tick;
    QTimer m_deadline;
    QTimer m_retry;
    QElapsedTimer m_requestClock;
    FrameProtocol::SharedFrame m_sharedFrame{FrameProtocol::SharedFrame::createFile()};
    bool m_awaitingSharedResponse = false;
    QImage m_frame;
    QImage m_backFrame;
    bool m_frameDirty = false;
    int m_targetFps = FrameProtocol::Fps;
    QUrl m_program;
    QUrl m_folder;
    QPointer<AudioAnalyzer> m_analyzer;
    QString m_preset;
    QString m_requestedPreset;
    QSize m_requestedSize;
    QPointF m_mouse;
    Status m_status = Loading;
    FrameProtocol::Response m_header;
    bool m_haveHeader = false;
    bool m_pending = false;
    bool m_waitingForSurface = false;
    bool m_idle = false;
    bool m_mouseInside = false;
    bool m_mousePressed = false;
    bool m_retryAvailable = true;
    double m_scale = 1;
    double m_blend = 0;
};
