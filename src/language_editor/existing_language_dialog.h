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

#include <QStringList>

// --- Version ------------------------------------------------------------
// existing_language_dialog.h 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Initial release

class QLineEdit;
class QPushButton;

namespace chrono_text {

// An imported language has the name of one that exists: overwrite that one, or rename the one that comes in.
class ExistingLanguageDialog : public CDialogWindow
{
    Q_OBJECT

public:
    ExistingLanguageDialog(const QString &name, QStringList names, QWidget *parent);

    // The name that an imported language gets, after the question when there is one with that name; empty: the user leaves it out.
    static QString nameFor(const QString &name, const QStringList &names, QWidget *parent);

    QLineEdit *field() const { return m_field; }
    QPushButton *overwriteButton() const { return m_overwrite; }
    QPushButton *renameButton() const { return m_rename; }
    QPushButton *cancelButton() const { return m_cancel; }

private:
    QString name() const;
    void showButtons();

    QStringList m_names;
    QLineEdit *m_field;
    QPushButton *m_overwrite;
    QPushButton *m_rename;
    QPushButton *m_cancel;
};

} // namespace chrono_text
