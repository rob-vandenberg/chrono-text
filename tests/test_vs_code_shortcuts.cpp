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

#include "chrono/dialog/c_window_blocker.h"
#include "application_setup.h"
#include "chrono/dialog/c_dialog_box.h"
#include "dialog_boxes.h"
#include "custom_texts/custom_texts.h"
#include "import_export/import_and_export.h"
#include "import_export/import_window.h"
#include "import_export/keybinding_keys.h"
#include "import_export/keybindings_file.h"
#include "import_export/ready_made_shortcuts.h"
#include "keyboard_commands.h"
#include "main_window.h"
#include "menu_table.h"
#include "preferences.h"
#include "settings/appearance.h"
#include "settings/settings_folder.h"
#include "chrono/sections_window/pages/c_shortcuts_window.h"

#include <ScintillaEditBase.h>

#include <QAbstractButton>
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QPointer>
#include <QPushButton>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QRegularExpression>
#include <QTest>
#include <QTimer>

#include <memory>
#include <vector>

// --- Version ------------------------------------------------------------
// test_vs_code_shortcuts.cpp 1.2.156

// --- Version history ----------------------------------------------------
// v1.2.156: The boxes are a CDialogBox
// v1.0.133: Uses the Chrono C++ library
// v0.2.109: F1 stays with About
// v0.2.105: No menu at Import, the choices of an import
// v0.2.104: Initial release

using namespace chrono_text;

// The shortcuts of another editor: the ready-made set and keybindings.json. Every file is made here.
class TestVsCodeShortcuts : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void theKeys_data();
    void theKeys();
    void theFile();
    void theSet();
    void theSetTakesKeysAway();
    void theSetAtWork();
    void theFileOnTopOfTheSet();
    void theFileWithoutTheSet();
    void onlyFreeKeys();
    void clearedFirst();
    void cancelled();
    void whatIsLeftOut();
    void laterLinesWin();
    void aDamagedFile();
    void theMenuFile();

private:
    using Step = std::function<void(QWidget *window)>;
    QString at(const QString &name) const { return QDir(m_folder->path()).filePath(name); }
    void write(const QString &name, const QByteArray &bytes) const;
    void start();
    void end();
    void during(const std::vector<Step> &steps, const std::function<void()> &action);
    Step press(const QString &button);
    CShortcutsWindow *open();
    // It comes in only with a file that changes something; this one has nothing for Chrono Text.
    void useSet() { importFile(R"([{"key": "f9", "command": "something.we.do.not.have"}])", {"Yes", "OK"}); }
    // Import... in Keyboard Shortcuts; the buttons answer the messages.
    void importFile(const QByteArray &text, const QStringList &buttons);
    // The same with File › Import..., which keeps it at once.
    void importMenuFile(const QByteArray &text, ImportChoices choices, const QString &answer);
    QString shown(const QString &id) const { return KeyboardCommands::keysText(m_window->keyboardCommands().keys(id)); }
    void setKeys(const QString &id, const QList<QKeySequence> &keys) { m_window->keyboardCommands().setKeys({{id, keys}}); }

    QStringList m_messages;
    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
    std::unique_ptr<Preferences> m_preferences;
};

const QString question = QStringLiteral("This file holds only the shortcuts that were changed. Load the default shortcuts of that program first?");
const QString comment = QStringLiteral("Edit/Comment/Uncomment/Single Line Comment");

QKeySequence key(const char *text)
{
    return QKeySequence(QLatin1String(text), QKeySequence::PortableText);
}

// The whole home folder is made up: the real settings and file types are never read or written.
void TestVsCodeShortcuts::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    qputenv("HOME", at("home").toLocal8Bit());
    qputenv("XDG_CONFIG_HOME", at("home/.config").toLocal8Bit());
    qputenv("XDG_DATA_HOME", at("home/.local/share").toLocal8Bit());
    qputenv("XDG_CONFIG_DIRS", at("system/config").toLocal8Bit());
    qputenv("XDG_DATA_DIRS", (at("system/share") + ":/usr/share").toLocal8Bit());
    qputenv("XDG_CURRENT_DESKTOP", "");
    QVERIFY(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation).startsWith(m_folder->path()));
    QVERIFY(QDir().mkpath(at("out")));
    m_messages.clear();
    start();
}

void TestVsCodeShortcuts::cleanup()
{
    end();
    m_folder.reset();
}

void TestVsCodeShortcuts::end()
{
    m_preferences.reset();
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    settings_folder::end();
}

void TestVsCodeShortcuts::start()
{
    end();
    m_settings = settings_folder::settings();
    m_appearance = std::make_unique<Appearance>(*m_settings);
    m_window = std::make_unique<MainWindow>(m_settings.get(), at("home/.local/share/chrono-text/backup"));
    m_preferences = std::make_unique<Preferences>(*m_window, *m_appearance, *m_settings);
    m_window->show();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
}

void TestVsCodeShortcuts::write(const QString &name, const QByteArray &bytes) const
{
    QVERIFY(QDir().mkpath(QFileInfo(at(name)).absolutePath()));
    QFile file(at(name));
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(bytes), bytes.size());
}

void TestVsCodeShortcuts::during(const std::vector<Step> &steps, const std::function<void()> &action)
{
    std::size_t done = 0;
    QList<QPointer<QWidget>> seen;
    QObject running;  // ends the looking
    // A timer of its own for each look: a step can open the window of the next one, and a timer never runs inside itself.
    const std::function<void()> look = [&] {
        QTimer::singleShot(1, &running, look);
        QWidget *window = CWindowBlocker::current();
        if (window == nullptr || !window->isVisible() || seen.contains(window))
            return;
        seen.append(window);
        if (done == steps.size()) {
            qWarning() << "not expected:" << window->windowTitle();
            QTest::qFail("a window that was not expected", __FILE__, __LINE__);
            window->close();
            return;
        }
        steps[done++](window);
    };
    look();
    action();
    QCOMPARE(done, steps.size());
}

TestVsCodeShortcuts::Step TestVsCodeShortcuts::press(const QString &button)
{
    return [this, button](QWidget *window) {
        auto *box = qobject_cast<CDialogBox *>(window);
        QVERIFY(box != nullptr);
        m_messages << box->text();
        for (QPushButton *each : buttonsOf(*box)) {
            if (each->text().remove('&') == button) {
                each->click();
                return;
            }
        }
        box->reject();
        QFAIL("no such button");
    };
}

CShortcutsWindow *TestVsCodeShortcuts::open()
{
    m_preferences->openShortcuts();
    return m_preferences->shortcutsWindow();
}

void TestVsCodeShortcuts::importFile(const QByteArray &text, const QStringList &buttons)
{
    write("keys.txt", text);  // the name says nothing
    CShortcutsWindow *window = open();
    window->setFileDialogs({[this](QWidget *, const QString &) { return at("keys.txt"); }, {}});
    std::vector<Step> steps;
    for (const QString &button : buttons)
        steps.push_back(press(button));
    during(steps, [window] { window->importButton()->click(); });
}

void TestVsCodeShortcuts::theKeys_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<QString>("expected");
    QTest::newRow("letter") << "ctrl+shift+k" << "Ctrl+Shift+K";
    QTest::newRow("capitals") << "Shift+Ctrl+K" << "Ctrl+Shift+K";
    QTest::newRow("two") << "ctrl+k   ctrl+t" << "Ctrl+K,Ctrl+T";
    QTest::newRow("letter alone") << "ctrl+k s" << "Ctrl+K,S";
    QTest::newRow("sign") << "ctrl+," << "Ctrl+,";
    QTest::newRow("sign with Shift") << "ctrl+shift+=" << "Ctrl+Shift+=";
    QTest::newRow("second with Shift") << "ctrl+k shift+1" << "Ctrl+K,Shift+!";
    QTest::newRow("minus") << "ctrl+-" << "Ctrl+-";
    QTest::newRow("number pad") << "ctrl+numpad_add" << "Ctrl+Num++";
    QTest::newRow("number of the pad") << "ctrl+numpad0" << "Ctrl+Num+0";
    QTest::newRow("function key") << "shift+f12" << "Shift+F12";
    QTest::newRow("code of a system") << "ctrl+oem_comma" << "Ctrl+,";
    QTest::newRow("the key of the system") << "cmd+win+e" << "Meta+E";
    QTest::newRow("named") << "alt+pagedown" << "Alt+PgDown";
    QTest::newRow("place on the keyboard") << "ctrl+[IntlBackslash]" << "unknown";
    QTest::newRow("no such key") << "f25" << "unknown";
    QTest::newRow("only a modifier") << "ctrl+" << "unknown";
    QTest::newRow("nothing") << "" << "unknown";
    QTest::newRow("three") << "ctrl+k ctrl+l ctrl+m" << "too many";
}

void TestVsCodeShortcuts::theKeys()
{
    QFETCH(QString, text);
    QFETCH(QString, expected);
    const keybinding_keys::Keys read = keybinding_keys::read(text);
    switch (read.problem) {
    case keybinding_keys::Problem::None:
        QCOMPARE(KeyboardCommands::keysText({read.keys}), expected);
        break;
    case keybinding_keys::Problem::Unknown:
        QCOMPARE(QString("unknown"), expected);
        break;
    case keybinding_keys::Problem::TooMany:
        QCOMPARE(QString("too many"), expected);
        break;
    }
}

void TestVsCodeShortcuts::theFile()
{
    const auto content = keybindings_file::read(
        "\xEF\xBB\xBF// Place your key bindings in this <file>\n"
        "[\n"
        "  /* a comment, with a comma ] */\n"
        "  { \"key\": \"ctrl+k ctrl+t\", \"command\": \"undo\", },  // and one here\n"
        "  { \"key\": \"f2\", \"linux\": \"ctrl+/\", \"mac\": \"f3\", \"command\": \"redo\", \"when\": \"editorTextFocus // no comment\" },\n"
        "  { \"command\": \"-editor.action.selectAll\" },\n"
        "  { \"key\": \"f5\", \"command\": \"type\", \"args\": { \"text\": \"a \\\" /* , ]\" } },\n"
        "  7, { \"key\": \"f6\" },\n"
        "]\n");
    QVERIFY(content.has_value());
    QCOMPARE(content->lines.size(), std::size_t(4));
    QCOMPARE(content->lines[0].key, QString("ctrl+k ctrl+t"));
    QCOMPARE(content->lines[1].key, QString("ctrl+/"));
    QCOMPARE(content->lines[1].when, QString("editorTextFocus // no comment"));
    QCOMPARE(content->lines[2].command, QString("editor.action.selectAll"));
    QVERIFY(content->lines[2].isRemoval && content->lines[2].key.isEmpty());
    QVERIFY(content->lines[3].hasArguments);
    QCOMPARE(content->unreadable, 2);
}

void TestVsCodeShortcuts::theSet()
{
    useSet();
    CShortcutsWindow *window = m_preferences->shortcutsWindow();
    QCOMPARE(shown("File/Open Folder as Workspace..."), QString("Ctrl+K,Ctrl+O"));
    QCOMPARE(shown("File/Save"), QString("Ctrl+S Ctrl+K,S"));
    QCOMPARE(shown("File/Exit"), QString("Alt+F4 Ctrl+Shift+W Ctrl+Q"));  // the one that it had comes first
    QCOMPARE(shown("Edit/Paste"), QString("Ctrl+V Shift+Ins"));
    QCOMPARE(shown(comment), QString("Ctrl+K,Ctrl+C"));
    QCOMPARE(shown("View/Zoom/Zoom In (Ctrl+Mouse Wheel Up)"), QString("Ctrl+Num++ Ctrl+Shift+= Ctrl+="));
    QCOMPARE(shown("Text area/LINEDELETE"), QString("Ctrl+Shift+K"));
    QCOMPARE(shown("View/Word wrap"), QString("Alt+Z"));
    // Without a key there: what is left of its own.
    QCOMPARE(shown("Edit/Convert Case to/Proper Case"), QString("Alt+U"));
    QCOMPARE(shown("File/Save All"), QString());
    // Keys that do something there which Chrono Text doesn't have do nothing.
    for (const char *id : {"Text area/LINECUT", "Edit/Column Editor...", "File/Print...", "File/Reload from Disk", "Text area/LINEDOWNRECTEXTEND", "Text area/LINECOPY", "Edit/Begin/End Select",
                           "Search/Incremental Search", "Search/Bookmark/Next Bookmark", "Search/Search Results Window", "View/Post-It"}) {
        QVERIFY2(m_window->keyboardCommands().defaultKeys(id).size() > 0, id);
        QCOMPARE(shown(id), QString());
    }
    QCOMPARE(shown("Search/Go to Matching Brace"), QString("Ctrl+Shift+\\"));
    QCOMPARE(shown("Edit/Convert Case to/UPPERCASE"), QString("Ctrl+Shift+U"));
    QCOMPARE(shown("UI scaling/Smaller"), QString("Ctrl+Alt+-"));
    // The others stay.
    QCOMPARE(shown("Settings/Preferences..."), QString("Ctrl+,"));
    QCOMPARE(shown("Custom text/warning"), QString("Ctrl+Alt+W"));
    QCOMPARE(shown("Custom text/dash"), QString("Ctrl+Alt+M"));
    QCOMPARE(shown("Custom text/date"), QString("Ctrl+Alt+D"));
    QCOMPARE(shown("UI scaling/Larger"), QString("Ctrl+Alt++ Ctrl+Alt+="));
    QCOMPARE(shown("Settings window/Search settings"), QString("F3 Ctrl+F"));
    QCOMPARE(shown("Text area/HOMEDISPLAY"), QString("Alt+Home"));
    QCOMPARE(shown("?/About"), QString("F1"));  // the owner's
    QVERIFY(ready_made_shortcuts::isInUse(m_window->keyboardCommands()));
    // Cancel puts everything back, OK keeps it.
    QVERIFY(window->hasChanges());
    during({press("Discard")}, [window] { window->cancelButton()->click(); });
    QCOMPARE(shown(comment), QString("Ctrl+K"));
    QCOMPARE(shown("Text area/LINECUT"), QString("Ctrl+L"));
    QTRY_VERIFY(m_preferences->shortcutsWindow() == nullptr);
    useSet();
    m_preferences->shortcutsWindow()->okButton()->click();
    start();
    QCOMPARE(shown(comment), QString("Ctrl+K,Ctrl+C"));
    QVERIFY(ready_made_shortcuts::isInUse(m_window->keyboardCommands()));
}

// Also the user's own keys, where the set needs them.
void TestVsCodeShortcuts::theSetTakesKeysAway()
{
    setKeys("Custom text/dash", {key("Ctrl+K"), key("Ctrl+Alt+F9")});
    setKeys("Custom text/date", {key("Ctrl+D")});
    setKeys("File/Save All", {key("Ctrl+Alt+F10")});
    setKeys("File/New", {key("F9")});
    useSet();
    QCOMPARE(shown("Custom text/dash"), QString("Ctrl+Alt+F9"));
    QCOMPARE(shown("Custom text/date"), QString());
    QCOMPARE(m_window->customTexts()->all().size(), 3);
    QCOMPARE(shown("File/Save All"), QString("Ctrl+Alt+F10"));
    QCOMPARE(shown("File/New"), QString("Ctrl+N"));
    // Every key that the program has for a command there is in use, and no key twice.
    const QList<CShortcutProgram::Action> actions = m_window->keyboardCommands().actions();
    for (const CShortcutProgram::Action &action : actions) {
        for (const QKeySequence &own : m_window->keyboardCommands().keys(action.id)) {
            for (const CShortcutProgram::Action &other : actions) {
                if (other.id == action.id || m_window->keyboardCommands().mayShareKey(action.id, other.id))
                    continue;
                for (const QKeySequence &each : m_window->keyboardCommands().keys(other.id))
                    QVERIFY2(!m_window->keyboardCommands().isInTheWay(own, each), qPrintable(action.id + " and " + other.id));
            }
        }
    }
}

void TestVsCodeShortcuts::theSetAtWork()
{
    useSet();
    m_preferences->shortcutsWindow()->okButton()->click();
    QTRY_VERIFY(m_preferences->shortcutsWindow() == nullptr);
    m_window->activateWindow();
    QTRY_COMPARE(QApplication::activeWindow(), m_window.get());
    ScintillaEditBase *editor = m_window->textArea();
    const auto text = [editor] {
        QByteArray all(editor->send(SCI_GETLENGTH), '\0');
        editor->sends(SCI_GETTEXT, static_cast<uptr_t>(all.size()), all.data());
        return all;
    };
    editor->setFocus();
    QTRY_VERIFY(editor->hasFocus());
    editor->sends(SCI_SETTEXT, 0, "one\ntwo\nthree");
    QTest::keyClick(editor, Qt::Key_L, Qt::ControlModifier);
    QCOMPARE(text(), QByteArray("one\ntwo\nthree"));
    QTest::keyClick(editor, Qt::Key_K, Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(text(), QByteArray("two\nthree"));
    // With Shift the keyboard gives another sign than the file has.
    importFile(R"([{"key": "ctrl+shift+.", "command": "editor.action.deleteLines"}])", {"OK"});
    QCOMPARE(shown("Text area/LINEDELETE"), QString("Ctrl+Shift+. Ctrl+Shift+K"));
    m_preferences->shortcutsWindow()->okButton()->click();
    QTRY_VERIFY(m_preferences->shortcutsWindow() == nullptr);
    m_window->activateWindow();
    QTRY_VERIFY(editor->hasFocus());
    QTest::keyClick(editor, Qt::Key_Greater, Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(text(), QByteArray("three"));
}

const QByteArray changes = R"([
    // Save gets another key, and Undo one more.
    { "key": "f9", "command": "workbench.action.files.save", "when": "editorTextFocus && !editorReadonly" },
    { "key": "ctrl+s", "command": "-workbench.action.files.save" },
    { "key": "ctrl+k ctrl+x", "command": "undo" },
    { "key": "ctrl+n", "command": "redo" },
    { "key": "ctrl+alt+w", "command": "editor.action.selectAll" },
    { "command": "-editor.action.clipboardCutAction" },
])";

void TestVsCodeShortcuts::theFileOnTopOfTheSet()
{
    importFile(changes, {"Yes", "OK"});
    QCOMPARE(m_messages.size(), 2);
    QCOMPARE(m_messages.first(), question);
    // New lost its key to the file, Reload from Disk to the set, where it does nothing. What the file itself takes away isn't lost.
    QVERIFY(m_messages.last().startsWith("Shortcuts taken over: 5.\n\nLost their key:\nFile › New: Ctrl+N\nFile › Reload from Disk: Ctrl+R\n"));
    QVERIFY(m_messages.last().contains(QRegularExpression("\nand \\d+ more$")));
    QVERIFY(!m_messages.last().contains("Edit › Cut"));
    QCOMPARE(shown("File/Save"), QString("F9 Ctrl+K,S"));
    // Its keys win, over those of the set and of every other command.
    QCOMPARE(shown("Edit/Undo"), QString("Ctrl+K,Ctrl+X Ctrl+Z"));
    QCOMPARE(shown("Edit/Blank Operations/Trim Trailing Space"), QString());
    QCOMPARE(shown("Edit/Redo"), QString("Ctrl+N Ctrl+Y Ctrl+Shift+Z"));
    QCOMPARE(shown("File/New"), QString());
    QCOMPARE(shown("Custom text/warning"), QString());
    QCOMPARE(shown("Edit/Cut"), QString());
    QCOMPARE(shown("File/Save As..."), QString("Ctrl+Shift+S"));
    // It is a change in the window, as any other.
    CShortcutsWindow *window = m_preferences->shortcutsWindow();
    during({press("Discard")}, [window] { window->cancelButton()->click(); });
    QCOMPARE(shown("File/Save"), QString("Ctrl+S"));
    // Nothing is asked when the set is in use.
    QTRY_VERIFY(m_preferences->shortcutsWindow() == nullptr);
    useSet();
    m_messages.clear();
    importFile(changes, {"OK"});
    QCOMPARE(m_messages.size(), 1);
    QVERIFY(m_messages.last().startsWith("Shortcuts taken over: 5.\n\nLost their key:\nFile › New: Ctrl+N\n"));
    QCOMPARE(shown("File/New"), QString());
}

const QByteArray swaps = R"([
    { "key": "ctrl+k ctrl+x", "command": "undo" },
    { "key": "ctrl+n", "command": "redo" },
    { "key": "ctrl+s", "command": "editor.action.selectAll" },
    { "key": "f9", "command": "workbench.action.files.save" },
    { "key": "ctrl+s", "command": "-workbench.action.files.save" },
    { "key": "ctrl+o ctrl+o", "command": "workbench.action.files.openFile" },
])";

void TestVsCodeShortcuts::theFileWithoutTheSet()
{
    importFile(swaps, {"No", "OK"});
    QCOMPARE(m_messages.last(), QString("Shortcuts taken over: 5.\n\nLost their key:\nFile › New: Ctrl+N\nFile › Save: Ctrl+S\n"
                                        "Edit › Comment/Uncomment › Single Line Comment: Ctrl+K"));
    // The file wins, also over a command that has only the first of its two keys.
    QCOMPARE(shown("Edit/Undo"), QString("Ctrl+K,Ctrl+X Ctrl+Z Alt+Backspace"));
    QCOMPARE(shown(comment), QString());
    QVERIFY(shown("Edit/Redo").startsWith("Ctrl+N "));
    QCOMPARE(shown("File/New"), QString());
    QCOMPARE(shown("Edit/Select All"), QString("Ctrl+S Ctrl+A"));
    QCOMPARE(shown("File/Save"), QString("F9"));
    QCOMPARE(shown("File/Open..."), QString("Ctrl+O,Ctrl+O"));  // its own key makes place
    QCOMPARE(shown("Text area/LINECUT"), QString("Ctrl+L"));
}

// With "Overwrite existing keys" off no command loses a key.
void TestVsCodeShortcuts::onlyFreeKeys()
{
    importMenuFile(swaps, {.overwrites = false, .clears = false}, "No");
    QCOMPARE(m_messages.last(), QString("Shortcuts taken over: 1.\n\nNot taken over:\n"
                                        "Edit › Undo: Ctrl+K is already used by Edit › Comment/Uncomment › Single Line Comment\n"
                                        "Edit › Redo: Ctrl+N is already used by File › New\n"
                                        "Edit › Select All: Ctrl+S is already used by File › Save\n"
                                        "File › Open...: Ctrl+O is already used by File › Open..."));
    QCOMPARE(shown("File/Save"), QString("Ctrl+S F9"));
    QCOMPARE(shown("Edit/Select All"), QString("Ctrl+A"));
    QCOMPARE(shown("File/Open..."), QString("Ctrl+O"));
    QCOMPARE(shown(comment), QString("Ctrl+K"));
    // With the set: after the file comes what is free of it, and a key that does nothing there stays.
    importMenuFile(R"([{"key": "alt+z", "command": "undo"}])", {.overwrites = false, .clears = false}, "Yes");
    QCOMPARE(m_messages.last(), QString("Shortcuts taken over: 1."));
    QCOMPARE(shown("Edit/Undo"), QString("Ctrl+Z Alt+Backspace Alt+Z"));
    QCOMPARE(shown("View/Word wrap"), QString());
    QCOMPARE(shown("Text area/LINECUT"), QString("Ctrl+L"));
    QCOMPARE(shown(comment), QString("Ctrl+K"));
}

// With Clear the defaults come back first, so it is always asked whether the set has to be there.
void TestVsCodeShortcuts::clearedFirst()
{
    useSet();
    m_preferences->shortcutsWindow()->okButton()->click();
    QTRY_VERIFY(m_preferences->shortcutsWindow() == nullptr);
    importMenuFile(R"([{"key": "f9", "command": "undo"}])", {.overwrites = true, .clears = true}, "No");
    QCOMPARE(shown("Edit/Undo"), QString("F9 Ctrl+Z Alt+Backspace"));
    QCOMPARE(shown(comment), QString("Ctrl+K"));
    QCOMPARE(shown("Text area/LINECUT"), QString("Ctrl+L"));
}

void TestVsCodeShortcuts::importMenuFile(const QByteArray &text, ImportChoices choices, const QString &answer)
{
    write("keybindings.json", text);
    m_preferences->importAndExport().setFileChooser([this, choices](QWidget *, const QString &, ImportChoices &given) {
        given = choices;
        return QStringList{at("keybindings.json")};
    });
    during({[](QWidget *window) { qobject_cast<ImportWindow *>(window)->importButton()->click(); }, press(answer), press("OK")},
           [this] { m_window->actionFor(Command::Import)->trigger(); });
}

void TestVsCodeShortcuts::cancelled()
{
    importFile(changes, {"Cancel"});
    QCOMPARE(shown("File/Save"), QString("Ctrl+S"));
    QVERIFY(!m_preferences->shortcutsWindow()->hasChanges());
}

void TestVsCodeShortcuts::whatIsLeftOut()
{
    importFile(R"([
        { "key": "ctrl+k ctrl+l ctrl+m", "command": "undo" },
        { "key": "ctrl+[IntlBackslash]", "command": "redo" },
        { "key": "f9", "command": "workbench.action.files.save", "when": "editorTextFocus && editorLangId == 'python'" },
        { "key": "f9", "command": "workbench.action.files.save", "when": "editorTextFocus && editorLangId == 'python'" },
        { "key": "f10", "command": "editor.action.selectAll", "args": { "a": 1 } },
        { "key": "a", "command": "workbench.action.files.newUntitledFile" },
        { "key": "f12", "command": "something.we.do.not.have" },
        { "key": "f11", "command": "something.we.do.not.have" },
        { "key": "f11", "command": "type", "args": { "text": "firefox" } },
        { "key": "f11", "command": "-another.one" },
        "text",
    ])", {"Yes", "OK"});
    QCOMPARE(m_messages.last().section("\n\nLost their key:", 0, 0), QString("Shortcuts taken over: 0.\n\nNot taken over:\n"
                                        "Edit › Undo: ctrl+k ctrl+l ctrl+m has more than two keys\n"
                                        "Edit › Redo: the key ctrl+[IntlBackslash] isn't known to Chrono Text\n"
                                        "File › Save: f9 works only under a condition in that program\n"
                                        "Edit › Select All: f10 gives the command arguments\n"
                                        "File › New: A is reserved\n\n"
                                        "Also not taken over:\nCommands that Chrono Text doesn't have: 2.\nLines that aren't a shortcut: 1."));
    QVERIFY(ready_made_shortcuts::isInUse(m_window->keyboardCommands()));
    // A long list is cut.
    QByteArray many = "[";
    for (int line = 0; line < 20; ++line)
        many += "{\"key\": \"f" + QByteArray::number(line + 30) + "\", \"command\": \"undo\"},";
    importFile(many + "]", {"OK"});
    QCOMPARE(m_messages.last().count("isn't known"), 15);
    QVERIFY(m_messages.last().endsWith("\nand 5 more"));
}

void TestVsCodeShortcuts::laterLinesWin()
{
    importFile(R"([
        { "key": "f9", "command": "undo" },
        { "key": "f9", "command": "redo" },
        { "key": "ctrl+e", "command": "editor.action.selectAll" },
        { "key": "ctrl+e ctrl+e", "command": "workbench.action.files.save" },
        { "key": "f10", "command": "workbench.action.files.openFile" },
        { "key": "f10", "command": "-workbench.action.files.openFile" },
    ])", {"Yes", "OK"});
    QCOMPARE(m_messages.last().section("\n\n", 0, 0), QString("Shortcuts taken over: 2."));
    QCOMPARE(shown("Edit/Undo"), QString("Ctrl+Z"));
    QCOMPARE(shown("Edit/Redo"), QString("F9 Ctrl+Y Ctrl+Shift+Z"));
    QCOMPARE(shown("Edit/Select All"), QString("Ctrl+A"));
    QCOMPARE(shown("File/Save"), QString("Ctrl+E,Ctrl+E Ctrl+S Ctrl+K,S"));
    QCOMPARE(shown("File/Open..."), QString("Ctrl+O"));
}

void TestVsCodeShortcuts::aDamagedFile()
{
    for (const char *text : {"[{\"key\": \"f9\", \"command\": \"undo\"}", "[{\"key\": \"f9\", \"command\": \"undo\"}] /* no end", "// nothing yet\n[\n]", "[1, 2]",
                             "{\"key\": \"f9\", \"command\": \"undo\"}", "[{\"key\": \"f9\",, \"command\": \"undo\"}]"}) {
        importFile(text, {"OK"});
        QVERIFY2(m_messages.last().startsWith("This file has no keyboard shortcuts of Chrono Text, or it is damaged."), text);
        QVERIFY(!m_preferences->shortcutsWindow()->hasChanges());
    }
}

void TestVsCodeShortcuts::theMenuFile()
{
    write("keybindings.json", changes);
    m_preferences->importAndExport().setFileChooser([this](QWidget *, const QString &, ImportChoices &) { return QStringList{at("keybindings.json")}; });
    const auto start = [](QWidget *window) {
        auto *importing = qobject_cast<ImportWindow *>(window);
        QVERIFY(importing != nullptr);
        QCOMPARE(importing->ticks().size(), std::size_t(1));
        importing->importButton()->click();
    };
    // Cancel goes back to the window Import, with nothing changed.
    during({[this, start](QWidget *window) {
               start(window);
               QVERIFY(window->isVisible());
               QCOMPARE(shown("File/Save"), QString("Ctrl+S"));
               window->close();
           }, press("Cancel")},
           [this] { m_window->actionFor(Command::Import)->trigger(); });
    during({start, press("Yes"), press("OK")}, [this] { m_window->actionFor(Command::Import)->trigger(); });
    QCOMPARE(m_messages.mid(0, 2), QStringList({question, question}));
    QVERIFY(m_messages.size() == 3 && m_messages.last().startsWith("Shortcuts taken over: 5."));
    // It is kept at once.
    this->start();
    QCOMPARE(shown("File/Save"), QString("F9 Ctrl+K,S"));
    QCOMPARE(shown("File/Save As..."), QString("Ctrl+Shift+S"));
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    setUpApplication();
    TestVsCodeShortcuts test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_vs_code_shortcuts.moc"
