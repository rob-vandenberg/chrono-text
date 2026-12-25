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

#include <QStringList>

class QLabel;
class QLineEdit;
class QPushButton;

// --- Version ------------------------------------------------------------
// existing_theme_dialog.h 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: Initial release

namespace chrono_text {

// An imported theme has the name of one that exists: overwrite that one, or rename the one that comes in.
class ExistingThemeDialog : public CDialogWindow
{
    Q_OBJECT

public:
    // `names`: the files of the themes there are.
    ExistingThemeDialog(const QString &name, QStringList names, QWidget *parent);

    // The file that an imported theme with this name gets, after the question when there is a theme with that name; empty: the user leaves it out.
    static QString fileFor(const QString &name, const QStringList &names, QWidget *parent);

    QLineEdit *field() const { return m_field; }
    QLabel *problem() const { return m_problem; }
    QPushButton *overwriteButton() const { return m_overwrite; }
    QPushButton *renameButton() const { return m_rename; }
    QPushButton *cancelButton() const { return m_cancel; }

private:
    void accept() override;
    void showButtons();
    // Of the theme that has the typed name; empty: it is new.
    QString existing() const;

    QStringList m_names;
    QLineEdit *m_field;
    QLabel *m_problem;
    QPushButton *m_overwrite;
    QPushButton *m_rename;
    QPushButton *m_cancel;
};

} // namespace chrono_text
