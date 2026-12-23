// SPDX-License-Identifier: AGPL-3.0-only
//
// Tests of the runs of a macro.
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
#include "documents/document_status_bar.h"
#include "documents/document_tabs.h"
#include "import_export/added_shortcuts.h"
#include "keyboard_commands.h"
#include "macros/macros.h"
#include "macros/run_macro_window.h"
#include "main_window.h"
#include "menu_table.h"
#include "search/finder.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QPushButton>
#include <QRadioButton>
#include <QSettings>
#include <QSpinBox>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_macro_runs.cpp 1.2.160

// --- Version history ----------------------------------------------------
// v1.2.160: Files with clear names and places
// v0.2.109: The status bar says that a macro runs
// v0.2.107: Initial release

using namespace chrono_text;

// Searches in macros, macros that run many times, and the macros of the reference program.
class TestMacroRuns : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpApplication(); }
    void init();
    void cleanup();

    void aSearchComesBack();
    void everyChoiceIsKept();
    void aQuestionIsAskedOncePerRun();
    void filesAreReadyForTheNextStep();
    void manyTimesIsOneStepForUndo();
    void untilTheEnd_data();
    void untilTheEnd();
    void escStopsALongRun();
    void theStatusBarSaysThatItRuns();
    void theWindowFollows();

    void macrosOfTheReferenceProgram();
    void stepsThatAreLeftOut();
    void keysOfImportedMacros();

private:
    void startProgram();
    void press(Qt::Key key, Qt::KeyboardModifiers modifiers = Qt::NoModifier) const { QTest::keyClick(area(), key, modifiers); }
    void type(const char *text) const { QTest::keyClicks(area(), QString::fromUtf8(text)); }
    void use(Command command) const { m_window->actionFor(command)->trigger(); }
    Macros &macros() const { return *m_window->keyboardCommands().macros(); }
    ScintillaEditBase *area() const { return m_window->textArea(); }
    QByteArray text() const { return m_window->documentTabs()->current()->bytes(); }
    void fill(const QByteArray &text) const;
    // The Find window, with this text in it.
    FindWindow *find(const QString &text) const;
    RunMacroWindow *runs() const;
    void run(int times) const;
    void runUntilEnd() const;
    void write(const QString &name, const QByteArray &bytes) const;
    QByteArray read(const QString &name) const;
    // Gives the message of the import.
    QString import(const QByteArray &macros, ImportChoices choices = {}) const;

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<MainWindow> m_window;
};

void TestMacroRuns::startProgram()
{
    m_window.reset();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.conf"), QSettings::IniFormat);
    m_window = std::make_unique<MainWindow>(m_settings.get(), QString());
    m_window->show();
    m_window->activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
    area()->setFocus();
}

void TestMacroRuns::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    startProgram();
}

void TestMacroRuns::cleanup()
{
    m_window.reset();
    m_settings.reset();
    m_folder.reset();
}

void TestMacroRuns::fill(const QByteArray &text) const
{
    area()->send(SCI_SETTEXT, 0, reinterpret_cast<Scintilla::sptr_t>(text.constData()));
    area()->send(SCI_GOTOPOS, 0);
    area()->send(SCI_EMPTYUNDOBUFFER);
}

FindWindow *TestMacroRuns::find(const QString &text) const
{
    m_window->finder()->open();
    FindWindow *window = m_window->finder()->window();
    window->setText(text);
    return window;
}

RunMacroWindow *TestMacroRuns::runs() const
{
    use(Command::RunMacro);
    return m_window->findChild<RunMacroWindow *>();
}

void TestMacroRuns::run(int times) const
{
    RunMacroWindow *window = runs();
    window->findChild<QSpinBox *>("times")->setValue(times);
    window->findChild<QRadioButton *>("byNumber")->setChecked(true);
    window->findChild<QPushButton *>("run")->click();
}

void TestMacroRuns::runUntilEnd() const
{
    RunMacroWindow *window = runs();
    window->findChild<QRadioButton *>("untilEnd")->setChecked(true);
    window->findChild<QPushButton *>("run")->click();
}

void TestMacroRuns::write(const QString &name, const QByteArray &bytes) const
{
    QFile file(m_folder->filePath(name));
    QVERIFY(file.open(QFile::WriteOnly));
    file.write(bytes);
}

QByteArray TestMacroRuns::read(const QString &name) const
{
    QFile file(m_folder->filePath(name));
    return file.open(QFile::ReadOnly) ? file.readAll() : QByteArray();
}

QString TestMacroRuns::import(const QByteArray &macros, ImportChoices choices) const
{
    const auto added = readAddedShortcuts("<?xml version=\"1.0\" encoding=\"UTF-8\" ?>\n<NotepadPlus><Macros>" + macros + "</Macros></NotepadPlus>");
    if (!added)
        return "no such file";
    const CImportedSettings imported = withAdded(*added, m_window->keyboardCommands(), choices);
    QSettings settings(m_folder->filePath("import.conf"), QSettings::IniFormat);
    settings.clear();
    for (auto each = imported.values.cbegin(); each != imported.values.cend(); ++each)
        settings.setValue(each.key(), each.value());
    m_window->keyboardCommands().load(settings);
    return imported.notes.join("\n");
}

void TestMacroRuns::aSearchComesBack()
{
    fill("a cat, a Cat, a cat and a dog");
    find("cat");
    use(Command::StartRecording);
    m_window->finder()->findNext();
    type("cow");
    use(Command::StopRecording);
    QCOMPARE(text(), QByteArray("a cow, a Cat, a cat and a dog"));
    QCOMPARE(macros().recording().size(), 2);
    // Another search of the user changes nothing in the macro, and the macro nothing in that search.
    FindWindow *window = find("dog");
    const QStringList history = window->history();
    use(Command::PlayMacro);
    QCOMPARE(text(), QByteArray("a cow, a cow, a cat and a dog"));
    QCOMPARE(window->options().text, QString("dog"));
    QCOMPARE(m_window->finder()->options().text, QString("dog"));
    QCOMPARE(window->history(), history);
    // Also after a restart, with a Find window that was never open.
    startProgram();
    fill("cat dog cat");
    use(Command::PlayMacro);
    QCOMPARE(text(), QByteArray("cow dog cat"));
    QCOMPARE(m_window->finder()->options().text, QString("dog"));
    // Select and Find takes the word at the caret each time.
    fill("one two one two");
    use(Command::StartRecording);
    use(Command::SelectAndFindNext);
    use(Command::StopRecording);
    QCOMPARE(macros().recording(), MacroSteps{MacroStep::ofCommand("Search/Select and Find Next")});
}

void TestMacroRuns::everyChoiceIsKept()
{
    SearchStep step{SearchStep::Action::ReplaceInFiles, {}};
    step.options.text = "a\tb";
    step.options.replacement = "c";
    step.options.filters = "*.txt";
    step.options.folder = "/somewhere";
    step.options.isInSelection = step.options.isBackward = step.options.isWholeWord = step.options.matchesCase = true;
    step.options.wrapsAround = step.options.isInSubFolders = false;
    step.options.dotMatchesNewline = step.options.isInHiddenFolders = step.options.hasBookmarks = step.options.purgesMarks = true;
    step.options.mode = SearchMode::RegularExpression;
    const MacroStep macro = MacroStep::ofSearch(step);
    QCOMPARE(MacroStep::fromJson(macro.toJson()), std::optional(macro));
    const MacroStep plain = MacroStep::ofSearch({SearchStep::Action::Count, {}});
    QCOMPARE(MacroStep::fromJson(plain.toJson()), std::optional(plain));
    QVERIFY(!MacroStep::fromJson({{"Search", "Something else"}}));
}

void TestMacroRuns::aQuestionIsAskedOncePerRun()
{
    int asked = 0;
    m_window->finder()->setAsker([&asked](QWidget *, const Question &) {
        ++asked;
        return Answer::Yes;
    });
    fill("a");
    use(Command::New);
    fill("a");
    FindWindow *window = find("a");
    SearchOptions options = window->options();
    options.replacement = "aa";
    m_window->finder()->window()->showTab(FindWindow::Tab::Replace);
    use(Command::StartRecording);
    emit window->replaceInAllAsked();
    use(Command::StopRecording);
    QCOMPARE(asked, 1);
    QCOMPARE(macros().recording().size(), 1);
    macros().setRecording({MacroStep::ofSearch({SearchStep::Action::ReplaceInAll, options})});
    fill("a");
    m_window->documentTabs()->setCurrent(m_window->documentTabs()->documents()[0]);
    fill("a");
    run(3);
    QCOMPARE(asked, 2);
    QCOMPARE(text(), QByteArray("aaaaaaaa"));
    use(Command::Undo);
    QCOMPARE(text(), QByteArray("a"));
    m_window->documentTabs()->setCurrent(m_window->documentTabs()->documents()[1]);
    QCOMPARE(text(), QByteArray("aaaaaaaa"));
    use(Command::Undo);
    QCOMPARE(text(), QByteArray("a"));
    run(1);
    QCOMPARE(asked, 3);
}

void TestMacroRuns::filesAreReadyForTheNextStep()
{
    m_window->finder()->setAsker([](QWidget *, const Question &) { return Answer::Replace; });
    QDir(m_folder->path()).mkdir("files");
    for (int number = 0; number < 50; ++number)
        write(QString("files/%1.txt").arg(number), "old text");
    SearchOptions options;
    options.text = "old";
    options.replacement = "older";
    options.folder = m_folder->filePath("files");
    options.filters = "*.txt";
    macros().setRecording({MacroStep::ofSearch({SearchStep::Action::ReplaceInFiles, options}), MacroStep::ofText("x")});
    fill("");
    run(2);
    QCOMPARE(text(), QByteArray("xx"));
    for (int number = 0; number < 50; ++number)
        QCOMPARE(read(QString("files/%1.txt").arg(number)), QByteArray("olderer text"));
    QVERIFY(m_window->finder()->options().text.isEmpty());
}

void TestMacroRuns::manyTimesIsOneStepForUndo()
{
    fill("\n\n\n\n\n");
    macros().setRecording({MacroStep::ofText("x"), MacroStep::ofCommand("Text area/LINEDOWN")});
    run(4);
    QCOMPARE(text(), QByteArray("x\n x\n  x\n   x\n\n").replace(" ", ""));
    QVERIFY(runs()->isVisible());
    use(Command::Undo);
    QCOMPARE(text(), QByteArray("\n\n\n\n\n"));
    use(Command::Redo);
    QCOMPARE(text(), QByteArray("x\nx\nx\nx\n\n"));
}

void TestMacroRuns::untilTheEnd_data()
{
    QTest::addColumn<MacroSteps>("steps");
    QTest::addColumn<QByteArray>("before");
    QTest::addColumn<int>("line");
    QTest::addColumn<QByteArray>("after");
    const auto command = [](const char *id) { return MacroStep::ofCommand(QString("Text area/") + id); };
    const MacroSteps down{MacroStep::ofText("- "), command("LINEDOWN"), command("VCHOMEWRAP")};
    QTest::newRow("down") << down << QByteArray("a\nb\nc") << 0 << QByteArray("- a\n- b\n- c");
    QTest::newRow("down, a line ending last") << down << QByteArray("a\nb\nc\n") << 1 << QByteArray("a\n- b\n- c\n");
    QTest::newRow("an empty line between") << down << QByteArray("a\n\nc\n") << 0 << QByteArray("- a\n- \n- c\n");
    QTest::newRow("up") << MacroSteps{MacroStep::ofText("- "), command("LINEUP"), command("VCHOMEWRAP")} << QByteArray("a\nb\nc") << 2 << QByteArray("- a\n- b\n- c");
    QTest::newRow("lines go away") << MacroSteps{command("LINEDELETE")} << QByteArray("a\nb\nc\n") << 1 << QByteArray("a\n");
    QTest::newRow("two lines at a time") << MacroSteps{command("LINEDOWN"), command("LINEDELETE")} << QByteArray("a\nb\nc\nd\n") << 0 << QByteArray("a\nc\n");
    QTest::newRow("nothing moves") << MacroSteps{MacroStep::ofText("x")} << QByteArray("a\nb") << 0 << QByteArray("xa\nb");
}

void TestMacroRuns::untilTheEnd()
{
    QFETCH(MacroSteps, steps);
    QFETCH(QByteArray, before);
    QFETCH(int, line);
    QFETCH(QByteArray, after);
    fill(before);
    area()->send(SCI_GOTOLINE, static_cast<Scintilla::uptr_t>(line));
    macros().setRecording(steps);
    runUntilEnd();
    QCOMPARE(text(), after);
    use(Command::Undo);
    QCOMPARE(text(), before);
}

void TestMacroRuns::escStopsALongRun()
{
    fill("a\nb\nc");
    // Every run makes the file a line longer, so it has no end.
    macros().setRecording({MacroStep::ofCommand("Text area/NEWLINE"), MacroStep::ofText("x")});
    QTimer::singleShot(150, this, [this] {
        type("typed");
        QTest::keyClick(area(), Qt::Key_N, Qt::ControlModifier);  // New
        m_window->activateWindow();
        press(Qt::Key_Escape);
    });
    runUntilEnd();
    QVERIFY(text().size() > 20);
    QVERIFY(!text().contains("typed"));
    QCOMPARE(m_window->documentTabs()->documents().size(), 1);
    use(Command::Undo);
    QCOMPARE(text(), QByteArray("a\nb\nc"));
    type("typed");
    QCOMPARE(text(), QByteArray("typeda\nb\nc"));
}

void TestMacroRuns::theStatusBarSaysThatItRuns()
{
    const auto *sign = m_window->statusBar()->findChild<QLabel *>("recording");
    const int width = m_window->minimumSizeHint().width();
    macros().setRecording({MacroStep::ofText("x")});
    run(2);
    QVERIFY(!sign->isVisible());
    // As "Recording", also in a hidden status bar, and only after a second.
    m_window->documentStatusBar()->setShown(false);
    fill("a\nb\nc");
    macros().setRecording({MacroStep::ofCommand("Text area/NEWLINE"), MacroStep::ofText("x")});
    bool isEarly = true;
    QString shown;
    int isWider = 0;
    QTimer::singleShot(500, this, [&] { isEarly = sign->isVisible(); });
    QTimer::singleShot(1500, this, [&] {
        if (sign->isVisible())
            shown = sign->text();
        isWider = m_window->minimumSizeHint().width() - width;
        press(Qt::Key_Escape);
    });
    runUntilEnd();
    QVERIFY(!isEarly);
    QCOMPARE(shown, QString("Macro running ...  (press Esc to abort)"));
    QCOMPARE(isWider, 0);
    QVERIFY(!sign->isVisible());
    QVERIFY(!m_window->statusBar()->isVisible());
    use(Command::StartRecording);
    QCOMPARE(sign->text(), QString("Recording"));
    QVERIFY(sign->isVisible());
    use(Command::StopRecording);
}

void TestMacroRuns::theWindowFollows()
{
    QVERIFY(!m_window->actionFor(Command::RunMacro)->isEnabled());
    macros().setAll({{"1", "First", {}, {MacroStep::ofText("1")}}, {"2", "Second", {}, {MacroStep::ofText("2")}}});
    QVERIFY(m_window->actionFor(Command::RunMacro)->isEnabled());
    const RunMacroWindow *window = runs();
    auto *macro = window->findChild<QComboBox *>("macro");
    const auto *button = window->findChild<QPushButton *>("run");
    const auto shown = [macro] {
        QStringList names;
        for (int index = 0; index < macro->count(); ++index)
            names += macro->itemText(index);
        return names;
    };
    QCOMPARE(shown(), QStringList({"First", "Second"}));
    macro->setCurrentIndex(1);
    use(Command::StartRecording);
    QVERIFY(!button->isEnabled());
    type("r");
    use(Command::StopRecording);
    QVERIFY(button->isEnabled());
    QCOMPARE(shown(), QStringList({"Current recorded macro", "First", "Second"}));
    QCOMPARE(macro->currentText(), QString("Second"));
    run(2);
    QCOMPARE(text(), QByteArray("r22"));
    macro->setCurrentIndex(0);
    run(1);
    QCOMPARE(text(), QByteArray("r22r"));
    // A macro that goes is no longer in the list, and with the last one nothing can run.
    macros().setAll({});
    macros().setRecording({});
    QCOMPARE(macro->count(), 0);
    QVERIFY(!button->isEnabled());
    QVERIFY(!m_window->actionFor(Command::RunMacro)->isEnabled());
}

void TestMacroRuns::macrosOfTheReferenceProgram()
{
    const QByteArray file =
        "<Macro name=\"Lines\" Ctrl=\"yes\" Alt=\"yes\" Shift=\"no\" Key=\"119\" FolderName=\"Mine\">"
        "<Action type=\"1\" message=\"2170\" wParam=\"0\" lParam=\"0\" sParam=\"a\"/>"
        "<Action type=\"1\" message=\"2170\" wParam=\"0\" lParam=\"0\" sParam=\"b\"/>"
        "<Action type=\"1\" message=\"2170\" wParam=\"0\" lParam=\"0\" sParam=\"&#x000D;\"/>"
        "<Action type=\"1\" message=\"2170\" wParam=\"0\" lParam=\"0\" sParam=\"&#x000A;\"/>"
        "<Action type=\"0\" message=\"2316\" wParam=\"0\" lParam=\"0\" sParam=\"\"/>"
        "<Action type=\"2\" message=\"0\" wParam=\"42016\" lParam=\"0\" sParam=\"\"/>"
        "<Action type=\"3\" message=\"1700\" wParam=\"0\" lParam=\"0\" sParam=\"\"/>"
        "<Action type=\"3\" message=\"1601\" wParam=\"0\" lParam=\"0\" sParam=\"cat\"/>"
        "<Action type=\"3\" message=\"1625\" wParam=\"0\" lParam=\"0\" sParam=\"\"/>"
        "<Action type=\"3\" message=\"1602\" wParam=\"0\" lParam=\"0\" sParam=\"dog\"/>"
        "<Action type=\"3\" message=\"1702\" wParam=\"0\" lParam=\"770\" sParam=\"\"/>"
        "<Action type=\"3\" message=\"1701\" wParam=\"0\" lParam=\"1609\" sParam=\"\"/>"
        "</Macro>";
    QCOMPARE(import(file), QString("Shortcuts taken over: 1."));
    QCOMPARE(macros().all().size(), 1);
    const Macro macro = macros().all().constFirst();
    QCOMPARE(macro.name, QString("Lines"));
    QCOMPARE(macro.submenu, QString("Mine"));
    QCOMPARE(macros().action(macro.id)->shortcut(), QKeySequence("Ctrl+Alt+F8"));
    SearchStep replace{SearchStep::Action::ReplaceAll, {}};
    replace.options.text = "cat";
    replace.options.replacement = "dog";
    replace.options.matchesCase = true;
    replace.options.isInSubFolders = false;
    QCOMPARE(macro.steps, (MacroSteps{MacroStep::ofText("ab"), MacroStep::ofCommand("Text area/NEWLINE"), MacroStep::ofCommand("Text area/DOCUMENTSTART"),
                                      MacroStep::ofCommand("Edit/Convert Case to/UPPERCASE"), MacroStep::ofSearch(replace)}));
    // Commands of the text area without a key in Chrono Text.
    import("<Macro name=\"Ends\" Key=\"0\"><Action type=\"0\" message=\"2314\" wParam=\"0\" lParam=\"0\" sParam=\"\"/>"
           "<Action type=\"1\" message=\"2170\" wParam=\"0\" lParam=\"0\" sParam=\"!\"/><Action type=\"0\" message=\"2325\" wParam=\"0\" lParam=\"0\" sParam=\"\"/>"
           "<Action type=\"0\" message=\"2313\" wParam=\"0\" lParam=\"0\" sParam=\"\"/></Macro>");
    fill("  end");
    QCOMPARE(macros().all().constLast().steps.size(), 4);
    macros().action(macros().all().constLast().id)->trigger();
    QCOMPARE(text(), QByteArray("  end!"));
    QCOMPARE(area()->send(SCI_GETSELECTIONEND) - area()->send(SCI_GETSELECTIONSTART), 6);
    macros().setAll({macro});
    fill("a cat and a Cat");
    macros().action(macro.id)->trigger();
    QCOMPARE(text(), QByteArray("ab\na dog and a Cat"));
    // The same one again is skipped; the same name with other steps gets a number.
    import(file);
    QCOMPARE(macros().all().size(), 1);
    import("<Macro name=\"Lines\" Key=\"0\"><Action type=\"2\" message=\"0\" wParam=\"42016\" lParam=\"0\" sParam=\"\"/></Macro>");
    QCOMPARE(macros().all().size(), 2);
    QCOMPARE(macros().all().constLast().name, QString("Lines (2)"));
}

void TestMacroRuns::stepsThatAreLeftOut()
{
    const QString message = import(
        "<Macro name=\"Some\" Key=\"0\"><Action type=\"2\" message=\"0\" wParam=\"48503\" lParam=\"0\" sParam=\"\"/>"
        "<Action type=\"2\" message=\"0\" wParam=\"48503\" lParam=\"0\" sParam=\"\"/>"
        "<Action type=\"0\" message=\"2190\" wParam=\"0\" lParam=\"0\" sParam=\"\"/>"
        "<Action type=\"7\" message=\"1\" wParam=\"0\" lParam=\"0\" sParam=\"\"/>"
        "<Action type=\"1\" message=\"2170\" wParam=\"0\" lParam=\"0\" sParam=\"x\"/></Macro>"
        "<Macro name=\"None\" Key=\"0\"><Action type=\"2\" message=\"0\" wParam=\"22000\" lParam=\"0\" sParam=\"\"/></Macro>");
    QCOMPARE(message, QString("Shortcuts taken over: 0.\n\nNot taken over:\nMacro › None: it has no step that Chrono Text can do\n\n"
                              "Macros without steps that Chrono Text can't do:\nSome: Tools > MD5 > Generate from selection into clipboard, text command 2190"));
    QCOMPARE(macros().all().size(), 1);
    QCOMPARE(macros().all().constFirst().steps, MacroSteps{MacroStep::ofText("x")});
}

void TestMacroRuns::keysOfImportedMacros()
{
    const auto file = [](const char *name) {
        return QByteArray("<Macro name=\"") + name + "\" Ctrl=\"yes\" Alt=\"no\" Shift=\"no\" Key=\"78\"><Action type=\"1\" message=\"2170\" wParam=\"0\" lParam=\"0\" sParam=\"x\"/></Macro>";
    };
    const QString message = import(file("Careful"), {.overwrites = false});
    QVERIFY2(message.contains("Macro › Careful: ") && message.contains("Ctrl+N"), qPrintable(message));
    QVERIFY(macros().action(macros().all().constFirst().id)->shortcut().isEmpty());
    import(file("Strong"), {.overwrites = true});
    QCOMPARE(macros().action(macros().all().constLast().id)->shortcut(), QKeySequence("Ctrl+N"));
    QVERIFY(m_window->actionFor(Command::New)->shortcut().isEmpty());
}

QTEST_MAIN(TestMacroRuns)
#include "test_macro_runs.moc"
