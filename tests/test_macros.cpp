// SPDX-License-Identifier: AGPL-3.0-only
//
// Tests of the macros: recording, playing and keeping.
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
#include "custom_texts/custom_texts.h"
#include "documents/document.h"
#include "documents/document_status_bar.h"
#include "documents/document_tabs.h"
#include "documents/recording_sign.h"
#include "import_export/shortcuts_file.h"
#include "keyboard_commands.h"
#include "macros/macros.h"
#include "macros/recordable_commands.h"
#include "macros/save_macro_window.h"
#include "main_window.h"
#include "menu_table.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QApplication>
#include <QInputMethodEvent>
#include <QJsonArray>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QSettings>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include <functional>
#include <memory>

// --- Version ------------------------------------------------------------
// test_macros.cpp 2.0.194

// --- Version history ----------------------------------------------------
// v2.0.194: Ctrl+Shift+R starts and stops recording (D-009)
// v2.0.187: One import and one export for every Chrono program
// v1.2.160: Files with clear names and places
// v1.2.156: Our own modal in place of Qt's
// v0.2.119: Tests for the keys Ctrl+M, 1 to Ctrl+M, 9 and the key pair of Mark
// v0.2.110: One key per macro
// v0.2.109: A recording can be saved again
// v0.2.106: Initial release

using namespace chrono_text;

namespace {

QKeySequence key(const char *text)
{
    return QKeySequence(QString::fromLatin1(text), QKeySequence::PortableText);
}

} // namespace

class TestMacros : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpApplication(); }
    void init();
    void cleanup();

    void whatIsTypedComesBackAsOneStep();
    void commandsOfTheMenuAndTheTextAreaComeBack();
    void aClickIsAPlaceInTheText();
    void aMacroGoesToOtherTabs();
    void undoInAMacro();
    void redactKeepsItsDots();
    void nothingClosesByItself();
    void whatIsRecorded();
    void whatCanBeUsedWhen();
    void oneKeyStartsAndStops();
    void theLastRecordingStays();
    void theStatusBarSaysIt();

    void saveGivesANameAndAKey();
    void aNameIsThereOnce();
    void aNewMacroGetsTheFirstFreeNumber();
    void theNumberedKeysRunTheirMacro();
    void markHasAPairOfKeys();
    void aMacroInAMacro();
    void aKeyOfAMacroIsInUse();
    void theFileHoldsTheMacros();
    void anImportAddsMacros();

private:
    void startProgram();
    void press(Qt::Key key, Qt::KeyboardModifiers modifiers = Qt::NoModifier) const { QTest::keyClick(area(), key, modifiers); }
    void type(const char *text) const { QTest::keyClicks(area(), QString::fromUtf8(text)); }
    void use(Command command) const { action(command)->trigger(); }
    QAction *action(Command command) const { return m_window->actionFor(command); }
    KeyboardCommands &commands() const { return m_window->keyboardCommands(); }
    Macros &macros() const { return *commands().macros(); }
    ScintillaEditBase *area() const { return m_window->textArea(); }
    QByteArray text() const { return m_window->documentTabs()->current()->bytes(); }
    void fill(const char *text) const;
    // Saves the last recording in the window, with this name and key.
    void save(const QString &name, const QKeySequence &key = {});
    QAction *item(const QString &name) const;
    void import(const QJsonObject &parts, int *skipped = nullptr);

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<MainWindow> m_window;
};

void TestMacros::startProgram()
{
    m_window.reset();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.conf"), QSettings::IniFormat);
    m_window = std::make_unique<MainWindow>(m_settings.get(), QString());
    m_window->show();
    m_window->activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
    area()->setFocus();
}

void TestMacros::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    startProgram();
}

void TestMacros::cleanup()
{
    m_window.reset();
    m_settings.reset();
    m_folder.reset();
}

void TestMacros::fill(const char *text) const
{
    area()->send(SCI_SETTEXT, 0, reinterpret_cast<Scintilla::sptr_t>(text));
    area()->send(SCI_GOTOPOS, 0);
    area()->send(SCI_EMPTYUNDOBUFFER);
}

void TestMacros::save(const QString &name, const QKeySequence &key)
{
    QTimer::singleShot(0, this, [name, key] {
        auto *window = qobject_cast<SaveMacroWindow *>(CWindowBlocker::current());
        QVERIFY(window != nullptr);
        window->findChild<QLineEdit *>("name")->setText(name);
        if (!key.isEmpty()) {
            QTimer::singleShot(0, window, [key] {
                QWidget *asks = CWindowBlocker::current();
                QTest::keyClick(asks, key[0].key(), key[0].keyboardModifiers());
                for (QPushButton *button : asks->findChildren<QPushButton *>()) {
                    if (button->text().remove('&') == "OK")
                        button->click();
                }
            });
            window->findChild<KeyRows *>()->addButton()->click();
        }
        window->findChild<QPushButton *>("ok")->click();
    });
    use(Command::SaveMacro);
}

QAction *TestMacros::item(const QString &name) const
{
    const auto *menu = qobject_cast<QMenu *>(action(Command::StartRecording)->parent());
    for (QAction *each : menu->actions()) {
        if (each->text() == name && each->isVisible())
            return each;
    }
    return nullptr;
}

void TestMacros::import(const QJsonObject &parts, int *skipped)
{
    const CImportedSettings imported = shortcuts_file::values(shortcuts_file::read(parts), commands());
    QSettings settings(m_folder->filePath("import.conf"), QSettings::IniFormat);
    settings.clear();
    for (auto each = imported.values.cbegin(); each != imported.values.cend(); ++each)
        settings.setValue(each.key(), each.value());
    commands().load(settings);
    if (skipped != nullptr)
        *skipped = imported.skipped;
}

void TestMacros::whatIsTypedComesBackAsOneStep()
{
    fill("one\ntwo\nthree\n");
    use(Command::StartRecording);
    type("- ");
    press(Qt::Key_End);
    type("; caf");
    QInputMethodEvent accent;
    accent.setCommitString(QString(QChar(0xe9)));
    QApplication::sendEvent(area(), &accent);
    press(Qt::Key_Backspace);
    press(Qt::Key_Down);
    press(Qt::Key_Home);
    use(Command::StopRecording);
    const QByteArray once = text();
    QCOMPARE(once, QByteArray("- one; caf\ntwo\nthree\n"));
    use(Command::PlayMacro);
    QCOMPARE(text(), QByteArray("- one; caf\n- two; caf\nthree\n"));
    // Its key, held while it plays.
    press(Qt::Key_P, Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(text(), QByteArray("- one; caf\n- two; caf\n- three; caf\n"));
    use(Command::Undo);
    use(Command::Undo);
    QCOMPARE(text(), once);
    use(Command::Redo);
    QCOMPARE(text(), QByteArray("- one; caf\n- two; caf\nthree\n"));
}

void TestMacros::commandsOfTheMenuAndTheTextAreaComeBack()
{
    fill("first\nsecond\nthird\nfourth\n");
    use(Command::StartRecording);
    press(Qt::Key_End, Qt::ShiftModifier);
    use(Command::Cut);
    press(Qt::Key_Return);
    use(Command::Paste);
    use(Command::Uppercase);
    press(Qt::Key_Up, Qt::ControlModifier | Qt::ShiftModifier);  // moves the line
    press(Qt::Key_D, Qt::ControlModifier);                       // twice the line
    press(Qt::Key_End, Qt::ControlModifier);
    use(Command::StopRecording);
    const QByteArray once = text();
    QCOMPARE(once, QByteArray("first\nfirst\n\nsecond\nthird\nfourth\n"));
    fill("first\nsecond\nthird\nfourth\n");
    use(Command::PlayMacro);
    QCOMPARE(text(), once);
    QCOMPARE(area()->send(SCI_GETCURRENTPOS), area()->send(SCI_GETLENGTH));
    use(Command::Undo);
    QCOMPARE(text(), QByteArray("first\nsecond\nthird\nfourth\n"));
}

void TestMacros::aClickIsAPlaceInTheText()
{
    fill("first line\nsecond line\nthird line\n");
    const auto at = [this](int position) {
        return QPoint(static_cast<int>(area()->send(SCI_POINTXFROMPOSITION, 0, position)) + 1, static_cast<int>(area()->send(SCI_POINTYFROMPOSITION, 0, position)) + 5);
    };
    use(Command::StartRecording);
    QTest::mouseClick(area()->viewport(), Qt::LeftButton, {}, at(3));
    QTest::qWait(QApplication::doubleClickInterval() + 50);
    QTest::mouseClick(area()->viewport(), Qt::LeftButton, {}, at(11));
    QCoreApplication::processEvents();
    use(Command::DuplicateLine);  // a command of the menu right after a click
    QTest::qWait(QApplication::doubleClickInterval() + 50);
    QTest::mousePress(area()->viewport(), Qt::LeftButton, {}, at(0));
    QTest::mouseMove(area()->viewport(), at(5));
    QTest::mouseRelease(area()->viewport(), Qt::LeftButton, {}, at(5));
    type("X");
    use(Command::StopRecording);
    const QByteArray once("X line\nsecond line\nsecond line\nthird line\n");
    QCOMPARE(text(), once);
    QCOMPARE(macros().recording().size(), 4);  // the second click takes the place of the first
    fill("first line\nsecond line\nthird line\n");
    use(Command::PlayMacro);
    QCOMPARE(text(), once);
    // In a short text the places are its end.
    fill("ab");
    use(Command::PlayMacro);
    QVERIFY(text().startsWith("X"));
}

void TestMacros::aMacroGoesToOtherTabs()
{
    fill("one");
    use(Command::New);
    fill("two");
    use(Command::StartRecording);
    type("a");
    press(Qt::Key_PageUp, Qt::ControlModifier);
    type("b");
    use(Command::New);
    type("c");
    use(Command::StopRecording);
    const DocumentTabs *tabs = m_window->documentTabs();
    QCOMPARE(tabs->documents().size(), 3);
    m_window->documentTabs()->setCurrent(tabs->documents()[1]);
    QCOMPARE(text(), QByteArray("atwo"));
    use(Command::PlayMacro);
    QCOMPARE(tabs->documents().size(), 4);
    QCOMPARE(text(), QByteArray("c"));
    m_window->documentTabs()->setCurrent(tabs->documents()[0]);
    QCOMPARE(text(), QByteArray("bbone"));
    use(Command::Undo);
    QCOMPARE(text(), QByteArray("bone"));
    m_window->documentTabs()->setCurrent(tabs->documents()[1]);
    QCOMPARE(text(), QByteArray("aatwo"));
    use(Command::Undo);
    QCOMPARE(text(), QByteArray("atwo"));
}

void TestMacros::undoInAMacro()
{
    fill("x");
    type("before ");
    use(Command::StartRecording);
    use(Command::Uppercase);
    type("a");
    use(Command::DuplicateLine);
    use(Command::Undo);
    use(Command::StopRecording);
    use(Command::PlayMacro);
    QCOMPARE(text(), QByteArray("before axa"));
}

void TestMacros::redactKeepsItsDots()
{
    fill("abc");
    use(Command::StartRecording);
    use(Command::SelectAll);
    QAction *redact = action(Command::RedactSelection);
    use(Command::RedactSelection);
    use(Command::StopRecording);
    QVERIFY(redact->isEnabled());
    QVERIFY(text() != "abc");
    QCOMPARE(text().size(), 9);
    const QByteArray once = text();
    fill("abc");
    // Shift of the key of Playback is not the Shift of the macro.
    press(Qt::Key_P, Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(text(), once);
    MacroSteps steps = macros().recording();
    steps.last().hasShift = true;
    macros().setRecording(steps);
    fill("abc");
    use(Command::PlayMacro);
    QCOMPARE(text(), QString::fromUtf8("\u25cf\u25cf\u25cf").toUtf8());
}

void TestMacros::nothingClosesByItself()
{
    m_settings->setValue("completion/closes-parenthesis", true);
    startProgram();
    fill("");
    type("f(");
    QCOMPARE(text(), QByteArray("f()"));
    fill("");
    use(Command::StartRecording);
    type("f(");
    QCOMPARE(text(), QByteArray("f("));
    use(Command::StopRecording);
    fill("");
    use(Command::PlayMacro);
    QCOMPARE(text(), QByteArray("f("));
    type("(");
    QCOMPARE(text(), QByteArray("f(()"));
}

void TestMacros::whatIsRecorded()
{
    QSet<QString> known;
    for (const CShortcutProgram::Action &each : commands().actions())
        known.insert(each.id);
    for (const char *id : {"File/New", "File/Save", "File/Save All", "File/Close", "File/Close All", "File/Reload from Disk", "Edit/Cut", "Edit/Paste", "Edit/Undo",
                           "Search/Bookmark/Toggle Bookmark", "Search/Jump Down/Find Mark", "View/Hide Lines", "View/Fold All", "View/Fold Current Level",
                           "View/Unfold Level/3", "View/Tab/Next Tab", "View/Focus on Another View", "Encoding/UTF-8", "Text area/VCHOMEWRAP", "Custom text/dash"}) {
        QVERIFY2(known.contains(id), id);
        QVERIFY2(isRecorded(id), id);
    }
    for (const char *id : {"File/Open...", "File/Save As...", "File/Exit", "Edit/Column Editor...", "Edit/Auto-Completion/Word Completion", "Edit/Character Panel",
                           "Edit/Clipboard History", "Edit/On Selection/Open File", "Search/Find Next", "Search/Find...", "Search/Incremental Search",
                           "Search/Search Results Window", "Search/Change History/Clear Change History", "Settings/Preferences...", "Macro/Playback",
                           "Macro/Start or Stop Recording", "View/Word wrap", "View/Zoom/Zoom In (Ctrl+Mouse Wheel Up)"}) {
        QVERIFY2(known.contains(id), id);
        QVERIFY2(!isRecorded(id), id);
    }
}

void TestMacros::whatCanBeUsedWhen()
{
    const auto usable = [this] {
        QString all;
        for (const Command command : {Command::StartRecording, Command::StopRecording, Command::PlayMacro, Command::SaveMacro})
            all += action(command)->isEnabled() ? "1" : "0";
        return all;
    };
    QCOMPARE(usable(), QString("1000"));
    use(Command::StartRecording);
    QCOMPARE(usable(), QString("0100"));
    type("a");
    use(Command::StopRecording);
    QCOMPARE(usable(), QString("1011"));
    save("First");
    QCOMPARE(usable(), QString("1011"));
    use(Command::StartRecording);
    use(Command::StopRecording);
    QCOMPARE(usable(), QString("1000"));  // nothing was recorded
    commands().action("Macro/Start or Stop Recording")->trigger();
    QCOMPARE(usable(), QString("0100"));
    commands().action("Macro/Start or Stop Recording")->trigger();
    QCOMPARE(usable(), QString("1000"));
}

// Ctrl+Shift+R does both, and isn't recorded itself.
void TestMacros::oneKeyStartsAndStops()
{
    const auto isRecording = [this] { return action(Command::StopRecording)->isEnabled(); };
    QVERIFY(!isRecording());
    press(Qt::Key_R, Qt::ControlModifier | Qt::ShiftModifier);
    QVERIFY(isRecording());
    type("ab");
    press(Qt::Key_R, Qt::ControlModifier | Qt::ShiftModifier);
    QVERIFY(!isRecording());
    use(Command::PlayMacro);
    QCOMPARE(text(), QByteArray("abab"));
    QVERIFY(!isRecording());
}

void TestMacros::theLastRecordingStays()
{
    use(Command::StartRecording);
    type("ab");
    press(Qt::Key_Return);
    use(Command::StopRecording);
    use(Command::Undo);
    startProgram();
    fill("");
    QVERIFY(action(Command::PlayMacro)->isEnabled() && action(Command::SaveMacro)->isEnabled());
    use(Command::PlayMacro);
    QCOMPARE(text(), QByteArray("ab\n"));
    save("Kept");
    startProgram();
    fill("");
    QVERIFY(action(Command::PlayMacro)->isEnabled() && action(Command::SaveMacro)->isEnabled());  // it can be saved again
    item("Kept")->trigger();
    QCOMPARE(text(), QByteArray("ab\n"));
}

void TestMacros::theStatusBarSaysIt()
{
    auto *sign = m_window->statusBar()->findChild<RecordingSign *>();
    QVERIFY(sign != nullptr && !sign->isVisible());
    use(Command::StartRecording);
    QVERIFY(sign->isVisible());
    QCOMPARE(area()->send(SCI_GETCURSOR), SC_CURSORREVERSEARROW);
    QTest::mouseClick(sign, Qt::LeftButton);
    QVERIFY(!sign->isVisible());
    QVERIFY(action(Command::StartRecording)->isEnabled());
    QCOMPARE(area()->send(SCI_GETCURSOR), SC_CURSORNORMAL);
    // A hidden status bar comes for as long as it lasts.
    m_window->documentStatusBar()->setShown(false);
    QVERIFY(!m_window->statusBar()->isVisible());
    use(Command::StartRecording);
    QVERIFY(sign->isVisible());
    use(Command::StopRecording);
    QVERIFY(!m_window->statusBar()->isVisible());
}

void TestMacros::saveGivesANameAndAKey()
{
    use(Command::StartRecording);
    type("ab");
    use(Command::StopRecording);
    save("Two letters & more", key("Ctrl+Alt+F8"));
    const QAction *shown = item("Two letters && more");
    QVERIFY(shown != nullptr);
    QCOMPARE(shown->shortcut(), key("Ctrl+Alt+F8"));
    m_window->activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
    fill("");
    press(Qt::Key_F8, Qt::ControlModifier | Qt::AltModifier);
    QCOMPARE(text(), QByteArray("ab"));
    startProgram();
    fill("");
    press(Qt::Key_F8, Qt::ControlModifier | Qt::AltModifier);
    QCOMPARE(text(), QByteArray("ab"));
}

void TestMacros::aNameIsThereOnce()
{
    use(Command::StartRecording);
    type("ab");
    use(Command::StopRecording);
    save("Mine");
    SaveMacroWindow window(commands(), KeyboardCommands::macroCommand(Macros::newId()), m_window.get());
    const auto *ok = window.findChild<QPushButton *>("ok");
    auto *name = window.findChild<QLineEdit *>("name");
    auto *problem = window.findChild<QLabel *>("problem");
    QVERIFY(!ok->isEnabled() && problem->text().isEmpty());
    name->setText(" Mine ");
    QVERIFY(!ok->isEnabled());
    QCOMPARE(problem->text(), QString("There is already a macro with this name."));
    name->setText("Mine too");
    QVERIFY(ok->isEnabled() && problem->text().isEmpty());
    QCOMPARE(macros().all().size(), 1);
    // One key: another takes its place, and the button that takes it away stays, gray without one.
    auto *rows = window.findChild<KeyRows *>();
    QCOMPARE(rows->keys().constBegin().value(), QList<QKeySequence>{key("Ctrl+M, 2")});  // "Mine" has Ctrl+M, 1
    window.show();
    const auto remove = [rows] {
        QCoreApplication::processEvents();  // the layout shows its new buttons
        QList<QPushButton *> shown;
        for (QPushButton *each : rows->findChildren<QPushButton *>()) {
            if (each != rows->addButton() && !each->isHidden())
                shown += each;
        }
        return shown;
    };
    const auto give = [rows](const QKeySequence &key) {
        QTimer::singleShot(0, rows, [key] {
            QWidget *asks = CWindowBlocker::current();
            QTest::keyClick(asks, key[0].key(), key[0].keyboardModifiers());
            for (QPushButton *button : asks->findChildren<QPushButton *>()) {
                if (button->text().remove('&') == "OK")
                    button->click();
            }
        });
        rows->addButton()->click();
    };
    QVERIFY(remove().size() == 1 && remove().constFirst()->isEnabled());
    remove().constFirst()->click();
    QVERIFY(rows->keys().constBegin().value().isEmpty());
    QVERIFY(remove().size() == 1 && !remove().constFirst()->isEnabled());
    give(key("Ctrl+Alt+F8"));
    give(key("Ctrl+Alt+F9"));
    QCOMPARE(rows->keys().constBegin().value(), QList<QKeySequence>{key("Ctrl+Alt+F9")});
    QVERIFY(remove().size() == 1 && remove().constFirst()->isEnabled());
    remove().constFirst()->click();
    QVERIFY(rows->keys().constBegin().value().isEmpty());
    QVERIFY(remove().size() == 1 && !remove().constFirst()->isEnabled());
}

void TestMacros::aNewMacroGetsTheFirstFreeNumber()
{
    use(Command::StartRecording);
    type("ab");
    use(Command::StopRecording);
    const auto keyOf = [this](const QString &name) {
        for (const Macro &each : macros().all()) {
            if (each.name == name)
                return commands().keys(KeyboardCommands::macroCommand(each.id));
        }
        return QList<QKeySequence>{key("Ctrl+Alt+F12")};
    };
    for (const char *name : {"A", "B", "C"})
        save(name);
    QCOMPARE(keyOf("A"), QList<QKeySequence>{key("Ctrl+M, 1")});
    QCOMPARE(keyOf("B"), QList<QKeySequence>{key("Ctrl+M, 2")});
    QCOMPARE(keyOf("C"), QList<QKeySequence>{key("Ctrl+M, 3")});
    // B goes: C keeps its number, and the next new macro gets that of B.
    QList<Macro> kept = macros().all();
    kept.removeIf([](const Macro &each) { return each.name == "B"; });
    commands().changeMacros(kept, {});
    QCOMPARE(keyOf("C"), QList<QKeySequence>{key("Ctrl+M, 3")});
    save("D");
    QCOMPARE(keyOf("D"), QList<QKeySequence>{key("Ctrl+M, 2")});
    // A key the user gives instead leaves the number free.
    save("E", key("Ctrl+Alt+F8"));
    QCOMPARE(keyOf("E"), QList<QKeySequence>{key("Ctrl+Alt+F8")});
    for (const char *name : {"F", "G", "H", "I", "J", "K"})
        save(name);
    QCOMPARE(keyOf("F"), QList<QKeySequence>{key("Ctrl+M, 4")});
    QCOMPARE(keyOf("K"), QList<QKeySequence>{key("Ctrl+M, 9")});
    // The tenth numbered macro: no key.
    save("L");
    QVERIFY(keyOf("L").isEmpty());
    // All nine are in use.
    QVERIFY(SaveMacroWindow::firstFreeKey(commands(), KeyboardCommands::macroCommand(Macros::newId())).isEmpty());
}

void TestMacros::theNumberedKeysRunTheirMacro()
{
    use(Command::StartRecording);
    type("ab");
    use(Command::StopRecording);
    save("First");
    fill("");
    use(Command::StartRecording);
    type("cd");
    use(Command::StopRecording);
    save("Second");
    m_window->activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
    fill("");
    press(Qt::Key_M, Qt::ControlModifier);
    press(Qt::Key_2);
    QCOMPARE(text(), QByteArray("cd"));
    press(Qt::Key_M, Qt::ControlModifier);
    press(Qt::Key_1);
    QCOMPARE(text(), QByteArray("cdab"));
}

void TestMacros::markHasAPairOfKeys()
{
    QCOMPARE(commands().defaultKeys("Search/Mark..."), QList<QKeySequence>{key("Ctrl+M, Ctrl+M")});
    QCOMPARE(commands().keys("Search/Mark..."), QList<QKeySequence>{key("Ctrl+M, Ctrl+M")});
    QVERIFY(!commands().isUsedInMainWindow(key("Ctrl+Shift+M")));
}

void TestMacros::aMacroInAMacro()
{
    use(Command::StartRecording);
    type("ab");
    use(Command::StopRecording);
    save("Inner");
    fill("");
    use(Command::StartRecording);
    type("1");
    item("Inner")->trigger();
    type("2");
    use(Command::StopRecording);
    QCOMPARE(text(), QByteArray("1ab2"));
    macros().setAll({});
    fill("");
    use(Command::PlayMacro);
    QCOMPARE(text(), QByteArray("1ab2"));
}

void TestMacros::aKeyOfAMacroIsInUse()
{
    use(Command::StartRecording);
    type("ab");
    use(Command::StopRecording);
    save("Mine", key("Ctrl+Alt+F8"));
    const QString id = KeyboardCommands::macroCommand(macros().all().first().id);
    bool isFound = false;
    for (const CShortcutProgram::Action &each : commands().actions()) {
        if (each.id == id) {
            isFound = true;
            QVERIFY(each.isHidden);
            QCOMPARE(each.name, QString("Mine"));
        }
    }
    QVERIFY(isFound);
    QCOMPARE(commands().keys(id), QList<QKeySequence>({key("Ctrl+Alt+F8")}));
}

void TestMacros::theFileHoldsTheMacros()
{
    use(Command::StartRecording);
    type("ab");
    use(Command::Uppercase);
    commands().action("Custom text/dash")->trigger();
    use(Command::StopRecording);
    save("Mine", key("Ctrl+Alt+F8"));
    const QJsonObject parts = shortcuts_file::parts(commands());
    const QJsonObject macro = parts["Macros"].toArray().first().toObject();
    QCOMPARE(macro["Name"].toString(), QString("Mine"));
    QCOMPARE(macro["Keys"].toArray(), QJsonArray{"Ctrl+Alt+F8"});
    QCOMPARE(macro["Steps"].toArray(), (QJsonArray{QJsonObject{{"Text", "ab"}}, QJsonObject{{"Command", "Edit/Convert Case to/UPPERCASE"}},
                                                   QJsonObject{{"Custom text", QString(QChar(0x2014))}}}));
    QVERIFY(!parts["Shortcuts"].toObject().contains(KeyboardCommands::macroCommand(macros().all().first().id)));
    // The same one is not doubled.
    import(parts);
    QCOMPARE(macros().all().size(), 1);
    // On another computer the custom text has another id.
    const MacroSteps steps = macros().all().first().steps;
    macros().setAll({});
    int skipped = 0;
    import(parts, &skipped);
    QCOMPARE(skipped, 0);
    QCOMPARE(macros().all().size(), 1);
    QCOMPARE(macros().all().first().steps, steps);
    QCOMPARE(commands().keys(KeyboardCommands::macroCommand(macros().all().first().id)), QList<QKeySequence>({key("Ctrl+Alt+F8")}));
}

void TestMacros::anImportAddsMacros()
{
    use(Command::StartRecording);
    type("ab");
    use(Command::StopRecording);
    save("Mine", key("Ctrl+Alt+F8"));
    const auto file = [](const QString &name, const QString &typed, const QJsonArray &keys, const QString &submenu = {}) {
        QJsonObject macro{{"Name", name}, {"Keys", keys}, {"Steps", QJsonArray{QJsonObject{{"Text", typed}}}}};
        if (!submenu.isEmpty())
            macro["Submenu"] = submenu;
        return QJsonObject{{"Macros", QJsonArray{macro}}};
    };
    const auto keysOf = [this](const QString &name) {
        const Macro *macro = macros().named(name);
        return macro == nullptr ? QString("none") : QKeySequence::listToString(commands().keys(KeyboardCommands::macroCommand(macro->id)), QKeySequence::PortableText);
    };
    // Another macro with the name gets a number, and the key of the file.
    import(file("Mine", "cd", {"Ctrl+Alt+F8"}));
    QCOMPARE(macros().all().size(), 2);
    QCOMPARE(keysOf("Mine"), QString());
    QCOMPARE(keysOf("Mine (2)"), QString("Ctrl+Alt+F8"));
    // The same file again adds nothing.
    import(file("Mine", "cd", {"Ctrl+Alt+F8"}));
    QCOMPARE(macros().all().size(), 2);
    import(file("Other", "ef", {"Ctrl+Alt+F8"}, "Group"));
    QCOMPARE(keysOf("Mine (2)"), QString());
    QCOMPARE(keysOf("Other"), QString("Ctrl+Alt+F8"));
    QVERIFY(item("Other") == nullptr);
    QVERIFY(item("Group") != nullptr && item("Group")->menu() != nullptr);
    QCOMPARE(item("Group")->menu()->actions().first()->text(), QString("Other"));
    // What isn't in the file keeps its keys.
    import(file("New", "gh", {"Ctrl+Alt+F9"}));
    QCOMPARE(macros().all().size(), 4);
    QCOMPARE(keysOf("Other"), QString("Ctrl+Alt+F8"));
    QCOMPARE(keysOf("New"), QString("Ctrl+Alt+F9"));
    // Of more keys the first; one that is here gets the key of the file.
    import(file("Newest", "ij", {"Ctrl+Alt+F10", "Ctrl+Alt+F11"}));
    QCOMPARE(keysOf("Newest"), QString("Ctrl+Alt+F10"));
    import(file("Newest", "ij", {"Ctrl+Alt+F12"}));
    QCOMPARE(keysOf("Newest"), QString("Ctrl+Alt+F12"));
    // What is damaged is left out.
    int skipped = 0;
    import(QJsonObject{{"Macros", QJsonArray{"no macro", QJsonObject{{"Name", "Empty"}, {"Steps", QJsonArray()}}}}}, &skipped);
    QCOMPARE(skipped, 2);
    QCOMPARE(macros().all().size(), 5);
}

QTEST_MAIN(TestMacros)
#include "test_macros.moc"
