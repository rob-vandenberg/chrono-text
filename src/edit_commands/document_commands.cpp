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

#include "edit_commands/document_commands.h"

#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/encodings.h"
#include "documents/file_commands.h"
#include "documents/questions.h"
#include "documents/text_editing.h"
#include "edit_commands/comments.h"
#include "edit_commands/insert_text.h"
#include "edit_commands/read_only_commands.h"
#include "edit_commands/selected_path.h"
#include "edit_commands/selected_text.h"
#include "files_on_disk/shown_path.h"
#include "search/finder.h"
#include "search/internet_search.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QMimeData>
#include <QRegularExpression>
#include <QUrl>

#include <algorithm>

// --- Version ------------------------------------------------------------
// document_commands.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Paths are shown as Windows writes them
// v1.2.162: A message says Preferences
// v1.0.139: Localization is called Regional Formats
// v0.2.106: Redact Selection in a macro
// v0.2.103: Redact: Shift can be in the second key of its shortcut
// v0.2.77: Several selections, automatic indent, and selecting between two characters
// v0.2.76: Initial release

namespace chrono_text {

namespace {

// Next to the text itself: every byte, also those that no text has.
const QString binaryKind = QStringLiteral("application/x-chrono-text-binary");

void copyText(const QString &text)
{
    QApplication::clipboard()->setText(text);
}

} // namespace

DocumentCommands::DocumentCommands(const Parts &parts, const std::map<Command, QAction *> &actions, std::function<void(const QString &)> showMessage, QObject *parent)
    : QObject(parent)
    , m_parts(parts)
    , m_showMessage(std::move(showMessage))
    , m_multiSelect([this](qint64 count) { return mayBeSoMany(count); })
    , m_redact(actions.at(Command::RedactSelection))
    , m_readOnly(new ReadOnlyCommands(parts.tabs, actions.at(Command::ReadOnlyCurrent), actions.at(Command::ReadOnlyPermission),
                                      [this](const QString &title, const QString &text) { tell(title, text); }, this))
    , m_desktop(standardDesktop())
{
}

bool DocumentCommands::run(Command command)
{
    const Document *document = m_parts.tabs->current();
    if (document == nullptr)
        return false;
    ScintillaEditBase *area = document->textArea();
    const TypingRules &rules = m_parts.editing->typing();
    switch (command) {
    case Command::ToggleLineComment:
        comments::changeLines(area, document->language(), comments::Change::Toggle);
        return true;
    case Command::AddLineComment:
        comments::changeLines(area, document->language(), comments::Change::Add);
        return true;
    case Command::RemoveLineComment:
        comments::changeLines(area, document->language(), comments::Change::Remove);
        return true;
    case Command::AddBlockComment:
        comments::addBlock(area, document->language());
        return true;
    case Command::RemoveBlockComment:
        comments::removeBlock(area, document->language());
        return true;
    case Command::InsertShortDate:
        insert(dateAndTime(QDateTime::currentDateTime(), m_regionalFormats, false, rules.insertsTimeFirst).toUtf8());
        return true;
    case Command::InsertLongDate:
        insert(dateAndTime(QDateTime::currentDateTime(), m_regionalFormats, true, rules.insertsTimeFirst).toUtf8());
        return true;
    case Command::InsertOwnDate:
        insert(dateAndTime(QDateTime::currentDateTime(), rules.dateFormat).toUtf8());
        return true;
    case Command::CopyFilePath:
        copyText(document->isNew() ? document->displayName() : shownPath(document->path()));
        return true;
    case Command::CopyFileName:
        copyText(document->displayName());
        return true;
    case Command::CopyFolder:
        copyText(shownPath(folderOf(*document)));
        return true;
    case Command::CopyAllFileNames:
        copyNames(false);
        return true;
    case Command::CopyAllFilePaths:
        copyNames(true);
        return true;
    case Command::OpenSelectedFile:
        openSelected(false);
        return true;
    case Command::OpenSelectedFolder:
        openSelected(true);
        return true;
    case Command::SearchOnInternet:
        searchOnInternet();
        return true;
    case Command::ChangeSearchEngine:
        emit searchEngineAsked();
        return true;
    case Command::RedactSelection:
        redact();
        return true;
    case Command::PasteHtml:
        insertSource(htmlSource(QApplication::clipboard()->mimeData()));
        return true;
    case Command::PasteRtf:
        insertSource(rtfSource(QApplication::clipboard()->mimeData()));
        return true;
    case Command::CopyBinary:
        copyBinary(false);
        return true;
    case Command::CutBinary:
        copyBinary(true);
        return true;
    case Command::PasteBinary:
        pasteBinary();
        return true;
    case Command::ReadOnlyCurrent:
        m_readOnly->switchCurrent();
        return true;
    case Command::ReadOnlyAll:
        m_readOnly->setAll(true);
        return true;
    case Command::ClearReadOnlyAll:
        m_readOnly->setAll(false);
        return true;
    case Command::ReadOnlyPermission:
        m_readOnly->switchPermission();
        return true;
    default:
        return m_multiSelect.run(area, command);
    }
}

void DocumentCommands::insert(const QByteArray &text)
{
    if (const QString problem = insertAtCarets(*m_parts.tabs->current(), text); !problem.isEmpty())
        m_showMessage(problem);
}

void DocumentCommands::insertSource(QByteArray source)
{
    source.replace("\r\n", "\n").replace('\r', '\n').replace("\n", lineEndingOf(*m_parts.tabs->current()));
    insert(source);
}

void DocumentCommands::copyNames(bool isPath) const
{
    QStringList names;
    for (const Document *document : m_parts.tabs->documents())
        names += isPath && !document->isNew() ? shownPath(document->path()) : document->displayName();
    copyText(names.join(u'\n'));
}

QString DocumentCommands::folderOf(const Document &document) const
{
    if (!document.isNew())
        return QFileInfo(document.path()).absolutePath();
    const QString start = m_parts.files->startFolder();
    return start.isEmpty() ? QDir::currentPath() : start;
}

void DocumentCommands::tell(const QString &title, const QString &text) const
{
    Question message;
    message.kind = Question::Kind::Warning;
    message.title = title;
    message.text = text;
    static_cast<void>(m_parts.files->askQuestion(message));
}

bool DocumentCommands::mayBeSoMany(qint64 count) const
{
    const Question question{.kind = Question::Kind::Question,
                            .title = tr("Multi-select All"),
                            .text = tr("There are %1 places. Typing at so many places at once is slow. Do you want to select them all?").arg(m_regionalFormats.number(static_cast<double>(count), 0)),
                            .answers = {Answer::Yes, Answer::No},
                            .defaultAnswer = Answer::No};
    return m_parts.files->askQuestion(question) == Answer::Yes;
}

void DocumentCommands::openSelected(bool isFolder)
{
    const Document &document = *m_parts.tabs->current();
    const QString path = fullPathOf(typedPath(document.textArea()), folderOf(document));
    if (path.isEmpty())
        return;
    const QString title = isFolder ? tr("Open Containing Folder") : tr("Open File");
    const QFileInfo info(path);
    if (!info.isFile() && !info.isDir()) {
        constexpr int longest = 300;  // characters: anything can be selected
        tell(title, tr("\"%1\" doesn't exist.").arg(shownPath(path.size() > longest ? path.left(longest) + QStringLiteral("...") : path)));
    } else if (isFolder) {
        m_desktop.showFile(path);
    } else if (info.isFile()) {
        m_parts.files->openPath(path);
    } else if (!m_desktop.open(QUrl::fromLocalFile(path))) {
        tell(title, tr("\"%1\" can't be opened.").arg(shownPath(path)));
    }
}

void DocumentCommands::searchOnInternet()
{
    const QString words = selectedWords(m_parts.tabs->current()->textArea());
    if (words.isEmpty())
        return;
    const QUrl url = internetSearch(m_parts.finder->settings(), words);
    if (url.isEmpty())
        tell(tr("Search on Internet"), tr("The own address of Search on Internet must start with http:// or https://. Change it in Preferences, Search."));
    else if (!m_desktop.open(url))
        tell(tr("Search on Internet"), tr("The browser can't be opened."));
}

bool DocumentCommands::redactsWithDots() const
{
    if (m_hasShift)
        return *m_hasShift;
    // Shift while the item is chosen; a key for the item can have Shift itself.
    const QList<QKeySequence> keys = m_redact->shortcuts();
    const bool hasShift = std::any_of(keys.begin(), keys.end(), [](const QKeySequence &key) { return !key.isEmpty() && key[static_cast<uint>(key.count() - 1)].keyboardModifiers().testFlag(Qt::ShiftModifier); });
    return !hasShift && QApplication::keyboardModifiers().testFlag(Qt::ShiftModifier);
}

void DocumentCommands::redact()
{
    const Document &document = *m_parts.tabs->current();
    const bool isDot = redactsWithDots();
    QByteArray sign = isDot ? QByteArray("\u25CF") : QByteArray("\u2588");
    if (!encodings::canHold(sign, document.encoding()))
        sign = isDot ? "." : "#";
    redactSelected(document.textArea(), sign);
}

void DocumentCommands::copyBinary(bool isCut)
{
    const Document &document = *m_parts.tabs->current();
    ScintillaEditBase *area = document.textArea();
    if (area->send(SCI_GETSELECTIONEMPTY) != 0)
        return;
    // Piece by piece: what the text area copies by itself has spaces for the null characters. The rows of a block are lines.
    const bool isColumns = area->send(SCI_SELECTIONISRECTANGLE) != 0;
    std::map<Scintilla::sptr_t, Scintilla::sptr_t> parts;
    for (Scintilla::uptr_t selection = 0; selection < static_cast<Scintilla::uptr_t>(area->send(SCI_GETSELECTIONS)); ++selection)
        parts[area->send(SCI_GETSELECTIONNSTART, selection)] = area->send(SCI_GETSELECTIONNEND, selection);
    QByteArray bytes;
    for (const auto &[start, end] : parts) {
        bytes.append(reinterpret_cast<const char *>(area->send(SCI_GETRANGEPOINTER, static_cast<Scintilla::uptr_t>(start), end - start)), end - start);
        if (isColumns)
            bytes += lineEndingOf(document);
    }
    auto *data = new QMimeData;  // the clipboard owns it
    data->setText(QString::fromUtf8(bytes));
    data->setData(binaryKind, bytes);
    QApplication::clipboard()->setMimeData(data);
    if (isCut)
        area->send(SCI_CLEAR);  // does nothing in a read-only text
}

void DocumentCommands::pasteBinary()
{
    const QMimeData *data = QApplication::clipboard()->mimeData();
    if (data != nullptr)
        insert(data->hasFormat(binaryKind) ? data->data(binaryKind) : data->text().toUtf8());
}

} // namespace chrono_text
