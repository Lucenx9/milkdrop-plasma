#pragma once

#include "audioanalyzer.h"

#include <QDataStream>
#include <QImage>
#include <QPointer>
#include <QProcess>
#include <QQuickPaintedItem>
#include <QTimer>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

class ImportedView : public QQuickPaintedItem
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
    Q_PROPERTY(Status status READ status NOTIFY statusChanged)

public:
    enum Status { Loading, Ready, Approximate, PresetFailed, RendererFailed };
    Q_ENUM(Status)

    explicit ImportedView(QQuickItem *parent = nullptr);
    ~ImportedView() override;
    Status status() const { return m_status; }
    void paint(QPainter *painter) override;

signals:
    void presetChanged();
    void statusChanged();

protected:
    void componentComplete() override;

private:
    void requestFrame();
    bool processReady();
    QSize renderSize() const;
    QByteArray frameRequest() const;
    void receiveFrame();
    bool receiveHeader();
    void setStatus(Status status);
    void fail();
    void stop();

    QProcess *m_process = new QProcess(this);
    QDataStream m_response{m_process};
    QTimer m_tick;
    QTimer m_deadline;
    QTimer m_retry;
    QImage m_frame;
    QUrl m_program;
    QUrl m_folder;
    QPointer<AudioAnalyzer> m_analyzer;
    QString m_preset;
    QString m_requestedPreset;
    QSize m_requestedSize;
    QPointF m_mouse;
    Status m_status = Loading;
    qint64 m_responseSize = -1;
    quint8 m_result = 0;
    bool m_pending = false;
    bool m_idle = false;
    bool m_mouseInside = false;
    bool m_mousePressed = false;
    bool m_retryAvailable = true;
    double m_scale = 1;
    double m_blend = 0;
};
