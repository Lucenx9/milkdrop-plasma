#pragma once

#include <QObject>
#include <QStringList>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

class PresetCollection : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QUrl folder READ folder WRITE setFolder NOTIFY folderChanged)
    Q_PROPERTY(int count READ count NOTIFY presetsChanged)
    Q_PROPERTY(bool scanning READ scanning NOTIFY presetsChanged)

public:
    using QObject::QObject;
    QUrl folder() const { return m_folder; }
    void setFolder(const QUrl &folder);
    int count() const { return m_files.size(); }
    bool scanning() const { return m_scanning; }
    Q_INVOKABLE QString title(int index) const;
    Q_INVOKABLE QString file(int index) const;
    Q_INVOKABLE QString key(int index) const { return m_files.value(index); }
    Q_INVOKABLE int indexOf(const QString &key) const { return m_files.indexOf(key); }
    Q_INVOKABLE int firstVisual() const;

signals:
    void folderChanged();
    void presetsChanged();

private:
    QUrl m_folder;
    QStringList m_files;
    quint64 m_revision = 0;
    bool m_scanning = false;
};
