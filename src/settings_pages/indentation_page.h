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

#include "documents/editing_rules.h"
#include "settings_pages/settings_page.h"

class QListWidget;
class QSettings;


// --- Version ------------------------------------------------------------
// indentation_page.h 0.2.77

// --- Version history ----------------------------------------------------
// v0.2.77: Several selections, automatic indent, and selecting between two characters
// v0.1.66: Import and Export
// v0.1.43: Initial release

namespace chrono_text {

class TextEditing;

// Editing › Indentation: the general indentation, and a list of the languages, each with the general values or its own.
class IndentationPage : public SettingsPage
{
    Q_OBJECT

public:
    // The controls of one indentation.
    struct Controls {
        QButtonGroup *kind;  // 0 a tab, 1 spaces
        QSpinBox *size;
        QCheckBox *backspace;
    };

    IndentationPage(TextEditing &editing, QSettings &settings);

    bool hasChanges() const override;
    void save() override;
    void revert() override;
    void restoreDefaults() override;
    void write(QSettings &settings) const override;
    void load(const QSettings &settings) override;

    QButtonGroup *automaticChoice() const { return m_automatic; }
    const Controls &general() const { return m_general; }
    QListWidget *languageList() const { return m_languages; }
    QCheckBox *generalValuesBox() const { return m_usesGeneral; }
    const Controls &ofLanguage() const { return m_ofLanguage; }

protected:
    void changeEvent(QEvent *event) override;

private:
    Controls addControls(QBoxLayout *group, Place place);
    static void show(const Controls &controls, const Indent &indent);
    static Indent shownBy(const Controls &controls);
    QString chosenLanguage() const;
    void use(const Indentation &indentation);
    void take();  // what the controls show
    void showLanguage();  // the values of the chosen language
    void nameLanguages();  // and, behind those with their own values, what these are

    TextEditing &m_editing;
    QSettings &m_settings;
    Indentation m_saved;
    QButtonGroup *m_automatic;
    Controls m_general{};
    QListWidget *m_languages;
    QCheckBox *m_usesGeneral;
    Controls m_ofLanguage{};
    bool m_isShowing = false;  // the controls are being filled
};

} // namespace chrono_text
