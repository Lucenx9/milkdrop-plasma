#pragma once

#include <QObject>
#include <QStringList>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

class QDir;

class PresetCollection : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QUrl folder READ folder WRITE setFolder NOTIFY folderChanged)
    Q_PROPERTY(int count READ count NOTIFY presetsChanged)
    Q_PROPERTY(bool scanning READ scanning NOTIFY presetsChanged)

public:
    using QObject::QObject;
    static QStringList scan(const QString &path);
    static QStringList scanPacks(const QString &path, const QStringList &packs);
    static QString packFolder(const QDir &root, const QString &name);
    QUrl folder() const { return m_folder; }
    void setFolder(const QUrl &folder);
    Q_INVOKABLE void selectFolder(const QUrl &folder, const QStringList &packs);
    int count() const { return m_files.size(); }
    bool scanning() const { return m_scanning; }
    Q_INVOKABLE QString title(int index) const;
    Q_INVOKABLE QString file(int index) const;
    Q_INVOKABLE QString key(int index) const { return m_files.value(index); }
    Q_INVOKABLE int indexOf(const QString &key) const { return m_files.indexOf(key); }
    Q_INVOKABLE int indexOfFile(const QString &file) const;
    Q_INVOKABLE int firstVisual() const;

signals:
    void folderChanged();
    void presetsChanged();

private:
    QUrl m_folder;
    QStringList m_packs;
    QStringList m_files;
    quint64 m_revision = 0;
    bool m_scanning = false;
};
