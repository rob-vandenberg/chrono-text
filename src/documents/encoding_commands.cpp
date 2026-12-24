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


#include "documents/encoding_commands.h"

#include "documents/document.h"
#include "documents/document_file.h"
#include "documents/encodings.h"
#include "documents/file_commands.h"
#include "files_on_disk/shown_path.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

// --- Version ------------------------------------------------------------
// encoding_commands.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Paths are shown as Windows writes them
// v0.2.81: Not while the tab follows its file
// v0.2.76: Comments, inserting, clipboard, On Selection, Paste Special and Read-Only
// v0.0.14: Initial release

namespace chrono_text {

namespace {

// Between these two the same bytes are read the other way; between ANSI and UTF-16 the characters stay.
bool isAnsiAndUtf8(const QString &first, const QString &second)
{
    return first == encodings::ansi && (second == encodings::utf8 || second == encodings::utf8Bom);
}

} // namespace

EncodingCommands::EncodingCommands(FileCommands *files, QObject *parent)
    : QObject(parent)
    , m_files(files)
{
}

void EncodingCommands::choose(Document *document, const QString &encoding)
{
    if (document == nullptr || document->isReadOnly() || document->isFollowing() || document->encoding() == encoding)
        return;
    const QString current = document->encoding();
    if (encodings::isCharacterSet(encoding) || encodings::isCharacterSet(current)) {
        readAgain(document, encoding);
    } else if (isAnsiAndUtf8(current, encoding) || isAnsiAndUtf8(encoding, current)) {
        reinterpret(document, encoding);
    } else {
        document->setEncoding(encoding);  // between the Unicode forms, or ANSI and UTF-16: the characters stay
        document->markUnsaved();
    }
}

void EncodingCommands::convertTo(Document *document, const QString &encoding)
{
    if (document == nullptr || document->isReadOnly() || document->isFollowing() || document->encoding() == encoding)
        return;
    document->setEncoding(encoding);
    document->markUnsaved();
}

void EncodingCommands::replaceText(Document *document, const QByteArray &text)
{
    const bool wasUnsaved = document->isUnsaved();
    document->setTextFromFile(text);
    if (wasUnsaved)
        document->markUnsaved();
}

void EncodingCommands::reinterpret(Document *document, const QString &encoding)
{
    // ANSI shows the UTF-8 bytes as Windows-1252 characters ("é" becomes "Ã©"), and UTF-8 the other way back.
    const QByteArray text = encoding == encodings::ansi ? encodings::toUtf8(document->bytes(), encodings::ansi)
                                                        : encodings::fromUtf8(document->bytes(), encodings::ansi);
    replaceText(document, text);
    document->setEncoding(encoding);
}

void EncodingCommands::readAgain(Document *document, const QString &encoding)
{
    QByteArray bytes;
    if (document->isNew()) {
        // Nothing on disk: the text's bytes as they would be written are read in the new encoding.
        const QString current = document->encoding();
        bytes = encodings::fromUtf8(document->bytes(), current).mid(encodings::byteOrderMark(current).size());
    } else {
        Question question;
        question.kind = Question::Kind::Warning;
        question.text = tr("You should save the current modification.\nAll the saved modifications cannot be undone.\n\nContinue?");
        question.answers = {Answer::Yes, Answer::No};
        question.defaultAnswer = Answer::Yes;
        if (document->isUnsaved()) {
            question.title = tr("Save Current Modification");
            if (m_files->askQuestion(question) != Answer::Yes || !m_files->save(document))
                return;
        } else if (document->textArea()->send(SCI_CANUNDO) != 0) {
            question.title = tr("Lose Undo Ability Warning");
            if (m_files->askQuestion(question) != Answer::Yes)
                return;
        }
        if (!readWholeFile(document->path(), bytes)) {
            Question error;
            error.kind = Question::Kind::Error;
            error.title = tr("ERROR");
            error.text = tr("Cannot open file \"%1\".").arg(shownPath(document->path()));
            m_files->askQuestion(error);
            return;
        }
        const QByteArray mark = encodings::byteOrderMark(encoding);
        if (!mark.isEmpty() && bytes.startsWith(mark))
            bytes.remove(0, mark.size());
    }
    const bool fromDisk = !document->isNew();
    if (fromDisk) {
        document->setTextFromFile(encodings::toUtf8(bytes, encoding));
        document->rememberDiskState();
    } else {
        replaceText(document, encodings::toUtf8(bytes, encoding));
    }
    document->setEncoding(encoding);
}

} // namespace chrono_text
