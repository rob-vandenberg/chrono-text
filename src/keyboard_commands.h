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

#include "macros/macros.h"
#include "chrono/regional_formats/c_regional_formats.h"
#include "chrono/sections_window/c_key_pairs.h"
#include "chrono/sections_window/c_section_keys.h"
#include "chrono/sections_window/pages/c_keyboard_shortcuts_section.h"

#include <QHash>
#include <QObject>
#include <QSet>

#include <vector>

class QAction;
class QMenu;
class QMenuBar;
class QSettings;
class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// keyboard_commands.h 2.0.199

// --- Version history ----------------------------------------------------
// v2.0.199: A shortcut with Shift and a sign is kept by its key: Ctrl+Shift+8 (D-014)
// v1.2.162: Comment: the window is called Preferences
// v1.0.139: Localization is called Regional Formats
// v1.0.133: Uses the Chrono C++ library
// v0.2.111: The name of a command with its menu
// v0.2.110: A macro has one key
// v0.2.109: Restore Defaults for all shortcuts at once
// v0.2.108: Takes the changes of the window Edit Macros
// v0.2.106: The macros; says which command was used
// v0.2.105: Reads keys from a text
// v0.2.103: Shortcuts of two keys in a row
// v0.2.97: Says how keys and custom texts are named in settings; its messages have the name of the window
// v0.2.96: The keys of the Settings window work in the window Keyboard Shortcuts too
// v0.1.66: Import and Export
// v0.1.52: Custom texts
// v0.0.37: The UI scaling works in both windows; the menu "?" is named Help
// v0.0.36: The sub-sections, and the commands of the Settings window
// v0.0.31: Initial release

namespace chrono_text {

class CustomTexts;

// Marks a menu item as working: it can have a key. `source` is its untranslated text, unless it has it already.
void markWorking(QAction *action, const QString &source = QString());

// Every working command of Chrono Text with its keys, on the pages of Keyboard Shortcuts: the menus' commands, the
// text area's own commands, those of the Settings menu and the Preferences window, and the others. Takes the user's keys
// from the settings and puts them in use. The commands of the Preferences window work only there and in the windows like it, those of the UI scaling
// there and in the main window, and all others only in the main window. No two that work in the same window share a key.
class KeyboardCommands : public QObject, public CShortcutProgram
{
    Q_OBJECT

public:
    // The macros, whose keys stand on no page, and the command of the menu Macro that no menu has.
    struct MacroActions {
        Macros *macros = nullptr;
        QAction *startOrStop = nullptr;
    };
    // The custom texts are commands too, in the sub-section Custom.
    KeyboardCommands(QMenuBar *menuBar, const QList<QAction *> &scaleActions, CustomTexts *texts, const MacroActions &macros, QSettings *settings);

    QList<Action> actions() const override;
    QList<QKeySequence> keys(const QString &id) const override;
    QList<QKeySequence> defaultKeys(const QString &id) const override;
    void setKeys(const Keys &keys) override;
    void saveKeys() override;
    void write(QSettings &settings) const override;
    void load(const QSettings &settings) override;
    // Keys that type text, and Alt with the letter of a menu in the menu bar; for a command that works in the Settings
    // window the keys that window needs.
    bool isReserved(const QString &id, const QKeySequence &key) const override;
    QString messageTitle() const override;
    QString fullName(const Action &action) const override;
    // How write() and load() name the keys of a command, and write the keys themselves.
    static QString settingsKey(const QString &id);
    // Between two keys of a pair stands a comma, between two shortcuts a space.
    static QString keysText(const QList<QKeySequence> &keys);
    static QList<QKeySequence> keysIn(const QString &text);
    // The command of a custom text, and whether a command is one.
    static QString customTextCommand(const QString &textId);
    static bool isCustomText(const QString &id);
    static QString macroCommand(const QString &macroId);
    static bool isMacro(const QString &id);
    // A kept key with Shift and a sign by its key on the keyboard in use: Ctrl+Shift+*, which never ran, is Ctrl+Shift+8. A default of the
    // command stays as it is.
    QKeySequence corrected(const QString &id, const QKeySequence &key) const;
    bool mayShareKey(const QString &a, const QString &b) const override;

    OwnSubSection ownSubSection() const override;
    bool editOwn(QWidget *parent, const QString &id) override;
    void removeOwn(const QString &id) override;
    QVariant ownActions() const override;
    void setOwnActions(const QVariant &actions) override;
    QVariant defaultOwnActions() const override;
    bool hasDefaultOwnActions() const override;
    bool hasOwnKeys(const QString &id) const override;
    bool hasOneKey(const QString &id) const override { return isMacro(id); }

    // How the window of a custom text writes its examples.
    void setRegionalFormats(const CRegionalFormats &regionalFormats) { m_regionalFormats = regionalFormats; }

    // What the Preferences window works with.
    CSectionKeys::Keys settingsWindowKeys() const;
    // The keys of the UI scaling that work there too; not one the user gave before that the window needs itself.
    struct ScaleKeys {
        QList<QKeySequence> larger;
        QList<QKeySequence> smaller;
        QList<QKeySequence> standard;
    };
    ScaleKeys settingsWindowScaleKeys() const;
    // Does what a key of the UI scaling does in the main window; -1: smaller, 1: larger, 0: back to 100%.
    void stepScale(int direction) const;
    // Waits in the main window for the second key of a pair.
    CKeyPairs *pairs() const { return m_pairs; }
    // Whether a command of the main window has the key, also as the first of two.
    bool isUsedInMainWindow(const QKeySequence &key) const;

    const CustomTexts *customTexts() const { return m_texts; }
    Macros *macros() const { return m_macros; }
    // Puts a new macro in use with these keys, of which another command may have lost one, and keeps them. Nothing else is kept with it: what is
    // changed in the window Keyboard Shortcuts waits there for its own buttons.
    void addMacro(const Macro &macro, const Keys &keys);
    // Puts these macros and keys in use, and keeps them; a macro that isn't among them is gone. Keyboard Shortcuts is closed then.
    void changeMacros(const QList<Macro> &macros, const Keys &keys);
    // Runs a command as its menu item or its key does; nothing when it is gray or not there.
    void run(const QString &id, ScintillaEditBase *textArea);
    QAction *action(const QString &id) const;

signals:
    // Other keys are in use.
    void keysChanged();
    // A command of a menu, a custom text or a macro has done its work.
    void used(const QString &id);

private:
    struct Entry {
        QString id;
        QAction *action = nullptr;    // a menu item or a key of the UI scaling
        int message = 0;              // else a command of the text area
        const char *name = nullptr;   // of a command of the text area or the Preferences window
        bool isInMainWindow = true;       // where it works
        bool isInSettingsWindow = false;
        int place = 0;                // the sub-section it stands in
        QList<QMenu *> menus;         // the menus it lies in, from the menu bar
        QList<QKeySequence> defaults;
        QList<QKeySequence> keys;
    };
    struct Unbuilt {
        QAction *action;
        QList<QKeySequence> defaults;
    };

    void collect(QMenu *menu, QList<QMenu *> menus, const QString &path);
    void add(Entry entry);
    void takeTexts();
    void takeMacros();
    CShortcutProgram::Keys allKeys() const;
    void addTexts();
    void addMacros();
    void tellUsed();
    void sortEntries();
    bool isReserved(const Entry &entry, const QKeySequence &key) const;
    void takeKeys(const QSettings &settings);
    void readAgain();
    void apply();
    const Entry *find(const QString &id) const;

    QMenuBar *m_menuBar;
    CustomTexts *m_texts;
    Macros *m_macros;
    QList<Macro> m_keptMacros;  // as the settings have them: an import counts at Apply or OK
    QSettings *m_settings;
    CRegionalFormats m_regionalFormats;
    CKeyPairs *m_pairs;
    bool m_areKeysChosen = false;  // since the start
    std::vector<Entry> m_entries;
    QHash<QString, std::size_t> m_byId;
    std::vector<Unbuilt> m_unbuilt;  // greyed items, whose key is only shown
};

} // namespace chrono_text
