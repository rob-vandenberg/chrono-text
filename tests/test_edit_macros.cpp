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

#include "application_setup.h"
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/file_window_choices.h"
#include "keyboard_commands.h"
#include "macros/edit_macros_window.h"
#include "macros/macros.h"
#include "macros/step_names.h"
#include "main_window.h"
#include "menu_table.h"

#include <QAction>
#include <QCheckBox>
#include <QFileDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSettings>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_edit_macros.cpp 0.2.108

// --- Version history ----------------------------------------------------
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
    void namesMustDiffer();
    void aKeyGoesFromOneToAnother();
    void aDeletedMacroFreesItsKey();
    void theRecordingCanBeSavedAgain();
    void itIsGrayWithoutMacros();
    void stepsInPlainWords();
    void choicesStandAboveTheName();

private:
    void open();
    template<typename T>
    T *part(const char *name) const { return m_edit->findChild<T *>(QLatin1String(name)); }
    void click(const char *name) const { part<QPushButton>(name)->click(); }
    void choose(int macro) const { part<QListWidget>("macros")->setCurrentRow(macro); }
    void rename(const QString &name) const;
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

void TestEditMacros::cleanup()
{
    m_edit.reset();
    m_window.reset();
    m_settings.reset();
    m_folder.reset();
}

void TestEditMacros::open()
{
    m_edit = std::make_unique<EditMacrosWindow>(commands(), m_window.get());
    m_edit->show();
    QVERIFY(QTest::qWaitForWindowActive(m_edit.get()));
}

void TestEditMacros::rename(const QString &name) const
{
    auto *field = part<QLineEdit>("name");
    field->selectAll();
    name.isEmpty() ? QTest::keyClick(field, Qt::Key_Delete) : QTest::keyClicks(field, name);
}

void TestEditMacros::pressForKey(const QKeySequence &key) const
{
    // The window that asks for a key, and then the one that asks whether another command may lose it.
    QTimer::singleShot(0, m_edit.get(), [key] {
        QWidget *asks = QApplication::activeModalWidget();
        QTest::keyClick(asks, key[0].key(), key[0].keyboardModifiers());
        for (QPushButton *button : asks->findChildren<QPushButton *>()) {
            if (button->text().remove('&') == "OK")
                button->click();
        }
    });
    part<QPushButton>("addKey")->click();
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
    QVERIFY(!part<QPushButton>("apply")->isEnabled());
    rename("Other");
    click("deleteStep");
    pressForKey(QKeySequence("Ctrl+Alt+F9"));
    choose(1);
    click("deleteMacro");
    QCOMPARE(part<QListWidget>("macros")->count(), 1);
    QVERIFY(part<QPushButton>("apply")->isEnabled());
    QCOMPARE(macros().all(), m_macros);
    click("cancel");
    QVERIFY(!m_edit->isVisible());
    QCOMPARE(macros().all(), m_macros);
    QCOMPARE(Macros::kept(m_settings.get()), m_macros);
    QCOMPARE(keys("1"), QList<QKeySequence>{QKeySequence("Ctrl+Alt+F8")});
}

void TestEditMacros::applyKeepsTheChanges()
{
    rename("Other");
    pressForKey(QKeySequence("Ctrl+Alt+F9"));
    click("apply");
    QVERIFY(m_edit->isVisible());
    QVERIFY(!part<QPushButton>("apply")->isEnabled());
    QCOMPARE(macros().find("1")->name, QString("Other"));
    QCOMPARE(macros().action("1")->text(), QString("Other"));
    QCOMPARE(macros().action("1")->shortcuts(), QList<QKeySequence>({QKeySequence("Ctrl+Alt+F8"), QKeySequence("Ctrl+Alt+F9")}));
    // What comes after it is undone by Cancel, what was applied is not.
    choose(1);
    QCOMPARE(part<QLineEdit>("name")->text(), QString("Second"));
    click("deleteMacro");
    click("cancel");
    QCOMPARE(Macros::kept(m_settings.get()), macros().all());
    QCOMPARE(macros().all().size(), 2);
    QCOMPARE(macros().find("2")->submenu, QString("Mine"));
    // OK keeps the rest.
    open();
    choose(1);
    click("deleteMacro");
    click("ok");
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
    click("ok");
    QCOMPARE(macros().find("1")->steps, MacroSteps{MacroStep::ofText("1st")});
}

void TestEditMacros::namesMustDiffer()
{
    const auto *problem = part<QLabel>("problem");
    rename("Second");
    QCOMPARE(problem->text(), QString("There are two macros with the name “Second”."));
    QVERIFY(!part<QPushButton>("ok")->isEnabled());
    QVERIFY(!part<QPushButton>("apply")->isEnabled());
    rename("");
    QCOMPARE(problem->text(), QString("A macro has no name."));
    choose(1);
    QVERIFY(!part<QPushButton>("ok")->isEnabled());
    choose(0);
    rename("Third");
    QVERIFY(problem->text().isEmpty());
    QVERIFY(part<QPushButton>("ok")->isEnabled());
}

void TestEditMacros::aKeyGoesFromOneToAnother()
{
    rename("Renamed");
    choose(1);
    QString question;
    QTimer::singleShot(0, m_edit.get(), [&question] {
        QWidget *asks = QApplication::activeModalWidget();
        QTest::keyClick(asks, Qt::Key_F8, Qt::ControlModifier | Qt::AltModifier);
        for (const QLabel *label : asks->findChildren<QLabel *>())
            question += label->text();
        for (QPushButton *button : asks->findChildren<QPushButton *>()) {
            if (button->text().remove('&') == "OK") {
                QTimer::singleShot(0, qApp, [] {
                    for (QPushButton *each : QApplication::activeModalWidget()->findChildren<QPushButton *>()) {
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
    part<QPushButton>("addKey")->click();
    QVERIFY2(question.contains("Renamed"), qPrintable(question));
    QCOMPARE(keys("2"), QList<QKeySequence>());
    click("ok");
    QCOMPARE(keys("1"), QList<QKeySequence>());
    QCOMPARE(keys("2"), QList<QKeySequence>{QKeySequence("Ctrl+Alt+F8")});
}

void TestEditMacros::aDeletedMacroFreesItsKey()
{
    click("deleteMacro");
    QCOMPARE(part<QLineEdit>("name")->text(), QString("Second"));
    pressForKey(QKeySequence("Ctrl+Alt+F8"));
    click("ok");
    QCOMPARE(keys("2"), QList<QKeySequence>{QKeySequence("Ctrl+Alt+F8")});
    QCOMPARE(macros().all().size(), 1);
}

void TestEditMacros::theRecordingCanBeSavedAgain()
{
    macros().setRecording(m_macros[0].steps, true);
    QVERIFY(!m_window->actionFor(Command::SaveMacro)->isEnabled());
    click("deleteMacro");
    click("apply");
    QVERIFY(m_window->actionFor(Command::SaveMacro)->isEnabled());
}

void TestEditMacros::itIsGrayWithoutMacros()
{
    const QAction *action = m_window->actionFor(Command::EditMacros);
    QVERIFY(action->isEnabled());
    m_window->actionFor(Command::StartRecording)->trigger();
    QVERIFY(!action->isEnabled());
    m_window->actionFor(Command::StopRecording)->trigger();
    QVERIFY(action->isEnabled());
    click("deleteMacro");
    click("deleteMacro");
    QVERIFY(!part<QLineEdit>("name")->isEnabled());
    QVERIFY(!part<QPushButton>("deleteMacro")->isEnabled());
    QVERIFY(steps().isEmpty());
    click("ok");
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
    QCOMPARE(search(SearchStep::Action::FindInFiles), QString("Find “%2 cat” in the files of /pets"));
    QCOMPARE(search(SearchStep::Action::ReplaceInFiles), QString("Replace “%2 cat” with “dog” in the files of /pets"));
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

QTEST_MAIN(TestEditMacros)
#include "test_edit_macros.moc"
