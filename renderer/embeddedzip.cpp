#include "embeddedzip.h"

#include <QtEndian>

namespace
{
constexpr qsizetype Limit = 128 * 1024 * 1024;
constexpr qsizetype EndRecordSize = 22;
constexpr QByteArrayView EndSignature("PK\005\006", 4);
constexpr QByteArrayView DirectorySignature("PK\001\002", 4);
constexpr QByteArrayView FileSignature("PK\003\004", 4);

QByteArrayView readContainer(QFile &file)
{
    if (file.size() > Limit || file.size() < EndRecordSize) {
        return {};
    }
    const auto *bytes = file.map(0, file.size());
    return QByteArrayView(reinterpret_cast<const char *>(bytes), bytes ? file.size() : 0);
}

QByteArrayView findZip(QByteArrayView data, qsizetype end)
{
    const auto *record = data.data() + end;
    const qint64 size = qFromLittleEndian<quint32>(record + 12);
    const qint64 offset = qFromLittleEndian<quint32>(record + 16);
    const qint64 start = end - offset - size;
    const qint64 limit = end + EndRecordSize + qFromLittleEndian<quint16>(record + 20);
    const bool validBounds = start >= 0 && limit <= data.size() && size >= 46;
    if (!validBounds) {
        return {};
    }
    const bool validHeader = data.sliced(start, 4) == FileSignature;
    const bool validDirectory = data.sliced(start + offset, 4) == DirectorySignature;
    return validHeader && validDirectory ? data.sliced(start, limit - start) : QByteArrayView{};
}
}

QList<QByteArrayView> embeddedZips(QFile &file)
{
    // The Windows package stores independent ZIP archives in its PE resources.
    auto data = readContainer(file);
    QList<QByteArrayView> zips;
    while (data.size() >= EndRecordSize) {
        const auto end = data.lastIndexOf(EndSignature, data.size() - EndRecordSize);
        if (end < 0) {
            break;
        }
        const auto zip = findZip(data, end);
        if (!zip.isEmpty()) {
            zips.prepend(zip);
        }
        const auto remaining = zip.isEmpty() ? end : zip.data() - data.data();
        data = data.first(remaining);
    }
    return zips;
}
