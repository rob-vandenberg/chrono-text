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
#include "chrono/regional_formats/c_regional_formats.h"

class QLabel;
class QLineEdit;
class QPushButton;
class QRadioButton;
class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// go_to_window.h 1.2.156

// --- Version history ----------------------------------------------------
// v1.2.156: On the shared CDialogWindow
// v1.0.139: Localization is called Regional Formats
// v1.0.133: Uses the Chrono C++ library
// v0.2.69: Initial release

namespace chrono_text {

// Search › Go to...: asks for a line or a position, counted as in the status bar, and puts the caret there.
class GoToWindow : public CDialogWindow
{
    Q_OBJECT

public:
    GoToWindow(ScintillaEditBase *area, const CRegionalFormats &regionalFormats, QWidget *parent);

private:
    void accept() override;
    void showPlace();
    qint64 here() const;
    qint64 last() const;

    ScintillaEditBase *m_area;
    CRegionalFormats m_regionalFormats;
    QRadioButton *m_line;
    QRadioButton *m_offset;
    QLabel *m_here;
    QLineEdit *m_wanted;
    QLabel *m_last;
    QPushButton *m_go;
};

} // namespace chrono_text
