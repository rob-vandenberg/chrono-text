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

#include "menu_table.h"
#include "printing/print_settings.h"
#include "printing/text_printer.h"
#include "chrono/regional_formats/c_regional_formats.h"

#include <QObject>

#include <functional>
#include <map>
#include <memory>
#include <utility>
#include <vector>

class QAction;
class QPrinter;
class QWidget;

// --- Version ------------------------------------------------------------
// print_commands.h 1.0.139

// --- Version history ----------------------------------------------------
// v1.0.139: Localization is called Regional Formats
// v1.0.133: Uses the Chrono C++ library
// v0.2.91: Initial release

namespace chrono_text {

class DocumentTabs;
class FileCommands;

// Where the paper comes from. The tests put their own in its place, which makes a PDF file.
struct PrinterChoice {
    // The print window of the desktop; false when it was cancelled.
    std::function<bool(QWidget *parent, QPrinter &printer, bool hasSelection)> ask;
    // The default printer; null when there is none.
    std::function<std::unique_ptr<QPrinter>()> usual;
};

// File › Print... and Print Now.
class PrintCommands : public QObject
{
    Q_OBJECT

public:
    struct Parts {
        DocumentTabs *tabs;
        FileCommands *files;
        QWidget *window;
    };
    PrintCommands(const Parts &parts, const PrintSettings &settings);

    // False for a command of another part of the program.
    bool run(Command command);
    const PrintSettings &settings() const { return m_settings; }
    void setSettings(const PrintSettings &settings) { m_settings = settings; }
    void setRegionalFormats(const CRegionalFormats &regionalFormats) { m_regionalFormats = regionalFormats; }
    void setPrinters(PrinterChoice printers) { m_printers = std::move(printers); }

private:
    void printAsked();
    void printNow();
    bool hasText() const;
    std::vector<TextPrinter::Range> selection() const;
    void print(QPrinter &printer, std::vector<TextPrinter::Range> ranges);
    void tell(const QString &text, bool isError) const;

    Parts m_parts;
    PrintSettings m_settings;
    CRegionalFormats m_regionalFormats;
    PrinterChoice m_printers;
    bool m_isPrinting = false;
};

} // namespace chrono_text
