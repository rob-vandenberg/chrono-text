// SPDX-License-Identifier: AGPL-3.0-only
//
// Chrono Text, a text editor for Linux.
// Copyright (C) 2026 Rob Vandenberg <RobVandenberg64@gmail.com>
//
// This program is free software: you can redistribute it and/or modify it
// under the terms of the GNU Affero General Public License version 3 as
// published by the Free Software Foundation.
//
// This program is distributed in the hope that it will be useful, but
// WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero
// General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License
// along with this program. If not, see <https://www.gnu.org/licenses/>.

#include "compare/git_objects.h"

#include "compare/local_place.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QtEndian>

#include <algorithm>
#include <cstring>

// --- Version ------------------------------------------------------------
// git_objects.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

namespace chrono_text {

namespace {

constexpr std::int64_t largest = std::int64_t(1) << 30;  // bytes of one object

// The compressed bytes start at the front of `packed`.
QByteArray unpacked(QByteArrayView packed, std::int64_t size)
{
    if (packed.isEmpty() || size < 0 || size > largest)
        return {};
    QByteArray withSize(4, '\0');
    qToBigEndian(static_cast<quint32>(size), withSize.data());
    withSize.append(packed);
    return qUncompress(withSize);
}

std::optional<GitObjects::Kind> kindOf(QByteArrayView name)
{
    if (name == "commit")
        return GitObjects::Kind::Commit;
    if (name == "tree")
        return GitObjects::Kind::Tree;
    if (name == "blob")
        return GitObjects::Kind::Blob;
    if (name == "tag")
        return GitObjects::Kind::Tag;
    return std::nullopt;
}

// The index of a pack, version 2: where in the pack each object starts.
class PackIndex
{
public:
    explicit PackIndex(const QString &path, qsizetype hashSize)
        : m_file(path)
        , m_hashSize(hashSize)
    {
        constexpr qsizetype heads = 8 + 256 * 4;
        if (!m_file.open(QIODevice::ReadOnly) || m_file.size() < heads)
            return;
        m_bytes = m_file.map(0, m_file.size());
        if (m_bytes == nullptr || std::memcmp(m_bytes, "\377tOc\0\0\0\2", 8) != 0)
            return;
        const std::int64_t count = number(8 + 255 * 4);
        const std::int64_t names = heads;
        if (names + count * (hashSize + 8) + 2 * hashSize > m_file.size())
            return;
        m_count = count;
        m_offsets = names + count * (hashSize + 4);
    }

    std::int64_t offsetOf(const QByteArray &name) const
    {
        if (m_count == 0 || name.size() != m_hashSize)
            return -1;
        const auto first = static_cast<unsigned char>(name.front());
        std::int64_t low = first == 0 ? 0 : number(8 + (first - 1) * 4);
        std::int64_t high = std::min<std::int64_t>(number(8 + first * 4), m_count);
        while (low < high) {
            const std::int64_t middle = (low + high) / 2;
            const int order = std::memcmp(m_bytes + 8 + 256 * 4 + middle * m_hashSize, name.constData(), static_cast<std::size_t>(m_hashSize));
            if (order == 0)
                return offsetAt(middle);
            order < 0 ? low = middle + 1 : high = middle;
        }
        return -1;
    }

private:
    std::int64_t number(std::int64_t at) const { return qFromBigEndian<quint32>(m_bytes + at); }

    std::int64_t offsetAt(std::int64_t place) const
    {
        constexpr std::int64_t isLarge = std::int64_t(1) << 31;
        const std::int64_t small = number(m_offsets + place * 4);
        if ((small & isLarge) == 0)
            return small;
        const std::int64_t at = m_offsets + m_count * 4 + (small & ~isLarge) * 8;
        return at + 8 > m_file.size() ? -1 : static_cast<std::int64_t>(qFromBigEndian<quint64>(m_bytes + at));
    }

    QFile m_file;
    qsizetype m_hashSize;
    const uchar *m_bytes = nullptr;
    std::int64_t m_count = 0;
    std::int64_t m_offsets = 0;
};

// A number in pieces of seven bits, the lowest first.
std::optional<std::int64_t> pieces(const QByteArray &bytes, qsizetype &at)
{
    constexpr int mostBits = 56;
    std::int64_t value = 0;
    for (int shift = 0; at < bytes.size() && shift <= mostBits; shift += 7) {
        const auto byte = static_cast<unsigned char>(bytes[at++]);
        value |= static_cast<std::int64_t>(byte & 0x7F) << shift;
        if ((byte & 0x80) == 0)
            return value;
    }
    return std::nullopt;
}

// The text that the changes make of another one.
std::optional<QByteArray> changed(const QByteArray &base, const QByteArray &changes)
{
    qsizetype at = 0;
    const auto baseSize = pieces(changes, at);
    const auto size = pieces(changes, at);
    if (!baseSize || !size || *baseSize != base.size() || *size > largest)
        return std::nullopt;
    QByteArray text;
    text.reserve(static_cast<qsizetype>(*size));
    while (at < changes.size()) {
        const auto command = static_cast<unsigned char>(changes[at++]);
        if (command == 0)
            return std::nullopt;
        if ((command & 0x80) == 0) {
            if (at + command > changes.size())
                return std::nullopt;
            text.append(changes.constData() + at, command);
            at += command;
            continue;
        }
        std::int64_t from = 0;
        std::int64_t count = 0;
        for (int bit = 0; bit < 7; ++bit) {
            if ((command & (1 << bit)) == 0)
                continue;
            if (at >= changes.size())
                return std::nullopt;
            const std::int64_t byte = static_cast<unsigned char>(changes[at++]);
            bit < 4 ? from |= byte << (8 * bit) : count |= byte << (8 * (bit - 4));
        }
        constexpr std::int64_t whenZero = 0x10000;
        count = count == 0 ? whenZero : count;
        if (from + count > base.size() || text.size() + count > *size)
            return std::nullopt;
        text.append(base.constData() + from, static_cast<qsizetype>(count));
    }
    return text.size() == *size ? std::optional(text) : std::nullopt;
}

} // namespace

GitObjects::GitObjects(const QString &folder)
{
    add(folder, 0);
}

void GitObjects::add(const QString &folder, int depth)
{
    constexpr int deepest = 5;
    if (depth > deepest || m_folders.contains(folder) || !QFileInfo(folder).isDir())
        return;
    m_folders.append(folder);
    QFile others(QDir(folder).filePath(QStringLiteral("info/alternates")));
    if (!others.open(QIODevice::ReadOnly))
        return;
    constexpr qint64 most = 65536;
    for (const QByteArray &line : others.read(most).split('\n')) {
        const QString other = QString::fromUtf8(line.trimmed());
        if (!other.isEmpty() && !other.startsWith(u'#') && local_place::mayFollow(folder, other))
            add(QDir::cleanPath(QDir(folder).absoluteFilePath(other)), depth + 1);
    }
}

std::optional<GitObjects::Object> GitObjects::read(const QByteArray &name) const
{
    if (std::optional<Object> loose = readLoose(name))
        return loose;
    return readPacked(name);
}

std::optional<GitObjects::Object> GitObjects::readLoose(const QByteArray &name) const
{
    const QString hash = QString::fromLatin1(name.toHex());
    for (const QString &folder : m_folders) {
        QFile file(QDir(folder).filePath(hash.left(2) + u'/' + hash.mid(2)));
        if (!file.open(QIODevice::ReadOnly) || file.size() > largest)
            continue;
        // The size stands inside; this only is a first guess.
        const QByteArray packed = file.readAll();
        constexpr std::int64_t usual = 4;
        const QByteArray bytes = unpacked(packed, std::min<std::int64_t>(packed.size() * usual, largest));
        const qsizetype space = bytes.indexOf(' ');
        const qsizetype end = bytes.indexOf('\0');
        if (space < 0 || end < space || bytes.mid(space + 1, end - space - 1).toLongLong() != bytes.size() - end - 1)
            continue;
        if (const std::optional<Kind> kind = kindOf(QByteArrayView(bytes).first(space)))
            return Object{*kind, bytes.mid(end + 1)};
    }
    return std::nullopt;
}

std::optional<GitObjects::Object> GitObjects::readPacked(const QByteArray &name) const
{
    for (const QString &folder : m_folders) {
        const QDir packs(QDir(folder).filePath(QStringLiteral("pack")));
        for (const QString &index : packs.entryList({QStringLiteral("*.idx")}, QDir::Files)) {
            const QString path = packs.filePath(index);
            if (const std::int64_t offset = PackIndex(path, name.size()).offsetOf(name); offset >= 0) {
                if (std::optional<Object> found = readPacked(path, offset, name.size()))
                    return found;
            }
        }
    }
    return std::nullopt;
}

// An object in a pack can be written as the changes against another one, and that one again.
std::optional<GitObjects::Object> GitObjects::readPacked(const QString &index, std::int64_t offset, qsizetype hashSize) const
{
    const PackIndex places(index, hashSize);
    QFile pack(index.chopped(3) + QStringLiteral("pack"));
    if (!pack.open(QIODevice::ReadOnly))
        return std::nullopt;
    const std::int64_t packEnd = pack.size() - hashSize;
    std::vector<QByteArray> changes;
    std::optional<Object> object;
    constexpr std::size_t deepest = 5000;
    while (!object && changes.size() < deepest) {
        if (offset <= 0 || offset >= packEnd || !pack.seek(offset))
            return std::nullopt;
        constexpr std::int64_t longestHead = 64;
        QByteArray bytes = pack.read(std::min<std::int64_t>(longestHead, packEnd - offset));
        if (bytes.isEmpty())
            return std::nullopt;
        // The kind and the size; the first byte has four bits of it.
        qsizetype at = 1;
        const auto first = static_cast<unsigned char>(bytes.front());
        const int kind = (first >> 4) & 7;
        std::int64_t size = first & 0x0F;
        if ((first & 0x80) != 0) {
            const auto rest = pieces(bytes, at);
            if (!rest || *rest > largest)
                return std::nullopt;
            size |= *rest << 4;
        }
        constexpr int nearBase = 6;
        constexpr int namedBase = 7;
        std::int64_t next = 0;
        if (kind == nearBase) {
            // How far back it starts, the highest seven bits first; each step counts one more.
            std::int64_t back = -1;
            for (bool goesOn = true; goesOn;) {
                if (at >= bytes.size() || back > packEnd)
                    return std::nullopt;
                const auto byte = static_cast<unsigned char>(bytes[at++]);
                back = ((back + 1) << 7) | (byte & 0x7F);
                goesOn = (byte & 0x80) != 0;
            }
            next = offset - back;
        } else if (kind == namedBase) {
            if (at + hashSize > bytes.size())
                return std::nullopt;
            next = places.offsetOf(bytes.mid(at, hashSize));
            at += hashSize;
        }
        // Where it ends isn't written; packed it is never longer than this, and what comes behind it is left alone.
        const std::int64_t longest = std::min<std::int64_t>(at + size + size / 4 + longestHead, packEnd - offset);
        if (size > largest)
            return std::nullopt;
        if (longest > bytes.size())
            bytes += pack.read(longest - bytes.size());
        const QByteArray text = unpacked(QByteArrayView(bytes).sliced(at), size);
        if (text.size() != size)
            return std::nullopt;
        if (kind == nearBase || kind == namedBase) {
            if (next >= offset && kind == nearBase)
                return std::nullopt;
            changes.push_back(text);
            offset = next;
            continue;
        }
        if (kind < 1 || kind > 4)
            return std::nullopt;
        object = Object{static_cast<Kind>(kind - 1), text};
    }
    for (auto change = changes.rbegin(); object && change != changes.rend(); ++change) {
        const std::optional<QByteArray> text = changed(object->bytes, *change);
        if (!text)
            return std::nullopt;
        object->bytes = *text;
    }
    return object;
}

} // namespace chrono_text
