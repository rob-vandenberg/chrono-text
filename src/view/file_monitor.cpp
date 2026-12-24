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

#include "view/file_monitor.h"

#include "documents/document.h"
#include "documents/encodings.h"
#include "documents/file_identity.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QDateTime>
#include <QFile>
#include <QFileInfo>

#include <algorithm>

// --- Version ------------------------------------------------------------
// file_monitor.cpp 1.2.172

// --- Version history ----------------------------------------------------
// v1.2.172: Asks FileIdentity which file it is
// v0.2.89: A file renamed here is followed on
// v0.2.81: Initial release

namespace chrono_text {

namespace {

constexpr int pause = 250;             // milliseconds between two looks
constexpr int shortPause = 10;         // while there is more: the window stays usable
constexpr qint64 largestPart = 2 << 20;
constexpr qint64 comparedBytes = 4096;
constexpr int mayMiss = 2;             // a program that starts a new log takes the old one away first

bool isUtf16(const QString &encoding)
{
    return encoding.startsWith(QLatin1String("UTF-16"));
}

bool isUtf8(const QString &encoding)
{
    return encoding == encodings::utf8 || encoding == encodings::utf8Bom;
}

} // namespace

FileMonitor::FileMonitor(Document *document)
    : QObject(document)
    , m_document(document)
    , m_path(document->path())
{
    m_timer.setSingleShot(true);
    connect(&m_timer, &QTimer::timeout, this, &FileMonitor::look);
    // Saved under another name: that is another file.
    connect(m_document, &Document::stateChanged, this, [this] {
        if (!m_document->isFollowing() || m_document->path() == m_path)
            return;
        if (const std::optional<FileIdentity> now = FileIdentity::of(m_document->path()); now.has_value() && now->number == m_file && now->device == m_disk)
            m_path = m_document->path();  // renamed here
        else
            stop();
    });
}

bool FileMonitor::isHere(qint64 &size, bool &isOther)
{
    const std::optional<FileIdentity> now = FileIdentity::of(m_path);
    if (!now.has_value() || !now->isFile())
        return false;
    size = now->size;
    isOther = now->number != m_file || now->device != m_disk;
    m_file = now->number;
    m_disk = now->device;
    return true;
}

// Whether the file still starts with what the tab has; only its end is compared.
bool FileMonitor::continues(const QByteArray &bytes) const
{
    QFile file(m_path);
    if (file.size() < bytes.size() || !file.open(QIODevice::ReadOnly))
        return false;
    const qint64 length = std::min<qint64>(comparedBytes, bytes.size());
    return file.seek(bytes.size() - length) && file.read(length) == bytes.last(length);
}

bool FileMonitor::start()
{
    qint64 size = 0;
    bool isOther = false;
    if (!isHere(size, isOther) || !QFileInfo(m_path).isReadable())
        return false;
    m_document->setFollowing(true);
    const QByteArray bytes = encodings::fromUtf8(m_document->bytes(), m_document->encoding());
    if (continues(bytes)) {
        m_offset = bytes.size();
        const ScintillaEditBase *area = m_document->textArea();
        area->send(SCI_GOTOPOS, static_cast<Scintilla::uptr_t>(area->send(SCI_GETLENGTH)));
    } else {
        restart();
    }
    look();
    return true;
}

void FileMonitor::stop()
{
    m_timer.stop();
    if (!m_rest.isEmpty())
        m_document->addFromFile(encodings::toUtf8(m_rest, m_document->encoding()));
    m_rest.clear();
    m_document->setFollowing(false);
    deleteLater();
}

void FileMonitor::restart()
{
    m_offset = 0;
    m_rest.clear();
    m_document->setTextFromFile({});
}

void FileMonitor::look()
{
    qint64 size = 0;
    bool isOther = false;
    if (!isHere(size, isOther)) {
        if (++m_missed < mayMiss) {
            m_timer.start(pause);
            return;
        }
        stop();
        emit lost();
        return;
    }
    m_missed = 0;
    if (isOther || size < m_offset)
        restart();
    const qint64 before = m_offset;
    readOn(size);
    // Nothing read while there is more: it can't be opened now, and is tried again at the usual moment.
    m_timer.start(m_offset > before && m_offset < size ? shortPause : pause);
}

// How many of the bytes can be shown: all of them, or, where a character can have more bytes, up to the last line ending.
// What comes after that waits until the file has nothing new for a moment.
qsizetype FileMonitor::wholePart(const QByteArray &bytes, bool isEnd) const
{
    const QString encoding = m_document->encoding();
    if (isUtf8(encoding)) {
        // Back to where the last character starts; when not all of it is there, it waits.
        constexpr int longest = 4;
        for (qsizetype back = 1; !isEnd && back <= std::min<qsizetype>(longest, bytes.size()); ++back) {
            const auto byte = static_cast<unsigned char>(bytes.at(bytes.size() - back));
            const bool isFollowing = (byte & 0xC0) == 0x80;
            if (isFollowing)
                continue;
            const int length = byte >= 0xF0 ? 4 : byte >= 0xE0 ? 3 : byte >= 0xC0 ? 2 : 1;
            return back < length ? bytes.size() - back : bytes.size();
        }
        return bytes.size();
    }
    if (!isUtf16(encoding))
        return isEnd ? bytes.size() : bytes.lastIndexOf('\n') + 1;
    const qsizetype even = bytes.size() - bytes.size() % 2;
    if (isEnd)
        return even;
    const QByteArray ending = encodings::fromUtf8("\n", encoding).last(2);
    qsizetype at = bytes.lastIndexOf(ending);
    while (at > 0 && at % 2 != 0)
        at = bytes.lastIndexOf(ending, at - 1);
    return at < 0 || at % 2 != 0 ? 0 : at + 2;
}

void FileMonitor::readOn(qint64 size)
{
    QByteArray added;
    if (size > m_offset) {
        QFile file(m_path);
        if (!file.open(QIODevice::ReadOnly) || !file.seek(m_offset))
            return;
        added = file.read(std::min(size - m_offset, largestPart));
    }
    if (added.isEmpty() && m_rest.isEmpty())
        return;
    if (m_offset == 0) {
        const QByteArray mark = encodings::byteOrderMark(m_document->encoding());
        if (!mark.isEmpty() && added.startsWith(mark)) {
            m_offset = mark.size();
            added.remove(0, mark.size());
        }
    }
    m_offset += added.size();
    const bool isEnd = added.isEmpty();
    m_rest += added;
    const qsizetype whole = wholePart(m_rest, isEnd);
    if (whole > 0)
        m_document->addFromFile(encodings::toUtf8(m_rest.first(whole), m_document->encoding()));
    m_rest.remove(0, whole);
    // What was read is known: else the tab would be read again when the window gets the focus.
    m_document->setKnownDiskState(false, QFileInfo(m_path).lastModified(), m_offset);
}

} // namespace chrono_text
