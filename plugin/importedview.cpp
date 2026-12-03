#include "importedview.h"
#include "frameprotocol.h"

#include <QDir>
#include <QPainter>
#include <QQuickWindow>
#include <algorithm>
#include <cstring>
#include <utility>

using namespace FrameProtocol;

ImportedView::ImportedView(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setOpaquePainting(true);
    m_tick.setInterval(1000 / Fps);
    m_deadline.setSingleShot(true);
    m_deadline.setInterval(12000);
    m_retry.setSingleShot(true);
    m_retry.setInterval(1000);
    connect(&m_tick, &QTimer::timeout, this, &ImportedView::requestFrame);
    connect(&m_deadline, &QTimer::timeout, this, &ImportedView::fail);
    connect(&m_retry, &QTimer::timeout, this, [this] { m_tick.start(); });
    connect(m_process, &QProcess::readyReadStandardOutput, this, &ImportedView::receiveFrame);
    connect(m_process, &QProcess::readyReadStandardError, this, [this] { m_process->readAllStandardError(); });
    connect(m_process, &QProcess::errorOccurred, this, &ImportedView::fail);
    connect(m_process, &QProcess::finished, this, [this] {
        if (m_tick.isActive()) {
            fail();
        }
    });
    connect(this, &ImportedView::presetChanged, this, [this] {
        m_retry.stop();
        m_retryAvailable = true;
        if (isComponentComplete()) {
            setStatus(Loading);
            m_tick.start();
        }
    });
}

ImportedView::~ImportedView()
{
    m_process->disconnect(this);
    stop();
    if (m_process->state() != QProcess::NotRunning) {
        m_process->setParent(nullptr);
        connect(m_process, &QProcess::finished, m_process, &QObject::deleteLater);
        connect(m_process, &QProcess::errorOccurred, m_process, &QObject::deleteLater);
    }
}

void ImportedView::componentComplete()
{
    QQuickPaintedItem::componentComplete();
    m_tick.start();
}

void ImportedView::paint(QPainter *painter)
{
    painter->fillRect(boundingRect(), Qt::black);
    if (!m_frame.isNull()) {
        painter->drawImage(boundingRect(), m_frame);
    }
}

void ImportedView::requestFrame()
{
    if (m_pending || m_preset.isEmpty()) {
        return;
    }
    if (!window() || boundingRect().isEmpty()) {
        return;
    }
    if (!processReady()) {
        return;
    }

    m_requestedSize = renderSize();
    m_requestedPreset = m_preset;
    m_pending = true;
    m_deadline.start();
    const auto request = frameRequest();
    if (m_process->write(request) != request.size()) {
        fail();
    }
}

bool ImportedView::processReady()
{
    if (m_process->state() == QProcess::NotRunning) {
        m_response.resetStatus();
        m_process->start(m_program.toLocalFile(), QStringList{});
        m_deadline.start();
    }
    return m_process->state() == QProcess::Running;
}

QSize ImportedView::renderSize() const
{
    const qreal scale = m_scale * window()->effectiveDevicePixelRatio();
    const QSize size(std::max(1, qRound(width() * scale)), std::max(1, qRound(height() * scale)));
    const QSize maximum(MaximumWidth, MaximumHeight);
    return size.boundedTo(maximum) == size ? size : size.scaled(maximum, Qt::KeepAspectRatio).expandedTo(QSize(1, 1));
}

QByteArray ImportedView::frameRequest() const
{
    Request frame;
    frame.size = m_requestedSize;
    frame.preset = m_requestedPreset;
    frame.collection = QDir::cleanPath(m_folder.toLocalFile());
    frame.blend = m_blend;
    frame.mouse = m_mouse;
    frame.mouseInside = m_mouseInside;
    frame.mousePressed = m_mousePressed;
    if (m_analyzer) {
        frame.pcm = m_analyzer->takePresetAudio();
        frame.gain = m_analyzer->sensitivity();
        frame.synthetic = m_idle || !m_analyzer->available();
    }
    QByteArray packet;
    QDataStream out(&packet, QIODevice::WriteOnly);
    out << frame;
    return packet;
}

bool ImportedView::receiveHeader()
{
    if (m_responseSize >= 0) {
        return true;
    }
    if (m_process->bytesAvailable() < qsizetype(sizeof(quint8) + sizeof(quint32))) {
        return false;
    }
    quint32 length = 0;
    m_response >> m_result >> length;
    const qsizetype expected = qsizetype(m_requestedSize.width()) * m_requestedSize.height() * BytesPerPixel;
    if (length != (isFrame(Result(m_result)) ? expected : 0)) {
        fail();
        return false;
    }
    m_responseSize = length;
    return true;
}

void ImportedView::receiveFrame()
{
    if (!receiveHeader() || m_process->bytesAvailable() < m_responseSize) {
        return;
    }
    const QByteArray pixels = m_process->read(std::exchange(m_responseSize, -1));
    m_pending = false;
    m_deadline.stop();
    if (m_requestedPreset != m_preset) {
        return;
    }
    if (m_result == PresetError) {
        m_tick.stop();
        setStatus(PresetFailed);
        return;
    }
    if (!isFrame(Result(m_result))) {
        fail();
        return;
    }
    m_frame = QImage(m_requestedSize, QImage::Format_RGBX8888);
    std::memcpy(m_frame.bits(), pixels.constData(), pixels.size());
    setStatus(m_result == ApproximateFrame ? Approximate : Ready);
    update();
}

void ImportedView::setStatus(Status status)
{
    if (std::exchange(m_status, status) != status) {
        emit statusChanged();
    }
}

void ImportedView::fail()
{
    stop();
    setStatus(RendererFailed);
    if (std::exchange(m_retryAvailable, false)) {
        m_retry.start();
    }
}

void ImportedView::stop()
{
    m_tick.stop();
    m_deadline.stop();
    m_pending = false;
    m_responseSize = -1;
    if (m_process->state() != QProcess::NotRunning) {
        m_process->kill();
    }
}
