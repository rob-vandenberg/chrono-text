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

#include "language_editor/language_boxes.h"

#include <QWidget>

// --- Version ------------------------------------------------------------
// language_editor.h 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Initial release

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QSettings;
class QSlider;
class QVBoxLayout;
namespace chrono_text {

class LanguageTabs;
class TextStyler;
class UserLanguageCommands;

// The contents of the window "User Defined Language": the list of the user's languages with its buttons, and the four tabs with the rules of the one that is
// chosen. A change counts at once in every text; the file is written when another language is chosen and when the window closes.
class LanguageEditor : public QWidget
{
    Q_OBJECT

public:
    LanguageEditor(UserLanguageCommands &commands, const TextStyler &styler, QSettings &settings, QWidget *parent = nullptr);

    // The key of the language that is chosen.
    const QString &language() const { return m_key; }
    void choose(const QString &key);
    // Writes the file of the chosen language when it has changes, and says so when that fails.
    bool save();

    // In the main window: the button says Undock, and a window of its own is no longer there to be see-through.
    void setDocked(bool isDocked);
    // Of 255: how much of the window is there.
    int opacity() const;

    QComboBox *languageList() const { return m_list; }
    LanguageTabs *tabs() const { return m_tabs; }
    QLineEdit *extensions() const { return m_extensions; }
    QCheckBox *ignoreCaseBox() const { return m_ignoresCase; }
    QCheckBox *transparencyBox() const { return m_transparency; }
    QSlider *opacitySlider() const { return m_opacity; }
    QPushButton *createButton() const { return m_create; }
    QPushButton *saveAsButton() const { return m_saveAs; }
    QPushButton *renameButton() const { return m_rename; }
    QPushButton *removeButton() const { return m_remove; }
    QPushButton *importButton() const { return m_import; }
    QPushButton *exportButton() const { return m_export; }
    QPushButton *dockButton() const { return m_dock; }

signals:
    void importAsked();
    void dockAsked();
    void opacityChanged();

private:
    void addHead(QVBoxLayout *rows);
    void showTexts();
    void showList();
    void showLanguage();
    void change(const LanguageChange &change);
    void create();
    void saveAs();
    // A new language with a name that the user gives, with everything of this one.
    void copy(const QString &key, const QString &title);
    void rename();
    void remove();
    void exportLanguage();
    void openStyler(int part, const QString &name);

    UserLanguageCommands &m_commands;
    const TextStyler &m_styler;
    QSettings &m_settings;
    QString m_key;
    bool m_isDocked = false;
    bool m_isChanging = false;  // from its own fields, which show it already
    QLabel *m_listLabel;
    QComboBox *m_list;
    QPushButton *m_create;
    QPushButton *m_saveAs;
    QPushButton *m_rename;
    QPushButton *m_remove;
    QPushButton *m_import;
    QPushButton *m_export;
    QPushButton *m_dock;
    QCheckBox *m_ignoresCase;
    QLabel *m_extensionsLabel;
    QLineEdit *m_extensions;
    QCheckBox *m_transparency;
    QSlider *m_opacity;
    LanguageTabs *m_tabs;
};

} // namespace chrono_text
