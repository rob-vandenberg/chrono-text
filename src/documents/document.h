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

#pragma once

#include <cstdint>

#include <ScintillaTypes.h>

#include "documents/large_files.h"

#include <QByteArray>
#include <QDateTime>
#include <QObject>
#include <QString>

#include <optional>
#include <vector>

class ScintillaEditBase;
class QWidget;

// --- Version ------------------------------------------------------------
// document.h 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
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
// v0.0.23: Setting the line ending
// v0.0.16: The language
// v0.0.14: Its encoding and its line ending
// v0.0.13: A name for its backup, the known disk state to keep between starts, and the signal edited
// v0.0.12: What the file on disk was when last read or written, to see changes by other programs
// v0.0.11: Initial release

namespace chrono_text {

// One open file, or one new file that has no path yet, with its own text area.
class Document : public QObject
{
    Q_OBJECT

public:
    // Makes the text area as a child of `areaParent`; the text area goes when the document goes.
    // `isForLargeText`: the text can be larger than 2 GB; it has no colors.
    explicit Document(QWidget *areaParent, QObject *parent = nullptr, bool isForLargeText = false);
    ~Document() override;

    // The one in use.
    ScintillaEditBase *textArea() const;
    // One, or two when the document has a tab in both areas of tabs. They share the text with its Undo, bookmarks and marks of changed lines; the
    // caret, the scrolling, the folding and the zoom are each one's own.
    const std::vector<ScintillaEditBase *> &textAreas() const { return m_textAreas; }
    // Starts with the caret, the view and the zoom of the one in use.
    ScintillaEditBase *addTextArea(QWidget *areaParent);
    // Deletes one of the two.
    void removeTextArea(ScintillaEditBase *textArea);
    void useTextArea(ScintillaEditBase *textArea);

    // The full path; empty for a new file.
    QString path() const;
    void setPath(const QString &path);
    bool isNew() const;
    // The number of a new file, as in "new 1"; 0 for a file with a path.
    int newNumber() const;
    void setNewNumber(int number);
    // The name a tab shows: the file name without its folder, or "new <n>".
    // With setNamedByFirstLine(), a new file shows its first line instead, as long as that has any text.
    QString displayName() const;
    // displayName(), with no sign in it that a new file's name cannot have.
    QString suggestedFileName() const;
    // The name the user gave a tab without a file; it goes before the others. Empty: none.
    QString givenName() const { return m_givenName; }
    void setGivenName(const QString &name);
    // The older text of a comparison: it is in no session, asks for nothing and closes with its comparison. It can't be changed; saved as a
    // file it is a tab as any other.
    bool isTemporary() const { return m_isTemporary; }
    void setTemporary(const QString &name);
    // What a comparison says about its tab: a sign behind the name, and lines in the hint.
    struct TabNote {
        QString sign;
        QString hint;
        bool operator==(const TabNote &) const = default;
    };
    const TabNote &tabNote() const { return m_tabNote; }
    void setTabNote(const TabNote &note);
    bool isNamedByFirstLine() const { return m_isNamedByFirstLine; }
    void setNamedByFirstLine(bool isNamed);

    // The file of last time could not be read: the tab is empty and read-only until it can.
    bool isUnreachable() const { return m_isUnreachable; }
    void setUnreachable(bool isUnreachable);

    // Whether long lines go on at the next row; none until the tab got it from the settings.
    std::optional<bool> wrapsLines() const { return m_wrapsLines; }
    void setWrapsLines(bool wraps);

    // What a large file does without; none for any other file. It is decided when the file is opened.
    const std::optional<LargeFileLimits> &limits() const { return m_limits; }
    void setLimits(const std::optional<LargeFileLimits> &limits);
    // The language whose colors and folding the text has: none in a large file.
    QString shownLanguage() const;
    bool isForLargeText() const { return m_isForLargeText; }

    // The user chose that the text can't be changed here; the file itself stays as it is.
    bool isReadOnly() const { return m_isReadOnly; }
    void setReadOnly(bool isReadOnly);

    // The tab follows its file (Monitoring): its text can't be changed here.
    bool isFollowing() const { return m_isFollowing; }
    void setFollowing(bool isFollowing);
    // What the file got more, at the end of the text; the caret goes there. It is no change, and Undo starts again.
    void addFromFile(const QByteArray &text);

    bool isPinned() const;
    void setPinned(bool pinned);

    // The color of its tab, 1 to 5; 0 is none.
    static constexpr int tabColors = 5;
    int tabColor() const { return m_tabColor; }
    void setTabColor(int color);

    // Whether the text differs from the file, or was marked so.
    bool isUnsaved() const;
    // Marks the text as differing from the file although it has not been edited (a file changed on disk).
    void markUnsaved();
    // A new file with nothing typed in it, which may close or go without asking.
    bool isEmptyUnchangedNew() const;
    // The file exists and may not be written.
    bool isReadOnlyOnDisk() const;
    // Whether the program may change the text.
    bool mayChange() const;  // a file without write permission too: only saving it fails

    // The text as it is written to the file.
    QByteArray bytes() const;
    // Puts the file's text in the text area: no undo history, and no unsaved changes. Enter then inserts the file's
    // first line ending.
    void setTextFromFile(const QByteArray &bytes);
    // The marks of changed lines go, with what Undo could bring back; the text and its state stay.
    void clearChangeHistory();
    // After a save: the text equals the file.
    void markSaved();

    // How the file's bytes are read and written (see encodings.h); a new file is UTF-8.
    QString encoding() const;
    void setEncoding(const QString &encoding);
    // What Enter inserts: SC_EOL_CRLF, SC_EOL_CR or SC_EOL_LF.
    int lineEnding() const;
    // Enter inserts `mode` from now on; the text is left as it is.
    void setLineEnding(int mode);

    // The language's key in langs.xml (see languages.h); a new file is Normal Text. A language the user chose from
    // the menu is never replaced by recognising the file.
    QString language() const;
    bool isLanguageChosen() const;
    void setLanguage(const QString &name, bool chosen = false);

    // How the file on disk stands against when it was last read or written here.
    enum class DiskState { Same, Changed, Missing };
    DiskState diskState() const;
    // The file on disk as it is now becomes the one known: after reading, writing, or the user's answer.
    void rememberDiskState();
    // The disk state known, to keep it between starts.
    bool knownMissing() const;
    QDateTime knownModified() const;
    qint64 knownSize() const;
    void setKnownDiskState(bool missing, const QDateTime &modified, qint64 size);

    // The name of this document's backup file: its own, for as long as it is open.
    QString backupName() const;
    // A document shown again at start keeps the backup file it had.
    void setBackupName(const QString &name);

signals:
    // The name, the path, the pin, the color or the unsaved state changed.
    void stateChanged();
    // Text was typed, deleted or replaced.
    void edited();
    // As the text area tells it, once for the document.
    void modified(Scintilla::ModificationFlags type, Scintilla::Position place, Scintilla::Position length);
    // Pieces of the text were marked, or their marks went.
    void marksChanged();
    // The file that could not be reached was read.
    void reached();
    // The text is that of the file on the disk now: it was written, or read again.
    void saved();
private:
    void setUp(ScintillaEditBase *textArea);
    void takeFirstLine();
    void showReadOnly();

    ScintillaEditBase *m_textArea;
    std::vector<ScintillaEditBase *> m_textAreas;
    QString m_path;
    int m_newNumber = 0;
    bool m_isNamedByFirstLine = false;
    QString m_givenName;
    bool m_isTemporary = false;
    TabNote m_tabNote;
    QString m_firstLine;
    bool m_isUnreachable = false;
    std::optional<bool> m_wrapsLines;
    std::optional<LargeFileLimits> m_limits;
    bool m_isForLargeText;
    bool m_isReadOnly = false;
    bool m_isFollowing = false;
    bool m_pinned = false;
    int m_tabColor = 0;
    bool m_markedUnsaved = false;
    bool m_knownMissing = false;
    QDateTime m_knownModified;
    qint64 m_knownSize = -1;
    QString m_backupName;
    QString m_encoding = QStringLiteral("UTF-8");
    QString m_language = QStringLiteral("normal");
    bool m_languageChosen = false;
};

} // namespace chrono_text
