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

#include <QObject>
#include <QString>

// --- Version ------------------------------------------------------------
// encoding_commands.h 0.0.14

// --- Version history ----------------------------------------------------
// v0.0.14: Initial release

namespace chrono_text {

class Document;
class FileCommands;

// The Encoding menu's commands on a document (description 02a section 10.2).
class EncodingCommands : public QObject
{
    Q_OBJECT

public:
    explicit EncodingCommands(FileCommands *files, QObject *parent = nullptr);

    // An upper item or a character set: how the bytes are read. Between the Unicode forms only the next save
    // changes; between ANSI and UTF-8 the same bytes are read again the other way; to or from a character set the
    // file is read again from disk, after asking when that loses unsaved changes or the undo history.
    void choose(Document *document, const QString &encoding);
    // "Convert to": the characters stay, the next save writes them in the new encoding.
    void convertTo(Document *document, const QString &encoding);

private:
    void reinterpret(Document *document, const QString &encoding);
    void readAgain(Document *document, const QString &encoding);
    // The text replaced by `text`, with the unsaved state it had.
    static void replaceText(Document *document, const QByteArray &text);

    FileCommands *m_files;
};

} // namespace chrono_text
