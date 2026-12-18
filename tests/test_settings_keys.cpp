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

#include "application_setup.h"
#include "chrono/message_box/c_message_box.h"
#include "keyboard_commands.h"
#include "main_window.h"
#include "preferences.h"
#include "settings/appearance.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/sections_window/c_search_field.h"
#include "chrono/sections_window/c_settings_window.h"
#include "chrono/sections_window/pages/c_general_section.h"
#include "chrono/sections_window/pages/c_reassign_question.h"
#include "chrono/sections_window/pages/c_keyboard_shortcuts_section.h"
#include "chrono/sections_window/pages/c_shortcuts_window.h"

#include <QAction>
#include <QApplication>
#include <QAbstractButton>
#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QPushButton>
#include <QSettings>
#include <QSlider>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QTimer>
#include <QVBoxLayout>
#include <QtTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_settings_keys.cpp 1.0.139

// --- Version history ----------------------------------------------------
// v1.0.139: Localization is called Regional Formats
// v1.0.133: Uses the Chrono C++ library
// v0.3.131: The smallest size is handed in
// v0.3.129: Multi-instance among the sections; the search word is "instance", found on every desktop
// v0.2.120: A key of the number pad is named Num5
// v0.2.117: Localization stands between Search and Languages
// v0.2.111: The question about a key in use is a window of its own
// v0.2.109: Restore Defaults restores the shortcuts of all pages
// v0.2.106: The menu Macro
// v0.2.103: A reserved key is refused in the window that asks for it
// v0.2.102: The search field and the list are one
// v0.2.98: Toolbar and menus stands before Tabs
// v0.2.96: The shortcuts have a window of their own
// v0.2.93: The page File types works
// v0.2.92: Backup and Large files work
// v0.2.91: Printing works
// v0.2.83: F8 is Focus on Another View now
// v0.2.80: The page Special characters works
// v0.2.79: The page Auto-Completion works
// v0.2.71: The page Highlighting works
// v0.1.66: Import and Export come first in the row of buttons
// v0.1.60: The page Edit theme is gone
// v0.1.59: A header of the sidebar is never selected
// v0.1.58: The page Styles works
// v0.1.57: The sub-sections Styles and File types
// v0.1.56: The sections Languages and Printing
// v0.1.55: The section Files
// v0.1.54: The section Window
// v0.1.53: The sub-section Custom
// v0.1.45: The section Search, and its commands
// v0.1.44: The name Auto-Completion
// v0.1.43: The section Editing
// v0.0.40: Appearance has sub-sections
// v0.0.37: The UI scaling keys in the Settings window; the place of the page
// v0.0.36: Initial release

namespace {

const QString preferences = QStringLiteral("Settings/Preferences...");
const QString toSearch = QStringLiteral("Settings window/Search settings");
const QString toNext = QStringLiteral("Settings window/Next section");
const QString save = QStringLiteral("File/Save");
const QString undo = QStringLiteral("Edit/Undo");

QKeySequence key(const char *text)
{
    return QKeySequence(QString::fromLatin1(text), QKeySequence::PortableText);
}

// Clicks `button` in the next box, and keeps the text under its first line.
void answerNextBox(QObject *context, const QString &button, QString &seen)
{
    QTimer::singleShot(0, context, [&seen, button] {
        if (auto *question = qobject_cast<CReassignQuestion *>(QApplication::activeModalWidget()); question != nullptr) {
            seen = question->text();
            for (QPushButton *each : question->findChildren<QPushButton *>()) {
                if (each->text() == button)
                    each->click();
            }
            QVERIFY(!question->isVisible());
            return;
        }
        auto *box = qobject_cast<CMessageBox *>(QApplication::activeModalWidget());
        QVERIFY(box != nullptr);
        seen = box->informativeText().isEmpty() ? box->text() : box->informativeText();
        for (QAbstractButton *each : box->buttons()) {
            if (each->text().remove('&') == button) {
                each->click();
                return;
            }
        }
        box->reject();
        QFAIL("no such button");
    });
}

// A program with one list.
class OneList : public CShortcutProgram
{
public:
    QList<Action> actions() const override { return {{"a", "First", "Open"}, {"b", "Second", "Close"}}; }
    QList<QKeySequence> keys(const QString &id) const override { return m_keys.value(id); }
    QList<QKeySequence> defaultKeys(const QString &) const override { return {}; }
    void setKeys(const Keys &keys) override { m_keys.insert(keys); }
    void saveKeys() override {}

private:
    Keys m_keys;
};

} // namespace

class TestSettingsKeys : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpApplication(); }
    void init();
    void cleanup();

    void theSubSectionsStandInTheirOrder();
    void aProgramWithoutADivisionHasOneList();
    void preferencesHasItsKey();
    void aUserWhoGaveTheKeyOfPreferencesAwayKeepsIt();
    void aKeyOfAnotherSubSectionIsAskedForAndShownAsLost();
    void restoreDefaultsWorksOnAllPages();
    void theSameKeyMayStandInBothWindows();
    void twoCommandsOfTheSettingsWindowShareNoKey();
    void theSettingsWindowObeysItsKeysAtOnce();
    void theKeysOfTheSettingsWindowAreKept();
    void aKeyTheSettingsWindowNeedsIsRefused_data();
    void aKeyTheSettingsWindowNeedsIsRefused();
    void f4OpensADropdown();
    void theKeysMoveTheRowAndTheSearchFieldHasTheFocus();
    void theCursorIsInTheSearchFieldAtOpening();
    void aClickInTheListKeepsTheCursorInTheField();
    void theBlueBarLooksTheSameWithoutTheCursor();
    void theSearchFieldKeepsTheFocus();
    void searchSettingsWorksFromEverywhere();
    void aFieldKeepsPageUpAndPageDownOnly();
    void nothingFoundMovesNothing();
    void aWindowWithoutASearchFieldStaysInItsList();
    void aHeaderIsNeverSelected();
    void tabGoesThroughTheWindowInTheOrderOfTheScreen();
    void tabFollowsTheButtonsOfARow();
    void theScalingKeysDoAsTheSlider();
    void theScalingKeysAreKeysOfBothWindows();
    void aScalingKeyTheWindowNeedsIsRefused();
    void thePageStartsLevelWithTheSearchField();

private:
    void startProgram();
    // The window Keyboard Shortcuts, opened when it is not; the window that is in use stays that.
    CSettingsWindow *keysWindow() const;
    CKeyboardShortcutsSection *shortcuts(const QString &title) const;
    QStringList rows() const;
    QWidget *field() const { return m_window->focusWidget(); }

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<chrono_text::Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_mainWindow;
    std::unique_ptr<chrono_text::Preferences> m_preferences;
    CSettingsWindow *m_window = nullptr;
};

void TestSettingsKeys::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    startProgram();
}

void TestSettingsKeys::cleanup()
{
    // The text area's keys belong to the whole program: the next test starts with the default ones.
    CShortcutProgram::Keys defaults;
    for (const CShortcutProgram::Action &action : m_mainWindow->keyboardCommands().actions())
        defaults.insert(action.id, m_mainWindow->keyboardCommands().defaultKeys(action.id));
    m_mainWindow->keyboardCommands().setKeys(defaults);
    m_preferences.reset();
    m_mainWindow.reset();
    m_appearance.reset();
    m_settings.reset();
    m_folder.reset();
    chrono_text::setProgramScale(100);
}

void TestSettingsKeys::startProgram()
{
    m_preferences.reset();
    m_mainWindow.reset();
    m_appearance.reset();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.conf"), QSettings::IniFormat);
    m_appearance = std::make_unique<chrono_text::Appearance>(*m_settings, chrono_text::Theme::Light);
    m_mainWindow = std::make_unique<MainWindow>(m_settings.get(), QString());
    m_preferences = std::make_unique<chrono_text::Preferences>(*m_mainWindow, *m_appearance, *m_settings);
    m_mainWindow->show();
    m_preferences->open();
    m_window = m_preferences->window();
    QVERIFY(QTest::qWaitForWindowActive(m_window));
}

CSettingsWindow *TestSettingsKeys::keysWindow() const
{
    if (m_preferences->shortcutsWindow() == nullptr) {
        QWidget *inUse = QApplication::activeWindow();
        m_preferences->openShortcuts();
        if (inUse != nullptr && QTest::qWaitForWindowActive(m_preferences->shortcutsWindow())) {
            inUse->activateWindow();
            if (!QTest::qWaitForWindowActive(inUse))
                return nullptr;
        }
    }
    return m_preferences->shortcutsWindow();
}

CKeyboardShortcutsSection *TestSettingsKeys::shortcuts(const QString &title) const
{
    const CSettingsWindow *window = keysWindow();
    for (int section = 0; section < window->sectionCount(); ++section) {
        auto *keys = qobject_cast<CKeyboardShortcutsSection *>(window->section(section));
        if (keys->title() == title)
            return keys;
    }
    return nullptr;
}

QStringList TestSettingsKeys::rows() const
{
    QStringList names;
    for (int row = 0; row < m_window->sectionList()->count(); ++row)
        names << m_window->sectionList()->item(row)->text();
    return names;
}

void TestSettingsKeys::theSubSectionsStandInTheirOrder()
{
    QCOMPARE(rows(), QStringList({"General", "Text area", "Theme", "Caret and lines", "Margins", "Highlighting", "Special characters", "Editing", "Typing and selecting", "Indentation", "Auto-Completion", "Window", "Toolbar and menus", "Tabs", "Multi-instance", "Files", "Startup", "Opening and saving", "New files", "Backup", "Recent files", "Large files", "File types", "Search", "Regional Formats", "Languages", "Printing"}));
    m_window = keysWindow();
    QCOMPARE(rows(), QStringList({"File", "Edit", "Search", "View", "Encoding", "Language", "Text area", "Settings", "Other", "Custom"}));
    QCOMPARE(m_window->section(m_window->currentSection())->title(), QString("File"));
    // Each command once, and the headings only where there are more groups.
    for (const CShortcutProgram::Action &action : m_mainWindow->keyboardCommands().actions()) {
        int times = 0;
        for (int section = 0; section < m_window->sectionCount(); ++section)
            times += qobject_cast<CKeyboardShortcutsSection *>(m_window->section(section))->addButton(action.id) != nullptr ? 1 : 0;
        QVERIFY2(times == 1, qPrintable(action.id));
        QVERIFY2(shortcuts(action.subSection)->addButton(action.id) != nullptr, qPrintable(action.id));
    }
    QVERIFY(shortcuts("Edit")->addButton(undo) != nullptr);
    const auto headings = [this](const QString &title) {
        QStringList shown;
        for (int group = 0; group < shortcuts(title)->groupCount(); ++group) {
            if (!shortcuts(title)->groupHeading(group)->isHidden())
                shown << shortcuts(title)->groupHeading(group)->text();
        }
        return shown;
    };
    QCOMPARE(headings("File"), QStringList());
    QCOMPARE(headings("Text area"), QStringList());
    QCOMPARE(headings("Settings"), QStringList({"Settings menu", "Settings windows"}));
    QCOMPARE(headings("Other"), QStringList({"Macro", "Help", "User-interface scaling"}));
    // A name that changes with the language of the menus.
    m_mainWindow->menuBar()->actions().first()->menu()->setTitle("&Datei");
    QEvent language(QEvent::LanguageChange);
    QApplication::sendEvent(shortcuts("File"), &language);
    QTRY_VERIFY(rows().contains("Datei"));
}

void TestSettingsKeys::aProgramWithoutADivisionHasOneList()
{
    OneList program;
    CSettingsWindow window("Test", nullptr, QSize(800, 400), QSize(760, 0));
    CKeyboardShortcutsSection::addTo(window, program);
    QCOMPARE(window.sectionCount(), 1);
    QCOMPARE(window.section(0)->title(), QString("Keyboard shortcuts"));
    QCOMPARE(window.section(0)->groupCount(), 2);
    QVERIFY(!window.section(0)->groupHeading(0)->isHidden());
}

void TestSettingsKeys::preferencesHasItsKey()
{
    QCOMPARE(shortcuts("Settings")->shownKeys(preferences), QStringList({"Ctrl+,"}));
    keysWindow()->close();
    QCOMPARE(m_mainWindow->actionFor(Command::Preferences)->shortcut(), key("Ctrl+,"));
    QSignalSpy asked(m_mainWindow.get(), &MainWindow::preferencesAsked);
    m_window->close();
    m_mainWindow->activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(m_mainWindow.get()));
    QTest::keyClick(m_mainWindow->focusWidget(), Qt::Key_Comma, Qt::ControlModifier);
    QCOMPARE(asked.size(), 1);
    QTRY_VERIFY(m_preferences->window() != nullptr && m_preferences->window()->isVisible());
}

void TestSettingsKeys::aUserWhoGaveTheKeyOfPreferencesAwayKeepsIt()
{
    m_settings->setValue("keyboard-shortcuts/File%2FSave", "Ctrl+S Ctrl+,");
    startProgram();
    QCOMPARE(shortcuts("File")->shownKeys(save), QStringList({"Ctrl+S", "Ctrl+,"}));
    QVERIFY(shortcuts("Settings")->shownKeys(preferences).isEmpty());
    QVERIFY(m_mainWindow->actionFor(Command::Preferences)->shortcut().isEmpty());
    QVERIFY(!keysWindow()->hasChanges());
}

void TestSettingsKeys::aKeyOfAnotherSubSectionIsAskedForAndShownAsLost()
{
    QString seen;
    answerNextBox(this, "Cancel", seen);
    shortcuts("File")->assign(save, key("Ctrl+Z"));
    QCOMPARE(seen, QString("This key has already been assigned to \"Edit > Undo\"!\nAre you sure you want to re-assign it to \"File > Save\"?"));
    QVERIFY(!keysWindow()->hasChanges());
    answerNextBox(this, "OK", seen);
    shortcuts("File")->assign(save, key("Ctrl+Z"));
    QCOMPARE(shortcuts("File")->shownKeys(save), QStringList({"Ctrl+S", "Ctrl+Z"}));
    QCOMPARE(shortcuts("Edit")->shownKeys(undo), QStringList({"Alt+Backspace"}));
    QVERIFY(keysWindow()->applyButton()->isEnabled());
    QVERIFY(!m_window->applyButton()->isEnabled());
    keysWindow()->apply();
    QVERIFY(!keysWindow()->hasChanges());
    startProgram();
    QCOMPARE(shortcuts("Edit")->shownKeys(undo), QStringList({"Alt+Backspace"}));
    QCOMPARE(shortcuts("File")->shownKeys(save), QStringList({"Ctrl+S", "Ctrl+Z"}));
}

void TestSettingsKeys::restoreDefaultsWorksOnAllPages()
{
    QString seen;
    const QPushButton *button = keysWindow()->restoreDefaultsButton();
    QVERIFY(!button->isEnabled());
    const QString redo = QStringLiteral("Edit/Redo");
    const QStringList redoKeys = shortcuts("Edit")->shownKeys(redo);
    answerNextBox(this, "OK", seen);
    shortcuts("Edit")->assign(redo, key("Ctrl+S"));  // from Save
    shortcuts("File")->assign(save, key("F9"));
    shortcuts("Settings")->removeButton(preferences, 0)->click();
    QVERIFY(button->isEnabled());
    // On another page, and also while a search finds nothing.
    keysWindow()->searchField()->setText("zzz");
    QCOMPARE(keysWindow()->currentSection(), -1);
    QVERIFY(button->isEnabled());
    QString title;
    QString text;
    for (const char *answer : {"Cancel", "Restore Defaults"}) {
        QTimer::singleShot(0, this, [&, answer] {
            QWidget *box = QApplication::activeModalWidget();
            title = box->windowTitle();
            text.clear();
            for (const QLabel *label : box->findChildren<QLabel *>())
                text += label->text();
            for (QPushButton *each : box->findChildren<QPushButton *>()) {
                if (each->text().remove('&') == QLatin1String(answer))
                    each->click();
            }
        });
        keysWindow()->restoreDefaultsButton()->click();
        QCOMPARE(title, QString("Restore Keyboard shortcuts"));
        QCOMPARE(text, QString("This resets ALL keyboard shortcuts to their defaults, not just those on the current page."));
        QCOMPARE(shortcuts("File")->shownKeys(save), QStringList({QLatin1String(answer) == "Cancel" ? "F9" : "Ctrl+S"}));
    }
    QCOMPARE(shortcuts("Edit")->shownKeys(redo), redoKeys);
    QCOMPARE(shortcuts("Settings")->shownKeys(preferences), QStringList({"Ctrl+,"}));
    QVERIFY(!button->isEnabled());
    QVERIFY(!keysWindow()->hasChanges());  // every key is as it was saved
}

void TestSettingsKeys::theSameKeyMayStandInBothWindows()
{
    // No question opens: it would stay unanswered.
    shortcuts("Settings")->assign(toNext, key("F9"));
    shortcuts("File")->assign(save, key("F9"));
    shortcuts("Settings")->assign(toNext, key("Ctrl+S"));
    QCOMPARE(shortcuts("File")->shownKeys(save), QStringList({"Ctrl+S", "F9"}));
    QCOMPARE(shortcuts("Settings")->shownKeys(toNext), QStringList({"PgDown", "F9", "Ctrl+S"}));
    // Find Next has F3 in the text, Search settings has it there.
    QCOMPARE(shortcuts("Search")->shownKeys("Search/Find Next"), QStringList({"F3"}));
    keysWindow()->apply();
    startProgram();
    QCOMPARE(shortcuts("File")->shownKeys(save), QStringList({"Ctrl+S", "F9"}));
    QCOMPARE(shortcuts("Settings")->shownKeys(toNext), QStringList({"PgDown", "F9", "Ctrl+S"}));
    QCOMPARE(shortcuts("Settings")->shownKeys(toSearch), QStringList({"F3", "Ctrl+F"}));
}

void TestSettingsKeys::twoCommandsOfTheSettingsWindowShareNoKey()
{
    QString seen;
    answerNextBox(this, "OK", seen);
    shortcuts("Settings")->assign(toNext, key("F3"));
    QCOMPARE(seen, QString("This key has already been assigned to \"Search settings\"!\nAre you sure you want to re-assign it to \"Next section\"?"));
    QCOMPARE(shortcuts("Settings")->shownKeys(toSearch), QStringList({"Ctrl+F"}));
}

void TestSettingsKeys::theSettingsWindowObeysItsKeysAtOnce()
{
    shortcuts("Settings")->assign(toNext, key("Ctrl+F8"));
    shortcuts("Settings")->removeButton(toNext, 0)->click();
    QListWidget *list = m_window->sectionList();
    m_window->setCurrentSection(0);
    QTest::keyClick(list, Qt::Key_PageDown);
    QCOMPARE(m_window->currentSection(), 0);
    QTest::keyClick(m_window->searchField(), Qt::Key_PageDown);
    QCOMPARE(m_window->currentSection(), 0);
    QTest::keyClick(list, Qt::Key_F8, Qt::ControlModifier);
    QCOMPARE(m_window->currentSection(), 2);  // past the row of Text area
    shortcuts("Settings")->revert();  // Discard
    QTest::keyClick(list, Qt::Key_F8, Qt::ControlModifier);
    QCOMPARE(m_window->currentSection(), 2);
    QTest::keyClick(list, Qt::Key_PageDown);
    QCOMPARE(m_window->currentSection(), 3);
    // The number pad has the same keys.
    QTest::keyClick(list, Qt::Key_PageUp, Qt::KeypadModifier);
    QCOMPARE(m_window->currentSection(), 2);
}

void TestSettingsKeys::theKeysOfTheSettingsWindowAreKept()
{
    shortcuts("Settings")->assign(toNext, key("Ctrl+F8"));
    keysWindow()->apply();
    startProgram();
    QCOMPARE(shortcuts("Settings")->shownKeys(toNext), QStringList({"PgDown", "Ctrl+F8"}));
    QTest::keyClick(m_window->sectionList(), Qt::Key_F8, Qt::ControlModifier);
    QCOMPARE(m_window->currentSection(), 2);
}

void TestSettingsKeys::aKeyTheSettingsWindowNeedsIsRefused_data()
{
    QTest::addColumn<QString>("pressed");
    for (const char *each : {"Return", "Enter", "Ctrl+Return", "Tab", "Shift+Tab", "Space", "Left", "Alt+Down", "Ctrl+Up", "Home", "Ctrl+End", "Del", "Backspace", "Ctrl+C",
                             "Ctrl+X", "Ctrl+V", "Ctrl+A", "Ctrl+Z", "Shift+Ins", "A", "Shift+A", "Num+5", "F4"})
        QTest::newRow(each) << QString::fromLatin1(each);
}

void TestSettingsKeys::aKeyTheSettingsWindowNeedsIsRefused()
{
    QFETCH(QString, pressed);
    const QKeySequence key(pressed, QKeySequence::PortableText);
    const CKeyQuestion::Obstacle obstacle = CKeyboardShortcutsSection::obstacle(m_mainWindow->keyboardCommands(), {toNext, {}, {}}, key, {});
    QVERIFY(!obstacle.canBeTakenAway());
    shortcuts("Settings")->assign(toNext, key);
    QCOMPARE(CKeyQuestion::text(obstacle, key), QString("The %1 key is reserved and cannot be assigned.").arg(QString(pressed).replace("Num+", "Num")));
    QCOMPARE(shortcuts("Settings")->shownKeys(toNext), QStringList({"PgDown"}));
}

void TestSettingsKeys::f4OpensADropdown()
{
    auto *list = m_window->page(0)->findChild<QComboBox *>();
    list->setFocus();
    QTest::keyClick(list, Qt::Key_F4);
    QVERIFY(list->view()->isVisible());
    list->hidePopup();
}

void TestSettingsKeys::theKeysMoveTheRowAndTheSearchFieldHasTheFocus()
{
    QListWidget *list = m_window->sectionList();
    m_window->setCurrentSection(24);
    auto *follow = m_window->page(24)->findChild<QCheckBox *>();
    follow->setFocus();
    QTest::keyClick(follow, Qt::Key_PageUp);
    QCOMPARE(m_window->currentSection(), 23);  // the fields of Search do not get it
    QCOMPARE(field(), m_window->searchField());
    QTest::keyClick(field(), Qt::Key_PageDown);
    QCOMPARE(m_window->currentSection(), 24);
    m_window->cancelButton()->setFocus();
    QTest::keyClick(field(), Qt::Key_PageUp);
    QCOMPARE(m_window->currentSection(), 23);
    QCOMPARE(field(), m_window->searchField());
    // At the first and the last section nothing more happens, but the cursor comes back there too.
    const int last = m_window->sectionCount() - 1;
    for (const auto &[end, pressed, arrow] : {std::tuple(0, Qt::Key_PageUp, Qt::Key_Up), std::tuple(last, Qt::Key_PageDown, Qt::Key_Down)}) {
        m_window->setCurrentSection(end);
        m_window->cancelButton()->setFocus();
        for (const Qt::Key each : {pressed, pressed, arrow}) {
            QTest::keyClick(field(), each);
            QCOMPARE(m_window->currentSection(), end);
            QCOMPARE(list->currentRow(), end);
            QCOMPARE(field(), m_window->searchField());
        }
    }
}

void TestSettingsKeys::theCursorIsInTheSearchFieldAtOpening()
{
    QCOMPARE(QApplication::focusWidget(), m_window->searchField());
    CSettingsWindow *keys = keysWindow();
    keys->activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(keys));
    QTRY_COMPARE(QApplication::focusWidget(), keys->searchField());
}

void TestSettingsKeys::aClickInTheListKeepsTheCursorInTheField()
{
    QListWidget *list = m_window->sectionList();
    CSearchField *search = m_window->searchField();
    const auto click = [list](int row) {
        list->scrollToItem(list->item(row));
        QTest::mouseClick(list->viewport(), Qt::LeftButton, {}, list->visualItemRect(list->item(row)).center());
    };
    m_window->setCurrentSection(0);
    // The words and the place of the caret stay, with a click and with a key.
    QTest::keyClicks(search, "instance");
    QVERIFY(list->count() > 1);
    search->setCursorPosition(2);
    click(3);  // Multi-instance, below Typing and selecting
    QCOMPARE(list->currentRow(), 3);
    const int second = m_window->currentSection();
    QVERIFY(second > 0);
    QCOMPARE(field(), search);
    QCOMPARE(search->cursorPosition(), 2);
    auto *tick = m_window->page(second)->findChild<QAbstractButton *>();
    QTest::mouseClick(tick, Qt::LeftButton, {}, QPoint(8, tick->height() / 2));
    QCOMPARE(field(), tick);
    click(3);  // the section that is open already
    QCOMPARE(m_window->currentSection(), second);
    QCOMPARE(field(), search);
    tick->setFocus();
    QTest::keyClick(tick, Qt::Key_PageUp);
    QCOMPARE(m_window->currentSection(), 8);  // the first that is found
    QCOMPARE(field(), search);
    QCOMPARE(search->text(), QString("instance"));
    QCOMPARE(search->cursorPosition(), 2);
    QVERIFY(!search->hasSelectedText());
    // The other keys belong to the words.
    QTest::keyClick(field(), Qt::Key_End);
    QTest::keyClick(field(), Qt::Key_Left);
    QTest::keyClick(field(), Qt::Key_Backspace);
    QCOMPARE(search->text(), QString("instane"));
    QTest::keyClick(field(), Qt::Key_Home);
    QTest::keyClick(field(), Qt::Key_Right);
    QTest::keyClick(field(), Qt::Key_Delete);
    QCOMPARE(search->text(), QString("istane"));
}

void TestSettingsKeys::theBlueBarLooksTheSameWithoutTheCursor()
{
    m_window->setCurrentSection(1);
    m_window->searchField()->setFocus();
    const QImage with = m_window->sectionList()->grab().toImage();
    m_window->cancelButton()->setFocus();
    QCOMPARE(m_window->sectionList()->grab().toImage(), with);
}

void TestSettingsKeys::theSearchFieldKeepsTheFocus()
{
    m_window->setCurrentSection(0);
    m_window->searchField()->setFocus();
    QTest::keyClicks(field(), "instance");
    QTest::keyClick(field(), Qt::Key_PageDown);
    QCOMPARE(m_window->currentSection(), 14);
    QCOMPARE(field(), m_window->searchField());
    QTest::keyClicks(field(), "x");
    QCOMPARE(m_window->searchField()->text(), QString("instancex"));
    QTest::keyClick(field(), Qt::Key_Escape);
    m_window->setCurrentSection(0);
    QTest::keyClick(field(), Qt::Key_Down);
    QCOMPARE(m_window->currentSection(), 2);  // past the row of Text area
    QTest::keyClick(field(), Qt::Key_Up);
    QCOMPARE(m_window->currentSection(), 0);
    QCOMPARE(field(), m_window->searchField());
}

void TestSettingsKeys::searchSettingsWorksFromEverywhere()
{
    auto *number = new QSpinBox;
    m_window->section(0)->addGroup("Number")->addWidget(number);
    for (QWidget *from : {static_cast<QWidget *>(m_window->page(0)->findChild<QComboBox *>()), static_cast<QWidget *>(number),
                          static_cast<QWidget *>(m_window->cancelButton())}) {
        for (const auto &[pressed, modifiers] : {std::pair{Qt::Key_F3, Qt::NoModifier}, std::pair{Qt::Key_F, Qt::ControlModifier}}) {
            from->setFocus();
            QTest::keyClick(from, pressed, modifiers);
            QCOMPARE(field(), m_window->searchField());
            QCOMPARE(m_window->currentSection(), 0);
        }
    }
    // Not while a question is open: the window behind it stays as it is.
    m_window->cancelButton()->setFocus();
    QString seen;
    QTimer::singleShot(0, this, [] {
        QWidget *box = QApplication::activeModalWidget();
        QTest::keyClick(box, Qt::Key_F3);
    });
    QTimer::singleShot(1, this, [] { QApplication::activeModalWidget()->close(); });
    m_window->restoreDefaultsButton()->click();
    QVERIFY(field() != m_window->searchField());
}

void TestSettingsKeys::aFieldKeepsPageUpAndPageDownOnly()
{
    auto *number = new QSpinBox;
    number->setRange(0, 100);
    number->setValue(50);
    m_window->section(0)->addGroup("Number")->addWidget(number);
    shortcuts("Settings")->assign(toNext, key("Ctrl+PgDown"));
    for (QWidget *from : {static_cast<QWidget *>(m_window->page(0)->findChild<QComboBox *>()), static_cast<QWidget *>(number)}) {
        m_window->setCurrentSection(0);
        from->setFocus();
        QTest::keyClick(from, Qt::Key_PageDown);
        QCOMPARE(m_window->currentSection(), 0);
        QCOMPARE(field(), from);
        QTest::keyClick(from, Qt::Key_PageDown, Qt::ControlModifier);
        QCOMPARE(m_window->currentSection(), 2);
        QCOMPARE(field(), m_window->searchField());
    }
    QCOMPARE(number->value(), 40);
    // Also after a click in the words of the field, to the widget that has the focus then.
    m_window->setCurrentSection(0);
    QTest::mouseClick(number->findChild<QLineEdit *>(), Qt::LeftButton);
    QCOMPARE(field(), number);
    QTest::keyClick(field(), Qt::Key_PageDown);
    QCOMPARE(m_window->currentSection(), 0);
    QCOMPARE(number->value(), 30);
}

void TestSettingsKeys::nothingFoundMovesNothing()
{
    m_window->searchField()->setText("zzz");
    for (QWidget *from : {static_cast<QWidget *>(m_window->searchField()), static_cast<QWidget *>(m_window->cancelButton())}) {
        for (const Qt::Key pressed : {Qt::Key_PageUp, Qt::Key_PageDown}) {
            from->setFocus();
            QTest::keyClick(from, pressed);
            QCOMPARE(m_window->currentSection(), -1);
            QCOMPARE(field(), m_window->searchField());
        }
    }
    QTest::keyClick(field(), Qt::Key_F3);
    QCOMPARE(field(), m_window->searchField());
}

void TestSettingsKeys::aWindowWithoutASearchFieldStaysInItsList()
{
    CSectionsWindow window(nullptr, QString(), QSize(500, 300), QSize(200, 100));
    auto *tick = new QCheckBox("Tick");
    window.addSection("One", tick);
    window.addSection("Two", new QWidget);
    window.setKeys({});
    window.show();
    tick->setFocus();
    QTest::keyClick(tick, Qt::Key_PageUp);
    QCOMPARE(window.focusWidget(), window.sectionList());
    QTest::keyClick(window.sectionList(), Qt::Key_F3);
    QCOMPARE(window.focusWidget(), window.sectionList());
    QTest::keyClick(window.sectionList(), Qt::Key_PageDown);
    QCOMPARE(window.currentSection(), 1);
}

void TestSettingsKeys::aHeaderIsNeverSelected()
{
    QListWidget *list = m_window->sectionList();
    // The row with the blue bar; -1 when there is not exactly one.
    const auto selected = [list] { return list->selectedItems().size() == 1 ? list->row(list->selectedItems().first()) : -1; };
    const std::vector<int> headers{1, 7, 11, 15};
    const auto isHeader = [&headers](int row) { return std::find(headers.begin(), headers.end(), row) != headers.end(); };
    for (const int header : headers) {
        for (const bool isOpen : {false, true}) {  // from elsewhere, and with its first sub-section open already
            m_window->setCurrentSection(isOpen ? header + 1 : 0);
            list->scrollToItem(list->item(header));
            QTest::mouseClick(list->viewport(), Qt::LeftButton, {}, list->visualItemRect(list->item(header)).center());
            QCOMPARE(m_window->currentSection(), header + 1);
            QCOMPARE(list->currentRow(), header + 1);
            QCOMPARE(selected(), header + 1);
        }
    }
    // Down the whole list and back up, with each pair of keys.
    for (const auto &[down, up] : {std::pair(Qt::Key_Down, Qt::Key_Up), std::pair(Qt::Key_PageDown, Qt::Key_PageUp)}) {
        m_window->setCurrentSection(0);
        QList<int> rows{0};
        while (rows.last() < list->count() - 1) {
            QTest::keyClick(field(), down);
            QVERIFY(selected() > rows.last());
            QVERIFY(!isHeader(selected()));
            rows.append(selected());
        }
        QCOMPARE(rows.size(), list->count() - static_cast<qsizetype>(headers.size()));
        for (qsizetype index = rows.size() - 2; index >= 0; --index) {
            QTest::keyClick(field(), up);
            QCOMPARE(selected(), rows[index]);
            QCOMPARE(m_window->currentSection(), rows[index]);
        }
    }
}

void TestSettingsKeys::tabGoesThroughTheWindowInTheOrderOfTheScreen()
{
    const auto top = [this](const QWidget *of) { return of->mapTo(m_window, QPoint()); };
    for (int section = 0; section < m_window->sectionCount(); ++section) {
        if (section == 1 || section == 7 || section == 11 || section == 15)
            continue;  // opens its first sub-section
        m_window->setCurrentSection(section);
        QCoreApplication::processEvents();
        m_window->searchField()->setFocus();
        QList<QWidget *> order;
        // Round once, back to the search field.
        for (int steps = 0; steps < 2000; ++steps) {
            QTest::keyClick(field(), Qt::Key_Tab);
            if (field() == m_window->searchField())
                break;
            order.append(field());
        }
        QCOMPARE(field(), m_window->searchField());
        const QWidget *page = m_window->page(section);
        const bool hasNoDefaults = section == 22;  // the file types are the desktop's
        QVERIFY2(page->isAncestorOf(order.first()), qPrintable(m_window->section(section)->title()));
        qsizetype inPage = 0;
        while (inPage < order.size() && page->isAncestorOf(order[inPage]))
            ++inPage;
        for (qsizetype index = 1; index < inPage; ++index)
            QVERIFY(top(order[index]).y() > top(order[index - 1]).y() || top(order[index]).x() > top(order[index - 1]).x());
        // Then the buttons from left to right, Apply only while it is not grey, and Restore Defaults not on a page without defaults.
        QCOMPARE(order[inPage], m_window->importButton());
        QCOMPARE(order[inPage + 1], m_window->exportButton());
        QCOMPARE(order[inPage + 2] == m_window->restoreDefaultsButton(), !hasNoDefaults);
        for (qsizetype index = inPage + 1; index < order.size(); ++index)
            QVERIFY(top(order[index]).x() > top(order[index - 1]).x());
        QVERIFY(order.contains(m_window->okButton()) && order.contains(m_window->cancelButton()));
        // Shift+Tab goes the same way back.
        for (auto back = order.crbegin(); back != order.crend(); ++back) {
            QTest::keyClick(field(), Qt::Key_Backtab, Qt::ShiftModifier);
            QCOMPARE(field(), *back);
        }
        QTest::keyClick(field(), Qt::Key_Backtab, Qt::ShiftModifier);
        QCOMPARE(field(), m_window->searchField());
    }
}

void TestSettingsKeys::tabFollowsTheButtonsOfARow()
{
    CKeyboardShortcutsSection *file = shortcuts("File");
    m_window = keysWindow();
    m_window->activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(m_window));
    m_window->setCurrentSection(0);
    file->assign(save, key("F9"));
    QCoreApplication::processEvents();
    file->removeButton(save, 0)->setFocus();
    QTest::keyClick(field(), Qt::Key_Tab);
    QCOMPARE(field(), file->addButton(save));
    QTest::keyClick(field(), Qt::Key_Tab);
    QCOMPARE(field(), file->removeButton(save, 1));  // of the key just added
    // A button that goes away leaves the focus with the next one.
    QTest::keyClick(field(), Qt::Key_Space);
    QVERIFY(field() != nullptr && field()->isVisible());
    QVERIFY(m_window->page(m_window->currentSection())->isAncestorOf(field()));
}

void TestSettingsKeys::theScalingKeysDoAsTheSlider()
{
    auto *general = qobject_cast<CGeneralSection *>(m_window->section(0));
    const auto press = [this](Qt::Key pressed) {
        QTest::keyClick(m_window->focusWidget(), pressed, Qt::ControlModifier | Qt::AltModifier);
        QCoreApplication::processEvents();
    };
    for (QWidget *from : {static_cast<QWidget *>(m_window->searchField()), static_cast<QWidget *>(m_window->sectionList()),
                          static_cast<QWidget *>(general->languageList()), static_cast<QWidget *>(general->scaleSlider())}) {
        from->setFocus();
        press(Qt::Key_Minus);
        QCOMPARE(chrono_text::programScale(), 95);
        QCOMPARE(general->scaleText()->text(), QString("95%"));
        QCOMPARE(general->scaleSlider()->value(), 19);
        QVERIFY(m_window->applyButton()->isEnabled());
        press(Qt::Key_Equal);
        QCOMPARE(chrono_text::programScale(), 100);
        QVERIFY(!m_window->applyButton()->isEnabled());
    }
    press(Qt::Key_Plus);
    press(Qt::Key_Plus);
    QCOMPARE(chrono_text::programScale(), 110);
    general->revert();  // Discard
    QCOMPARE(chrono_text::programScale(), 100);
    press(Qt::Key_Minus);
    press(Qt::Key_0);
    QCOMPARE(chrono_text::programScale(), 100);
    press(Qt::Key_Minus);
    m_window->apply();
    QCOMPARE(m_settings->value("appearance/scale").toInt(), 95);
    // The limits.
    general->stepScale(0);
    for (int steps = 0; steps < 12; ++steps)
        general->stepScale(-1);
    QCOMPARE(chrono_text::programScale(), 50);
    general->revert();
    // Another key, at once.
    shortcuts("Other")->assign("UI scaling/Larger", key("Ctrl+F7"));
    QTest::keyClick(m_window->sectionList(), Qt::Key_F7, Qt::ControlModifier);
    QCOMPARE(chrono_text::programScale(), 100);
    shortcuts("Other")->revert();
    QTest::keyClick(m_window->sectionList(), Qt::Key_F7, Qt::ControlModifier);
    QCOMPARE(chrono_text::programScale(), 100);
    // In the main window as before: kept at once, also while the Settings window is open.
    m_mainWindow->activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(m_mainWindow.get()));
    QTest::keyClick(m_mainWindow->focusWidget(), Qt::Key_Minus, Qt::ControlModifier | Qt::AltModifier);
    QCoreApplication::processEvents();
    QCOMPARE(chrono_text::programScale(), 95);
    QCOMPARE(m_settings->value("appearance/scale").toInt(), 95);
    QVERIFY(!m_window->hasChanges());
}

void TestSettingsKeys::theScalingKeysAreKeysOfBothWindows()
{
    QString seen;
    answerNextBox(this, "Cancel", seen);
    shortcuts("Settings")->assign(toNext, key("Ctrl+Alt+0"));
    QCOMPARE(seen, QString("This key has already been assigned to \"Back to 100%\"!\nAre you sure you want to re-assign it to \"Next section\"?"));
    answerNextBox(this, "Cancel", seen);
    shortcuts("Other")->assign("UI scaling/Larger", key("F3"));
    QCOMPARE(seen, QString("This key has already been assigned to\n\"Search > Find Next\"\n\"Search settings\"!\nAre you sure you want to re-assign it to \"Larger\"?"));
    answerNextBox(this, "OK", seen);
    shortcuts("Settings")->assign(toNext, key("Ctrl+Alt+0"));
    QVERIFY(shortcuts("Other")->shownKeys("UI scaling/Back to 100%").isEmpty());
    shortcuts("Other")->restoreDefaults();
    QCOMPARE(shortcuts("Settings")->shownKeys(toNext), QStringList({"PgDown"}));
    // As 0.0.36 could save it: the user's own key goes before a default.
    m_settings->setValue("keyboard-shortcuts/Settings%20window%2FNext%20section", "PgDown Ctrl+Alt+0");
    startProgram();
    QCOMPARE(shortcuts("Settings")->shownKeys(toNext), QStringList({"PgDown", "Ctrl+Alt+0"}));
    QVERIFY(shortcuts("Other")->shownKeys("UI scaling/Back to 100%").isEmpty());
}

void TestSettingsKeys::aScalingKeyTheWindowNeedsIsRefused()
{
    const QString smaller = QStringLiteral("UI scaling/Smaller");
    const QStringList before = shortcuts("Other")->shownKeys(smaller);
    QVERIFY(!CKeyboardShortcutsSection::obstacle(m_mainWindow->keyboardCommands(), {smaller, {}, {}}, key("Ctrl+Home"), {}).canBeTakenAway());
    shortcuts("Other")->assign(smaller, key("Ctrl+Home"));
    QCOMPARE(shortcuts("Other")->shownKeys(smaller), before);
    m_settings->setValue("keyboard-shortcuts/UI%20scaling%2FSmaller", "Ctrl+Shift+Home");  // given before 0.0.37
    startProgram();
    QCOMPARE(shortcuts("Other")->shownKeys("UI scaling/Smaller"), QStringList({"Ctrl+Shift+Home"}));
    m_window->searchField()->setFocus();
    QTest::keyClick(m_window->searchField(), Qt::Key_Home, Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(chrono_text::programScale(), 100);
    m_window->close();
    m_mainWindow->activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(m_mainWindow.get()));
    QTest::keyClick(m_mainWindow->focusWidget(), Qt::Key_Home, Qt::ControlModifier | Qt::ShiftModifier);
    QCoreApplication::processEvents();
    QCOMPARE(chrono_text::programScale(), 95);
}

void TestSettingsKeys::thePageStartsLevelWithTheSearchField()
{
    const auto top = [this](const QWidget *of) { return of->mapTo(m_window, QPoint()).y(); };
    const auto bottom = [this](const QWidget *of) { return of->mapTo(m_window, QPoint(0, of->height())).y(); };
    QCOMPARE(top(m_window->page(0)), top(m_window->searchField()));
    QVERIFY(top(m_window->sectionList()) > bottom(m_window->searchField()));
    const QWidget *view = m_window->page(0)->parentWidget();
    QCOMPARE(bottom(view), bottom(m_window->sectionList()));
    const int field = top(m_window->searchField());
    const int list = top(m_window->sectionList());
    m_window->searchField()->setText("zzz");
    QCoreApplication::processEvents();
    QCOMPARE(top(m_window->nothingFound()), field);
    QCOMPARE(top(m_window->searchField()), field);
    QCOMPARE(top(m_window->sectionList()), list);
}

QTEST_MAIN(TestSettingsKeys)
#include "test_settings_keys.moc"
