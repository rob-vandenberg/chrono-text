// SPDX-License-Identifier: AGPL-3.0-only
//
// Tests of the shortcuts of two keys in a row.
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
#include "import_export/shortcuts_file.h"
#include "keyboard_commands.h"
#include "main_window.h"
#include "menu_table.h"
#include "preferences.h"
#include "search/incremental_bar.h"
#include "settings/appearance.h"
#include "chrono/look/scaled_style.h"
#include "chrono_library.h"
#include "chrono/sections_window/c_search_field.h"
#include "chrono/sections_window/c_settings_window.h"
#include "chrono/sections_window/c_window_look.h"
#include "chrono/sections_window/pages/c_key_catcher.h"
#include "chrono/sections_window/pages/c_reassign_words.h"
#include "chrono/sections_window/pages/c_keyboard_shortcuts_section.h"
#include "chrono/sections_window/pages/c_shortcuts_window.h"

#include <Scintilla.h>
#include <ScintillaEditBase.h>

#include <QAction>
#include <QInputMethodEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPainter>
#include <QProxyStyle>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QSignalSpy>
#include <QStyleFactory>
#include <QStyleOptionMenuItem>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QScopeGuard>
#include <QtTest>
#include <QTimer>
#include <QToolButton>

#include <algorithm>
#include <cmath>
#include <memory>

// --- Version ------------------------------------------------------------
// test_key_pairs.cpp 2.0.187

// --- Version history ----------------------------------------------------
// v2.0.187: One import and one export for every Chrono program
// v1.2.156: The boxes are a CDialogBox
// v1.0.137: The standard text area scaling is +1
// v1.0.133: Uses the Chrono C++ library
// v0.3.132: The smallest size of Keyboard Shortcuts is handed in
// v0.2.120: Keys of the number pad: their own commands and their names
// v0.2.113: The width of the question, and the colours in the window that asks for a key
// v0.2.111: A key in use can always be re-assigned; the question
// v0.2.109: Restore Defaults asks nothing about keys
// v0.2.105: The import of shortcuts has choices
// v0.2.103: Initial release

using namespace chrono_text;

namespace {

const QString fresh = QStringLiteral("File/New");
const QString save = QStringLiteral("File/Save");
const QString saveCopy = QStringLiteral("File/Save a Copy As...");
const QString findNext = QStringLiteral("Search/Find Next");
const QString deleteLine = QStringLiteral("Text area/LINEDELETE");
const QString uppercase = QStringLiteral("Edit/Convert Case to/UPPERCASE");
const QString larger = QStringLiteral("UI scaling/Larger");
const QString searchSettings = QStringLiteral("Settings window/Search settings");

QKeySequence key(const char *text)
{
    return QKeySequence(QString::fromLatin1(text), QKeySequence::PortableText);
}

QPushButton *buttonOf(const QWidget &window, const QString &text)
{
    for (QPushButton *each : window.findChildren<QPushButton *>()) {
        if (each->text().remove('&') == text)
            return each;
    }
    return nullptr;
}

// The box that CKeyQuestion::newKey() shows.
class KeyBox : public CDialogBox
{
public:
    KeyBox(const QString &action, CKeyQuestion::Judge judge, QWidget *parent)
        : CDialogBox("Press the new key", QString("Press a key for \"%1\"").arg(action), Type::Generic, {QString("OK"), QString("Cancel")}, parent)
    {
        setTextVisible(false);
        for (const Button &each : buttons())
            pushButton(each)->setFocusPolicy(Qt::NoFocus);
        setDefaultButton(QString("OK"));
        setEscapeButton(QString("Cancel"));
        m_catcher = new CKeyCatcher(*this, QString("OK"), std::move(judge));
    }
    QKeySequence keys() const { return m_catcher->keys(); }

private:
    CKeyCatcher *m_catcher;
};

// The box that CKeyQuestion::reassign() shows.
class ReassignBox : public CDialogBox
{
public:
    ReassignBox(const QKeySequence &key, const QList<CKeyQuestion::Owner> &owners, const QString &action)
        : ReassignBox(new CReassignWords(key, owners, action))
    {
    }

private:
    explicit ReassignBox(CReassignWords *words)
        : CDialogBox("Title", words->text(), Type::Warning, {QString("OK"), QString("Cancel")}, nullptr)
    {
        setTextVisible(false);
        setPart(words);
        setDefaultButton(QString("Cancel"));
        setEscapeButton(QString("Cancel"));
    }
};

} // namespace

class TestKeyPairs : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpApplication(); }
    void init();
    void cleanup();

    void aPairRunsItsCommandAndTheStatusBarWaits();
    void aKeyThatMakesNoPairDoesNothing();
    void escAClickAndAnotherTabEndTheWaiting();
    void aKeyHeldDownCountsOnce();
    void theMenuAndTheTextAreaShareAFirstKey();
    void aPanelAndAFieldFollowTheRulesOfASingleKey();
    void theSearchBarTakesThePairOfFindNext();
    void anInputMethodTypesNothingWhileItWaits();
    void theWindowsOfTheSettingsHavePairsToo();
    void aKeyOfTheNumberPadRunsItsOwnCommand();
    void aKeyOfTheNumberPadHasOneName();

    void theWindowShowsTheKeysPressed();
    void enterIsAKeyOnlyWhenNothingStandsThere();
    void whatIsInTheWayIsSaidAtOnce();
    void aTakenPairIsAskedFor();
    void theFirstKeyOfTwoCanBeTakenAway();
    void theQuestionHasRoomForEveryName();
    void theQuestionIsAsWideAsItsText();
    void whatIsInTheWayStandsOut_data();
    void whatIsInTheWayStandsOut();
    void restoreDefaultsTakesThePairsInItsWay();

    void menusHintsAndPagesShowThePair();
    void pairsAreKeptForTheNextStart_data();
    void pairsAreKeptForTheNextStart();
    void aDamagedFileGivesNoAmbiguousPair();
    void theFileOfTheShortcutsHoldsPairs();

private:
    void startProgram();
    // Gives the command these keys, and takes away what is in their way, such as the default Ctrl+K.
    void give(const QString &id, const QList<QKeySequence> &keys);
    void pressKeys(const QKeySequence &keys, QWidget *widget = nullptr);
    KeyboardCommands &commands() const { return m_window->keyboardCommands(); }
    ScintillaEditBase *area() const { return m_window->textArea(); }
    QByteArray text() const { return m_window->documentTabs()->current()->bytes(); }
    void fill(const char *text) const;
    QString status() const { return m_window->statusBar()->currentMessage(); }
    QAction *action(Command command) const { return m_window->actionFor(command); }

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<MainWindow> m_window;
};

void TestKeyPairs::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    startProgram();
}

void TestKeyPairs::cleanup()
{
    // The text area's keys belong to the whole program: the next test starts with the default ones.
    CShortcutProgram::Keys defaults;
    for (const CShortcutProgram::Action &each : commands().actions())
        defaults.insert(each.id, commands().defaultKeys(each.id));
    commands().setKeys(defaults);
    m_window.reset();
    m_settings.reset();
    m_folder.reset();
}

void TestKeyPairs::startProgram()
{
    m_window.reset();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.conf"), QSettings::IniFormat);
    m_window = std::make_unique<MainWindow>(m_settings.get(), QString());
    m_window->show();
    m_window->activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
    area()->setFocus();
}

void TestKeyPairs::give(const QString &id, const QList<QKeySequence> &keys)
{
    CShortcutProgram::Keys changes{{id, keys}};
    for (const CShortcutProgram::Action &each : commands().actions()) {
        if (each.id == id)
            continue;
        QList<QKeySequence> left = commands().keys(each.id);
        const auto removed = left.removeIf([&](const QKeySequence &own) {
            return std::any_of(keys.cbegin(), keys.cend(),
                               [&](const QKeySequence &key) { return key.count() != own.count() && commands().isInTheWay(own, key); });
        });
        if (removed > 0)
            changes.insert(each.id, left);
    }
    commands().setKeys(changes);
}

void TestKeyPairs::pressKeys(const QKeySequence &keys, QWidget *widget)
{
    for (uint place = 0; place < static_cast<uint>(keys.count()); ++place)
        QTest::keyClick(widget != nullptr ? widget : QApplication::focusWidget(), keys[place].key(), keys[place].keyboardModifiers());
}

void TestKeyPairs::fill(const char *text) const
{
    area()->send(SCI_SETTEXT, 0, reinterpret_cast<Scintilla::sptr_t>(text));
    area()->send(SCI_GOTOPOS, 0);
}

void TestKeyPairs::aPairRunsItsCommandAndTheStatusBarWaits()
{
    give(saveCopy, {key("Ctrl+K, N")});
    QSignalSpy ran(action(Command::SaveCopyAs), &QAction::triggered);
    disconnect(action(Command::SaveCopyAs), &QAction::triggered, m_window.get(), nullptr);
    pressKeys(key("Ctrl+K"));
    QCOMPARE(status(), QString("Ctrl+K was pressed. Waiting for the second key..."));
    QCOMPARE(ran.count(), 0);
    pressKeys(key("N"));
    QCOMPARE(ran.count(), 1);
    QCOMPARE(status(), QString());
    QCOMPARE(text(), QByteArray());
    // And the keys do what they always did again.
    pressKeys(key("N"));
    QCOMPARE(text(), QByteArray("n"));
    // A gray command: nothing happens, as with a single key.
    action(Command::SaveCopyAs)->setEnabled(false);
    pressKeys(key("Ctrl+K, N"));
    QCOMPARE(ran.count(), 1);
    QCOMPARE(text(), QByteArray("n"));
}

void TestKeyPairs::aKeyThatMakesNoPairDoesNothing()
{
    give(saveCopy, {key("Ctrl+K, N")});
    const int tabs = m_window->documentTabs()->count();
    pressKeys(key("Ctrl+K, X"));
    QCOMPARE(status(), QString("Ctrl+K, X is no shortcut"));
    QCOMPARE(text(), QByteArray());
    pressKeys(key("Ctrl+K, Ctrl+N"));  // New, as a single key
    QCOMPARE(m_window->documentTabs()->count(), tabs);
    QCOMPARE(status(), QString("Ctrl+K, Ctrl+N is no shortcut"));
    // Keys that other parts of the window take by themselves.
    pressKeys(key("Ctrl+K, Ctrl+Tab"));
    QCOMPARE(status(), QString("Ctrl+K, Ctrl+Tab is no shortcut"));
    pressKeys(key("Ctrl+K, F10"));
    QCoreApplication::processEvents();
    QVERIFY(area()->hasFocus());
    // Shift and the like are no keys.
    pressKeys(key("Ctrl+K"));
    QTest::keyClick(area(), Qt::Key_Shift);
    QVERIFY(commands().pairs()->isWaiting());
}

void TestKeyPairs::escAClickAndAnotherTabEndTheWaiting()
{
    give(saveCopy, {key("Ctrl+K, N")});
    const auto begin = [this] {
        pressKeys(key("Ctrl+K"));
        return commands().pairs()->isWaiting();
    };
    QVERIFY(begin());
    pressKeys(key("Esc"));
    QVERIFY(!commands().pairs()->isWaiting());
    QCOMPARE(status(), QString());
    QVERIFY(begin());
    QTest::mouseClick(area()->viewport(), Qt::LeftButton);
    QVERIFY(!commands().pairs()->isWaiting());
    QVERIFY(begin());
    action(Command::New)->trigger();
    QVERIFY(!commands().pairs()->isWaiting());
    QCOMPARE(status(), QString());
    area()->setFocus();
    QVERIFY(begin());
    QDialog other(m_window.get());
    other.show();
    other.activateWindow();
    QTRY_COMPARE(QApplication::activeWindow(), &other);
    QVERIFY(!commands().pairs()->isWaiting());
}

void TestKeyPairs::aKeyHeldDownCountsOnce()
{
    give(saveCopy, {key("Ctrl+K, Ctrl+K")});
    disconnect(action(Command::SaveCopyAs), &QAction::triggered, m_window.get(), nullptr);
    QSignalSpy ran(action(Command::SaveCopyAs), &QAction::triggered);
    const auto hold = [this](int pressed, Qt::KeyboardModifiers modifiers, const QString &letter) {
        for (const QEvent::Type type : {QEvent::ShortcutOverride, QEvent::KeyPress}) {
            QKeyEvent repeated(type, pressed, modifiers, letter, true);
            QCoreApplication::sendEvent(area(), &repeated);
        }
    };
    pressKeys(key("Ctrl+K"));
    hold(Qt::Key_K, Qt::ControlModifier, {});
    hold(Qt::Key_K, Qt::ControlModifier, {});
    QVERIFY(commands().pairs()->isWaiting());
    QCOMPARE(ran.count(), 0);
    // The second key neither runs the command again nor types.
    give(saveCopy, {key("Ctrl+K, N")});
    pressKeys(key("Ctrl+K"));
    QTest::keyPress(area(), Qt::Key_N);
    hold(Qt::Key_N, Qt::NoModifier, "n");
    hold(Qt::Key_N, Qt::NoModifier, "n");
    QTest::keyRelease(area(), Qt::Key_N);
    QCOMPARE(ran.count(), 1);
    QCOMPARE(text(), QByteArray());
}

void TestKeyPairs::theMenuAndTheTextAreaShareAFirstKey()
{
    give(uppercase, {key("Ctrl+K, Ctrl+C")});
    give(deleteLine, {key("Ctrl+K, Ctrl+X"), key("F9")});
    fill("one\ntwo\n");
    pressKeys(key("Ctrl+K, Ctrl+X"));
    QCOMPARE(text(), QByteArray("two\n"));
    area()->send(SCI_SELECTALL);
    pressKeys(key("Ctrl+K, Ctrl+C"));
    QCOMPARE(text(), QByteArray("TWO\n"));
    // A single key of the same command, and one that starts no pair, never wait.
    area()->send(SCI_GOTOPOS, 0);
    pressKeys(key("F9"));
    QCOMPARE(text(), QByteArray());
    // The first key alone does nothing of the text area.
    give(deleteLine, {key("Ctrl+Shift+L, Ctrl+X")});
    fill("one\n");
    pressKeys(key("Ctrl+Shift+L, Esc"));
    QCOMPARE(text(), QByteArray("one\n"));
}

void TestKeyPairs::aPanelAndAFieldFollowTheRulesOfASingleKey()
{
    give(saveCopy, {key("Ctrl+K, S")});
    give(uppercase, {key("Ctrl+K, Ctrl+C")});
    give(deleteLine, {key("Ctrl+K, Ctrl+X")});
    disconnect(action(Command::SaveCopyAs), &QAction::triggered, m_window.get(), nullptr);
    QSignalSpy ran(action(Command::SaveCopyAs), &QAction::triggered);
    fill("one\n");
    area()->send(SCI_SELECTALL);
    action(Command::DocumentList)->trigger();
    QWidget *panel = nullptr;
    for (QWidget *each : m_window->findChildren<QWidget *>()) {
        if (each->isVisible() && each->focusPolicy() != Qt::NoFocus && each->inherits("QTreeWidget"))
            panel = each;
    }
    QVERIFY(panel != nullptr);
    panel->setFocus();
    QVERIFY(panel->hasFocus());
    pressKeys(key("Ctrl+K, S"));
    QCOMPARE(ran.count(), 1);
    // What changes the text works in the text only.
    pressKeys(key("Ctrl+K, Ctrl+C"));
    pressKeys(key("Ctrl+K, Ctrl+X"));
    QCOMPARE(status(), QString("Ctrl+K, Ctrl+X is no shortcut"));
    QCOMPARE(text(), QByteArray("one\n"));
    // A field keeps the key it uses itself.
    give(saveCopy, {key("Ctrl+A, S")});
    give(QStringLiteral("Edit/Select All"), {});
    action(Command::IncrementalSearch)->trigger();
    auto *field = m_window->findChild<IncrementalBar *>()->findChild<QLineEdit *>();
    field->setFocus();
    pressKeys(key("Ctrl+A"), field);
    QVERIFY(!commands().pairs()->isWaiting());
    area()->setFocus();
    pressKeys(key("Ctrl+A, S"));
    QCOMPARE(ran.count(), 2);
}

void TestKeyPairs::theSearchBarTakesThePairOfFindNext()
{
    give(findNext, {key("Ctrl+K, F")});
    fill("one one one");
    action(Command::IncrementalSearch)->trigger();
    auto *bar = m_window->findChild<IncrementalBar *>();
    auto *field = bar->findChild<QLineEdit *>();
    QVERIFY(field->hasFocus());
    field->setText("one");
    QSignalSpy asked(bar, &IncrementalBar::searchAsked);
    QSignalSpy ran(action(Command::FindNext), &QAction::triggered);
    pressKeys(key("Ctrl+K, F"), field);
    QCOMPARE(asked.count(), 1);
    QCOMPARE(asked.first().first().toBool(), false);
    QCOMPARE(ran.count(), 0);
    QCOMPARE(field->text(), QString("one"));
}

void TestKeyPairs::anInputMethodTypesNothingWhileItWaits()
{
    give(saveCopy, {key("Ctrl+K, N")});
    disconnect(action(Command::SaveCopyAs), &QAction::triggered, m_window.get(), nullptr);
    QSignalSpy ran(action(Command::SaveCopyAs), &QAction::triggered);
    const auto typeText = [this](const QString &typed) {
        QInputMethodEvent event;
        event.setCommitString(typed);
        QCoreApplication::sendEvent(area(), &event);
    };
    pressKeys(key("Ctrl+K"));
    typeText("n");
    QCOMPARE(ran.count(), 1);
    pressKeys(key("Ctrl+K"));
    typeText(QString(QChar(0xe9)));
    QCOMPARE(text(), QByteArray());
    QVERIFY(!commands().pairs()->isWaiting());
    typeText("n");
    QCOMPARE(text(), QByteArray("n"));
}

void TestKeyPairs::aKeyOfTheNumberPadRunsItsOwnCommand()
{
    const auto zoom = [this] { return static_cast<int>(area()->send(SCI_GETZOOM)); };
    const auto pad = [this](Qt::Key key, Qt::KeyboardModifiers held = Qt::ControlModifier) { QTest::keyClick(area(), key, held | Qt::KeypadModifier); };
    // The keys of the main row run another command.
    give(uppercase, {key("Ctrl++")});
    give(deleteLine, {key("Ctrl+-")});
    fill("ab\ncd\n");
    area()->send(SCI_SETSEL, 0, 2);
    const int before = zoom();
    pad(Qt::Key_Plus);
    QCOMPARE(zoom(), before + 1);
    QCOMPARE(text(), QByteArray("ab\ncd\n"));
    pad(Qt::Key_Minus);
    pad(Qt::Key_Minus);
    QCOMPARE(zoom(), before - 1);
    QCOMPARE(text(), QByteArray("ab\ncd\n"));
    pad(Qt::Key_Slash);
    QCOMPARE(zoom(), 1);
    // And the other way round.
    QTest::keyClick(area(), Qt::Key_Plus, Qt::ControlModifier);
    QCOMPARE(text(), QByteArray("AB\ncd\n"));
    QTest::keyClick(area(), Qt::Key_Minus, Qt::ControlModifier);
    QCOMPARE(text(), QByteArray("cd\n"));
    QCOMPARE(zoom(), 1);
    // The tabs, and a key that the user gives.
    action(Command::New)->trigger();
    QCOMPARE(m_window->documentTabs()->current(), m_window->documentTabs()->documents()[1]);
    area()->setFocus();
    pad(Qt::Key_1);
    QCOMPARE(m_window->documentTabs()->current(), m_window->documentTabs()->documents()[0]);
    give(uppercase, {key("Alt+Num+5")});
    fill("ef");
    area()->send(SCI_SETSEL, 0, 2);
    pad(Qt::Key_5, Qt::AltModifier);
    QCOMPARE(text(), QByteArray("EF"));
    // Without Ctrl or Alt it types.
    area()->send(SCI_GOTOPOS, 2);
    pad(Qt::Key_5, Qt::NoModifier);
    pad(Qt::Key_Plus, Qt::NoModifier);
    QCOMPARE(text(), QByteArray("EF5+"));
}

void TestKeyPairs::aKeyOfTheNumberPadHasOneName()
{
    const QList<std::pair<const char *, const char *>> names{{"Ctrl+Num++", "Ctrl+Num+"}, {"Ctrl+Num+-", "Ctrl+Num-"}, {"Ctrl+Num+/", "Ctrl+Num/"},
                                                             {"Ctrl+Num+1", "Ctrl+Num1"}, {"Num+5", "Num5"}, {"Ctrl+Alt+Num+*", "Ctrl+Alt+Num*"},
                                                             {"Ctrl+M, Ctrl+Num+1", "Ctrl+M, Ctrl+Num1"}, {"Ctrl++", "Ctrl++"}, {"Num+Enter", "Num+Enter"}};
    for (const auto &[stored, shown] : names)
        QCOMPARE(CKeyQuestion::text(key(stored)), QString(shown));
    // The settings keep Qt's way of writing.
    QCOMPARE(KeyboardCommands::keysText({key("Ctrl+Num++")}), QString("Ctrl+Num++"));
    // The window that asks for a key.
    KeyBox asks(QStringLiteral("Zoom In"), [](const QKeySequence &) { return CKeyQuestion::Obstacle{}; }, nullptr);
    asks.show();
    QTest::keyClick(&asks, Qt::Key_Plus, Qt::ControlModifier | Qt::KeypadModifier);
    QCOMPARE(asks.findChild<QLabel *>("keys")->text(), QString("Ctrl+Num+"));
    // A menu.
    class Seen : public QProxyStyle
    {
    public:
        Seen() : QProxyStyle(QStyleFactory::create("Fusion")) {}
        void drawControl(ControlElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const override
        {
            if (const auto *item = qstyleoption_cast<const QStyleOptionMenuItem *>(option); element == CE_MenuItem && item != nullptr)
                texts.append(item->text);
            QProxyStyle::drawControl(element, option, painter, widget);
        }
        mutable QStringList texts;
    };
    auto *seen = new Seen;
    ScaledStyle style(seen);
    QStyleOptionMenuItem item;
    item.menuItemType = QStyleOptionMenuItem::Normal;
    item.rect = QRect(0, 0, 300, 30);
    item.text = QStringLiteral("Zoom &In\tCtrl+Num++");
    QImage picture(300, 30, QImage::Format_ARGB32);
    QPainter painter(&picture);
    style.drawControl(QStyle::CE_MenuItem, &item, &painter, nullptr);
    QCOMPARE(seen->texts, QStringList{"Zoom &In\tCtrl+Num+"});
    QCOMPARE(action(Command::ZoomIn)->shortcut(), key("Ctrl+Num++"));
}

void TestKeyPairs::theWindowsOfTheSettingsHavePairsToo()
{
    give(searchSettings, {key("Ctrl+K, F"), key("Ctrl+F8, F")});
    QSettings settings(m_folder->filePath("other.conf"), QSettings::IniFormat);
    Appearance appearance(settings, Theme::Light);
    Preferences preferences(*m_window, appearance, settings);
    preferences.open();
    CSettingsWindow *window = preferences.window();
    QVERIFY(window != nullptr);
    window->activateWindow();
    QTRY_COMPARE(QApplication::activeWindow(), window);
    window->cancelButton()->setFocus();
    pressKeys(key("Ctrl+F8"), window->cancelButton());
    QCOMPARE(status(), QString("Ctrl+F8 was pressed. Waiting for the second key..."));
    pressKeys(key("F"), window->cancelButton());
    QVERIFY(window->searchField()->hasFocus());
    QCOMPARE(window->searchField()->text(), QString());
    // The UI scaling; a change of its keys counts at once in an open window.
    const double before = window->cancelButton()->font().pointSizeF();
    give(larger, {key("Ctrl+F8, L")});
    pressKeys(key("Ctrl+F8, L"), window->searchField());
    QTRY_VERIFY(window->cancelButton()->font().pointSizeF() > before);
    QCOMPARE(window->searchField()->text(), QString());
    // Nothing of the main window.
    const int tabs = m_window->documentTabs()->count();
    give(fresh, {key("Ctrl+F8, N")});
    pressKeys(key("Ctrl+F8, N"), window->searchField());
    QCOMPARE(m_window->documentTabs()->count(), tabs);
    delete window;  // without its question about the changes
}

void TestKeyPairs::theWindowShowsTheKeysPressed()
{
    KeyBox window("New", [](const QKeySequence &) { return CKeyQuestion::Obstacle(); }, m_window.get());
    window.show();
    const auto *shown = window.findChild<QLabel *>("keys");
    QPushButton *ok = buttonOf(window, "OK");
    QCOMPARE(shown->text(), QString());
    QVERIFY(!ok->isEnabled());
    const QSize size = window.size();
    for (const auto &[pressed, expected] : {std::pair{"Ctrl+K", "Ctrl+K"}, {"T", "Ctrl+K, T"}, {"Ctrl+L", "Ctrl+L"}, {"Shift+Tab", "Ctrl+L, Shift+Tab"},
                                            {"Space", "Space"}}) {
        pressKeys(key(pressed), &window);
        QCOMPARE(shown->text(), QString(expected));
        QVERIFY(ok->isEnabled());
        QVERIFY(window.isVisible());  // never without OK
    }
    QCOMPARE(window.size(), size);
    pressKeys(key("Ctrl+K"), &window);
    QCOMPARE(window.keys(), key("Space, Ctrl+K"));
    pressKeys(key("Esc"), &window);
    QVERIFY(!window.isVisible());
    QVERIFY(window.clickedButton() != KeyBox::Button(QString("OK")));
    // Very long names: the window grows, and nothing is cut off.
    const QString name = QString("A very long name of a command").repeated(5);
    KeyBox full("New", [&name](const QKeySequence &) { return CKeyQuestion::Obstacle{CKeyQuestion::Obstacle::Kind::StartsPairs, {name, name, name}}; },
                    m_window.get());
    full.show();
    pressKeys(key("Ctrl+K"), &full);
    const auto *problem = full.findChild<QLabel *>("problem");
    QTRY_VERIFY(problem->height() >= problem->heightForWidth(problem->width()));
    QTRY_VERIFY(problem->geometry().bottom() < buttonOf(full, "OK")->parentWidget()->y());
}

void TestKeyPairs::enterIsAKeyOnlyWhenNothingStandsThere()
{
    using Kind = CKeyQuestion::Obstacle::Kind;
    KeyBox window("New", [](const QKeySequence &pressed) { return CKeyQuestion::Obstacle{pressed.count() == 1 ? Kind::Reserved : Kind::None, {}}; },
                      m_window.get());
    window.show();
    pressKeys(key("Return"), &window);
    QCOMPARE(window.keys(), key("Return"));
    pressKeys(key("Return"), &window);  // OK is gray
    QVERIFY(window.isVisible());
    QCOMPARE(window.keys(), key("Return"));
    pressKeys(key("Ctrl+Return"), &window);
    QCOMPARE(window.keys(), key("Return, Ctrl+Return"));
    pressKeys(key("Enter"), &window);
    QVERIFY(!window.isVisible());
    QVERIFY(window.clickedButton() == KeyBox::Button(QString("OK")));
}

void TestKeyPairs::whatIsInTheWayIsSaidAtOnce()
{
    give(saveCopy, {key("Ctrl+K, A"), key("F9")});
    const auto say = [this](const char *pressed, bool canHave) {
        const CKeyQuestion::Obstacle found = CKeyboardShortcutsSection::obstacle(commands(), {saveCopy, {}, "Save a Copy As..."}, key(pressed), {});
        return found.canBeTakenAway() == canHave ? CKeyQuestion::text(found, key(pressed)) : QString("wrong");
    };
    QCOMPARE(say("Ctrl+Alt+F9", true), QString());
    QCOMPARE(say("Ctrl+K, B", true), QString());
    QCOMPARE(say("Ctrl+S", true), QString("Ctrl+S is already used by \"File > Save\"."));
    QCOMPARE(say("Ctrl+S, B", true), QString("Ctrl+S is already used by \"File > Save\"."));
    QCOMPARE(say("F9", false), QString("F9 is already a key of this command."));
    QCOMPARE(say("F9, B", true), QString("F9 is already used by \"File > Save a Copy As...\"."));
    QCOMPARE(say("A, Ctrl+K", false), QString("The A key is reserved and cannot be assigned."));
    give(fresh, {key("Ctrl+K, B")});
    QCOMPARE(say("Ctrl+K, B", true), QString("Ctrl+K, B is already used by \"File > New\"."));
    QCOMPARE(say("Ctrl+K", true), QString("Ctrl+K is the first key of Ctrl+K, A (File > Save a Copy As...); Ctrl+K, B (File > New)."));
    give(fresh, {key("Ctrl+K, B"), key("Ctrl+K, C"), key("Ctrl+K, D"), key("Ctrl+K, E")});
    QCOMPARE(say("Ctrl+K", true),
             QString("Ctrl+K is the first key of Ctrl+K, A (File > Save a Copy As...); Ctrl+K, B (File > New); Ctrl+K, C (File > New) and 2 more."));
    // Keys of windows that are never in use together are no trouble.
    give(searchSettings, {key("Ctrl+Alt+F8")});
    QCOMPARE(say("Ctrl+Alt+F8, A", true), QString());
}

void TestKeyPairs::aTakenPairIsAskedFor()
{
    give(saveCopy, {key("Ctrl+K, A")});
    CKeyboardShortcutsSection section(commands());
    QString question;
    for (const QString &answer : {QStringLiteral("Cancel"), QStringLiteral("OK")}) {
        QTimer::singleShot(0, this, [this, &question, answer] {
            QWidget *asking = CWindowBlocker::current();
            pressKeys(key("Ctrl+K, A"), asking);
            QTimer::singleShot(0, this, [&question, answer] {
                auto *box = qobject_cast<CDialogBox *>(CWindowBlocker::current());
                QVERIFY(box != nullptr);
                question = box->text();
                buttonOf(*box, answer)->click();
            });
            buttonOf(*asking, "OK")->click();
        });
        section.addButton(fresh)->click();
        QCOMPARE(question, QString("This key has already been assigned to \"File > Save a Copy As...\"!\nAre you sure you want to re-assign it to \"File > New\"?"));
        QCOMPARE(commands().keys(fresh).contains(key("Ctrl+K, A")), answer == "OK");
        QCOMPARE(commands().keys(saveCopy).isEmpty(), answer == "OK");
    }
}

void TestKeyPairs::theFirstKeyOfTwoCanBeTakenAway()
{
    CKeyboardShortcutsSection section(commands());
    QString question;
    const auto ask = [&](const char *pressed, const QString &answer) {
        question.clear();
        QTimer::singleShot(0, this, [&question, answer] {
            auto *box = qobject_cast<CDialogBox *>(CWindowBlocker::current());
            QVERIFY(box != nullptr);
            question = box->text();
            buttonOf(*box, answer)->click();
        });
        section.assign(saveCopy, key(pressed));
    };
    // The first of two keys is a shortcut.
    ask("Ctrl+N, 1", "Cancel");
    QCOMPARE(commands().keys(fresh), QList<QKeySequence>{key("Ctrl+N")});
    QVERIFY(commands().keys(saveCopy).isEmpty());
    ask("Ctrl+N, 1", "OK");
    QCOMPARE(question, QString("Ctrl+N has already been assigned to \"File > New\"!\nAre you sure you want to re-assign it to \"File > Save a Copy As...\"?"));
    QVERIFY(commands().keys(fresh).isEmpty());
    QCOMPARE(commands().keys(saveCopy), QList<QKeySequence>{key("Ctrl+N, 1")});
    // After that the other keys behind it are free, without a question.
    section.assign(fresh, key("Ctrl+N, 2"));
    section.assign(fresh, key("Ctrl+N, 3"));
    QCOMPARE(commands().keys(fresh).size(), 2);
    // One key that starts more shortcuts, also one of its own: one question for all.
    ask("Ctrl+N", "Cancel");
    QCOMPARE(commands().keys(fresh).size(), 2);
    ask("Ctrl+N", "OK");
    QCOMPARE(question, QString("Multiple keys that start with Ctrl+N have been assigned to\n\"File > Save a Copy As...\" (Ctrl+N, 1)\n\"File > New\" (Ctrl+N, 2)\n"
                               "\"File > New\" (Ctrl+N, 3)!\nAre you sure you want to re-assign Ctrl+N to \"File > Save a Copy As...\"?"));
    QVERIFY(commands().keys(fresh).isEmpty());
    QCOMPARE(commands().keys(saveCopy), QList<QKeySequence>{key("Ctrl+N")});
    // One that starts a single shortcut.
    give(saveCopy, {});
    give(fresh, {key("Ctrl+N, 2")});
    ask("Ctrl+N", "OK");
    QCOMPARE(question, QString("Ctrl+N, 2 has already been assigned to \"File > New\"!\nAre you sure you want to re-assign it to \"File > Save a Copy As...\"?"));
}

void TestKeyPairs::theQuestionHasRoomForEveryName()
{
    const QKeySequence one = key("Ctrl+M");
    const QString longName = QString("A name that needs a whole line ").repeated(2).trimmed();
    const auto ask = [&](const QString &owner, const QString &action) { return ReassignBox(one, {{owner, one}}, action).text(); };
    const QString longLine = QString("\"%1\"").arg(longName);
    QCOMPARE(ask("A", "B"), QString("This key has already been assigned to \"A\"!\nAre you sure you want to re-assign it to \"B\"?"));
    QCOMPARE(ask(longName, "B"), QString("This key has already been assigned to\n%1!\nAre you sure you want to re-assign it to \"B\"?").arg(longLine));
    QCOMPARE(ask("A", longName), QString("This key has already been assigned to \"A\"!\nAre you sure you want to re-assign it to\n%1?").arg(longLine));
    QCOMPARE(ask(longName, longName), QString("This key has already been assigned to\n%1!\nAre you sure you want to re-assign it to\n%1?").arg(longLine));
    // A very long list scrolls, and a name of one long word doesn't make the window wider.
    ReassignBox usual(one, {{"A", one}}, "B");
    usual.show();
    QList<CKeyQuestion::Owner> many;
    for (int each = 0; each < 60; ++each)
        many.append({QString("x").repeated(150), key("Ctrl+M, 1")});
    many.append({"last", key("Ctrl+M, 2")});
    ReassignBox full(one, many, QString("y").repeated(1000));
    full.show();
    QVERIFY(full.width() > usual.width() && full.width() < CWindowLook::scaledSize(660));
    QVERIFY2(full.height() < 500, qPrintable(QString::number(full.height())));
    QVERIFY(full.findChild<QScrollArea *>()->verticalScrollBar()->maximum() > 0);
    QVERIFY(full.rect().contains(buttonOf(full, "OK")->mapTo(&full, buttonOf(full, "OK")->rect().bottomRight())));
    // Enter keeps everything as it is.
    QTest::keyClick(&full, Qt::Key_Return);
    QVERIFY(!full.isVisible());
    QVERIFY(full.clickedButton() == KeyBox::Button(QString("Cancel")));
}

void TestKeyPairs::theQuestionIsAsWideAsItsText()
{
    const QKeySequence one = key("Ctrl+M");
    // The room at the right of the longest line: the margin, and the pixel that a text is rounded to.
    const int margin = CWindowLook::scaledSize(12) + 1;
    const auto roomAtTheRight = [](const ReassignBox &question) {
        int right = 0;
        for (const char *name : {"has", "list", "question"}) {
            const auto *label = question.findChild<QLabel *>(name);
            if (!label->isVisible())
                continue;
            const int wide = label->fontMetrics().boundingRect(QRect(0, 0, label->width(), 10000), Qt::TextWordWrap, label->text()).width();
            right = std::max(right, label->mapTo(&question, QPoint(wide, 0)).x());
        }
        return question.width() - right;
    };
    const auto show = [](ReassignBox &question) {
        question.show();
        return question.width();
    };
    const QString longName = QString("A name that needs a whole line ").repeated(2).trimmed();
    ReassignBox usual(one, {{"Search > Mark...", one}}, "Temp");
    const int width = show(usual);
    QCOMPARE(roomAtTheRight(usual), margin);
    QVERIFY(width < CWindowLook::scaledSize(480));
    ReassignBox wide(one, {{longName, one}}, longName);
    QVERIFY(show(wide) > width);
    QCOMPARE(roomAtTheRight(wide), margin);
    ReassignBox list(one, {{"A", key("Ctrl+M, 1")}, {"B", key("Ctrl+M, 2")}}, "Temp");
    show(list);
    QCOMPARE(roomAtTheRight(list), margin);
    QCOMPARE(list.findChild<QScrollArea *>()->verticalScrollBar()->maximum(), 0);
    // The names are the longest lines, and the scroll bar stands beside them.
    QList<CKeyQuestion::Owner> many;
    for (int each = 1; each < 13; ++each)
        many.append({longName, QKeySequence(one[0], QKeySequence("Ctrl+F12")[0])});
    ReassignBox scrolls(one, many, "Temp");
    show(scrolls);
    const auto *names = scrolls.findChild<QLabel *>("list");
    const auto *bar = scrolls.findChild<QScrollArea *>()->verticalScrollBar();
    QVERIFY(bar->maximum() > 0);
    QCOMPARE(roomAtTheRight(scrolls), margin + bar->sizeHint().width());
    QCOMPARE(names->height(), names->fontMetrics().boundingRect(QRect(0, 0, 10000, 10000), 0, names->text()).height());  // no name wraps
}

void TestKeyPairs::whatIsInTheWayStandsOut_data()
{
    QTest::addColumn<Theme>("theme");
    QTest::newRow("light") << Theme::Light;
    QTest::newRow("dark") << Theme::Dark;
}

void TestKeyPairs::whatIsInTheWayStandsOut()
{
    QFETCH(const Theme, theme);
    // The window is open before the look changes.
    Appearance appearance(*m_settings, theme == Theme::Light ? Theme::Dark : Theme::Light);
    const auto back = qScopeGuard([&appearance] { appearance.setTheme(Theme::Light); });
    KeyBox window("Temp", [this](const QKeySequence &pressed) {
        return CKeyboardShortcutsSection::obstacle(commands(), {saveCopy, {}, "Save a Copy As..."}, pressed, {});
    }, m_window.get());
    window.show();
    pressKeys(key("Ctrl+S"), &window);
    appearance.setTheme(theme);
    const auto *problem = window.findChild<QLabel *>("problem");
    const auto light = [](const QColor &color) {
        const auto part = [](double value) { return value <= 0.04045 ? value / 12.92 : std::pow((value + 0.055) / 1.055, 2.4); };
        return 0.2126 * part(color.redF()) + 0.7152 * part(color.greenF()) + 0.0722 * part(color.blueF()) + 0.05;
    };
    const auto contrast = [&] {
        const double text = light(problem->palette().color(QPalette::WindowText));
        const double behind = light(window.palette().color(QPalette::Window));
        return std::max(text, behind) / std::min(text, behind);
    };
    QCOMPARE(problem->text(), QString("Ctrl+S is already used by \"File > Save\"."));
    QVERIFY(problem->font().bold());
    QTRY_COMPARE(problem->palette().color(QPalette::WindowText), QColor(theme == Theme::Light ? "#a84f00" : "#f67400"));
    QVERIFY2(contrast() >= 4.5, qPrintable(QString::number(contrast())));
    pressKeys(key("A"), &window);  // Ctrl+S, A
    pressKeys(key("A"), &window);
    QCOMPARE(problem->text(), QString("The A key is reserved and cannot be assigned."));
    QCOMPARE(problem->palette().color(QPalette::WindowText), QColor(theme == Theme::Light ? "#c0392b" : "#ef6f5f"));
    QVERIFY2(contrast() >= 4.5, qPrintable(QString::number(contrast())));
    QVERIFY(!buttonOf(window, "OK")->isEnabled());
}

void TestKeyPairs::restoreDefaultsTakesThePairsInItsWay()
{
    CKeyboardShortcutsSection file(commands(), QStringList{fresh});
    give(fresh, {});
    give(deleteLine, {key("Ctrl+N, A"), key("F9")});
    file.restoreDefaults();
    QCOMPARE(commands().keys(fresh), {key("Ctrl+N")});
    QCOMPARE(commands().keys(deleteLine), commands().defaultKeys(deleteLine));
}

void TestKeyPairs::menusHintsAndPagesShowThePair()
{
    give(fresh, {key("Ctrl+K, Ctrl+N")});
    QCOMPARE(action(Command::New)->shortcut().toString(QKeySequence::NativeText), QString("Ctrl+K, Ctrl+N"));
    CShortcutsWindow window("Chrono Text", nullptr, commands(), {}, QSize(900, 600), QSize(760, 0));
    auto *page = qobject_cast<CKeyboardShortcutsSection *>(window.section(0));
    QCOMPARE(page->shownKeys(fresh), QStringList({"Ctrl+K, Ctrl+N"}));
    window.searchField()->setText("ctrl+k, ctrl+n");
    QVERIFY(window.nothingFound()->isHidden());
    QCOMPARE(window.currentSection(), 0);
    window.searchField()->setText("ctrl+k, ctrl+m");
    QVERIFY(!window.nothingFound()->isHidden());
}

void TestKeyPairs::pairsAreKeptForTheNextStart_data()
{
    QTest::addColumn<QString>("keys");
    for (const char *each : {"Ctrl+K, Ctrl+T", "Ctrl+K, T", "Ctrl+K, ,", "Ctrl+,, A", "Ctrl+Alt++, Ctrl++", "F9, PgDown", "Ctrl+K, Shift+Tab", "Ctrl+Num+9, Num+5"})
        QTest::newRow(each) << QString::fromLatin1(each);
}

void TestKeyPairs::pairsAreKeptForTheNextStart()
{
    QFETCH(QString, keys);
    const QKeySequence pair(keys, QKeySequence::PortableText);
    QCOMPARE(pair.count(), 2);
    give(QStringLiteral("Settings/Preferences..."), {});  // its key can be one of these
    give(larger, {});
    give(saveCopy, {pair, key("Ctrl+F9")});
    commands().saveKeys();
    startProgram();
    QCOMPARE(commands().keys(saveCopy), QList<QKeySequence>({pair, key("Ctrl+F9")}));
}

void TestKeyPairs::aDamagedFileGivesNoAmbiguousPair()
{
    m_settings->setValue("keyboard-shortcuts/File%2FSave", "Ctrl+D,Ctrl+X A,Ctrl+K Ctrl+K,Esc Ctrl+K,A,B Ctrl+K,, Ctrl+K");
    m_settings->setValue("keyboard-shortcuts/File%2FOpen...", "Ctrl+D Ctrl+K,A");
    startProgram();
    QCOMPARE(commands().keys("File/Open..."), QList<QKeySequence>({key("Ctrl+D"), key("Ctrl+K, A")}));  // the first in the list has it
    QCOMPARE(commands().keys(save), QList<QKeySequence>({key("Ctrl+K, ,")}));
    // A default key that starts a pair of the user stays away.
    m_settings->clear();
    m_settings->setValue("keyboard-shortcuts/File%2FSave", "Ctrl+D,Ctrl+X");
    startProgram();
    QCOMPARE(commands().keys(save), QList<QKeySequence>({key("Ctrl+D, Ctrl+X")}));
    QVERIFY(commands().keys("Text area/SELECTIONDUPLICATE").isEmpty());
}

void TestKeyPairs::theFileOfTheShortcutsHoldsPairs()
{
    give(saveCopy, {key("Ctrl+K, ,"), key("F9")});
    const QJsonObject parts = shortcuts_file::parts(commands());
    give(saveCopy, {});
    const CImportedSettings imported = shortcuts_file::values(shortcuts_file::read(parts), commands());
    QCOMPARE(imported.skipped, 0);
    QSettings settings(m_folder->filePath("import.conf"), QSettings::IniFormat);
    for (auto each = imported.values.cbegin(); each != imported.values.cend(); ++each)
        settings.setValue(each.key(), each.value());
    commands().load(settings);
    QCOMPARE(commands().keys(saveCopy), QList<QKeySequence>({key("Ctrl+K, ,"), key("F9")}));
}

QTEST_MAIN(TestKeyPairs)
#include "test_key_pairs.moc"
