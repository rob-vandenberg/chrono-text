// SPDX-License-Identifier: AGPL-3.0-only
//
// CKeyboardShortcutsSection, the Keyboard shortcuts section of the Settings window of every Chrono program.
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

#include "shared/sections_window/c_settings_section.h"

#include <QHash>
#include <QKeySequence>
#include <QList>
#include <QString>
#include <QStringList>

#include <vector>

class CSettingsWindow;
class QPushButton;

// --- Version ------------------------------------------------------------
// c_keyboard_shortcuts_section.h 0.0.36

// --- Version history ----------------------------------------------------
// v0.0.36: Sub-sections; a reserved key is asked for its action
// v0.0.31: Initial release

// What a program hands to its Keyboard shortcuts section: its actions and their keys.
class CShortcutProgram
{
public:
    struct Action {
        QString id;     // never shown, never translated
        QString group;  // the heading it stands under; actions of one group stand together
        QString name;
        QString subSection = {};  // the sub-section it stands in; empty in a program with one list
    };
    using Keys = QHash<QString, QList<QKeySequence>>;  // the keys of an action, by its id

    virtual ~CShortcutProgram() = default;

    // Every action that can have a key, in the order of the list; those of one sub-section stand together.
    virtual QList<Action> actions() const = 0;
    virtual QList<QKeySequence> keys(const QString &id) const = 0;
    virtual QList<QKeySequence> defaultKeys(const QString &id) const = 0;
    // Puts these keys in use at once; actions not named keep theirs.
    virtual void setKeys(const Keys &keys) = 0;
    // Keeps the keys in use for the next start.
    virtual void saveKeys() = 0;
    // Whether the action cannot have the key, because something else needs it.
    virtual bool isReserved(const QString &, const QKeySequence &) const { return false; }
    // Whether two keys are one and the same on the keyboard, although written differently.
    virtual bool isSameKey(const QKeySequence &a, const QKeySequence &b) const { return a == b; }
    // Whether the context always makes clear which of the two actions a shared key runs.
    virtual bool mayShareKey(const QString &, const QString &) const { return false; }
};

// The Keyboard shortcuts section (application-requirements.md, section 19): every action with its keys, a button to
// remove each key and a button to add one. No key ever becomes ambiguous. It shows one list, or one of the sub-sections
// the program divides its actions over.
class CKeyboardShortcutsSection : public CSettingsSection
{
    Q_OBJECT

public:
    // Adds the section to the window, with the sub-sections of the program under it when it has them.
    static void addTo(CSettingsWindow &window, CShortcutProgram &program);

    // Every action in one list.
    explicit CKeyboardShortcutsSection(CShortcutProgram &program, QWidget *parent = nullptr);
    // A sub-section with these actions, which takes its name from them; without any, the section above the sub-sections.
    CKeyboardShortcutsSection(CShortcutProgram &program, const QStringList &ids, QWidget *parent = nullptr);

    QString title() const override;
    bool hasChanges() const override;
    void save() override;
    void revert() override;
    // Asks first for each default key that an action of another sub-section has now; Cancel leaves it there.
    void restoreDefaults() override;

    // The texts of an action's keys on the page; empty when the page shows "no key".
    QStringList shownKeys(const QString &id) const;
    QPushButton *addButton(const QString &id) const;
    QPushButton *removeButton(const QString &id, int index) const;

    // Gives the action the key as if the user had pressed it: with the question or message it needs.
    void assign(const QString &id, const QKeySequence &key);

signals:
    // The keys in use changed, perhaps also those of another sub-section.
    void keysChanged();

protected:
    void changeEvent(QEvent *event) override;

private:
    class Row;

    CKeyboardShortcutsSection(CShortcutProgram &program, const QStringList &ids, bool isWhole, QWidget *parent);

    // Its own actions, as the program names them now.
    QList<CShortcutProgram::Action> ownActions() const;
    CShortcutProgram::Keys inUse() const;
    // Takes the key out of `changes`, or out of use there, for every other action it would be ambiguous with, each after
    // a question; false when the user keeps it.
    bool takeFromOthers(const CShortcutProgram::Action &action, const QKeySequence &key, CShortcutProgram::Keys &changes);
    void use(const CShortcutProgram::Keys &keys);
    void remove(const QString &id, int index);
    void askKey(const QString &id);
    void showNames();
    void showKeys();
    void fitKeys();
    Row *row(const QString &id) const;

    CShortcutProgram &m_program;
    QStringList m_ids;
    bool m_isWhole;  // one list with every action
    QList<CShortcutProgram::Action> m_actions;
    CShortcutProgram::Keys m_saved;
    std::vector<Row *> m_rows;  // one for each action
};
