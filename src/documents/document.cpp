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

#include "documents/document.h"

#include "compare/compare_look.h"
#include "chrono/dialog/file_name.h"
#include "documents/bookmarks.h"
#include "documents/changed_lines.h"
#include "documents/column_editing.h"
#include "documents/file_settings.h"
#include "highlights/bracket_look.h"
#include "marks/text_marks.h"
#include "text_area_keys.h"
#include "documents/text_area.h"
#include "documents/text_place.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QCoreApplication>
#include <QFileInfo>
#include <QRegularExpression>
#include <QUuid>

#include <algorithm>
#include <utility>

// --- Version ------------------------------------------------------------
// document.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v1.3.186: High-contrast light and dark, borders in themes
// v1.2.174: Windows: a name that a file can have is suggested
// v0.2.101: Each text area marks its own brackets
// v0.2.94: Mark
// v0.2.92: The limits of a large file; a text larger than 2 GB
// v0.2.89: A name the user gave a tab without a file
// v0.2.83: A second text area with the same text
// v0.2.82: The color of its tab
// v0.2.81: The tab that follows its file
// v0.2.80: Word wrap
// v0.2.77: A file without write permission can be changed here; only saving it fails
// v0.2.76: Comments, inserting, clipboard, On Selection, Paste Special and Read-Only
// v0.2.70: Bookmarks and changed lines
// v0.1.55: A name from the first line; a file that cannot be reached
// v0.1.52: mayChange
// v0.0.31: The text area follows the keys in use
// v0.0.24: Column selections and several carets
// v0.0.23: Setting the line ending
// v0.0.16: The language
// v0.0.14: Its encoding and its line ending
// v0.0.13: Its backup name, the known disk state kept between starts, and the signal edited
// v0.0.12: The file's state on disk
// v0.0.11: Initial release

namespace chrono_text {

namespace {

void wrapLines(ScintillaEditBase *textArea, bool wraps)
{
    // The line at the top of the window stays there; the text area only sees to that by itself when it starts wrapping.
    const auto number = [](Scintilla::sptr_t value) { return static_cast<Scintilla::uptr_t>(value); };
    const Scintilla::sptr_t top = textArea->send(SCI_DOCLINEFROMVISIBLE, number(textArea->send(SCI_GETFIRSTVISIBLELINE)));
    textArea->send(SCI_SETWRAPMODE, wraps ? SC_WRAP_WORD : SC_WRAP_NONE);
    if (!wraps) {
        textArea->send(SCI_ENSUREVISIBLE, number(top));  // gives every line its one row again; this one is in view already
        textArea->send(SCI_SETFIRSTVISIBLELINE, number(textArea->send(SCI_VISIBLEFROMDOCLINE, number(top))));
    }
    if (wraps)
        textArea->send(SCI_SETXOFFSET, 0);
}

} // namespace

Document::Document(QWidget *areaParent, QObject *parent, bool isForLargeText)
    : QObject(parent)
    , m_textArea(new TextArea(areaParent))
    , m_isForLargeText(isForLargeText)
{
    if (m_isForLargeText) {
        const Scintilla::sptr_t text = m_textArea->send(SCI_CREATEDOCUMENT, 0, SC_DOCUMENTOPTION_TEXT_LARGE | SC_DOCUMENTOPTION_STYLES_NONE);
        m_textArea->send(SCI_SETDOCPOINTER, 0, text);
        m_textArea->send(SCI_RELEASEDOCUMENT, 0, text);  // the text area holds it
    }
    m_textArea->send(SCI_SETCODEPAGE, SC_CP_UTF8);
    m_textArea->send(SCI_SETEOLMODE, FileSettings::usualLineEnding() == FileSettings::LineEnding::Windows ? SC_EOL_CRLF : SC_EOL_LF);  // those of the system
    setUp(m_textArea);
    changed_lines::restart(m_textArea);
}

// What each text area needs for itself.
void Document::setUp(ScintillaEditBase *textArea)
{
    m_textAreas.push_back(textArea);
    text_area_keys::follow(textArea);
    column_editing::setUp(textArea);
    // What lights up is marked in the text, so in both text areas; each shows only the marks that were given a look there.
    for (Scintilla::uptr_t indicator = INDICATOR_CONTAINER; indicator < INDICATOR_IME; ++indicator)
        textArea->send(SCI_INDICSETSTYLE, indicator, INDIC_HIDDEN);
    text_marks::setUp(textArea);
    compare_look::hide(textArea);
    // Both tell the same: the first one counts.
    connect(textArea, &ScintillaEditBase::savePointChanged, this, [this, textArea] {
        if (textArea == m_textAreas.front())
            emit stateChanged();
    });
    connect(textArea, &ScintillaEditBase::modified, this, [this, textArea](Scintilla::ModificationFlags type, Scintilla::Position place, Scintilla::Position length) {
        if (textArea != m_textAreas.front())
            return;
        emit modified(type, place, length);
        if (Scintilla::FlagSet(type, Scintilla::ModificationFlags::InsertText | Scintilla::ModificationFlags::DeleteText)) {
            if (m_isNamedByFirstLine)
                takeFirstLine();
            emit edited();
        }
    });
}

Document::~Document()
{
    for (ScintillaEditBase *textArea : std::exchange(m_textAreas, {}))
        delete textArea;
}

ScintillaEditBase *Document::addTextArea(QWidget *areaParent)
{
    auto *added = new TextArea(areaParent);
    added->send(SCI_SETDOCPOINTER, 0, m_textArea->send(SCI_GETDOCPOINTER));
    setUp(added);
    BracketLook::of(added)->differFrom(*BracketLook::of(m_textArea));
    added->send(SCI_SETCHANGEHISTORY, static_cast<Scintilla::uptr_t>(m_textArea->send(SCI_GETCHANGEHISTORY)));
    added->send(SCI_SETWRAPMODE, m_wrapsLines.value_or(false) ? SC_WRAP_WORD : SC_WRAP_NONE);
    added->send(SCI_SETZOOM, static_cast<Scintilla::uptr_t>(m_textArea->send(SCI_GETZOOM)));
    new TextPlaceRestorer(added, textPlace(m_textArea));  // the text area owns it
    return added;
}

void Document::removeTextArea(ScintillaEditBase *textArea)
{
    if (m_textAreas.size() < 2)
        return;
    std::erase(m_textAreas, textArea);
    if (m_textArea == textArea)
        m_textArea = m_textAreas.front();
    delete textArea;
}

void Document::useTextArea(ScintillaEditBase *textArea)
{
    if (textArea != nullptr)
        m_textArea = textArea;
}

ScintillaEditBase *Document::textArea() const
{
    return m_textArea;
}

QString Document::path() const
{
    return m_path;
}

void Document::setPath(const QString &path)
{
    m_path = path;
    m_newNumber = 0;
    m_givenName.clear();
    if (m_isTemporary) {
        m_isTemporary = false;
        setReadOnly(false);
    }
    emit stateChanged();
}

void Document::setTemporary(const QString &name)
{
    m_givenName = name;
    m_isTemporary = true;
    m_isReadOnly = true;
    showReadOnly();
    emit stateChanged();
}

void Document::setTabNote(const TabNote &note)
{
    if (note == m_tabNote)
        return;
    m_tabNote = note;
    emit stateChanged();
}
bool Document::isNew() const
{
    return m_path.isEmpty();
}

int Document::newNumber() const
{
    return m_newNumber;
}

void Document::setNewNumber(int number)
{
    m_newNumber = number;
    emit stateChanged();
}

void Document::setGivenName(const QString &name)
{
    if (name == m_givenName)
        return;
    m_givenName = name;
    emit stateChanged();
}

QString Document::displayName() const
{
    if (!isNew())
        return QFileInfo(m_path).fileName();
    if (!m_givenName.isEmpty())
        return m_givenName;
    return m_firstLine.isEmpty() ? QCoreApplication::translate("Documents", "new %1").arg(m_newNumber) : m_firstLine;
}

QString Document::suggestedFileName() const
{
    QString name = displayName();
    name.replace(QLatin1Char('/'), QLatin1Char('_'));
    if (name.startsWith(QLatin1Char('~')) || name == QLatin1String(".") || name == QLatin1String(".."))
        name[0] = QLatin1Char('_');  // the dialog would go to a folder instead
#ifdef Q_OS_WIN
    static const QRegularExpression never(QStringLiteral("[\\\\:*?\"<>|\\x00-\\x1f]|[. ]$"));
    name.replace(never, QStringLiteral("_"));
    if (!chrono::canBeFileName(name))
        name.prepend(QLatin1Char('_'));  // that of a device, such as "con"
#endif
    return name;
}

void Document::setNamedByFirstLine(bool isNamed)
{
    m_isNamedByFirstLine = isNamed;
    takeFirstLine();
}

void Document::takeFirstLine()
{
    constexpr int longestName = 60;
    constexpr Scintilla::sptr_t mostBytes = 4 * longestName;  // of UTF-8
    QString line;
    if (m_isNamedByFirstLine) {
        const auto end = std::min<Scintilla::sptr_t>(m_textArea->send(SCI_GETLINEENDPOSITION, 0), mostBytes);
        QByteArray bytes;
        for (Scintilla::sptr_t place = 0; place < end; ++place)
            bytes.append(static_cast<char>(m_textArea->send(SCI_GETCHARAT, static_cast<Scintilla::uptr_t>(place))));
        line = QString::fromUtf8(bytes).simplified();
        line.removeIf([](QChar sign) { return !sign.isPrint() && !sign.isSurrogate(); });
        line = line.left(longestName).trimmed();
    }
    if (line == m_firstLine)
        return;
    m_firstLine = line;
    emit stateChanged();
}

void Document::setUnreachable(bool isUnreachable)
{
    if (isUnreachable == m_isUnreachable)
        return;
    m_isUnreachable = isUnreachable;
    showReadOnly();
    emit stateChanged();
}

void Document::setReadOnly(bool isReadOnly)
{
    if (isReadOnly == m_isReadOnly || m_isTemporary)
        return;
    m_isReadOnly = isReadOnly;
    showReadOnly();
    emit stateChanged();
}

void Document::showReadOnly()
{
    m_textArea->send(SCI_SETREADONLY, m_isReadOnly || m_isUnreachable || m_isFollowing ? 1 : 0);
}

void Document::setWrapsLines(bool wraps)
{
    if (m_wrapsLines == wraps)
        return;
    m_wrapsLines = wraps;
    for (ScintillaEditBase *textArea : m_textAreas)
        wrapLines(textArea, wraps);
    emit stateChanged();
}

void Document::setLimits(const std::optional<LargeFileLimits> &limits)
{
    if (limits == m_limits)
        return;
    m_limits = limits;
    emit stateChanged();
}

QString Document::shownLanguage() const
{
    return m_limits.has_value() || m_isForLargeText ? QStringLiteral("normal") : m_language;
}

bool Document::isPinned() const
{
    return m_pinned;
}

void Document::setTabColor(int color)
{
    m_tabColor = std::clamp(color, 0, tabColors);
    emit stateChanged();
}

void Document::setPinned(bool pinned)
{
    m_pinned = pinned;
    emit stateChanged();
}

bool Document::isUnsaved() const
{
    return m_markedUnsaved || m_textArea->send(SCI_GETMODIFY) != 0;
}

void Document::markUnsaved()
{
    if (m_isUnreachable)  // there is no text to save
        return;
    m_markedUnsaved = true;
    emit stateChanged();
}

bool Document::isEmptyUnchangedNew() const
{
    return isNew() && !m_isTemporary && !isUnsaved() && m_textArea->send(SCI_GETLENGTH) == 0;
}

bool Document::isReadOnlyOnDisk() const
{
    if (isNew())
        return false;
    const QFileInfo file(m_path);
    return file.exists() && !file.isWritable();
}

bool Document::mayChange() const
{
    return m_textArea->send(SCI_GETREADONLY) == 0;
}

QByteArray Document::bytes() const
{
    const auto length = m_textArea->send(SCI_GETLENGTH);
    // Scintilla writes a closing zero after the text, so it gets room for one more.
    QByteArray buffer(static_cast<qsizetype>(length) + 1, Qt::Uninitialized);
    m_textArea->send(SCI_GETTEXT, static_cast<Scintilla::uptr_t>(length + 1), reinterpret_cast<Scintilla::sptr_t>(buffer.data()));
    buffer.truncate(static_cast<qsizetype>(length));
    return buffer;
}

void Document::setFollowing(bool isFollowing)
{
    if (isFollowing == m_isFollowing)
        return;
    m_isFollowing = isFollowing;
    showReadOnly();
    emit stateChanged();
}

void Document::addFromFile(const QByteArray &text)
{
    m_textArea->send(SCI_SETREADONLY, 0);
    changed_lines::takeFromFile(m_textArea, [&] {
        m_textArea->send(SCI_APPENDTEXT, static_cast<Scintilla::uptr_t>(text.size()), reinterpret_cast<Scintilla::sptr_t>(text.constData()));
    });
    showReadOnly();
    m_textArea->send(SCI_GOTOPOS, static_cast<Scintilla::uptr_t>(m_textArea->send(SCI_GETLENGTH)));
}

void Document::setTextFromFile(const QByteArray &bytes)
{
    // Read again, the text has them on the same lines as before.
    const std::vector<bookmarks::Line> marked = bookmarks::lines(m_textArea);
    bookmarks::clear(m_textArea);
    m_textArea->send(SCI_SETREADONLY, 0);  // this is the file itself, and no change of the user
    changed_lines::takeFromFile(m_textArea, [&] {
        m_textArea->send(SCI_CLEARALL);
        // Growing by itself the text would take twice the memory it needs.
        constexpr qsizetype roomToType = 1 << 20;
        if (bytes.size() > roomToType)
            m_textArea->send(SCI_ALLOCATE, static_cast<Scintilla::uptr_t>(bytes.size() + roomToType));
        m_textArea->send(SCI_APPENDTEXT, static_cast<Scintilla::uptr_t>(bytes.size()), reinterpret_cast<Scintilla::sptr_t>(bytes.constData()));
    });
    showReadOnly();
    bookmarks::add(m_textArea, marked);
    m_textArea->send(SCI_GOTOPOS, 0);
    // The first line ending in the file decides what Enter inserts; a file without one keeps the default.
    const qsizetype end = bytes.indexOf('\n');
    const qsizetype carriageReturn = bytes.indexOf('\r');
    if (carriageReturn >= 0 && (end < 0 || carriageReturn < end))
        m_textArea->send(SCI_SETEOLMODE, carriageReturn + 1 == end ? SC_EOL_CRLF : SC_EOL_CR);
    else if (end >= 0)
        m_textArea->send(SCI_SETEOLMODE, SC_EOL_LF);
    markSaved();
}

void Document::clearChangeHistory()
{
    const bool wasUnsaved = isUnsaved();
    changed_lines::restart(m_textArea);  // it takes the text of now for the saved one
    if (wasUnsaved)
        markUnsaved();
}

void Document::markSaved()
{
    m_markedUnsaved = false;
    m_textArea->send(SCI_SETSAVEPOINT);
    emit stateChanged();
    emit saved();
}

Document::DiskState Document::diskState() const
{
    if (isNew())
        return DiskState::Same;
    const QFileInfo file(m_path);
    if (!file.exists())
        return m_knownMissing ? DiskState::Same : DiskState::Missing;
    if (m_knownMissing || file.lastModified() != m_knownModified || file.size() != m_knownSize)
        return DiskState::Changed;
    return DiskState::Same;
}

void Document::rememberDiskState()
{
    const QFileInfo file(m_path);
    m_knownMissing = !file.exists();
    m_knownModified = file.lastModified();
    m_knownSize = file.size();
}

bool Document::knownMissing() const
{
    return m_knownMissing;
}

QDateTime Document::knownModified() const
{
    return m_knownModified;
}

qint64 Document::knownSize() const
{
    return m_knownSize;
}

void Document::setKnownDiskState(bool missing, const QDateTime &modified, qint64 size)
{
    m_knownMissing = missing;
    m_knownModified = modified;
    m_knownSize = size;
}

QString Document::backupName() const
{
    if (m_backupName.isEmpty())
        const_cast<Document *>(this)->m_backupName = QUuid::createUuid().toString(QUuid::WithoutBraces) + QStringLiteral(".txt");
    return m_backupName;
}

QString Document::encoding() const
{
    return m_encoding;
}

void Document::setEncoding(const QString &encoding)
{
    m_encoding = encoding;
    emit stateChanged();
}

QString Document::language() const
{
    return m_language;
}

bool Document::isLanguageChosen() const
{
    return m_languageChosen;
}

void Document::setLanguage(const QString &name, bool chosen)
{
    m_language = name;
    m_languageChosen = chosen;
    emit stateChanged();
}

int Document::lineEnding() const
{
    return static_cast<int>(m_textArea->send(SCI_GETEOLMODE));
}

void Document::setLineEnding(int mode)
{
    m_textArea->send(SCI_SETEOLMODE, static_cast<Scintilla::uptr_t>(mode));
    emit stateChanged();
}

void Document::setBackupName(const QString &name)
{
    m_backupName = name;
}

} // namespace chrono_text
