#include "presetcollection.h"

#include <QDir>
#include <QDirListing>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QtConcurrentRun>
#include <algorithm>

void PresetCollection::setFolder(const QUrl &folder)
{
    if (folder != m_folder || !m_packs.isEmpty()) {
        selectFolder(folder, {});
    }
}

void PresetCollection::selectFolder(const QUrl &folder, const QStringList &packs)
{
    const bool changedFolder = folder != m_folder;
    m_folder = folder;
    m_packs = packs;
    const auto revision = ++m_revision;
    const auto path = folder.toLocalFile();
    m_files.clear();
    m_scanning = !path.isEmpty();
    if (changedFolder) {
        emit folderChanged();
    }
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
    scan->setFuture(QtConcurrent::run(&PresetCollection::scanPacks, path, packs));
}

QStringList PresetCollection::scan(const QString &path)
{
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
}

QStringList PresetCollection::scanPacks(const QString &path, const QStringList &packs)
{
    if (packs.isEmpty()) {
        return scan(path);
    }
    const QDir root(path);
    QStringList files;
    for (const auto &pack : packs) {
        const auto folder = packFolder(root, pack);
        if (folder.isEmpty()) {
            continue;
        }
        for (const auto &file : scan(folder)) {
            files.append(pack + u'/' + file);
        }
    }
    files.removeDuplicates();
    std::ranges::sort(files);
    return files;
}

QString PresetCollection::packFolder(const QDir &root, const QString &name)
{
    const QFileInfo directory(root.filePath(name));
    if (directory.fileName() != name || name.startsWith(u'.')) {
        return {};
    }
    return directory.isDir() && !directory.isSymLink() ? directory.absoluteFilePath() : QString{};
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

int PresetCollection::indexOfFile(const QString &file) const
{
    return file.isEmpty() ? -1 : indexOf(QDir(m_folder.toLocalFile()).relativeFilePath(file));
}

int PresetCollection::firstVisual() const
{
    const auto visual = std::ranges::find_if(m_files, [](const QString &file) {
        return !file.split(u'/').contains(QStringLiteral("! Transition"));
    });
    return visual == m_files.end() ? 0 : int(visual - m_files.begin());
}
