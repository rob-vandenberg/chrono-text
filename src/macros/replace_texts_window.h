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
#include "search/search_step.h"

class QLineEdit;
class QPushButton;

// --- Version ------------------------------------------------------------
// replace_texts_window.h 1.2.156

// --- Version history ----------------------------------------------------
// v1.2.156: On the shared CDialogWindow
// v1.0.133: Uses the Chrono C++ library
// v0.2.109: Initial release

namespace chrono_text {

class ResultLine;

// The two texts of a step that replaces. Nothing else of the step changes.
class ReplaceTextsWindow : public CDialogWindow
{
    Q_OBJECT

public:
    explicit ReplaceTextsWindow(const SearchStep &step, QWidget *parent = nullptr);

    // With the texts as they are now.
    SearchStep step() const;

private:
    void check();

    SearchStep m_step;
    QLineEdit *m_text;
    QLineEdit *m_replacement;
    ResultLine *m_problem;
    QPushButton *m_ok;
};

} // namespace chrono_text
