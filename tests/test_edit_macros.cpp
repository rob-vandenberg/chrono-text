// SPDX-License-Identifier: AGPL-3.0-only
//
// Tests of the window Edit Macros.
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

#include "files_on_disk/shown_path.h"
#include "chrono/dialog/c_window_blocker.h"
#include "dialog_boxes.h"
#include "application_setup.h"
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/file_window_choices.h"
#include "keyboard_commands.h"
#include "macros/edit_macros_window.h"
#include "macros/macro_page.h"
#include "macros/macros.h"
#include "macros/step_names.h"
#include "main_window.h"
#include "menu_table.h"
#include "preferences.h"
#include "settings/appearance.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/scaled_style.h"
#include "chrono/sections_window/c_search_field.h"
#include "chrono/sections_window/c_window_look.h"
#include "chrono/sections_window/pages/c_shortcuts_window.h"

#include <QScopeGuard>
#include <QScrollBar>
#include <QAction>
#include <QCheckBox>
#include <QFileDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPointer>
#include <QPushButton>
#include <QSettings>
#include <QStyleFactory>
#include <QTemporaryDir>
#include <QTimer>
#include <QToolTip>
#include <QTranslator>
#include <QtTest>

#include <functional>
#include <memory>

// --- Version ------------------------------------------------------------
// test_edit_macros.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Paths are shown as Windows writes them
// v1.2.173: No page scrolls sideways at any size
// v1.2.160: Files with clear names and places
// v1.2.156: The boxes are a CDialogBox
// v1.0.133: Uses the Chrono C++ library
// v0.2.111: The first of two keys can be taken from a command
// v0.2.110: The keys in the list, and the places of the parts
// v0.2.109: The texts of searches and replacements
// v0.2.108: Initial release

using namespace chrono_text;

// The window Edit Macros, and the place of the tick boxes in a file window.
class TestEditMacros : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpApplication(); }
    void init();
    void cleanup();

    void cancelBringsEverythingBack();
    void applyKeepsTheChanges();
    void aStepIsChangedMovedAndDeleted();
    void aSearchIsChanged();
    void aReplacementIsChanged();
    void namesMustDiffer();
    void aKeyGoesFromOneToAnother();
    void aDeletedMacroFreesItsKey();
    void theRecordingIsChanged();
    void theRecordingCanBeDeleted();
    void theNameOfTheRecordingIsKept();
    void whatHappensElsewhereIsTakenOver();
    void theSearchFindsNamesAndSteps();
    void aSubmenuOpensItsFirstMacro();
    void anotherLanguageIsNoChange();
    void leavingTheProgramAsks();
    void itIsGrayWithoutMacros();
    void stepsInPlainWords();
    void choicesStandAboveTheName();
    void theListShowsTheKeys();
    void aMacroHasOneKey();
    void theFirstKeyOfTwoIsTakenFromACommand();
    void aLongNameEndsInDots();
    void thePartsStandInLine();
    void noPageScrollsSideways();

private:
    void open();
    template<typename T>
    T *part(const char *name) const { return m_edit->currentPage()->findChild<T *>(QLatin1String(name)); }
    // One of the two buttons of the open macro in the list: the one that takes its key away, the one that asks for a key.
    QPushButton *rowButton(int place) const
    {
        QCoreApplication::processEvents();
        return m_edit->rowEnds()->buttons(m_edit->sectionList()->currentRow()).at(place);
    }
    void click(const char *name) const { part<QPushButton>(name)->click(); }
    // A row of the list.
    void choose(int row) const { m_edit->sectionList()->setCurrentRow(row); }
    QStringList sections() const;
    // Presses a button in the question that comes next.
    void answer(const QString &button) const;
    void rename(const QString &name) const;
    // In the line of the list that is being changed.
    void typeInLine(const QString &text) const;
    void openWith(const SearchStep &step);
    void pressForKey(const QKeySequence &key) const;
    QStringList steps() const;
    KeyboardCommands &commands() const { return m_window->keyboardCommands(); }
    Macros &macros() const { return *commands().macros(); }
    QList<QKeySequence> keys(const char *id) const { return commands().keys(KeyboardCommands::macroCommand(id)); }

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<MainWindow> m_window;
    std::unique_ptr<EditMacrosWindow> m_edit;
    QList<Macro> m_macros;
};

void TestEditMacros::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.conf"), QSettings::IniFormat);
    m_window = std::make_unique<MainWindow>(m_settings.get(), QString());
    m_window->show();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
    m_macros = {{"1", "First", {}, {MacroStep::ofText("one"), MacroStep::ofCommand("Text area/NEWLINE"), MacroStep::ofText("two")}},
                {"2", "Second", "Mine", {MacroStep::ofText("2")}}};
    commands().changeMacros(m_macros, {{KeyboardCommands::macroCommand("1"), {QKeySequence("Ctrl+Alt+F8")}}});
    open();
}

// At the first size of the window and at its smallest one: the list leaves the page the width it needs.
void TestEditMacros::noPageScrollsSideways()
{
    const auto back = qScopeGuard([] { setProgramScale(100); });
    for (const int scale : {100, 125, 150}) {
        m_edit.reset();
        setProgramScale(scale);
        open();
        for (const bool isSmallest : {false, true}) {
            if (isSmallest)
                m_edit->resize(m_edit->minimumSize());
            for (int row = 0; row < m_edit->sectionList()->count(); ++row) {
                choose(row);
                QCoreApplication::processEvents();
                for (const QScrollBar *bar : m_edit->findChildren<QScrollBar *>()) {
                    if (bar->orientation() == Qt::Horizontal && bar->isVisible() && bar->maximum() > 0)
                        QFAIL(qPrintable(QStringLiteral("%1 pixels at %2, %3%").arg(bar->maximum()).arg(m_edit->width()).arg(scale)));
                }
            }
        }
    }
}

void TestEditMacros::cleanup()
{
    m_edit.reset();
    m_window.reset();
    m_settings.reset();
    m_folder.reset();
}

void TestEditMacros::open()
{
    m_edit = std::make_unique<EditMacrosWindow>(commands(), m_settings.get(), m_window.get());
    m_edit->show();
    m_edit->activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(m_edit.get()));
    QTRY_VERIFY(m_edit->isActiveWindow());
}

QStringList TestEditMacros::sections() const
{
    QStringList all;
    for (int row = 0; row < m_edit->sectionList()->count(); ++row)
        all += m_edit->sectionList()->item(row)->text();
    return all;
}

void TestEditMacros::answer(const QString &button) const
{
    QTimer::singleShot(0, m_edit.get(), [button] {
        for (QPushButton *each : CWindowBlocker::current()->findChildren<QPushButton *>()) {
            if (each->text().remove('&') == button) {
                each->click();
                return;
            }
        }
        CWindowBlocker::current()->close();
        QFAIL("no such button");
    });
}

void TestEditMacros::rename(const QString &name) const
{
    auto *field = part<QLineEdit>("name");
    field->selectAll();
    name.isEmpty() ? QTest::keyClick(field, Qt::Key_Delete) : QTest::keyClicks(field, name);
}

void TestEditMacros::pressForKey(const QKeySequence &key) const
{
    QPushButton *ask = rowButton(1);
    // The window that asks for a key, and then the one that asks whether another command may lose it.
    QTimer::singleShot(0, m_edit.get(), [key] {
        QWidget *asks = CWindowBlocker::current();
        QTest::keyClick(asks, key[0].key(), key[0].keyboardModifiers());
        for (QPushButton *button : asks->findChildren<QPushButton *>()) {
            if (button->text().remove('&') == "OK")
                button->click();
        }
    });
    ask->click();
}

QStringList TestEditMacros::steps() const
{
    QStringList all;
    const auto *list = part<QListWidget>("steps");
    for (int row = 0; row < list->count(); ++row)
        all += list->item(row)->text();
    return all;
}

void TestEditMacros::cancelBringsEverythingBack()
{
    QVERIFY(!m_edit->applyButton()->isEnabled());
    rename("Other");
    click("deleteStep");
    pressForKey(QKeySequence("Ctrl+Alt+F9"));
    choose(1);
    part<QPushButton>("deleteMacro")->click();
    QCOMPARE(sections(), QStringList{"Other"});  // without the heading of the submenu
    QVERIFY(m_edit->applyButton()->isEnabled());
    QCOMPARE(macros().all(), m_macros);
    answer("Cancel");
    m_edit->cancelButton()->click();
    QVERIFY(m_edit->isVisible() && m_edit->hasChanges());
    answer("Discard");
    m_edit->cancelButton()->click();
    QVERIFY(!m_edit->isVisible());
    QCOMPARE(macros().all(), m_macros);
    QCOMPARE(Macros::kept(m_settings.get()), m_macros);
    QCOMPARE(keys("1"), QList<QKeySequence>{QKeySequence("Ctrl+Alt+F8")});
}

void TestEditMacros::applyKeepsTheChanges()
{
    rename("Other");
    pressForKey(QKeySequence("Ctrl+Alt+F9"));
    m_edit->applyButton()->click();
    QVERIFY(m_edit->isVisible());
    QVERIFY(!m_edit->applyButton()->isEnabled());
    QCOMPARE(macros().find("1")->name, QString("Other"));
    QCOMPARE(macros().action("1")->text(), QString("Other"));
    QCOMPARE(macros().action("1")->shortcuts(), QList<QKeySequence>{QKeySequence("Ctrl+Alt+F9")});
    // What comes after it is undone by Cancel, what was applied is not.
    choose(1);
    QCOMPARE(part<QLineEdit>("name")->text(), QString("Second"));
    part<QPushButton>("deleteMacro")->click();
    answer("Discard");
    m_edit->cancelButton()->click();
    QCOMPARE(Macros::kept(m_settings.get()), macros().all());
    QCOMPARE(macros().all().size(), 2);
    QCOMPARE(macros().find("2")->submenu, QString("Mine"));
    // OK keeps the rest.
    open();
    choose(1);
    part<QPushButton>("deleteMacro")->click();
    m_edit->okButton()->click();
    QVERIFY(!m_edit->isVisible());
    QCOMPARE(Macros::kept(m_settings.get()).size(), 1);
    QCOMPARE(m_settings->value(KeyboardCommands::settingsKey(KeyboardCommands::macroCommand("1"))).toString(), KeyboardCommands::keysText(keys("1")));
}

void TestEditMacros::aStepIsChangedMovedAndDeleted()
{
    auto *list = part<QListWidget>("steps");
    QCOMPARE(steps(), QStringList({"Type “one”", "New line", "Type “two”"}));
    click("changeStep");
    auto *field = qobject_cast<QLineEdit *>(list->indexWidget(list->currentIndex()) != nullptr ? list->indexWidget(list->currentIndex()) : QApplication::focusWidget());
    QVERIFY(field != nullptr);
    QCOMPARE(field->text(), QString("one"));
    field->selectAll();
    QTest::keyClicks(field, "1st");
    QTest::keyClick(field, Qt::Key_Return);
    QVERIFY(m_edit->isVisible());
    QTRY_COMPARE(steps().constFirst(), QString("Type “1st”"));
    QVERIFY(!part<QPushButton>("stepUp")->isEnabled());
    click("stepDown");
    click("stepDown");
    QVERIFY(!part<QPushButton>("stepDown")->isEnabled());
    QCOMPARE(steps(), QStringList({"New line", "Type “two”", "Type “1st”"}));
    list->setCurrentRow(0);
    QVERIFY(!part<QPushButton>("changeStep")->isEnabled());
    list->setFocus();
    QTest::keyClick(list, Qt::Key_Delete);
    QCOMPARE(steps(), QStringList({"Type “two”", "Type “1st”"}));
    click("stepDown");
    click("deleteStep");
    QVERIFY(!part<QPushButton>("deleteStep")->isEnabled());
    m_edit->okButton()->click();
    QCOMPARE(macros().find("1")->steps, MacroSteps{MacroStep::ofText("1st")});
}

void TestEditMacros::typeInLine(const QString &text) const
{
    auto *field = qobject_cast<QLineEdit *>(QApplication::focusWidget());
    QVERIFY(field != nullptr && part<QListWidget>("steps")->isAncestorOf(field));
    field->selectAll();
    text.isEmpty() ? QTest::keyClick(field, Qt::Key_Delete) : QTest::keyClicks(field, text);
    QTest::keyClick(field, Qt::Key_Return);
    QCoreApplication::processEvents();
}

void TestEditMacros::openWith(const SearchStep &step)
{
    m_edit.reset();
    commands().changeMacros({{"1", "First", {}, {MacroStep::ofSearch(step), MacroStep::ofSearch({SearchStep::Action::ClearMarks, {}})}}}, {});
    open();
}

void TestEditMacros::aSearchIsChanged()
{
    SearchStep search{SearchStep::Action::MarkAll, {}};
    search.options.text = "cat";
    search.options.matchesCase = true;
    search.options.mode = SearchMode::RegularExpression;
    openWith(search);
    auto *list = part<QListWidget>("steps");
    const auto *problem = m_edit->messageLine();
    QTest::mouseClick(list->viewport(), Qt::LeftButton, {}, list->visualItemRect(list->item(0)).center());
    QTest::mouseDClick(list->viewport(), Qt::LeftButton, {}, list->visualItemRect(list->item(0)).center());
    typeInLine("c(at");
    QCOMPARE(steps().constFirst(), QString("Mark every “c(at”"));
    QCOMPARE(problem->text(), QString("Find: Invalid regular expression"));
    QVERIFY(!problem->toolTip().isEmpty());
    QVERIFY(!m_edit->okButton()->isEnabled() && !m_edit->applyButton()->isEnabled());
    QTest::keyClick(list, Qt::Key_F2);
    typeInLine("");
    QCOMPARE(steps().constFirst(), QString("Mark every “c(at”"));
    QTest::keyClick(list, Qt::Key_F2);
    typeInLine("c.t");
    QVERIFY(problem->text().isEmpty() && problem->toolTip().isEmpty());
    list->setCurrentRow(1);
    QVERIFY(!part<QPushButton>("changeStep")->isEnabled());
    m_edit->okButton()->click();
    search.options.text = "c.t";
    QCOMPARE(*macros().find("1")->steps.constFirst().search, search);
}

void TestEditMacros::aReplacementIsChanged()
{
    SearchStep search{SearchStep::Action::ReplaceInFiles, {}};
    search.options.text = "cat";
    search.options.replacement = "dog";
    search.options.folder = "/pets";
    search.options.isWholeWord = true;
    search.options.mode = SearchMode::RegularExpression;
    openWith(search);
    auto *list = part<QListWidget>("steps");
    const auto during = [this](const std::function<void(QWidget *)> &step) { QTimer::singleShot(0, m_edit.get(), [step] { step(CWindowBlocker::current()); }); };
    const auto set = [](QWidget *window, const char *name, const QString &text) { window->findChild<QLineEdit *>(QLatin1String(name))->setText(text); };
    const auto button = [](QWidget *window, const char *name) { return window->findChild<QPushButton *>(QLatin1String(name)); };
    during([&](QWidget *window) {
        QCOMPARE(window->findChild<QLineEdit *>("findWhat")->text(), QString("cat"));
        QCOMPARE(window->findChild<QLineEdit *>("replaceWith")->text(), QString("dog"));
        set(window, "findWhat", "");
        QVERIFY(!button(window, "ok")->isEnabled());
        set(window, "findWhat", "c(at");
        QVERIFY(!button(window, "ok")->isEnabled());
        QCOMPARE(window->findChild<QLabel *>("problem")->text(), QString("Find: Invalid regular expression"));
        set(window, "findWhat", "c.t");
        QVERIFY(button(window, "ok")->isEnabled());
        QVERIFY(window->findChild<QLabel *>("problem")->text().isEmpty());
        button(window, "cancel")->click();
    });
    click("changeStep");
    QVERIFY(!m_edit->applyButton()->isEnabled());
    during([&](QWidget *window) {
        set(window, "findWhat", "c.t");
        set(window, "replaceWith", "");
        button(window, "ok")->click();
    });
    QTest::mouseClick(list->viewport(), Qt::LeftButton, {}, list->visualItemRect(list->item(0)).center());
    QTest::mouseDClick(list->viewport(), Qt::LeftButton, {}, list->visualItemRect(list->item(0)).center());
    QCOMPARE(steps().constFirst(), "Replace “c.t” with “” in the files of " + shownPath("/pets"));
    QCOMPARE(*macros().find("1")->steps.constFirst().search, search);
    m_edit->applyButton()->click();
    search.options.text = "c.t";
    search.options.replacement.clear();
    QCOMPARE(*macros().find("1")->steps.constFirst().search, search);
}

void TestEditMacros::namesMustDiffer()
{
    const auto *problem = m_edit->messageLine();
    rename("Second");
    QCOMPARE(problem->text(), QString("There are two macros with the name “Second”."));
    QVERIFY(!m_edit->okButton()->isEnabled());
    QVERIFY(!m_edit->applyButton()->isEnabled());
    rename("");
    QCOMPARE(problem->text(), QString("A macro has no name."));
    choose(1);
    QVERIFY(!m_edit->okButton()->isEnabled());
    choose(0);
    rename("Third");
    QVERIFY(problem->text().isEmpty());
    QVERIFY(m_edit->okButton()->isEnabled());
}

void TestEditMacros::aKeyGoesFromOneToAnother()
{
    rename("Renamed");
    choose(1);
    QPushButton *ask = rowButton(1);
    QString question;
    QTimer::singleShot(0, m_edit.get(), [&question] {
        QWidget *asks = CWindowBlocker::current();
        QTest::keyClick(asks, Qt::Key_F8, Qt::ControlModifier | Qt::AltModifier);
        for (const QLabel *label : asks->findChildren<QLabel *>())
            question += label->text();
        for (QPushButton *button : asks->findChildren<QPushButton *>()) {
            if (button->text().remove('&') == "OK") {
                QTimer::singleShot(0, qApp, [] {
                    for (QPushButton *each : CWindowBlocker::current()->findChildren<QPushButton *>()) {
                        if (each->text().remove('&') != "Cancel") {
                            each->click();
                            return;
                        }
                    }
                });
                button->click();
                return;
            }
        }
    });
    ask->click();
    QVERIFY2(question.contains("Renamed"), qPrintable(question));
    QCOMPARE(keys("2"), QList<QKeySequence>());
    m_edit->okButton()->click();
    QCOMPARE(keys("1"), QList<QKeySequence>());
    QCOMPARE(keys("2"), QList<QKeySequence>{QKeySequence("Ctrl+Alt+F8")});
}

void TestEditMacros::aDeletedMacroFreesItsKey()
{
    part<QPushButton>("deleteMacro")->click();
    QCOMPARE(part<QLineEdit>("name")->text(), QString("Second"));
    pressForKey(QKeySequence("Ctrl+Alt+F8"));
    m_edit->okButton()->click();
    QCOMPARE(keys("2"), QList<QKeySequence>{QKeySequence("Ctrl+Alt+F8")});
    QCOMPARE(macros().all().size(), 1);
}

void TestEditMacros::theRecordingIsChanged()
{
    const QString name = QStringLiteral("Current recorded macro");
    m_edit.reset();
    macros().setRecording({MacroStep::ofText("a"), MacroStep::ofText("b")});
    open();
    QCOMPARE(sections(), QStringList({name, "First", "Mine", "Second"}));
    QCOMPARE(m_edit->currentSection(), 0);
    QCOMPARE(part<QLineEdit>("name")->text(), name);
    QVERIFY(!part<QLineEdit>("name")->isEnabled());
    QVERIFY(m_edit->rowEnds()->buttons(0).isEmpty());
    QVERIFY(part<QPushButton>("deleteMacro")->isEnabled());
    click("deleteStep");
    answer("Discard");
    m_edit->cancelButton()->click();
    QCOMPARE(macros().recording().size(), 2);
    open();
    click("deleteStep");
    QVERIFY(m_edit->applyButton()->isEnabled());
    choose(1);
    QVERIFY(part<QLineEdit>("name")->isEnabled() && rowButton(1)->isEnabled());
    m_edit->applyButton()->click();
    QVERIFY(!m_edit->applyButton()->isEnabled());
    QCOMPARE(macros().recording(), MacroSteps{MacroStep::ofText("b")});
    QCOMPARE(macros().all(), m_macros);
    QCOMPARE(Macros(m_settings.get()).recording(), macros().recording());
    m_edit->okButton()->click();
    m_window->actionFor(Command::PlayMacro)->trigger();
    QCOMPARE(m_window->findChild<DocumentTabs *>()->current()->bytes(), QByteArray("b"));
    // Once a saved macro has it, that one isn't passed over any more.
    macros().setRecording(macros().recording(), true);
    QVERIFY(m_window->actionFor(Command::SaveMacro)->isEnabled());
    open();
    QCOMPARE(m_edit->currentSection(), 1);
}

void TestEditMacros::theRecordingCanBeDeleted()
{
    m_edit.reset();
    commands().changeMacros({}, {});
    const QAction *action = m_window->actionFor(Command::EditMacros);
    QVERIFY(!action->isEnabled());
    macros().setRecording({MacroStep::ofText("a")});
    QVERIFY(action->isEnabled());
    open();
    QCOMPARE(m_edit->sectionCount(), 1);
    part<QPushButton>("deleteMacro")->click();
    m_edit->okButton()->click();
    QVERIFY(macros().recording().isEmpty());
    QVERIFY(!m_window->actionFor(Command::PlayMacro)->isEnabled());
    QVERIFY(!action->isEnabled());
}

void TestEditMacros::theNameOfTheRecordingIsKept()
{
    const QString name = QStringLiteral("Current recorded macro");
    rename(name);
    QTRY_COMPARE(m_edit->messageLine()->text(), QString("The name “Current recorded macro” is kept for the last recording."));
    QVERIFY(!m_edit->okButton()->isEnabled());
    rename("Other");
    QVERIFY(m_edit->okButton()->isEnabled());
    QCOMPARE(Macros::freeName(name, {}), name + " (2)");
}

void TestEditMacros::whatHappensElsewhereIsTakenOver()
{
    rename("Mine too");
    pressForKey(QKeySequence("Ctrl+Alt+F9"));
    QPointer<MacroPage> before = m_edit->currentPage();
    // Saved from the menu, with the key that was chosen here but isn't in use yet.
    commands().addMacro({"3", "Third", {}, {MacroStep::ofText("3")}}, {{KeyboardCommands::macroCommand("3"), {QKeySequence("Ctrl+Alt+F9")}}});
    macros().setRecording({MacroStep::ofText("r")});
    QTRY_COMPARE(sections(), QStringList({"Current recorded macro", "Mine too", "Mine", "Second", "Third"}));
    QCOMPARE(part<QLineEdit>("name")->text(), QString("Mine too"));
    m_edit->applyButton()->click();
    QCOMPARE(keys("1"), QList<QKeySequence>{QKeySequence("Ctrl+Alt+F8")});
    QCOMPARE(keys("3"), QList<QKeySequence>{QKeySequence("Ctrl+Alt+F9")});
    QCOMPARE(macros().find("1")->name, QString("Mine too"));
    // A new recording replaces the one that was being changed.
    choose(0);
    m_edit->activateWindow();  // without a desktop no window is active after the question for a key
    QTRY_VERIFY(m_edit->isActiveWindow());
    click("changeStep");
    typeInLine("other");
    QVERIFY(m_edit->hasChanges());
    m_window->actionFor(Command::StartRecording)->trigger();
    QTRY_COMPARE(sections().constFirst(), QString("Mine too"));
    m_window->actionFor(Command::StopRecording)->trigger();
    macros().setRecording({MacroStep::ofText("new")});
    QTRY_COMPARE(m_edit->sectionCount(), 5);
    QVERIFY(!m_edit->hasChanges());
    choose(0);
    QCOMPARE(steps(), QStringList{"Type “new”"});
}

void TestEditMacros::theSearchFindsNamesAndSteps()
{
    m_edit->searchField()->setText("second");
    QCOMPARE(sections(), QStringList({"Mine", "Second"}));
    m_edit->searchField()->setText("two");
    QCOMPARE(sections(), QStringList{"First"});
    m_edit->searchField()->setText("name");  // only the label of a field
    QVERIFY(sections().isEmpty());
    QVERIFY(m_edit->currentPage() == nullptr);
    m_edit->searchField()->setText("alt+f8");  // a key, as it stands in the list
    QCOMPARE(sections(), QStringList{"First"});
    m_edit->searchField()->setText("no key");
    QVERIFY(sections().isEmpty());
    m_edit->searchField()->setText("first");
    // The macro that is being renamed stays open.
    part<QLineEdit>("name")->setFocus();
    rename("Other");
    QCoreApplication::processEvents();
    QCOMPARE(part<QLineEdit>("name")->text(), QString("Other"));
    QCOMPARE(sections(), QStringList{"Other"});
}

void TestEditMacros::aSubmenuOpensItsFirstMacro()
{
    m_edit.reset();
    commands().changeMacros({{"1", "Table row", "Tables", {MacroStep::ofText("r")}}, {"2", "Other", {}, {MacroStep::ofText("o")}}}, {});
    macros().setRecording({MacroStep::ofText("r")}, true);
    open();
    QVERIFY(m_edit->currentPage() != nullptr);
    QCOMPARE(m_edit->currentPage()->id(), QString("1"));
    // Its name is found too, with its macros.
    choose(0);
    m_edit->searchField()->setText("tables");
    QTRY_COMPARE(sections(), QStringList({"Tables", "Table row"}));
    QVERIFY(m_edit->currentPage() != nullptr);
    QCOMPARE(m_edit->currentPage()->id(), QString("1"));
}

void TestEditMacros::anotherLanguageIsNoChange()
{
    class OtherLanguage : public QTranslator
    {
    public:
        bool isEmpty() const override { return false; }
        QString translate(const char *, const char *text, const char *, int) const override
        {
            return qstrcmp(text, "Current recorded macro") == 0 ? QString("Opgenomen macro") : QString();
        }
    };
    macros().setRecording({MacroStep::ofText("r")});
    open();
    choose(0);
    QVERIFY(!m_edit->hasChanges());
    OtherLanguage other;
    QVERIFY(QCoreApplication::installTranslator(&other));
    QTRY_COMPARE(part<QLineEdit>("name")->text(), QString("Opgenomen macro"));
    QVERIFY(!m_edit->hasChanges());
    QVERIFY(!m_edit->applyButton()->isEnabled());
    QCoreApplication::removeTranslator(&other);
    QTRY_COMPARE(part<QLineEdit>("name")->text(), QString("Current recorded macro"));
    QVERIFY(!m_edit->hasChanges());
}

void TestEditMacros::leavingTheProgramAsks()
{
    Appearance appearance(*m_settings);
    Preferences preferences(*m_window, appearance, *m_settings);
    preferences.openMacros();
    m_edit.reset(preferences.macrosWindow());
    QVERIFY(QTest::qWaitForWindowActive(m_edit.get()));
    QVERIFY(m_edit->keyPairs() != nullptr);
    preferences.openMacros();
    QCOMPARE(preferences.macrosWindow(), m_edit.get());
    rename("Changed");
    answer("Cancel");
    QVERIFY(!m_window->close());
    QVERIFY(m_window->isVisible() && m_edit->isVisible());
    // Keyboard Shortcuts changes the same keys.
    answer("Cancel");
    preferences.openShortcuts();
    QVERIFY(preferences.shortcutsWindow() == nullptr);
    m_edit->setAttribute(Qt::WA_DeleteOnClose, false);  // the test deletes it
    answer("Save");
    preferences.openShortcuts();
    QVERIFY(preferences.shortcutsWindow() != nullptr);
    QCOMPARE(macros().find("1")->name, QString("Changed"));
    delete preferences.shortcutsWindow();
    m_edit.reset();
}

void TestEditMacros::itIsGrayWithoutMacros()
{
    const QAction *action = m_window->actionFor(Command::EditMacros);
    QVERIFY(action->isEnabled());
    m_window->actionFor(Command::StartRecording)->trigger();
    QVERIFY(!action->isEnabled());
    m_window->actionFor(Command::StopRecording)->trigger();
    QVERIFY(action->isEnabled());
    part<QPushButton>("deleteMacro")->click();
    part<QPushButton>("deleteMacro")->click();
    QVERIFY(m_edit->currentPage() == nullptr);
    m_edit->okButton()->click();
    QVERIFY(!action->isEnabled());
    QVERIFY(Macros::kept(m_settings.get()).isEmpty());
}

void TestEditMacros::stepsInPlainWords()
{
    const StepNames names(commands());
    const auto search = [&names](SearchStep::Action action) {
        SearchOptions options;
        options.text = "%2 cat";
        options.replacement = "dog";
        options.folder = "/pets";
        return names.of(MacroStep::ofSearch({action, options}));
    };
    QCOMPARE(names.of(MacroStep::ofCommand("Edit/Convert Case to/UPPERCASE")), QString("Edit › Convert Case to › UPPERCASE"));
    QCOMPARE(names.of(MacroStep::ofCommand("Text area/VCHOME")), QString("Move to the start of the whole line"));
    QCOMPARE(names.of(MacroStep::ofCommand("Custom/gone")), QString("A command that isn't there any more"));
    QCOMPARE(names.of(MacroStep::ofText("a\tb")), QString("Type “a⇥b”"));
    MacroStep click;
    click.carets = {{0, 0}};
    QCOMPARE(names.of(click), QString("Put the caret at position 1"));
    click.carets = {{4, 9}};
    QCOMPARE(names.of(click), QString("Select from position 5 to 10"));
    QCOMPARE(search(SearchStep::Action::FindNext), QString("Find the next “%2 cat”"));
    QCOMPARE(search(SearchStep::Action::FindInFiles), "Find “%2 cat” in the files of " + shownPath("/pets"));
    QCOMPARE(search(SearchStep::Action::ReplaceInFiles), "Replace “%2 cat” with “dog” in the files of " + shownPath("/pets"));
}

void TestEditMacros::choicesStandAboveTheName()
{
    QFileDialog dialog;
    dialog.setOption(QFileDialog::DontUseNativeDialog);
    auto *first = new QCheckBox("First", &dialog);
    auto *second = new QCheckBox("Second", &dialog);
    addChoice(dialog, first);
    addChoice(dialog, second);
    dialog.show();
    const auto place = [&dialog](const QWidget *widget) { return QRect(widget->mapTo(&dialog, QPoint()), widget->size()); };
    const QRect list = place(dialog.findChild<QWidget *>("splitter"));
    const QRect name = place(dialog.findChild<QWidget *>("fileNameEdit"));
    const QRect type = place(dialog.findChild<QWidget *>("fileTypeCombo"));
    QVERIFY(list.bottom() < place(first).top());
    QVERIFY(place(first).bottom() < place(second).top());
    QVERIFY(place(second).bottom() < name.top());
    QVERIFY(name.bottom() < type.top());
    QCOMPARE(place(first).left(), name.left());
    QCOMPARE(place(second).left(), type.left());
    QCOMPARE(place(dialog.findChild<QWidget *>("fileNameLabel")).center().y(), name.center().y());
    QVERIFY(list.height() > name.height() * 4);
}

void TestEditMacros::theListShowsTheKeys()
{
    m_edit.reset();
    macros().setRecording({MacroStep::ofText("r")});
    commands().setKeys({{"Macro/Playback", {QKeySequence("Ctrl+Alt+P")}}});
    open();
    const QListWidget *list = m_edit->sectionList();
    QStringList shown;
    QStringList grays;
    for (int row = 0; row < list->count(); ++row) {
        shown += list->item(row)->data(CRowEnds::textRole).toString();
        if (list->item(row)->data(CRowEnds::isGrayRole).toBool())
            grays += list->item(row)->text();
    }
    QCOMPARE(shown, QStringList({"Ctrl+Alt+P", "Ctrl+Alt+F8", "", "no key"}));
    QCOMPARE(grays, QStringList({"Current recorded macro", "Second"}));
    QCoreApplication::processEvents();
    for (const int row : {0, 2})
        QVERIFY(m_edit->rowEnds()->buttons(row).isEmpty());
    QVERIFY(m_edit->rowEnds()->buttons(1).constFirst()->isEnabled());
    QVERIFY(!m_edit->rowEnds()->buttons(3).constFirst()->isEnabled());
    // A click on a button opens its macro too.
    QCOMPARE(m_edit->currentSection(), 0);
    QTest::mouseClick(m_edit->rowEnds()->buttons(1).constFirst(), Qt::LeftButton);
    QCOMPARE(part<QLineEdit>("name")->text(), QString("First"));
    QCOMPARE(list->item(1)->data(CRowEnds::textRole).toString(), QString("no key"));
    QVERIFY(!rowButton(0)->isEnabled());
    // A gray one is still the row of its macro.
    const QPushButton *gray = m_edit->rowEnds()->buttons(3).constFirst();
    QTest::mouseClick(m_edit->windowHandle(), Qt::LeftButton, {}, gray->mapTo(m_edit.get(), gray->rect().center()));
    QCOMPARE(part<QLineEdit>("name")->text(), QString("Second"));
    QCOMPARE(keys("1").size(), 1);
    m_edit->okButton()->click();
    QVERIFY(keys("1").isEmpty());
}

void TestEditMacros::aMacroHasOneKey()
{
    pressForKey(QKeySequence("Ctrl+Alt+F9"));
    QCOMPARE(m_edit->sectionList()->item(0)->data(CRowEnds::textRole).toString(), QString("Ctrl+Alt+F9"));
    // The key that it had is free.
    choose(1);
    pressForKey(QKeySequence("Ctrl+Alt+F8"));
    m_edit->okButton()->click();
    QCOMPARE(keys("1"), QList<QKeySequence>{QKeySequence("Ctrl+Alt+F9")});
    QCOMPARE(keys("2"), QList<QKeySequence>{QKeySequence("Ctrl+Alt+F8")});
    // One that has more from before keeps the first.
    const QString place = KeyboardCommands::settingsKey(KeyboardCommands::macroCommand("1"));
    m_settings->setValue(place, "Ctrl+Alt+F10 Ctrl+Alt+F9");
    m_edit.reset();
    m_window = std::make_unique<MainWindow>(m_settings.get(), QString());
    QCOMPARE(keys("1"), QList<QKeySequence>{QKeySequence("Ctrl+Alt+F10")});
    commands().setKeys({{"File/Save", {QKeySequence("Ctrl+S"), QKeySequence("F9")}}});
    QCOMPARE(commands().keys("File/Save").size(), 2);
}

void TestEditMacros::theFirstKeyOfTwoIsTakenFromACommand()
{
    const QList<QKeySequence> before = commands().keys("File/Save");
    QCOMPARE(before, QList<QKeySequence>{QKeySequence("Ctrl+S")});
    QString question;
    QPushButton *ask = rowButton(1);
    QTimer::singleShot(0, m_edit.get(), [this, &question] {
        QWidget *asks = CWindowBlocker::current();
        QTest::keyClick(asks, Qt::Key_S, Qt::ControlModifier);
        QTest::keyClick(asks, Qt::Key_1);
        QTimer::singleShot(0, m_edit.get(), [&question] {
            auto *box = qobject_cast<CDialogBox *>(CWindowBlocker::current());
            QVERIFY(box != nullptr);
            question = box->text();
            buttonNamed(*box, "OK")->click();
        });
        for (QPushButton *button : asks->findChildren<QPushButton *>()) {
            if (button->text() == "OK")
                button->click();
        }
    });
    ask->click();
    QCOMPARE(question, QString("Ctrl+S has already been assigned to \"File > Save\"!\nAre you sure you want to re-assign it to \"First\"?"));
    QCOMPARE(commands().keys("File/Save"), before);  // it counts at Apply
    m_edit->applyButton()->click();
    QVERIFY(commands().keys("File/Save").isEmpty());
    QCOMPARE(keys("1"), QList<QKeySequence>{QKeySequence("Ctrl+S, 1")});
}

void TestEditMacros::aLongNameEndsInDots()
{
    // The list gives up the room for a scroll bar once the window has its height.
    for (int round = 0; round < 5; ++round) {
        QCoreApplication::sendPostedEvents();
        QCoreApplication::processEvents();
    }
    const int width = m_edit->sectionList()->width();
    rename(QString(60, 'm'));
    QCoreApplication::processEvents();
    QCOMPARE(m_edit->sectionList()->width(), width);
    QListWidget *list = m_edit->sectionList();
    const auto hintOf = [list](int row) {
        const QPoint place = list->visualItemRect(list->item(row)).center();
        QHelpEvent asks(QEvent::ToolTip, place, list->viewport()->mapToGlobal(place));
        QToolTip::hideText();
        QCoreApplication::sendEvent(list->viewport(), &asks);
        return QToolTip::text();
    };
    QCOMPARE(hintOf(0), QString(60, 'm'));
    QToolTip::hideText();
    QTRY_VERIFY(!QToolTip::isVisible());
    QCOMPARE(hintOf(2), QString());
}

void TestEditMacros::thePartsStandInLine()
{
    QApplication::setStyle(new ScaledStyle(QStyleFactory::create("Fusion")));  // as the program does
    const auto place = [this](const QWidget *widget) { return QRect(widget->mapTo(m_edit.get(), QPoint()), widget->size()); };
    const auto check = [&](const QSize &size) {
        m_edit->resize(size);
        QCoreApplication::processEvents();
        const QRect list = place(m_edit->sectionList());
        const QRect steps = place(part<QListWidget>("steps"));
        const QRect ok = place(m_edit->okButton());
        QCOMPARE(list.bottom(), steps.bottom());
        QCOMPARE(ok.top() - steps.bottom() - 1, CWindowLook::scaledSize(24));
        QCOMPARE(place(part<QLineEdit>("name")).right(), steps.right());
        const QRect remove = place(part<QPushButton>("deleteMacro"));
        for (const char *name : {"changeStep", "stepUp", "stepDown", "deleteStep"}) {
            QCOMPARE(place(part<QPushButton>(name)).left(), remove.left());
            QCOMPARE(place(part<QPushButton>(name)).width(), remove.width());
        }
        QVERIFY(remove.bottom() < place(part<QPushButton>("changeStep")).top());
        if (!m_edit->message().isEmpty()) {
            const QRect message = place(m_edit->messageLine());
            QCOMPARE(message.left(), steps.left());
            QVERIFY(message.top() > steps.bottom() && message.bottom() < ok.top());
        }
    };
    for (const int percent : {100, 50, 150, 100}) {
        setProgramScale(percent);
        QTest::qWait(50);
        for (const char *name : {"First", "Second"}) {  // without a message, and with one
            rename(name);
            QCOMPARE(m_edit->message().isEmpty(), QByteArray(name) == "First");
            for (const QSize &size : {QSize(700, 420), QSize(863, 541), QSize(1200, 777)})
                check(size * percent / 100);
            const double share = double(m_edit->sectionList()->width()) / m_edit->width();
            QVERIFY2(share > 0.42 && share < 0.48, qPrintable(QString::number(share)));
        }
        rename("First");
    }
}

QTEST_MAIN(TestEditMacros)
#include "test_edit_macros.moc"
