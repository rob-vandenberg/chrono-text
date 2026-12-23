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

#include <functional>
#include <optional>

class QCheckBox;
class QLineEdit;
class QRadioButton;
class ScintillaEditBase;

class QSettings;

// --- Version ------------------------------------------------------------
// character_range_window.h 1.2.156

// --- Version history ----------------------------------------------------
// v1.2.156: On the shared CDialogWindow
// v1.0.133: Uses the Chrono C++ library
// v0.2.69: Initial release

namespace chrono_text {

class ResultLine;
struct CharacterRange;

// Search › Find characters in range...: finds the next character with a number in the chosen range. It stays open beside
// the text and works in the text area `target` gives at that moment.
class CharacterRangeWindow : public CDialogWindow
{
    Q_OBJECT

public:
    CharacterRangeWindow(std::function<ScintillaEditBase *()> target, QSettings *settings, QWidget *parent);

    void find();
    ResultLine *result() const { return m_result; }

private:
    void accept() override;
    // Nothing when the numbers are wrong.
    std::optional<CharacterRange> range() const;

    std::function<ScintillaEditBase *()> m_target;
    QRadioButton *m_nonAscii;
    QRadioButton *m_ascii;
    QRadioButton *m_custom;
    QLineEdit *m_first;
    QLineEdit *m_last;
    QRadioButton *m_up;
    QRadioButton *m_down;
    QCheckBox *m_wrap;
    ResultLine *m_result;
};

} // namespace chrono_text
