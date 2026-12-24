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

#include "documents/language_settings.h"
#include "settings_pages/language_list.h"
#include "settings_pages/settings_page.h"

class MainWindow;
class QCheckBox;
class QListWidget;
class QPushButton;
class QSettings;

// --- Version ------------------------------------------------------------
// languages_page.h 1.2.171

// --- Version history ----------------------------------------------------
// v1.2.171: The section is called Programming Languages
// v0.1.66: Import and Export
// v0.1.63: The user's own keywords and extensions of the chosen language
// v0.1.57: The list fills the page
// v0.1.56: Initial release

namespace chrono_text {

class LanguageFields;

// Programming Languages: what the Language menu shows, the user's own keywords and extensions, and the backslash in SQL.
class LanguagesPage : public SettingsPage
{
    Q_OBJECT

public:
    LanguagesPage(MainWindow &window, QSettings &settings);

    bool hasChanges() const override;
    void save() override;
    void revert() override;
    void restoreDefaults() override;
    void write(QSettings &settings) const override;
    void load(const QSettings &settings) override;
    QString restoreDefaultsText() const override;

    LanguageList *languageList() const { return m_list; }
    LanguageFields *fields() const { return m_fields; }
    QPushButton *allButton() const { return m_all; }
    QPushButton *noneButton() const { return m_none; }
    QCheckBox *compactBox() const { return m_compact; }
    QCheckBox *backslashBox() const { return m_backslash; }

protected:
    void changeEvent(QEvent *event) override;

private:
    void use(const LanguageSettings &languages);
    void take();  // what the controls show
    void tickAll(bool isOn);

    MainWindow &m_window;
    QSettings &m_settings;
    LanguageSettings m_saved;
    LanguageList *m_list;
    LanguageFields *m_fields;
    QPushButton *m_all;
    QPushButton *m_none;
    QCheckBox *m_compact;
    QCheckBox *m_backslash;
    bool m_isShowing = false;  // the controls are being filled
};

} // namespace chrono_text
