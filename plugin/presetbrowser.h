#pragma once

#include <QAbstractListModel>
#include <QFutureWatcher>
#include <QStringList>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

class PresetBrowser : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

public:
    explicit PresetBrowser(QObject *parent = nullptr);
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    bool busy() const { return m_loading || m_filtering; }

    Q_INVOKABLE void scan(const QUrl &library);
    Q_INVOKABLE void show(const QString &folder, const QString &query,
                          const QStringList &builtIns, const QStringList &favorites);
    Q_INVOKABLE QString keyAt(int row) const { return m_rows.value(row); }

signals:
    void busyChanged();

private:
    struct View {
        QString folder;
        QString query;
        QStringList builtIns;
        QStringList favorites;
    };

    static QStringList rowsFor(const QStringList &files, const View &view);
    void updateRows();

    QStringList m_files;
    QStringList m_rows;
    View m_view;
    QFutureWatcher<QStringList> m_filter;
    quint64 m_scanRevision = 0;
    bool m_loading = false;
    bool m_filtering = false;
    bool m_refresh = false;
};
