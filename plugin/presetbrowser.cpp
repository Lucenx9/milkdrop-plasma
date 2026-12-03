#include "presetbrowser.h"
#include "presetcollection.h"

#include <QUrl>
#include <QtConcurrentRun>
#include <algorithm>
#include <utility>

namespace
{
constexpr QLatin1StringView FilePrefix("file:");
constexpr QLatin1StringView FolderPrefix("folder:");
constexpr QLatin1StringView BuiltInPrefix("builtin:");
constexpr QLatin1StringView FavoritesFolder("favorites:");
constexpr QLatin1StringView CollectionsFolder("collections:");
enum Role { Key = Qt::UserRole + 1, Title, Location };

QStringView titleOf(QStringView file)
{
    const auto name = file.sliced(file.lastIndexOf(u'/') + 1);
    return name.first(name.lastIndexOf(u'.'));
}

bool matches(QStringView title, const QStringList &words)
{
    return std::ranges::all_of(words, [title](const QString &word) {
        return title.contains(word, Qt::CaseInsensitive);
    });
}

QStringList folderRows(const QStringList &files, const QString &folder)
{
    const QString prefix = folder.isEmpty() ? QString{} : folder + u'/';
    auto file = std::lower_bound(files.begin(), files.end(), prefix);
    QStringList folders;
    QStringList presets;
    QString previous;
    for (; file != files.end() && file->startsWith(prefix); ++file) {
        const auto suffix = QStringView(*file).sliced(prefix.size());
        const auto next = suffix.indexOf(u'/');
        if (next < 0) {
            presets.append(FilePrefix + *file);
            continue;
        }
        const auto child = QStringView(*file).first(prefix.size() + next);
        if (child != previous) {
            previous = child.toString();
            folders.append(FolderPrefix + previous);
        }
    }
    return folders + presets;
}

QStringView favoriteTitle(const QString &key, const QStringList &files, const QStringList &builtIns)
{
    const auto value = QStringView(key);
    if (value.startsWith(BuiltInPrefix)) {
        const auto name = value.sliced(BuiltInPrefix.size());
        return builtIns.contains(name) ? name : QStringView{};
    }
    if (value.startsWith(FilePrefix)) {
        const auto file = value.sliced(FilePrefix.size());
        return std::binary_search(files.begin(), files.end(), file) ? titleOf(file) : QStringView{};
    }
    return {};
}

QStringList favoriteRows(const QStringList &files, const QStringList &builtIns,
                         const QStringList &favorites, const QStringList &words)
{
    QStringList rows;
    for (const auto &key : favorites) {
        const auto title = favoriteTitle(key, files, builtIns);
        if (!title.isNull() && matches(title, words)) {
            rows.append(key);
        }
    }
    return rows;
}

QStringList matchingRows(const QStringList &items, QLatin1StringView prefix, const QStringList &words)
{
    QStringList rows;
    for (const auto &item : items) {
        const auto title = prefix == FilePrefix ? titleOf(item) : QStringView(item);
        if (matches(title, words)) {
            rows.append(prefix + item);
        }
    }
    return rows;
}

QString titleFor(const QString &key)
{
    if (key.startsWith(FilePrefix)) {
        return titleOf(QStringView(key).sliced(FilePrefix.size())).toString();
    }
    if (key.startsWith(FolderPrefix)) {
        return key.sliced(qMax(FolderPrefix.size(), key.lastIndexOf(u'/') + 1));
    }
    return key.sliced(BuiltInPrefix.size());
}
}

PresetBrowser::PresetBrowser(QObject *parent)
    : QAbstractListModel(parent)
{
    connect(&m_filter, &QFutureWatcherBase::finished, this, [this] {
        m_filtering = false;
        if (std::exchange(m_refresh, false)) {
            updateRows();
        } else {
            beginResetModel();
            m_rows = m_filter.result();
            endResetModel();
            emit busyChanged();
        }
    });
}

int PresetBrowser::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_rows.size();
}

QHash<int, QByteArray> PresetBrowser::roleNames() const
{
    return {{Key, "presetKey"}, {Title, "presetTitle"}, {Location, "presetLocation"}};
}

QVariant PresetBrowser::data(const QModelIndex &index, int role) const
{
    if (!index.isValid()) {
        return {};
    }
    const auto key = keyAt(index.row());
    switch (role) {
    case Key:
        return key;
    case Title:
        return titleFor(key);
    case Location:
        if (key.startsWith(FilePrefix) && key.contains(u'/')) {
            return key.sliced(FilePrefix.size(), key.lastIndexOf(u'/') - FilePrefix.size());
        }
        return {};
    default:
        return {};
    }
}

void PresetBrowser::scan(const QUrl &library)
{
    const auto revision = ++m_scanRevision;
    const auto path = library.toLocalFile();
    if (path.isEmpty()) {
        m_files.clear();
        m_loading = false;
        updateRows();
        return;
    }
    m_loading = true;
    emit busyChanged();
    auto *scan = new QFutureWatcher<QStringList>(this);
    connect(scan, &QFutureWatcherBase::finished, this, [this, scan, revision] {
        scan->deleteLater();
        if (revision == m_scanRevision) {
            m_files = scan->result();
            m_loading = false;
            updateRows();
        }
    });
    scan->setFuture(QtConcurrent::run(&PresetCollection::scan, path));
}

void PresetBrowser::show(const QString &folder, const QString &query,
                         const QStringList &builtIns, const QStringList &favorites)
{
    m_view = {folder, query.simplified(), builtIns, favorites};
    updateRows();
}

void PresetBrowser::updateRows()
{
    if (m_filtering) {
        m_refresh = true;
        emit busyChanged();
        return;
    }
    m_filtering = true;
    emit busyChanged();
    m_filter.setFuture(QtConcurrent::run(&PresetBrowser::rowsFor, m_files, m_view));
}

QStringList PresetBrowser::rowsFor(const QStringList &files, const View &view)
{
    if (view.folder == CollectionsFolder) {
        auto rows = folderRows(files, {});
        rows.removeIf([](const QString &row) { return !row.startsWith(FolderPrefix); });
        return rows;
    }
    const auto words = view.query.split(u' ', Qt::SkipEmptyParts);
    if (view.folder == FavoritesFolder) {
        return favoriteRows(files, view.builtIns, view.favorites, words);
    }
    if (!words.isEmpty()) {
        return matchingRows(view.builtIns, BuiltInPrefix, words) + matchingRows(files, FilePrefix, words);
    }
    if (view.folder == BuiltInPrefix) {
        return matchingRows(view.builtIns, BuiltInPrefix, words);
    }
    auto rows = folderRows(files, view.folder.startsWith(FolderPrefix) ? view.folder.sliced(FolderPrefix.size()) : QString{});
    if (view.folder.isEmpty() && !view.builtIns.isEmpty()) {
        rows.prepend(BuiltInPrefix.toString());
    }
    return rows;
}
