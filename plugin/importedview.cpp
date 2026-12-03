#include "importedview.h"

#include <QDir>
#include <QScreen>
#include <QSGSimpleTextureNode>
#include <QQuickWindow>
#include <algorithm>
#include <cstring>
#include <utility>
#include <fcntl.h>
#include <cerrno>

using namespace FrameProtocol;

ImportedView::ImportedView(QQuickItem *parent)
    : QQuickItem(parent)
{
    setFlag(ItemHasContents, true);
    if (m_sharedFrame.pixels()) {
        m_process->setChildProcessModifier([fd = m_sharedFrame.handle(), process = m_process] {
            if (fcntl(fd, F_SETFD, 0) < 0) {
                process->failChildProcessModifier("fcntl", errno);
            }
        });
    }
    m_tick.setSingleShot(true);
    m_tick.setTimerType(Qt::PreciseTimer);
    m_deadline.setSingleShot(true);
    m_deadline.setInterval(12000);
    m_retry.setSingleShot(true);
    m_retry.setInterval(1000);
    connect(&m_tick, &QChronoTimer::timeout, this, &ImportedView::requestFrame);
    connect(&m_deadline, &QTimer::timeout, this, &ImportedView::fail);
    connect(&m_retry, &QTimer::timeout, this, [this] {
        if (m_awaitingSharedResponse) {
            m_process->setChildProcessModifier({});
            m_sharedFrame.reset();
        }
        setStatus(Loading);
        scheduleFrame();
    });
    connect(this, &QQuickItem::windowChanged, this, &ImportedView::wakeForSurface);
    connect(this, &QQuickItem::widthChanged, this, &ImportedView::wakeForSurface);
    connect(this, &QQuickItem::heightChanged, this, &ImportedView::wakeForSurface);
    connect(m_process, &QProcess::started, this, &ImportedView::requestFrame);
    connect(m_process, &QProcess::readyReadStandardOutput, this, &ImportedView::receiveFrame);
    connect(m_process, &QProcess::readyReadStandardError, this, [this] { m_process->readAllStandardError(); });
    connect(m_process, &QProcess::errorOccurred, this, &ImportedView::fail);
    connect(m_process, &QProcess::finished, this, [this] {
        if (m_status != PresetFailed) {
            fail();
        }
    });
    connect(this, &ImportedView::presetChanged, this, [this] {
        m_retry.stop();
        m_retryAvailable = true;
        if (isComponentComplete()) {
            setStatus(Loading);
            scheduleFrame();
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
    QQuickItem::componentComplete();
    scheduleFrame();
}

void ImportedView::scheduleFrame(std::chrono::nanoseconds delay)
{
    m_tick.setInterval(delay);
    m_tick.start();
}

void ImportedView::wakeForSurface()
{
    if (m_waitingForSurface) {
        scheduleFrame();
    }
}

int ImportedView::frameRate() const
{
    const auto *screen = window() ? window()->screen() : nullptr;
    return effectiveFps(m_targetFps, screen ? screen->refreshRate() : 0);
}

void ImportedView::setTargetFps(int target)
{
    const int fps = target == 0 ? 0 : std::clamp(target, 1, MaximumFps);
    if (std::exchange(m_targetFps, fps) != fps) {
        if (m_tick.isActive() && m_requestClock.isValid()) {
            scheduleFrame(nextFrameDelay(frameRate(), m_requestClock.durationElapsed()));
        }
        emit targetFpsChanged();
    }
}

QSGNode *ImportedView::updatePaintNode(QSGNode *oldNode, UpdatePaintNodeData *)
{
    auto *node = static_cast<QSGSimpleTextureNode *>(oldNode);
    if (m_frame.isNull()) {
        return node;
    }
    if (!node || m_frameDirty) {
        auto *texture = window()->createTextureFromImage(m_frame, QQuickWindow::TextureIsOpaque);
        if (!texture) {
            return node;
        }
        if (!node) {
            node = new QSGSimpleTextureNode;
            node->setOwnsTexture(true);
            node->setFiltering(QSGTexture::Linear);
        }
        node->setTexture(texture);
        m_frameDirty = false;
    }
    node->setRect(boundingRect());
    return node;
}

void ImportedView::requestFrame()
{
    if (m_pending || m_preset.isEmpty()) {
        return;
    }
    m_waitingForSurface = !window() || boundingRect().isEmpty();
    if (m_waitingForSurface) {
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
    m_requestClock.start();
    if (m_process->write(request) != request.size()) {
        fail();
    }
}

bool ImportedView::processReady()
{
    if (m_process->state() == QProcess::NotRunning) {
        m_response.resetStatus();
        QStringList arguments;
        m_awaitingSharedResponse = m_sharedFrame.pixels() != nullptr;
        if (m_awaitingSharedResponse) {
            arguments << QStringLiteral("--shm-fd") << QString::number(m_sharedFrame.handle());
        }
        m_deadline.start();
        m_process->start(m_program.toLocalFile(), arguments);
        return false;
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
    frame.fps = frameRate();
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
    if (m_haveHeader) {
        return true;
    }
    if (m_process->bytesAvailable() < Response::HeaderBytes) {
        return false;
    }
    m_response >> m_header;
    if (m_response.status() != QDataStream::Ok || !m_header.isValid(m_requestedSize)) {
        fail();
        return false;
    }
    m_awaitingSharedResponse = false;
    m_haveHeader = true;
    return true;
}

bool ImportedView::readPixels()
{
    if (!m_sharedFrame.pixels() && m_process->bytesAvailable() < m_header.length) {
        return false;
    }
    // A texture can keep its source image after the scene graph releases the GUI thread.
    if (m_backFrame.size() != m_requestedSize || !m_backFrame.isDetached()) {
        m_backFrame = QImage(m_requestedSize, QImage::Format_RGBX8888);
    }
    if (m_backFrame.isNull()) {
        fail();
        return false;
    }
    if (m_sharedFrame.pixels()) {
        std::memcpy(m_backFrame.bits(), m_sharedFrame.pixels(), m_header.length);
    } else if (m_process->read(reinterpret_cast<char *>(m_backFrame.bits()), m_header.length) != m_header.length) {
        fail();
        return false;
    }
    return true;
}

void ImportedView::receiveFrame()
{
    if (!m_pending || !receiveHeader()) {
        return;
    }
    if (isFrame(m_header.result) && !readPixels()) {
        return;
    }
    m_haveHeader = false;
    m_pending = false;
    m_deadline.stop();
    finishFrame();
}

void ImportedView::finishFrame()
{
    if (m_requestedPreset != m_preset) {
        scheduleFrame();
        return;
    }
    if (m_header.result == PresetError) {
        setStatus(PresetFailed);
        return;
    }
    if (m_header.result == EngineError) {
        fail();
        return;
    }
    m_frame.swap(m_backFrame);
    m_frameDirty = true;
    setStatus(m_header.result == ApproximateFrame ? Approximate : Ready);
    update();
    scheduleFrame(nextFrameDelay(frameRate(), m_requestClock.durationElapsed()));
}

void ImportedView::setStatus(Status status)
{
    if (std::exchange(m_status, status) != status) {
        emit statusChanged();
    }
}

void ImportedView::fail()
{
    if (m_status == RendererFailed) {
        return;
    }
    stop();
    setStatus(RendererFailed);
    if (std::exchange(m_retryAvailable, false)) {
        m_retry.start();
    }
}

void ImportedView::stop()
{
    m_tick.stop();
    m_waitingForSurface = false;
    m_deadline.stop();
    m_pending = false;
    m_haveHeader = false;
    if (m_process->state() != QProcess::NotRunning) {
        m_process->kill();
    }
}
