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
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "documents/questions.h"
#include "documents/text_editing.h"
#include "main_window.h"
#include "preferences.h"
#include "settings/appearance.h"
#include "settings_pages/indentation_page.h"
#include "settings_pages/typing_page.h"
#include "chrono/sections_window/c_settings_window.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAbstractButton>
#include <QAction>
#include <QButtonGroup>
#include <QCheckBox>
#include <QClipboard>
#include <QElapsedTimer>
#include <QLineEdit>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>

#include <memory>
#include <vector>

// --- Version ------------------------------------------------------------
// test_multi_select_and_indent.cpp 1.2.160

// --- Version history ----------------------------------------------------
// v1.2.160: Files with clear names and places
// v1.0.133: Uses the Chrono C++ library
// v0.2.117: Localization stands between Search and Languages
// v0.2.78: Multi-select Next first selects the word alone
// v0.2.77: Initial release

using namespace chrono_text;

// Edit › Multi-select, the automatic indent, and Ctrl + double click between two characters. In the texts "|" is the caret.
class TestTypingHelp : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void everyPlaceIsSelected_data();
    void everyPlaceIsSelected();
    void theNextPlaceIsAdded();
    void theLatestGoesAndIsSkipped();
    void typingWorksAtEveryPlace();
    void manyPlacesAreAskedFirst();
    void nothingToSelect();
    void aNewLineIsIndented_data();
    void aNewLineIsIndented();
    void theKindOfIndentIsTheLanguages();
    void enterAndItsIndentAreOneStep();
    void onlyTypingIndents();
    void theSelectionBetweenCharacters_data();
    void theSelectionBetweenCharacters();
    void theSettingsAreKept();

private:
    ScintillaEditBase *area() const { return m_window->textArea(); }
    Document *document() const { return m_window->documentTabs()->current(); }
    void put(QByteArray text, const QString &language = "normal") const;
    QByteArray shown() const;
    QByteArray selected() const;  // "0-3 8-11", the latest last
    void run(Command command) const { m_window->actionFor(command)->trigger(); }
    void setAutomatic(AutomaticIndent automatic) const;

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<MainWindow> m_window;
    std::vector<Question> m_asked;
    Answer m_answer = Answer::No;
};

void TestTypingHelp::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.ini"), QSettings::IniFormat);
    m_window = std::make_unique<MainWindow>(m_settings.get(), m_folder->filePath("backup"));
    m_window->resize(900, 600);
    m_window->show();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
    area()->setFocus();
    m_asked.clear();
    m_window->fileCommands()->setAsker([this](QWidget *, const Question &question) {
        m_asked.push_back(question);
        return m_answer;
    });
}

void TestTypingHelp::cleanup()
{
    m_window.reset();
    m_settings.reset();
    m_folder.reset();
}

void TestTypingHelp::put(QByteArray text, const QString &language) const
{
    const qsizetype caret = text.indexOf('|');
    document()->setTextFromFile(text.replace('|', ""));
    document()->setLanguage(language);
    area()->send(SCI_GOTOPOS, static_cast<Scintilla::uptr_t>(std::max<qsizetype>(0, caret)));
}

QByteArray TestTypingHelp::shown() const
{
    return document()->bytes().insert(area()->send(SCI_GETCURRENTPOS), '|');
}

QByteArray TestTypingHelp::selected() const
{
    QByteArrayList all;
    for (Scintilla::uptr_t index = 0; index < static_cast<Scintilla::uptr_t>(area()->send(SCI_GETSELECTIONS)); ++index)
        all += QByteArray::number(qlonglong(area()->send(SCI_GETSELECTIONNSTART, index))) + '-' + QByteArray::number(qlonglong(area()->send(SCI_GETSELECTIONNEND, index)));
    return all.join(' ');
}

void TestTypingHelp::setAutomatic(AutomaticIndent automatic) const
{
    Indentation indentation = m_window->textEditing()->indentation();
    indentation.automatic = automatic;
    m_window->textEditing()->setIndentation(indentation);
}

void TestTypingHelp::everyPlaceIsSelected_data()
{
    QTest::addColumn<Command>("command");
    QTest::addColumn<QByteArray>("places");
    // The selected one is the first, and then going round.
    QTest::newRow("any") << Command::MultiSelectAll << QByteArray("4-7 8-11 13-16 0-3");
    QTest::newRow("case") << Command::MultiSelectAllCase << QByteArray("4-7 13-16 0-3");
    QTest::newRow("word") << Command::MultiSelectAllWord << QByteArray("4-7 8-11 0-3");
    QTest::newRow("both") << Command::MultiSelectAllBoth << QByteArray("4-7 0-3");
}

void TestTypingHelp::everyPlaceIsSelected()
{
    QFETCH(const Command, command);
    QFETCH(const QByteArray, places);
    put("red re|d Red bred");
    run(command);
    QCOMPARE(selected(), places);
    QCOMPARE(area()->send(SCI_GETCURRENTPOS), 7);
    area()->send(SCI_SETSELECTION, 7, 4);  // the same with the word selected
    run(command);
    QCOMPARE(selected(), places);
    QVERIFY(!document()->isUnsaved() && m_asked.empty());
}

void TestTypingHelp::theNextPlaceIsAdded()
{
    put("red Red |red bred red");
    run(Command::MultiSelectNextWord);  // the word alone
    QCOMPARE(selected(), QByteArray("8-11"));
    run(Command::MultiSelectNextWord);
    QCOMPARE(selected(), QByteArray("8-11 17-20"));
    run(Command::MultiSelectNextWord);  // going round
    QCOMPARE(selected(), QByteArray("8-11 17-20 0-3"));
    run(Command::MultiSelectNextBoth);  // nothing is left but "Red"
    QCOMPARE(selected(), QByteArray("8-11 17-20 0-3"));
    run(Command::MultiSelectNext);
    run(Command::MultiSelectNext);
    QCOMPARE(selected(), QByteArray("8-11 17-20 0-3 4-7 13-16"));
    run(Command::MultiSelectNext);
    QCOMPARE(selected(), QByteArray("8-11 17-20 0-3 4-7 13-16"));
    // The new place comes into view.
    put("far|" + QByteArray("\n").repeated(400) + "far");
    run(Command::MultiSelectNextCase);
    run(Command::MultiSelectNextCase);
    QVERIFY(area()->send(SCI_GETFIRSTVISIBLELINE) > 300);
}

void TestTypingHelp::theLatestGoesAndIsSkipped()
{
    put("|red Red red bred");
    run(Command::MultiSelectNextCase);
    run(Command::MultiSelectNextCase);
    QCOMPARE(selected(), QByteArray("0-3 8-11"));
    run(Command::MultiSelectSkip);  // in the way of the last time
    QCOMPARE(selected(), QByteArray("0-3 13-16"));
    run(Command::MultiSelectUndo);
    QCOMPARE(selected(), QByteArray("0-3"));
    run(Command::MultiSelectUndo);
    QCOMPARE(selected(), QByteArray("0-3"));
    run(Command::MultiSelectSkip);
    QCOMPARE(selected(), QByteArray("8-11"));
    run(Command::MultiSelectAll);
    run(Command::MultiSelectUndo);
    QCOMPARE(selected(), QByteArray("8-11 13-16 0-3"));
}

void TestTypingHelp::typingWorksAtEveryPlace()
{
    put("a|b x\nab\nab");
    run(Command::MultiSelectAll);
    QTest::keyClicks(area(), "cd");
    QCOMPARE(document()->bytes(), QByteArray("cd x\ncd\ncd"));
    QTest::keyClick(area(), Qt::Key_Backspace);
    QCOMPARE(document()->bytes(), QByteArray("c x\nc\nc"));
    run(Command::MultiSelectUndo);
    QTest::keyClick(area(), Qt::Key_Z);
    QCOMPARE(document()->bytes(), QByteArray("cz x\ncz\nc"));
}

void TestTypingHelp::manyPlacesAreAskedFirst()
{
    put("|ab" + QByteArray(" ab").repeated(200'000));
    run(Command::MultiSelectAll);
    QCOMPARE(m_asked.size(), std::size_t(1));
    QVERIFY(m_asked[0].text.startsWith("There are 200"));
    QCOMPARE(area()->send(SCI_GETSELECTIONS), 1);
    m_answer = Answer::Yes;
    QElapsedTimer timer;
    timer.start();
    run(Command::MultiSelectAll);
    QCOMPARE(area()->send(SCI_GETSELECTIONS), 200'001);
    qInfo("selected in %lld ms", timer.restart());
    put("|ab" + QByteArray(" ab").repeated(20'000));
    run(Command::MultiSelectAll);
    timer.restart();
    QTest::keyClick(area(), Qt::Key_X);
    QVERIFY(document()->bytes() == "x" + QByteArray(" x").repeated(20'000));
    qInfo("typed in %lld ms", timer.restart());
    m_answer = Answer::No;
}

void TestTypingHelp::nothingToSelect()
{
    put("a  |  b");
    for (const Command command : {Command::MultiSelectAll, Command::MultiSelectNext, Command::MultiSelectSkip, Command::MultiSelectUndo})
        run(command);
    QCOMPARE(selected(), QByteArray("3-3"));
    put("abc");
    area()->send(SCI_SETSELECTION, 2, 0);  // a part of a word is no whole word
    run(Command::MultiSelectAllWord);
    QCOMPARE(selected(), QByteArray("0-2"));
}

void TestTypingHelp::aNewLineIsIndented_data()
{
    QTest::addColumn<QString>("language");
    QTest::addColumn<QByteArray>("before");
    QTest::addColumn<QString>("keys");  // "\n" is Enter
    QTest::addColumn<QByteArray>("after");
    const auto row = [](const char *name, const char *language, const char *before, const char *keys, const char *after) {
        QTest::newRow(name) << QString(language) << QByteArray(before) << QString(keys) << QByteArray(after);
    };
    row("text", "normal", "\ta|", "\nb", "\ta\n\tb|");
    row("text, no brace", "normal", "\ta {|", "\n", "\ta {\n\t|");
    row("an empty line above", "normal", "\ta\n|", "\n", "\ta\n\n\t|");
    row("start of a line", "normal", "\ta\n|b", "\n", "\ta\n\n|b");
    row("in the indent", "normal", "\t|\ta", "\n", "\t\n|\ta");
    row("behind the indent", "normal", "\t|a", "\n", "\t\n\t|a");
    row("in the text", "normal", "\ta|b", "\n", "\ta\n\t|b");
    row("brace", "cpp", "\tif (a) {|", "\nb", "\tif (a) {\n\t\tb|");
    row("brace, comment", "cpp", "a() { // why?|", "\n", "a() { // why?\n\t|");
    row("brace in a comment", "cpp", "\ta; // {|", "\n", "\ta; // {\n\t|");
    row("between braces", "cpp", "\ta {|}", "\nb", "\ta {\n\t\tb|\n\t}");
    row("closing brace", "cpp", "a {\n\tb;|", "\n}", "a {\n\tb;\n}|");
    row("closing brace, inner", "java", "a {\n\tb {\n\t\tc;|", "\n}\n}", "a {\n\tb {\n\t\tc;\n\t}\n}|");
    row("if", "cpp", "if (a)|", "\nb();\nc", "if (a)\n\tb();\nc|");
    row("if in for", "cpp", "\tfor (;;)|", "\nif (b())\nc;\nd", "\tfor (;;)\n\t\tif (b())\n\t\t\tc;\n\td|");
    row("else", "javascript.js", "if (a)\n\tb();|", "\nelse\nc();\nd", "if (a)\n\tb();\nelse\n\tc();\nd|");
    row("if, then a brace", "cs", "\tif (a)|", "\n{\nb", "\tif (a)\n\t{\n\t\tb|");
    row("if on one line", "javascript.js", "\tif (a) b()|", "\n", "\tif (a) b()\n\t|");
    row("no if in Perl", "perl", "if (a)|", "\n", "if (a)\n|");
    row("JSON", "json", "{|}", "\n", "{\n\t|\n}");
    row("Rust", "rust", "fn a() {|", "\nb;\n}", "fn a() {\n\tb;\n}|");
    row("Zig", "zig", "fn a() void {|", "\n", "fn a() void {\n\t|");
    row("Python", "python", "def a():|", "\nif b:  # why\nc", "def a():\n    if b:  # why\n        c|");
    row("Python, no block", "python", "    a = 1|", "\n", "    a = 1\n    |");
    row("HTML", "html", "\t<div class=\"a\">|", "\n<p>b</p>\n</div>", "\t<div class=\"a\">\n\t\t<p>b</p>\n\t</div>|");
    row("HTML, no end tag", "html", "\t<br>|", "\n", "\t<br>\n\t|");
    row("between tags", "html", "\t<b>|</b>", "\n", "\t<b>\n\t|</b>");
    row("XML", "xml", "<a>|", "\n<b/>\n</a>\n", "<a>\n\t<b/>\n</a>\n|");
}

void TestTypingHelp::aNewLineIsIndented()
{
    QFETCH(const QString, language);
    QFETCH(const QByteArray, before);
    QFETCH(const QString, keys);
    QFETCH(const QByteArray, after);
    put(before, language);
    for (const QChar &key : keys)
        key == '\n' ? QTest::keyClick(area(), Qt::Key_Return) : QTest::keyClicks(area(), key);
    QCOMPARE(shown(), after);
}

void TestTypingHelp::theKindOfIndentIsTheLanguages()
{
    Indentation indentation = m_window->textEditing()->indentation();
    QCOMPARE(indentation.automatic, AutomaticIndent::Advanced);
    indentation.own["cpp"] = Indent{true, 2, false};
    m_window->textEditing()->setIndentation(indentation);
    put("a {|", "cpp");
    QTest::keyClick(area(), Qt::Key_Return);
    QCOMPARE(shown(), QByteArray("a {\n  |"));
    setAutomatic(AutomaticIndent::Basic);
    put("  a {|", "cpp");
    QTest::keyClick(area(), Qt::Key_Return);
    QCOMPARE(shown(), QByteArray("  a {\n  |"));
    setAutomatic(AutomaticIndent::None);
    put("  a {|", "cpp");
    QTest::keyClick(area(), Qt::Key_Return);
    QCOMPARE(shown(), QByteArray("  a {\n|"));
}

void TestTypingHelp::enterAndItsIndentAreOneStep()
{
    for (const int ending : {SC_EOL_LF, SC_EOL_CRLF, SC_EOL_CR}) {
        put("\ta {|}", "cpp");
        document()->setLineEnding(ending);
        const QByteArray sign = ending == SC_EOL_LF ? "\n" : ending == SC_EOL_CRLF ? "\r\n" : "\r";
        QTest::keyClick(area(), Qt::Key_Return);
        QCOMPARE(shown(), "\ta {" + sign + "\t\t|" + sign + "\t}");
        area()->send(SCI_UNDO);
        QCOMPARE(shown(), QByteArray("\ta {|}"));
    }
}

void TestTypingHelp::onlyTypingIndents()
{
    put("\ta\n\tb");
    area()->send(SCI_SETSELECTION, 2, 2);
    area()->send(SCI_ADDSELECTION, 5, 5);
    QTest::keyClick(area(), Qt::Key_Return);  // several carets
    QCOMPARE(document()->bytes(), QByteArray("\ta\n\n\tb\n"));
    QApplication::clipboard()->setText("{\nb");
    put("\ta|", "cpp");
    run(Command::Paste);
    QCOMPARE(shown(), QByteArray("\ta{\nb|"));
}

void TestTypingHelp::theSelectionBetweenCharacters_data()
{
    QTest::addColumn<QByteArray>("text");
    QTest::addColumn<QString>("pair");
    QTest::addColumn<bool>("acrossLines");
    QTest::addColumn<QByteArray>("result");
    QTest::newRow("pair") << QByteArray("a(b c|d e)f") << "()" << false << QByteArray("b cd e");
    QTest::newRow("pairs inside") << QByteArray("a((b) c|d (e))f") << "()" << false << QByteArray("(b) cd (e)");
    QTest::newRow("no pair") << QByteArray("(a) bc|d (e)") << "()" << false << QByteArray("bcd");
    QTest::newRow("quotes") << QByteArray("'a' 'b c|d' 'e'") << "''" << true << QByteArray("b cd");
    QTest::newRow("another line") << QByteArray("(a\nbc|d\n)") << "()" << false << QByteArray("bcd");
    QTest::newRow("across lines") << QByteArray("(a\nbc|d\n)") << "()" << true << QByteArray("a\nbcd\n");
    QTest::newRow("no character") << QByteArray("(a bc|d)") << "(" << false << QByteArray("bcd");
    QTest::newRow("outside ASCII") << QByteArray("\xC2\xAB" "a bc|d\xC2\xBB") << QString::fromUtf8("\xC2\xAB\xC2\xBB") << false << QByteArray("a bcd");
}

void TestTypingHelp::theSelectionBetweenCharacters()
{
    QFETCH(const QByteArray, text);
    QFETCH(const QString, pair);
    QFETCH(const bool, acrossLines);
    QFETCH(const QByteArray, result);
    TypingRules rules;
    rules.openingCharacter = pair.left(1);
    rules.closingCharacter = pair.mid(1);
    rules.selectsAcrossLines = acrossLines;
    m_window->textEditing()->setTyping(rules);
    put(text);
    const auto caret = area()->send(SCI_GETCURRENTPOS);
    const QPoint mouse(static_cast<int>(area()->send(SCI_POINTXFROMPOSITION, 0, caret)), static_cast<int>(area()->send(SCI_POINTYFROMPOSITION, 0, caret)) + 3);
    QTest::mouseClick(area()->viewport(), Qt::LeftButton, Qt::ControlModifier, mouse);
    QTest::mouseDClick(area()->viewport(), Qt::LeftButton, Qt::ControlModifier, mouse);
    QCOMPARE(area()->send(SCI_GETSELECTIONS), 1);
    const auto start = area()->send(SCI_GETSELECTIONSTART);
    QCOMPARE(document()->bytes().sliced(start, area()->send(SCI_GETSELECTIONEND) - start), result);
    // Ctrl + click still adds a caret.
    area()->send(SCI_GOTOPOS, 0);
    QTest::qWait(QApplication::doubleClickInterval() + 50);
    QTest::mouseClick(area()->viewport(), Qt::LeftButton, Qt::ControlModifier, mouse);
    QCOMPARE(area()->send(SCI_GETSELECTIONS), 2);
}

void TestTypingHelp::theSettingsAreKept()
{
    Appearance appearance(*m_settings, Theme::Light);
    Preferences preferences(*m_window, appearance, *m_settings);
    preferences.open();
    auto *typing = qobject_cast<TypingPage *>(preferences.window()->section(8));
    auto *indentation = qobject_cast<IndentationPage *>(preferences.window()->section(9));
    QVERIFY(typing != nullptr && indentation != nullptr);
    QCOMPARE(typing->openingField()->text() + typing->closingField()->text(), QString("()"));
    QCOMPARE(indentation->automaticChoice()->checkedId(), 2);
    typing->openingField()->setText("[");
    typing->closingField()->setText("]");
    typing->acrossLinesBox()->click();
    indentation->automaticChoice()->button(1)->click();
    QCOMPARE(m_window->textEditing()->indentation().automatic, AutomaticIndent::Basic);
    preferences.window()->apply();
    QVERIFY(keptTypingRules(m_settings.get()) == m_window->textEditing()->typing());
    QVERIFY(keptIndentation(m_settings.get()) == m_window->textEditing()->indentation());
    QCOMPARE(keptTypingRules(m_settings.get()).openingCharacter, QString("["));
    QVERIFY(keptTypingRules(m_settings.get()).selectsAcrossLines);
    indentation->restoreDefaults();
    QCOMPARE(indentation->automaticChoice()->checkedId(), 2);
    indentation->revert();
    preferences.window()->close();
}

QTEST_MAIN(TestTypingHelp)
#include "test_multi_select_and_indent.moc"
