#pragma once

#include <QLockFile>
#include <QNetworkAccessManager>
#include <QProcess>
#include <QQueue>
#include <QTemporaryFile>
#include <QUrl>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>
#include <memory>
#include <vector>

class PresetInstaller : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QUrl program MEMBER m_program)
    Q_PROPERTY(State state READ state NOTIFY stateChanged)
    Q_PROPERTY(int progress READ progress NOTIFY progressChanged)
    Q_PROPERTY(QUrl library READ library CONSTANT)

public:
    enum State { Idle, Downloading, Installing, Failed, BusyElsewhere };
    Q_ENUM(State)

    explicit PresetInstaller(QObject *parent = nullptr, const QUrl &program = {});
    ~PresetInstaller() override;
    State state() const { return m_state; }
    int progress() const { return m_progress; }
    QUrl library() const;
    Q_INVOKABLE QVariantMap presetLocation(const QString &key) const;
    Q_INVOKABLE QString presetKey(const QString &file) const;
    Q_INVOKABLE QUrl collectionFolder(const QString &name) const;
    Q_INVOKABLE QString libraryRelativePath(const QUrl &folder) const;
    Q_INVOKABLE bool selectRotation(const QUrl &folder, const QStringList &packs);
    Q_INVOKABLE void importFolder(const QUrl &folder);
    Q_INVOKABLE void download(const QString &name, const QUrl &archive, const QUrl &textures);
    Q_INVOKABLE void cancel();
    Q_INVOKABLE void dismissError();

signals:
    void stateChanged();
    void progressChanged();
    void installed(const QUrl &folder);
    void rotationRequested(const QUrl &folder, const QStringList &packs);

private:
    bool busy() const;
    QString destination(const QString &name) const;
    bool prepareWork();
    void releaseWork();
    void downloadNext();
    void saveDownload();
    void finishDownload();
    void startInstall(const QStringList &sources);
    void finish(bool success);
    void setState(State state);
    void setProgress(int progress);

    QUrl m_program;
    QNetworkAccessManager m_network;
    QNetworkReply *m_reply = nullptr;
    QProcess m_process;
    QQueue<QUrl> m_urls;
    std::vector<std::unique_ptr<QTemporaryFile>> m_files;
    std::unique_ptr<QLockFile> m_lock;
    QString m_workspace;
    QString m_target;
    State m_state = Idle;
    int m_progress = -1;
    bool m_cancelled = false;
};

class PresetInstallers : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    using QObject::QObject;
    Q_INVOKABLE PresetInstaller *forApplet(QObject *applet, const QUrl &program) const;
};
