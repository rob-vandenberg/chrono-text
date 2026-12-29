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
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "keyboard_commands.h"
#include "main_window.h"
#include "menu_table.h"
#include "us_keyboard.h"
#include "chrono/sections_window/pages/c_keyboard_shortcuts_section.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QApplication>
#include <QLabel>
#include <QPushButton>
#include <QSettings>
#include <QTemporaryDir>
#include <QTimer>
#include <QUrl>
#include <QtTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_keyboard_shortcuts.cpp 2.0.202

// --- Version history ----------------------------------------------------
// v2.0.202: The names of all commands of the recent files
// v2.0.199: A shortcut with Shift and a sign is kept by its key: Ctrl+Shift+8 (D-014)
// v2.0.194: Ctrl+Shift+R starts and stops recording (D-009)
// v1.2.156: The boxes are a CDialogBox
// v1.0.133: Uses the Chrono C++ library
// v0.2.120: A key of the number pad is named Num5
// v0.2.119: A default can be a pair of keys, never in the way of another
// v0.2.111: The question about a key in use is a window of its own
// v0.2.106: The menu Macro
// v0.2.103: The window that asks for the key has OK
// v0.2.97: The title of the messages
// v0.2.96: The shortcuts have a window of their own
// v0.2.94: Mark
// v0.2.83: F8 is Focus on Another View now
// v0.2.82: Another free key: Ctrl+Num+7 chooses the 7th tab
// v0.2.76: Ctrl+K belongs to a command now
// v0.2.73: Find in Files
// v0.1.59: The clearer names in Settings
// v0.1.52: The sub-section Custom
// v0.1.49: Replace... is in the list
// v0.1.45: The commands of the Search menu
// v0.0.37: The menu Help
// v0.0.36: The sub-sections
// v0.0.31: Initial release

namespace {

const QString save = QStringLiteral("File/Save");
const QString saveCopy = QStringLiteral("File/Save a Copy As...");
const QString undo = QStringLiteral("Edit/Undo");
const QString deleteLine = QStringLiteral("Text area/LINEDELETE");
const QString duplicate = QStringLiteral("Text area/SELECTIONDUPLICATE");

QKeySequence key(const char *text)
{
    return QKeySequence(QString::fromLatin1(text), QKeySequence::PortableText);
}

struct Seen {
    QString title;
    QString text;
    QString more;
    QString defaultButton;
    QStringList buttons;
};

// Looks at the next box and presses a key in it, or clicks a button when `press` is 0.
void answerNextBox(QObject *context, Seen &seen, int press, Qt::KeyboardModifiers modifiers = Qt::NoModifier, const QString &button = QString())
{
    QTimer::singleShot(0, context, [&seen, press, modifiers, button] {
        auto *box = qobject_cast<CDialogBox *>(CWindowBlocker::current());
        QVERIFY(box != nullptr);
        const QPushButton *usual = box->pushButton(box->defaultButton());
        seen = {box->windowTitle(), box->text(), {}, usual != nullptr ? usual->text().remove('&') : QString(), {}};
        for (QPushButton *each : buttonsOf(*box))
            seen.buttons << each->text().remove('&');
        if (press != 0) {
            QTest::keyClick(buttonsOf(*box).constFirst(), static_cast<Qt::Key>(press), modifiers);
        } else {
            for (QPushButton *each : buttonsOf(*box)) {
                if (each->text().remove('&') == button)
                    each->click();
            }
        }
        if (box->isVisible()) {
            box->reject();
            QFAIL("the box stayed open");
        }
    });
}

// Presses keys in the window that asks for a new one, looks at it, and clicks a button.
void answerKeyWindow(QObject *context, Seen &seen, const QList<QKeyCombination> &pressed, const QString &button)
{
    QTimer::singleShot(0, context, [&seen, pressed, button] {
        auto *window = qobject_cast<CDialogBox *>(CWindowBlocker::current());
        QVERIFY(window != nullptr);
        for (const QKeyCombination each : pressed)
            QTest::keyClick(window, each.key(), each.keyboardModifiers());
        seen = {window->windowTitle(), window->text(), window->findChild<QLabel *>("problem")->text(), {}, {}};
        for (QPushButton *each : window->findChildren<QPushButton *>()) {
            if (each->isEnabled())
                seen.buttons << each->text();
        }
        for (QPushButton *each : window->findChildren<QPushButton *>()) {
            if (each->text() == button)
                each->click();
        }
        if (window->isVisible()) {
            window->reject();
            QFAIL("the window stayed open");
        }
    });
}

} // namespace

class TestKeyboardShortcuts : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        setUpApplication();
        useUsKeyboard();
    }
    void init();
    void cleanup();

    void everyWorkingCommandIsInTheListOnce();
    void noDefaultKeyIsAmbiguousOrReserved();
    void aRowShowsEachKeyWithItsButtons();
    void theColumnsStandUnderOneAnother();
    void plusAsksForAKeyAndUsesItAtOnce();
    void escCancelsTheQuestion();
    void aKeyInUseIsReassignedOnlyWhenAsked();
    void aReservedKeyIsRefused_data();
    void aReservedKeyIsRefused();
    void revertAndRestoreDefaults();
    void theTextAreaFollowsItsKeys();
    void theKeysAreKeptForTheNextStart();
    void aDamagedSettingsFileGivesNoAmbiguousKey();
    void aNewDefaultKeyLeavesTheKeysOfTheUser_data();
    void aNewDefaultKeyLeavesTheKeysOfTheUser();

private:
    void startProgram();
    CShortcutProgram &commands() const { return m_window->keyboardCommands(); }
    ScintillaEditBase *area() const { return m_window->textArea(); }
    QByteArray text() const { return m_window->documentTabs()->current()->bytes(); }

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<MainWindow> m_window;
    std::unique_ptr<CKeyboardShortcutsSection> m_section;
};

void TestKeyboardShortcuts::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    startProgram();
}

void TestKeyboardShortcuts::cleanup()
{
    // The text area's keys belong to the whole program: the next test starts with the default ones.
    m_section->restoreDefaults();
    m_section.reset();
    m_window.reset();
    m_settings.reset();
    m_folder.reset();
}

void TestKeyboardShortcuts::startProgram()
{
    m_section.reset();
    m_window.reset();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.conf"), QSettings::IniFormat);
    m_window = std::make_unique<MainWindow>(m_settings.get(), QString());
    m_section = std::make_unique<CKeyboardShortcutsSection>(commands());
    m_window->show();
}

void TestKeyboardShortcuts::everyWorkingCommandIsInTheListOnce()
{
    QSet<QString> ids;
    QStringList groups;
    QStringList subSections;
    QHash<QString, QString> names;
    for (const CShortcutProgram::Action &action : commands().actions()) {
        QVERIFY2(!ids.contains(action.id), qPrintable(action.id));
        QVERIFY2(!action.name.isEmpty(), qPrintable(action.id));
        ids.insert(action.id);
        names.insert(action.id, action.name);
        if (groups.isEmpty() || groups.last() != action.group)
            groups << action.group;
        if (subSections.isEmpty() || subSections.last() != action.subSection)
            subSections << action.subSection;
    }
    QCOMPARE(subSections, QStringList({"File", "Edit", "Search", "View", "Encoding", "Language", "Text area", "Settings", "Other", "Custom"}));
    QCOMPARE(groups, QStringList({"File", "Edit", "Search", "View", "Encoding", "Language", "Text area", "Settings menu", "Settings windows", "Macro", "Help", "User-interface scaling", "Custom"}));
    QCOMPARE(names.value(save), QString("Save"));
    QCOMPARE(names.value("Edit/Convert Case to/UPPERCASE"), QString::fromUtf8("Convert Case to › UPPERCASE"));
    QCOMPARE(names.value(duplicate), QString("Duplicate the selection or the line"));
    for (const char *recent : {"File/Restore Recent Closed File", "File/Open All Recent Files", "File/Empty Recent Files List"})
        QVERIFY2(ids.contains(recent), recent);
    QVERIFY(ids.contains("Encoding/Convert to UTF-8"));
    QVERIFY(ids.contains("Settings/Preferences..."));
    QVERIFY(ids.contains("Search/Find Previous"));
    QVERIFY(ids.contains("Search/Replace..."));
    QVERIFY(ids.contains("Search/Find in Files..."));
    QVERIFY(ids.contains("Search/Mark..."));
    QVERIFY(ids.contains("Search/Jump Down/Find Mark"));
}

void TestKeyboardShortcuts::noDefaultKeyIsAmbiguousOrReserved()
{
    QList<std::pair<QKeySequence, QString>> seen;
    for (const CShortcutProgram::Action &action : commands().actions()) {
        for (const QKeySequence &each : commands().defaultKeys(action.id)) {
            QVERIFY(each.count() == 1 || CKeyPairs::isPair(each));  // a pair: Mark...
            QVERIFY2(!commands().isReserved(action.id, each), qPrintable(each.toString()));
            for (const auto &[other, owner] : seen)
                QVERIFY2(!commands().isInTheWay(each, other) || commands().mayShareKey(action.id, owner), qPrintable(each.toString() + ": " + action.id + ", " + owner));
            seen.append({each, action.id});
        }
    }
}

void TestKeyboardShortcuts::aRowShowsEachKeyWithItsButtons()
{
    QCOMPARE(m_section->title(), QString("Keyboard shortcuts"));
    QCOMPARE(m_section->shownKeys(undo), QStringList({"Ctrl+Z", "Alt+Backspace"}));
    QVERIFY(m_section->addButton(undo) != nullptr);
    QVERIFY(m_section->removeButton(undo, 1) != nullptr);
    QVERIFY(m_section->removeButton(undo, 2) == nullptr);
    QVERIFY(m_section->shownKeys(saveCopy).isEmpty());
    QVERIFY(m_section->removeButton(saveCopy, 0) == nullptr);
    m_section->removeButton(undo, 0)->click();
    QCOMPARE(m_section->shownKeys(undo), QStringList({"Alt+Backspace"}));
    QCOMPARE(m_window->actionFor(Command::Undo)->shortcuts(), QList<QKeySequence>({key("Alt+Backspace")}));
    QVERIFY(m_section->hasChanges());
}

void TestKeyboardShortcuts::theColumnsStandUnderOneAnother()
{
    m_section->resize(560, m_section->sizeHint().height());
    m_section->show();
    QCoreApplication::processEvents();
    const auto label = [this](const QString &id) {
        for (QLabel *each : m_section->addButton(id)->parentWidget()->findChildren<QLabel *>()) {
            if (each->isVisible() && (each->text() == "no key" || !each->wordWrap()))
                return each;
        }
        return static_cast<QLabel *>(nullptr);
    };
    QCOMPARE(label(saveCopy)->text(), QString("no key"));
    QCOMPARE(label(saveCopy)->x(), label(save)->x());
    QCOMPARE(m_section->addButton(saveCopy)->x(), m_section->addButton(save)->x());
    // The key stands level with its buttons, at the top, also beside a name of two lines.
    const QString longName = QStringLiteral("File/Close Multiple Documents/Close All but Active Document");
    QVERIFY(m_section->addButton(longName)->parentWidget()->height() > m_section->addButton(save)->parentWidget()->height());
    QCOMPARE(label(longName)->y(), 0);
    QCOMPARE(m_section->addButton(longName)->y(), 0);
    m_section->hide();
}

void TestKeyboardShortcuts::plusAsksForAKeyAndUsesItAtOnce()
{
    Seen seen;
    answerKeyWindow(this, seen, {Qt::CTRL | Qt::Key_F9}, "OK");
    m_section->addButton(saveCopy)->click();
    QCOMPARE(seen.title, QString("Press the new key"));
    QCOMPARE(seen.text, QString("Press a key for \"Save a Copy As...\""));
    QCOMPARE(seen.buttons, QStringList({"OK", "Cancel"}));
    QCOMPARE(m_section->shownKeys(saveCopy), QStringList({"Ctrl+F9"}));
    QCOMPARE(m_window->actionFor(Command::SaveCopyAs)->shortcut(), key("Ctrl+F9"));
    // A menu command answers to its new key, and no longer to the removed one.
    const QString fresh = QStringLiteral("File/New");
    m_section->assign(fresh, key("F9"));
    m_section->removeButton(fresh, 0)->click();
    m_window->activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
    const int tabs = m_window->documentTabs()->count();
    QTest::keyClick(area(), Qt::Key_N, Qt::ControlModifier);
    QCOMPARE(m_window->documentTabs()->count(), tabs);
    QTest::keyClick(area(), Qt::Key_F9);
    QCOMPARE(m_window->documentTabs()->count(), tabs + 1);
}

void TestKeyboardShortcuts::escCancelsTheQuestion()
{
    Seen seen;
    answerKeyWindow(this, seen, {Qt::CTRL | Qt::Key_F9}, "Cancel");
    m_section->addButton(saveCopy)->click();
    QVERIFY(m_section->shownKeys(saveCopy).isEmpty());
    QTimer::singleShot(0, this, [] { QTest::keyClick(CWindowBlocker::current(), Qt::Key_Escape); });
    m_section->addButton(saveCopy)->click();
    QVERIFY(m_section->shownKeys(saveCopy).isEmpty());
    QVERIFY(!m_section->hasChanges());
}

void TestKeyboardShortcuts::aKeyInUseIsReassignedOnlyWhenAsked()
{
    Seen seen;
    answerNextBox(this, seen, 0, {}, "Cancel");
    m_section->assign(saveCopy, key("Ctrl+D"));
    QCOMPARE(seen.title, QString("Keyboard Shortcuts"));
    QCOMPARE(seen.text, QString("This key has already been assigned to \"Duplicate the selection or the line\"!\nAre you sure you want to re-assign it to \"File > Save a Copy As...\"?"));
    QCOMPARE(seen.defaultButton, QString("Cancel"));
    QVERIFY(!m_section->hasChanges());
    answerNextBox(this, seen, 0, {}, "OK");
    m_section->assign(saveCopy, key("Ctrl+D"));
    QCOMPARE(m_section->shownKeys(saveCopy), QStringList({"Ctrl+D"}));
    QVERIFY(m_section->shownKeys(duplicate).isEmpty());
    // The same key of the keyboard, which Qt reports by the character it gives with Shift.
    answerNextBox(this, seen, 0, {}, "Cancel");
    m_section->assign(saveCopy, key("Ctrl+Shift+}"));
    QVERIFY2(seen.text.startsWith("This key has already been assigned to"), qPrintable(seen.text));
}

void TestKeyboardShortcuts::aReservedKeyIsRefused_data()
{
    QTest::addColumn<QString>("pressed");
    QTest::newRow("a letter") << "A";
    QTest::newRow("a capital") << "Shift+A";
    QTest::newRow("a digit of the number pad") << "Num+5";
    QTest::newRow("the letter of a menu") << "Alt+F";
}

void TestKeyboardShortcuts::aReservedKeyIsRefused()
{
    QFETCH(QString, pressed);
    Seen seen;
    const QKeySequence reserved(pressed, QKeySequence::PortableText);
    answerKeyWindow(this, seen, {reserved[0]}, "Cancel");
    m_section->addButton(saveCopy)->click();
    QCOMPARE(seen.buttons, QStringList({"Cancel"}));
    QCOMPARE(seen.more, QString("The %1 key is reserved and cannot be assigned.").arg(QString(pressed).replace("Num+", "Num")));
    QVERIFY(!m_section->hasChanges());
}

void TestKeyboardShortcuts::revertAndRestoreDefaults()
{
    m_section->assign(saveCopy, key("F9"));
    m_section->save();
    QVERIFY(!m_section->hasChanges());
    m_section->removeButton(save, 0)->click();
    m_section->revert();
    QCOMPARE(m_section->shownKeys(save), QStringList({"Ctrl+S"}));
    QCOMPARE(m_section->shownKeys(saveCopy), QStringList({"F9"}));
    m_section->restoreDefaults();
    QVERIFY(m_section->shownKeys(saveCopy).isEmpty());
    QVERIFY(m_section->hasChanges());
}

void TestKeyboardShortcuts::theTextAreaFollowsItsKeys()
{
    const auto fill = [this] {
        area()->send(SCI_SETTEXT, 0, reinterpret_cast<Scintilla::sptr_t>("one\ntwo\n"));
        area()->send(SCI_GOTOPOS, 0);
    };
    fill();
    m_section->removeButton(deleteLine, 0)->click();
    QTest::keyClick(area(), Qt::Key_L, Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(text(), QByteArray("one\ntwo\n"));
    for (const auto &[name, pressed, modifiers] : std::initializer_list<std::tuple<const char *, Qt::Key, Qt::KeyboardModifiers>>{
             {"Ctrl+Alt+K", Qt::Key_K, Qt::ControlModifier | Qt::AltModifier},
             {"F9", Qt::Key_F9, Qt::NoModifier},
             {"Meta+K", Qt::Key_K, Qt::MetaModifier},
             {"Ctrl+Num+0", Qt::Key_0, Qt::ControlModifier | Qt::KeypadModifier}}) {
        m_section->assign(deleteLine, key(name));
        fill();
        QTest::keyClick(area(), pressed, modifiers);
        QVERIFY2(text() == QByteArray("two\n"), name);
    }
    // In a tab opened later too.
    m_window->actionFor(Command::New)->trigger();
    fill();
    QTest::keyClick(area(), Qt::Key_F9);
    QCOMPARE(text(), QByteArray("two\n"));
}

void TestKeyboardShortcuts::theKeysAreKeptForTheNextStart()
{
    m_section->assign(saveCopy, key("Ctrl+Shift+F9"));
    m_section->removeButton(save, 0)->click();
    m_section->assign(deleteLine, key("F9"));
    m_section->save();
    startProgram();
    QCOMPARE(m_section->shownKeys(saveCopy), QStringList({"Ctrl+Shift+F9"}));
    QVERIFY(m_section->shownKeys(save).isEmpty());
    QCOMPARE(m_section->shownKeys(deleteLine), QStringList({"Ctrl+Shift+L", "F9"}));
    QCOMPARE(m_section->shownKeys(undo), QStringList({"Ctrl+Z", "Alt+Backspace"}));
    QVERIFY(!m_section->hasChanges());
    // Only what differs from the defaults is kept.
    m_settings->beginGroup("keyboard-shortcuts");
    QCOMPARE(m_settings->childKeys().size() + m_settings->childGroups().size(), 3);
    m_settings->endGroup();
}

void TestKeyboardShortcuts::aDamagedSettingsFileGivesNoAmbiguousKey()
{
    m_settings->setValue("keyboard-shortcuts/File%2FSave", "Ctrl+D nonsense A Esc F9");
    m_settings->setValue("keyboard-shortcuts/File%2FOpen...", "F9");
    startProgram();
    QCOMPARE(m_section->shownKeys("File/Open..."), QStringList({"F9"}));  // the first in the list has it
    QCOMPARE(m_section->shownKeys(save), QStringList({"Ctrl+D"}));
    QVERIFY(m_section->shownKeys(duplicate).isEmpty());
}

void TestKeyboardShortcuts::aNewDefaultKeyLeavesTheKeysOfTheUser_data()
{
    QTest::addColumn<QString>("command");
    QTest::addColumn<QStringList>("keys");
    QTest::newRow("a command") << save << QStringList({"Ctrl+S", "Ctrl+Shift+R"});
    QTest::newRow("the first of two keys") << save << QStringList({"Ctrl+S", "Ctrl+Shift+R, A"});
    QTest::newRow("the text area") << deleteLine << QStringList({"Ctrl+Shift+R"});
    QTest::newRow("a custom text") << "Custom text/dash" << QStringList({"Ctrl+Shift+R"});
}

// Ctrl+Shift+R came with 2.0.194.
void TestKeyboardShortcuts::aNewDefaultKeyLeavesTheKeysOfTheUser()
{
    QFETCH(const QString, command);
    QFETCH(const QStringList, keys);
    const QString startOrStop = QStringLiteral("Macro/Start or Stop Recording");
    QCOMPARE(m_section->shownKeys(startOrStop), QStringList({"Ctrl+Shift+R"}));
    QString kept = keys.join(' ');
    m_settings->setValue("keyboard-shortcuts/" + QString::fromLatin1(QUrl::toPercentEncoding(command)), kept.replace(", ", ","));
    startProgram();
    QCOMPARE(m_section->shownKeys(command), keys);
    QVERIFY(m_section->shownKeys(startOrStop).isEmpty());
    QVERIFY(!m_section->hasChanges());
    m_section->restoreDefaults();
    QCOMPARE(m_section->shownKeys(startOrStop), QStringList({"Ctrl+Shift+R"}));
    QVERIFY(!m_section->shownKeys(command).contains("Ctrl+Shift+R"));
}

QTEST_MAIN(TestKeyboardShortcuts)
#include "test_keyboard_shortcuts.moc"
