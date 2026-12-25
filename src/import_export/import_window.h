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

#include "chrono/dialog/c_dialog_window.h"
#include "chrono_library.h"
#include "import_export/imported_file.h"

#include <functional>
#include <utility>
#include <vector>

class QLabel;
class QPushButton;

// --- Version ------------------------------------------------------------
// import_window.h 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: VS Code themes can be imported and exported; a theme whose name exists is overwritten or renamed
// v1.2.156: On the shared CDialogWindow
// v1.0.133: Uses the Chrono C++ library
// v0.2.97: Initial release

namespace chrono_text {

class ColorTicks;
class PartTick;

// The window Import: a tick box for every part of the files that were chosen, and why something can't be imported. Of two files with the same part
// only one can be ticked, and that is the newest at first.
class ImportWindow : public CDialogWindow
{
    Q_OBJECT

public:
    ImportWindow(std::vector<ImportedFile> files, QWidget *parent = nullptr);

    // Imports the parts that are ticked; false when the user wants to go on as it was, and then the window stays.
    using Importer = std::function<bool(const std::vector<const ImportedPart *> &parts)>;
    void setImporter(Importer importer) { m_importer = std::move(importer); }
    // What is taken of the themes that can have both; null when nothing can be imported.
    ColorTicks *colorTicks() const { return m_colors; }

    const std::vector<PartTick *> &ticks() const { return m_ticks; }
    // What can't be imported; null when all can.
    QLabel *problems() const { return m_problems; }
    QPushButton *importButton() const { return m_import; }
    QPushButton *cancelButton() const { return m_cancel; }

private:
    void accept() override;
    void tickNewest();
    void untickOthers(std::size_t part);
    void showImport();

    std::vector<ImportedFile> m_files;
    std::vector<const ImportedPart *> m_parts;
    std::vector<PartTick *> m_ticks;  // one for each part
    Importer m_importer;
    ColorTicks *m_colors = nullptr;
    QLabel *m_problems = nullptr;
    QPushButton *m_import;
    QPushButton *m_cancel;
};

} // namespace chrono_text
