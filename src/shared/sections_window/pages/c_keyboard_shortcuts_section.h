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
#include "shared/sections_window/pages/c_key_question.h"

#include <QHash>
#include <QKeySequence>
#include <QList>
#include <QString>
#include <QStringList>
#include <QVariant>

#include <vector>

class CSettingsWindow;
class QPushButton;

// --- Version ------------------------------------------------------------
// c_keyboard_shortcuts_section.h 0.2.111

// --- Version history ----------------------------------------------------
// v0.2.111: One question for a key that is in use; the name of an action in it
// v0.2.110: An action can have one key only
// v0.2.109: Restore Defaults restores the shortcuts of all pages
// v0.2.106: Actions without a page
// v0.2.103: Shortcuts of two keys in a row: what is in the way of a key
// v0.2.97: A program names the messages as its window
// v0.2.96: Its pages can stand in a window of their own
// v0.1.66: Import and Export
// v0.1.53: Other words by which the search finds the own sub-section
// v0.1.52: A sub-section whose rows the user makes himself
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
        bool isHidden = false;    // on no page, but its key is in use: another action that gets it, asks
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
    // Whether the action cannot have the key, because something else needs it. Of two keys in a row the first is looked at.
    virtual bool isReserved(const QString &, const QKeySequence &) const { return false; }
    // Whether two keys are one and the same on the keyboard, although written differently.
    virtual bool isSameKey(const QKeySequence &a, const QKeySequence &b) const { return a == b; }
    // Whether only one of the two can be in use: they are the same, or the one is the first key of the other.
    bool isInTheWay(const QKeySequence &a, const QKeySequence &b) const;
    // Whether the context always makes clear which of the two actions a shared key runs.
    virtual bool mayShareKey(const QString &, const QString &) const { return false; }

    // A sub-section whose actions the user makes himself: each has a button to change and one to delete it, and a button
    // under them adds one. It is shown without actions too. Its texts are in the language in use.
    struct OwnSubSection {
        QString name;  // as the actions give it; empty in a program without one
        QString add;
        QString change;  // the help texts of the buttons of an action
        QString remove;
        QStringList otherNames;  // the search finds the page by these too
    };
    virtual OwnSubSection ownSubSection() const { return {}; }
    // Lets the user change the action, or make one when `id` is empty, and puts it in use; false when nothing changed.
    virtual bool editOwn(QWidget *, const QString &) { return false; }
    virtual void removeOwn(const QString &) {}
    // Everything about these actions but their keys, to put it back later; saveKeys() keeps it too.
    virtual QVariant ownActions() const { return {}; }
    virtual void setOwnActions(const QVariant &) {}
    virtual QVariant defaultOwnActions() const { return {}; }
    virtual bool hasDefaultOwnActions() const { return ownActions() == defaultOwnActions(); }
    // Whether the keys of the action are the user's own, so that there is no default for them.
    virtual bool hasOwnKeys(const QString &) const { return false; }
    // Whether the action has one key at most: a new one takes the place of the one it has.
    virtual bool hasOneKey(const QString &) const { return false; }

    // The keys of every action, and the actions the user made, in other settings than those of the program, for Export and Import. load() puts
    // them in use at once; what isn't there is the default.
    virtual void write(QSettings &) const {}
    // Above its messages, in the language in use: the name of the window with the shortcuts. Empty in a program with the section of that name.
    virtual QString messageTitle() const { return {}; }
    // The name of the action where it stands alone, such as in a question.
    virtual QString fullName(const Action &action) const { return action.name; }
    virtual void load(const QSettings &) {}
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
    // The same without the section above them, for a window of their own.
    static void addPagesTo(CSettingsWindow &window, CShortcutProgram &program) { addPages(window, program, false); }

    // Every action in one list.
    explicit CKeyboardShortcutsSection(CShortcutProgram &program, QWidget *parent = nullptr);
    // A sub-section with these actions, which takes its name from them; without any, the section above the sub-sections.
    CKeyboardShortcutsSection(CShortcutProgram &program, const QStringList &ids, QWidget *parent = nullptr);

    QString title() const override;
    // Names the page, whatever the language; a later version with other actions still knows it.
    QString pageId() const;
    bool isPage(const QString &id) const;
    bool hasChanges() const override;
    void save() override;
    void revert() override;
    void write(QSettings &settings) const override { m_program.write(settings); }
    void load(const QSettings &settings) override;
    // Of every page. An action with keys of the user's own keeps them, except one that a default needs.
    void restoreDefaults() override;
    bool canRestoreDefaults() const override;
    QString restoreDefaultsTitle() const override;
    QString restoreDefaultsText() const override;

    // The texts of an action's keys on the page; empty when the page shows "no key".
    QStringList shownKeys(const QString &id) const;
    QPushButton *addButton(const QString &id) const;
    QPushButton *removeButton(const QString &id, int index) const;

    // The buttons of the sub-section whose rows the user makes; null in any other.
    QPushButton *changeButton(const QString &id) const;
    QPushButton *deleteButton(const QString &id) const;
    QPushButton *addRowButton() const { return m_addRow; }
    // Asks for a key for the action and puts it in `changes`, as the page does: with the question or message it needs.
    static void askKey(CShortcutProgram &program, const CShortcutProgram::Action &action, CShortcutProgram::Keys &changes, QWidget *parent);
    // What is in the way of the key for the action, when `changes` are in use.
    static CKeyQuestion::Obstacle obstacle(const CShortcutProgram &program, const CShortcutProgram::Action &action, const QKeySequence &key,
                                           const CShortcutProgram::Keys &changes);
    // Gives the action the key as if the user had pressed it and OK: with the question it needs, and not when OK would be gray.
    void assign(const QString &id, const QKeySequence &key);

signals:
    // The keys in use changed, perhaps also those of another sub-section.
    void keysChanged();
    // Those of every sub-section, also the actions that the user makes.
    void allRestored();

protected:
    void changeEvent(QEvent *event) override;

private:
    class Row;

    static void addPages(CSettingsWindow &window, CShortcutProgram &program, bool hasHeader);

    enum class Kind { Whole, SubSection, Own };  // one list with every action, a part of them, or those the user makes

    CKeyboardShortcutsSection(CShortcutProgram &program, const QStringList &ids, Kind kind, QWidget *parent);
    void makeRows();
    void remakeRows();
    void edit(const QString &id);
    void removeAction(const QString &id);
    static bool addKey(CShortcutProgram &program, const CShortcutProgram::Action &action, const QKeySequence &key, CShortcutProgram::Keys &changes,
                       QWidget *parent);

    // Its own actions, as the program names them now.
    QList<CShortcutProgram::Action> ownActions() const;
    QList<CShortcutProgram::Action> hiddenActions() const;
    CShortcutProgram::Keys inUse() const;
    // Takes every key that would be ambiguous with the new one out of `changes`, or out of use there, after one question;
    // false when the user keeps them.
    static bool takeFromOwners(CShortcutProgram &program, const CShortcutProgram::Action &action, const QKeySequence &key,
                               CShortcutProgram::Keys &changes, QWidget *parent);
    void use(const CShortcutProgram::Keys &keys);
    void remove(const QString &id, int index);
    void showNames();
    void showKeys();
    void fitKeys();
    Row *row(const QString &id) const;

    CShortcutProgram &m_program;
    QStringList m_ids;
    Kind m_kind;
    QList<CShortcutProgram::Action> m_actions;
    CShortcutProgram::Keys m_saved;
    QVariant m_savedActions;         // of the actions the user makes
    QVBoxLayout *m_ownRows = nullptr;  // where they stand
    QPushButton *m_addRow = nullptr;
    std::vector<Row *> m_rows;  // one for each action
};
