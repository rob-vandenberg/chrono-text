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

#include "chrono/dialog/c_dialog_box.h"
#include "chrono_library.h"

class QPlainTextEdit;

// --- Version ------------------------------------------------------------
// summary_window.h 1.2.156

// --- Version history ----------------------------------------------------
// v1.2.156: The shared CDialogBox
// v1.0.133: Uses the Chrono C++ library
// v0.2.81: Initial release

namespace chrono_text {

// View › Summary...: the numbers of the text, which can be selected and copied.
class SummaryWindow : public CDialogBox
{
    Q_OBJECT

public:
    SummaryWindow(const QString &text, QWidget *parent);

    QPlainTextEdit *field() const { return m_field; }

private:
    QPlainTextEdit *m_field;
};

} // namespace chrono_text
