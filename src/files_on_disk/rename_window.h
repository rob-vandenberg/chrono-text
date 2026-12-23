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

#include <QString>

#include <functional>

class QLabel;
class QLineEdit;
class QPushButton;

// --- Version ------------------------------------------------------------
// rename_window.h 1.2.156

// --- Version history ----------------------------------------------------
// v1.2.156: On the shared CDialogWindow
// v1.0.133: Uses the Chrono C++ library
// v0.2.89: Initial release

namespace chrono_text {

// File › Rename...: asks for a name. A name that can't be is told under the field, and can't be chosen.
class RenameWindow : public CDialogWindow
{
    Q_OBJECT

public:
    // `selected`: how many signs of the name are selected at first. `problemWith`: why a name can't be; empty when it can. `rename`: gives
    // the name; what went wrong, or empty.
    using Check = std::function<QString(const QString &name)>;
    RenameWindow(const QString &name, int selected, Check problemWith, Check rename, QWidget *parent);

    QLineEdit *field() const { return m_field; }
    QLabel *problem() const { return m_problem; }
    QPushButton *okButton() const { return m_ok; }

private:
    void accept() override;
    void check();

    QString m_before;
    Check m_problemWith;
    Check m_rename;
    QLineEdit *m_field;
    QLabel *m_problem;
    QPushButton *m_ok;
};

} // namespace chrono_text
