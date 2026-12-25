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

class QLabel;
class QRadioButton;
class QVBoxLayout;
class QLineEdit;
class QPushButton;

// --- Version ------------------------------------------------------------
// theme_name_dialog.h 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: High-contrast light and dark, borders in themes
// v1.2.156: On the shared CDialogWindow
// v1.2.155: A new theme with every box off, or a copy, for dark or light mode
// v1.0.133: Uses the Chrono C++ library
// v0.1.64: A sentence below the name
// v0.1.62: Also for another name of a theme
// v0.1.61: Initial release

namespace chrono_text {

// Asks for the name of a theme, and for a new one also what it starts with. A name that can't be used gets a sentence that says why, and the window stays.
class ThemeNameDialog : public CDialogWindow
{
    Q_OBJECT

public:
    // `button`: the word on the button that takes the name; `proposed`: the name to start with; `renamed`: the file of the theme that gets
    // the name, which may keep its own.
    ThemeNameDialog(const QString &title, const QString &button, const QString &proposed, QWidget *parent, const QString &renamed = {});

    // For a new theme: asks whether it is an empty one or a copy of `copied`, the shown name of a theme, and for an empty one whether it is for dark
    // mode. A copy keeps the mode of its original.
    void askForStart(const QString &copied, bool isDark);
    bool isCopy() const;
    bool isDark() const;
    QRadioButton *newChoice() const { return m_new; }
    QRadioButton *copyChoice() const { return m_copy; }
    QRadioButton *darkChoice() const { return m_dark; }
    QRadioButton *lightChoice() const { return m_light; }


    // Why a theme can't have this name; empty when it can.
    static QString sentenceFor(const QString &name, const QString &renamed);

    QString name() const;
    QLineEdit *field() const { return m_field; }
    QLabel *problem() const { return m_problem; }
    QPushButton *okButton() const { return m_ok; }

private:
    void accept() override;
    void showProblem();

    QString m_renamed;
    QLabel *m_label;
    QLineEdit *m_field;
    QLabel *m_problem;
    QPushButton *m_ok;
    QPushButton *m_cancel;
    QVBoxLayout *m_start;  // empty, except for a new theme
    QRadioButton *m_new = nullptr;
    QRadioButton *m_copy = nullptr;
    QRadioButton *m_dark = nullptr;
    QRadioButton *m_light = nullptr;
};

} // namespace chrono_text
