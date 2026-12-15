// SPDX-License-Identifier: AGPL-3.0-only
//
// CSettingsButtons, the buttons OK, Apply and Cancel of the windows with settings of every Chrono program.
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

#include <QDialogButtonBox>

// --- Version ------------------------------------------------------------
// c_settings_buttons.h 0.1.63

// --- Version history ----------------------------------------------------
// v0.1.63: Initial release, taken out of c_settings_window

// OK, Apply and Cancel at the bottom right of a window with settings, with their icons. Enter never presses one of them. What they do is for
// the window: OK keeps the changes and closes, Apply keeps them, Cancel closes.
class CSettingsButtons : public QDialogButtonBox
{
    Q_OBJECT

public:
    explicit CSettingsButtons(QWidget *parent = nullptr);

    QPushButton *okButton() const { return m_ok; }
    QPushButton *applyButton() const { return m_apply; }
    QPushButton *cancelButton() const { return m_cancel; }

protected:
    bool event(QEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    void showTexts();
    void showIcons();

    QPushButton *m_ok;
    QPushButton *m_apply;
    QPushButton *m_cancel;
};
