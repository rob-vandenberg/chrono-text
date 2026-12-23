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

#include "chrono/dialog/c_save_file_dialog.h"
#include "documents/file_dialogs.h"


class QCheckBox;
class QComboBox;
class QLineEdit;

// --- Version ------------------------------------------------------------
// save_dialog.h 1.2.156

// --- Version history ----------------------------------------------------
// v1.2.156: On CSaveFileDialog
// v0.1.57: Initial release

namespace chrono_text {

// Save As and Save a Copy As: Qt's own dialog with the file types and the tick box "Append extension". While it is on, a name
// without an extension gets the first one of the chosen type when it is saved, before Qt asks about a file that exists.
class SaveDialog : public CSaveFileDialog
{
    Q_OBJECT

public:
    SaveDialog(QWidget *parent, const QString &title, const QString &suggestedPath, bool isCopy, const SaveTypes &types);

    // After it closed, also when it was cancelled.
    SaveChoice choice() const;

protected:
    void accept() override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    QCheckBox *addCheckBox(const QString &text);
    // The user chose a type in the list: another one gives the name its first extension.
    void takeType(int index);
    void takeAppend(bool isOn);
    // Shows a type without a change of the name.
    void showType(int index);

    std::vector<chrono_text::FileType> m_types;  // Qt has another FileType
    int m_type = 0;
    int m_lastLanguage = 0;  // the language type chosen last, for when "Append extension" is switched on again
    bool m_isAppendChanged = false;
    QString m_nameBefore;  // as it was when the user went to the list
    QComboBox *m_list;
    QLineEdit *m_name;
    QCheckBox *m_append;
    QCheckBox *m_openCopy = nullptr;
};

} // namespace chrono_text
