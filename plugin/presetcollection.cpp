#include "presetcollection.h"

#include <QDir>
#include <QDirListing>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QtConcurrentRun>
#include <algorithm>

void PresetCollection::setFolder(const QUrl &folder)
{
    if (folder == m_folder) {
        return;
    }
    m_folder = folder;
    const auto revision = ++m_revision;
    const auto path = folder.toLocalFile();
    m_files.clear();
    m_scanning = !path.isEmpty();
    emit folderChanged();
    emit presetsChanged();
    if (path.isEmpty()) {
        return;
    }

    auto *scan = new QFutureWatcher<QStringList>(this);
    connect(scan, &QFutureWatcherBase::finished, this, [this, scan, revision] {
        scan->deleteLater();
        if (revision == m_revision) {
            m_files = scan->result();
            m_scanning = false;
            emit presetsChanged();
        }
    });
    scan->setFuture(QtConcurrent::run([path] {
        const QDir root(path);
        QStringList files;
        using Flag = QDirListing::IteratorFlag;
        const QDirListing entries(path, {QStringLiteral("*.milk"), QStringLiteral("*.milk2")},
                                  Flag::FilesOnly | Flag::Recursive);
        for (const auto &entry : entries) {
            files.append(root.relativeFilePath(entry.filePath()));
        }
        std::ranges::sort(files);
        return files;
    }));
}

QString PresetCollection::title(int index) const
{
    return QFileInfo(m_files.value(index)).completeBaseName();
}

QString PresetCollection::file(int index) const
{
    const auto selected = key(index);
    return selected.isEmpty() ? QString{} : QDir(m_folder.toLocalFile()).filePath(selected);
}

int PresetCollection::firstVisual() const
{
    const auto visual = std::ranges::find_if(m_files, [](const QString &file) {
        return !file.split(u'/').contains(QStringLiteral("! Transition"));
    });
    return visual == m_files.end() ? 0 : int(visual - m_files.begin());
}
