#pragma once

#include "updatepackage.h"

#include <QFile>
#include <QNetworkAccessManager>
#include <QPointer>
#include <QSettings>
#include <QSocketNotifier>
#include <QtQml/qqmlregistration.h>

#include <chrono>

class QNetworkReply;
class QTemporaryFile;

class WidgetUpdateService : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY enabledChanged)

public:
    explicit WidgetUpdateService(const QString &packagePath, QObject *parent);

    bool available() const { return m_clock.isOpen(); }
    bool enabled() const;
    void setEnabled(bool enabled);

signals:
    void enabledChanged();

private:
    void startTimer();
    void scheduleCheck(std::chrono::milliseconds delay);
    void check();
    void fetchRelease();
    bool finishReply(QNetworkReply *reply);
    void readRelease(QNetworkReply *reply, const QByteArray &json);
    void download(const WidgetUpdate::ReleaseAsset &asset);
    void prepareDownload(QNetworkReply *reply, QTemporaryFile &file, const WidgetUpdate::ReleaseAsset &asset);
    void activate();

    const QString m_packagePath;
    const QString m_workspace;
    const QString m_stagedPath;
    const QVersionNumber m_runningVersion;
    QFile m_sessionLock;
    QSettings m_settings;
    QNetworkAccessManager m_network;
    QPointer<QNetworkReply> m_reply;
    QFile m_clock;
    QSocketNotifier m_timer{QSocketNotifier::Read};
};

class WidgetUpdates : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    using QObject::QObject;
    Q_INVOKABLE QObject *forPackage(const QUrl &package) const;
};
