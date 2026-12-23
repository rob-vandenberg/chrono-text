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
#include "search/search_options.h"

class QCheckBox;
class QLineEdit;
class QPushButton;

// --- Version ------------------------------------------------------------
// search_in_results_window.h 1.2.156

// --- Version history ----------------------------------------------------
// v1.2.156: On the shared CDialogWindow
// v1.0.133: Uses the Chrono C++ library
// v0.2.72: Initial release

namespace chrono_text {

// "Find in these search results...": asks for the text that the result lines must hold.
class SearchInResultsWindow : public CDialogWindow
{
    Q_OBJECT

public:
    explicit SearchInResultsWindow(QWidget *parent);

signals:
    void asked(const chrono_text::SearchOptions &options);

private:
    void accept() override;

    QLineEdit *m_text;
    QCheckBox *m_wholeWord;
    QCheckBox *m_matchCase;
    QPushButton *m_find;
};

} // namespace chrono_text
