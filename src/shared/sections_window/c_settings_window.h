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

#include "shared/sections_window/c_sections_window.h"

#include <vector>

class QDialogButtonBox;
class QPushButton;

// --- Version ------------------------------------------------------------
// c_settings_window.h 0.0.28

// --- Version history ----------------------------------------------------
// v0.0.28: Initial release

namespace chrono_text {

class CSettingsSection;

// The Settings window (application-requirements.md, sections 2.2, 3 and 5): sections added by the program, General
// first, and the buttons Restore Defaults, OK, Apply and Cancel with their rules. Every change takes effect at once;
// OK and Apply save, Cancel puts back what was not saved, after asking when there is something.
class CSettingsWindow : public CSectionsWindow
{
    Q_OBJECT

public:
    // `programName` goes into the title, "<program> - Settings"; `settings` keeps the window's size and place.
    CSettingsWindow(const QString &programName, QSettings *settings, QSize firstSize, QWidget *parent = nullptr);

    int addSection(CSettingsSection *section, int parentSection = -1);
    CSettingsSection *section(int index) const;
    bool hasChanges() const;

    // The buttons, by what they do.
    QPushButton *restoreDefaultsButton() const;
    QPushButton *okButton() const;
    QPushButton *applyButton() const;
    QPushButton *cancelButton() const;

    void apply();
    void restoreDefaults();

protected:
    void closeEvent(QCloseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void changeEvent(QEvent *event) override;
    void showEvent(QShowEvent *event) override;

private:
    void showTexts();
    void showApply();
    void fitSmallestSize();

    QString m_programName;
    std::vector<CSettingsSection *> m_sections;
    QPushButton *m_restoreDefaults;
    QDialogButtonBox *m_buttons;
    QPushButton *m_ok;
    QPushButton *m_apply;
    QPushButton *m_cancel;
};

} // namespace chrono_text
