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

#include "files_on_disk/desktop_programs.h"
#include "menu_table.h"
#include "search/multi_select.h"
#include "chrono/regional_formats/c_regional_formats.h"

#include <QObject>
#include <QString>

#include <functional>
#include <map>
#include <optional>

class QAction;

// --- Version ------------------------------------------------------------
// document_commands.h 1.2.160

// --- Version history ----------------------------------------------------
// v1.2.160: Files with clear names and places
// v1.0.139: Localization is called Regional Formats
// v1.0.133: Uses the Chrono C++ library
// v0.2.106: Redact Selection in a macro
// v0.2.79: The folder of a file is for Auto-Completion too
// v0.2.78: The Character Panel and the Clipboard History
// v0.2.77: Several selections, automatic indent, and selecting between two characters
// v0.2.76: Initial release

namespace chrono_text {

class Document;
class DocumentTabs;
class FileCommands;
class Finder;
class ReadOnlyCommands;
class TextEditing;

// The commands of the Edit menu that need more than the text: the language, the path, the clipboard, the settings or the desktop.
class DocumentCommands : public QObject
{
    Q_OBJECT

public:
    struct Parts {
        DocumentTabs *tabs;
        FileCommands *files;
        const TextEditing *editing;
        const Finder *finder;
    };
    // `showMessage`: for a moment, in the bottom line.
    DocumentCommands(const Parts &parts, const std::map<Command, QAction *> &actions, std::function<void(const QString &)> showMessage, QObject *parent);

    // False for a command of another part of the program.
    bool run(Command command);
    // Whether Redact Selection puts dots now: Shift is held. A macro says it itself, whatever the keyboard says.
    bool redactsWithDots() const;
    void setShift(std::optional<bool> hasShift) { m_hasShift = hasShift; }
    // At each caret, with the line endings of the tab.
    void insertText(const QByteArray &text) { insertSource(text); }
    // As it is: a line feed stays one.
    void insertCharacter(const QByteArray &text) { insert(text); }
    // Where a path in the text that is no full path starts.
    QString folderOf(const Document &document) const;
    void setRegionalFormats(const CRegionalFormats &regionalFormats) { m_regionalFormats = regionalFormats; }
    void setDesktop(Desktop desktop) { m_desktop = std::move(desktop); }

signals:
    // Change Search Engine... was chosen.
    void searchEngineAsked();

private:
    void insert(const QByteArray &text);
    void insertSource(QByteArray source);
    void copyNames(bool isPath) const;
    void openSelected(bool isFolder);
    void searchOnInternet();
    void redact();
    void copyBinary(bool isCut);
    void pasteBinary();
    bool mayBeSoMany(qint64 count) const;
    void tell(const QString &title, const QString &text) const;

    Parts m_parts;
    std::function<void(const QString &)> m_showMessage;
    MultiSelect m_multiSelect;
    QAction *m_redact;
    std::optional<bool> m_hasShift;
    ReadOnlyCommands *m_readOnly;
    CRegionalFormats m_regionalFormats;
    Desktop m_desktop;
};

} // namespace chrono_text
