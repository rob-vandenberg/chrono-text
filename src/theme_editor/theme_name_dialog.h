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

#include "fixed_dialog.h"

class QLabel;
class QLineEdit;
class QPushButton;

// --- Version ------------------------------------------------------------
// theme_name_dialog.h 0.1.61

// --- Version history ----------------------------------------------------
// v0.1.61: Initial release

namespace chrono_text {

// Asks for the name of a new theme. A name that can't be used gets a sentence that says why, and the window stays.
class ThemeNameDialog : public FixedDialog
{
    Q_OBJECT

public:
    // `button`: the word on the button that takes the name; `proposed`: the name to start with.
    ThemeNameDialog(const QString &title, const QString &button, const QString &proposed, QWidget *parent);

    QString name() const;
    QLineEdit *field() const { return m_field; }
    QLabel *problem() const { return m_problem; }
    QPushButton *okButton() const { return m_ok; }

private:
    void accept() override;
    void showProblem();

    QLineEdit *m_field;
    QLabel *m_problem;
    QPushButton *m_ok;
};

} // namespace chrono_text
