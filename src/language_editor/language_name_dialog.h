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

// --- Version ------------------------------------------------------------
// language_name_dialog.h 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Initial release

class QLabel;
class QLineEdit;

namespace chrono_text {

// Asks for the name of a language of the user. A name that another one has gets a sentence that says so, and the window stays; an empty one changes nothing.
class LanguageNameDialog : public CDialogWindow
{
    Q_OBJECT

public:
    // `kept`: the name that the language has, which it may keep.
    LanguageNameDialog(const QString &title, const QString &kept, QWidget *parent);

    // Empty when the user gave none.
    static QString ask(const QString &title, const QString &kept, QWidget *parent);

    QString name() const;
    QLineEdit *field() const { return m_field; }
    QLabel *problem() const { return m_problem; }

private:
    void accept() override;

    QString m_kept;
    QLineEdit *m_field;
    QLabel *m_problem;
};

} // namespace chrono_text
