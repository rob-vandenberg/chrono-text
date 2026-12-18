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
#include "documents/status_bar_sections.h"
#include "main_window.h"
#include "menu_table.h"
#include "preferences.h"
#include "search/character_range_window.h"
#include "search/find_window.h"
#include "search/finder.h"
#include "search/go_to_window.h"
#include "search/incremental_search.h"
#include "search/match_background.h"
#include "search/result_line.h"
#include "search/text_search.h"
#include "settings/appearance.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QCheckBox>
#include <QLabel>
#include <QLineEdit>
#include <QPointer>
#include <QPushButton>
#include <QRadioButton>
#include <QSettings>
#include <QStatusBar>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>
#include <QToolButton>

#include <memory>

// --- Version ------------------------------------------------------------
// test_search_menu.cpp 1.0.139

// --- Version history ----------------------------------------------------
// v1.0.139: Localization is called Regional Formats
// v1.0.133: Uses the Chrono C++ library
// v0.2.69: Initial release

using namespace chrono_text;

using text_search::Range;

// The commands of the Search menu that go to a place: Select and Find, Find (Volatile), Incremental Search, Go to...,
// the two of the brackets, and Find characters in range.
class TestSearchMenu : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void selectAndFindGivesFindItsText();
    void volatileLeavesFindAlone();
    void nothingAtTheCaretDoesNothing();
    void typingSearchesAtOnce();
    void theBarGoesOnAndAround();
    void theKeysOfFindWorkInTheBar();
    void theBarCountsAndHighlights();
    void theBarIsRemembered();
    void theWindowStaysAsNarrowAsItWas();
    void goToALine();
    void goToAnOffset();
    void aClickOnThePositionGoesToo();
    void bracketsBelongTogether();
    void aBracketInACommentIsNoPartner();
    void charactersInARange();
    void wrongNumbersAreTold();

private:
    void startProgram();
    void endProgram();
    ScintillaEditBase *area() const { return m_window->textArea(); }
    void write(const QByteArray &text) const { m_window->documentTabs()->current()->setTextFromFile(text); }
    void select(Scintilla::uptr_t start, Scintilla::sptr_t end) const { area()->send(SCI_SETSEL, start, end); }
    Range selected() const { return text_search::selection(area()); }
    void run(Command command) const { m_window->actionFor(command)->trigger(); }
    IncrementalBar *bar() const { return m_window->incrementalSearch()->bar(); }
    QLineEdit *field() const { return bar()->findChild<QLineEdit *>("incrementalText"); }
    void type(const QString &text) const { QTest::keyClicks(field(), text); }
    template<typename Button> static Button *button(const QWidget *in, const QString &text)
    {
        for (Button *each : in->findChildren<Button *>()) {
            if (each->text().remove('&') == text)
                return each;
        }
        qFatal("%s", qPrintable(text));
    }
    GoToWindow *goTo() const
    {
        run(Command::GoTo);
        GoToWindow *window = nullptr;
        for (GoToWindow *each : m_window->findChildren<GoToWindow *>())
            window = each->isVisible() ? each : window;
        return window;
    }

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
};

void TestSearchMenu::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    setUpApplication();
}

void TestSearchMenu::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    startProgram();
}

void TestSearchMenu::cleanup()
{
    endProgram();
    m_folder.reset();
}

void TestSearchMenu::startProgram()
{
    endProgram();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.conf"), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), QString());
    m_window->show();
    m_window->activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
}

void TestSearchMenu::endProgram()
{
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
}

void TestSearchMenu::selectAndFindGivesFindItsText()
{
    write("cat a.b cat axb CAT");
    select(1, 1);
    run(Command::SelectAndFindNext);
    QCOMPARE(selected(), Range({8, 11}));
    run(Command::FindNext);
    QCOMPARE(selected(), Range({16, 19}));
    run(Command::SelectAndFindNext);
    QCOMPARE(selected(), Range({0, 3}));  // around
    QVERIFY(m_window->statusBar()->currentMessage().contains("first occurrence from the top"));
    run(Command::SelectAndFindPrevious);
    QCOMPARE(selected(), Range({16, 19}));
    // As a plain text, also when Find looked for an expression.
    m_window->finder()->open();
    button<QRadioButton>(m_window->finder()->window(), "Regular expression")->setChecked(true);
    m_window->finder()->window()->reject();
    select(4, 7);
    run(Command::SelectAndFindNext);
    QCOMPARE(selected(), Range({4, 7}));
    QCOMPARE(m_window->finder()->options().text, QString("a.b"));
    QVERIFY(m_window->finder()->options().mode == SearchMode::Normal);
    QCOMPARE(m_window->finder()->window()->history().mid(0, 2), QStringList({"a.b", "cat"}));
}

void TestSearchMenu::volatileLeavesFindAlone()
{
    write("cat dog catalog Cat");
    select(4, 7);
    run(Command::SelectAndFindNext);
    m_window->finder()->open();
    button<QCheckBox>(m_window->finder()->window(), "Match case")->setChecked(true);
    button<QCheckBox>(m_window->finder()->window(), "Match whole word only")->setChecked(true);
    button<QCheckBox>(m_window->finder()->window(), "Wrap around")->setChecked(false);
    m_window->finder()->window()->reject();
    const SearchOptions before = m_window->finder()->options();
    select(2, 2);
    run(Command::FindVolatileNext);
    QCOMPARE(selected(), Range({8, 11}));
    run(Command::FindVolatileNext);
    QCOMPARE(selected(), Range({16, 19}));
    run(Command::FindVolatileNext);
    QCOMPARE(selected(), Range({0, 3}));
    run(Command::FindVolatilePrevious);
    QCOMPARE(selected(), Range({16, 19}));
    QVERIFY(m_window->finder()->options() == before);
    QCOMPARE(m_window->finder()->window()->history(), QStringList({"dog"}));
}

void TestSearchMenu::nothingAtTheCaretDoesNothing()
{
    write("a   b");
    select(2, 2);
    for (const Command command : {Command::SelectAndFindNext, Command::SelectAndFindPrevious, Command::FindVolatileNext, Command::FindVolatilePrevious,
                                  Command::GoToMatchingBrace, Command::SelectBetweenBraces}) {
        run(command);
        QCOMPARE(selected(), Range({2, 2}));
    }
    QVERIFY(m_window->finder()->window() == nullptr);
}

void TestSearchMenu::typingSearchesAtOnce()
{
    write("the bird, a bike, the BIRDS");
    select(5, 5);
    QVERIFY(!bar()->isVisible());
    run(Command::IncrementalSearch);
    QVERIFY(bar()->isVisible());
    QVERIFY(field()->hasFocus());
    type("bi");
    QCOMPARE(selected(), Range({12, 14}));
    type("r");
    QCOMPARE(selected(), Range({22, 25}));
    type("x");
    QCOMPARE(bar()->result()->message(), QString("Phrase not found"));
    QVERIFY(field()->palette().color(QPalette::Text) != bar()->palette().color(QPalette::Text));
    QCOMPARE(selected(), Range({22, 25}));
    QTest::keyClick(field(), Qt::Key_Backspace);
    QCOMPARE(bar()->result()->message(), QString());
    QCOMPARE(field()->palette().color(QPalette::Text), bar()->palette().color(QPalette::Text));
    // Match case searches again, from the same place and around.
    field()->clear();
    type("bird");
    QCOMPARE(selected(), Range({22, 26}));
    button<QCheckBox>(bar(), "Match case")->click();
    QCOMPARE(selected(), Range({4, 8}));
    QCOMPARE(bar()->result()->message(), QString("Reached end of text, continued from the top"));
    // Esc: the match stays, and the text gets the focus.
    QTest::keyClick(field(), Qt::Key_Escape);
    QVERIFY(!bar()->isVisible());
    QVERIFY(area()->hasFocus());
    QCOMPARE(selected(), Range({4, 8}));
    // It opens with the selected text.
    select(12, 16);
    run(Command::IncrementalSearch);
    QCOMPARE(field()->text(), QString("bike"));
    QCOMPARE(field()->selectedText(), QString("bike"));
}

void TestSearchMenu::theBarGoesOnAndAround()
{
    write("one two one two one");
    select(0, 3);
    run(Command::IncrementalSearch);
    run(Command::IncrementalSearch);  // with the focus in the field: the next one
    QCOMPARE(selected(), Range({8, 11}));
    QTest::keyClick(field(), Qt::Key_Return);
    QCOMPARE(selected(), Range({16, 19}));
    QTest::keyClick(field(), Qt::Key_Return);
    QCOMPARE(selected(), Range({0, 3}));
    QCOMPARE(bar()->result()->message(), QString("Reached end of text, continued from the top"));
    QTest::keyClick(field(), Qt::Key_Return, Qt::ShiftModifier);
    QCOMPARE(selected(), Range({16, 19}));
    QCOMPARE(bar()->result()->message(), QString("Reached top of text, continued from the end"));
    area()->setFocus();
    run(Command::IncrementalSearch);  // with the focus in the text: back to the field
    QVERIFY(field()->hasFocus());
    QCOMPARE(selected(), Range({16, 19}));
}

void TestSearchMenu::theKeysOfFindWorkInTheBar()
{
    write("one two one two one");
    select(4, 7);
    run(Command::SelectAndFindNext);  // Find looks for "two"
    select(0, 3);
    run(Command::IncrementalSearch);
    QTest::keyClick(field(), Qt::Key_F3);
    QCOMPARE(selected(), Range({8, 11}));
    QTest::keyClick(field(), Qt::Key_F3, Qt::ShiftModifier);
    QCOMPARE(selected(), Range({0, 3}));
    area()->setFocus();
    QTest::keyClick(area(), Qt::Key_F3);
    QCOMPARE(selected(), Range({4, 7}));
}

void TestSearchMenu::theBarCountsAndHighlights()
{
    write("one two one two one");
    select(8, 11);
    run(Command::IncrementalSearch);
    button<QCheckBox>(bar(), "Count")->click();
    QTRY_COMPARE(bar()->result()->message(), QString("2/3"));
    QTest::keyClick(field(), Qt::Key_Return);
    QTest::keyClick(field(), Qt::Key_Return);
    QTRY_COMPARE(bar()->result()->message(), QString("1/3 - Reached end of text, continued from the top"));
    const auto isHighlighted = [this] { return area()->send(SCI_INDICATORVALUEAT, MatchBackground::incrementalIndicator, 9) != 0; };
    QVERIFY(!isHighlighted());
    button<QCheckBox>(bar(), "Highlight all")->click();
    QTRY_VERIFY(isHighlighted());
    // Find's own background doesn't take it away.
    m_window->finder()->open();
    m_window->finder()->window()->reject();
    QVERIFY(isHighlighted());
    QTest::keyClick(field(), Qt::Key_Escape);
    QVERIFY(!isHighlighted());
    // Numbers as Regional Formats writes them.
    QByteArray many;
    for (int index = 0; index < 1200; ++index)
        many += "one ";
    write(many);
    CRegionalFormats regionalFormats;
    regionalFormats.setFollowsSystem(CRegionalFormats::Group::Numbers, false);
    m_window->setRegionalFormats(regionalFormats);
    select(0, 3);
    run(Command::IncrementalSearch);
    QTest::keyClick(field(), Qt::Key_Return);
    QTRY_COMPARE(bar()->result()->message(), QStringLiteral("2/") + regionalFormats.number(1200, 0));
}

void TestSearchMenu::theBarIsRemembered()
{
    run(Command::IncrementalSearch);
    QVERIFY(bar()->mapTo(m_window.get(), QPoint(0, 0)).y() > area()->mapTo(m_window.get(), QPoint(0, 0)).y());
    for (const char *box : {"Match case", "Highlight all", "Count"}) {
        QVERIFY(!button<QCheckBox>(bar(), box)->isChecked());
        button<QCheckBox>(bar(), box)->click();
    }
    for (QToolButton *each : bar()->findChildren<QToolButton *>()) {
        if (each->toolTip() == "Move this bar to the top") {
            each->click();
            break;
        }
    }
    QVERIFY(bar()->isVisible() && field()->hasFocus());
    QTRY_VERIFY(bar()->mapTo(m_window.get(), QPoint(0, 0)).y() < area()->mapTo(m_window.get(), QPoint(0, 0)).y());
    startProgram();
    QVERIFY(!bar()->isVisible());
    QVERIFY((bar()->options() == IncrementalOptions{true, true, true}));
    run(Command::IncrementalSearch);
    QTRY_VERIFY(bar()->mapTo(m_window.get(), QPoint(0, 0)).y() < area()->mapTo(m_window.get(), QPoint(0, 0)).y());
}

void TestSearchMenu::theWindowStaysAsNarrowAsItWas()
{
    const int narrowest = m_window->minimumSizeHint().width();
    run(Command::IncrementalSearch);
    QVERIFY(m_window->minimumSizeHint().width() <= narrowest);
    m_window->resize(900, 400);
    QTRY_VERIFY(bar()->width() > 800);
    QTRY_COMPARE(button<QCheckBox>(bar(), "Count")->mapTo(bar(), QPoint(0, 0)).y() / 10, field()->mapTo(bar(), QPoint(0, 0)).y() / 10);
    const int low = bar()->height();
    m_window->resize(340, 400);
    QTRY_VERIFY(bar()->height() > low);
    const QCheckBox *count = button<QCheckBox>(bar(), "Count");
    QVERIFY(count->mapTo(bar(), QPoint(count->width(), 0)).x() <= bar()->width());
    QVERIFY(field()->width() >= scaledSize(60));
}

void TestSearchMenu::goToALine()
{
    write("one\ntwo\nthree\nfour");
    select(5, 5);
    QPointer<GoToWindow> window = goTo();
    QVERIFY(window != nullptr);
    auto *wanted = window->findChild<QLineEdit *>("wanted");
    QPushButton *go = button<QPushButton>(window, "Go");
    QTRY_VERIFY(wanted->hasFocus());
    QVERIFY(!go->isEnabled());
    QCOMPARE(window->findChild<QLabel *>("here")->text(), QString("2"));
    QCOMPARE(window->findChild<QLabel *>("last")->text(), QString("4"));
    QTest::keyClicks(wanted, "x-3");
    QCOMPARE(wanted->text(), QString("3"));
    QVERIFY(go->isEnabled());
    QTest::keyClick(wanted, Qt::Key_Return);
    QCOMPARE(selected(), Range({8, 8}));
    QTRY_VERIFY(window == nullptr);
    // More goes to the last line, and 0 to the first one.
    for (const auto &[typed, place] : {std::pair("999999999999999999", 14), std::pair("0", 0)}) {
        window = goTo();
        QTest::keyClicks(window->findChild<QLineEdit *>("wanted"), typed);
        button<QPushButton>(window, "Go")->click();
        QCOMPARE(selected(), Range({place, place}));
        QTRY_VERIFY(window == nullptr);
    }
    // A folded line opens.
    area()->send(SCI_HIDELINES, 2, 2);
    window = goTo();
    QTest::keyClicks(window->findChild<QLineEdit *>("wanted"), "3");
    button<QPushButton>(window, "Go")->click();
    QVERIFY(area()->send(SCI_GETLINEVISIBLE, 2) != 0);
    QTRY_VERIFY(window == nullptr);
    window = goTo();
    button<QPushButton>(window, "Cancel")->click();
    QCOMPARE(selected(), Range({8, 8}));
}

void TestSearchMenu::aClickOnThePositionGoesToo()
{
    auto *sections = m_window->statusBar()->findChild<StatusBarSections *>();
    m_window->resize(900, 400);
    QTRY_VERIFY(sections->width() > 300);
    QTest::mouseClick(sections, Qt::LeftButton, {}, sections->label(StatusBarSections::Position)->geometry().center());
    const auto *window = m_window->findChild<GoToWindow *>();
    QVERIFY(window != nullptr && window->isVisible());
}

void TestSearchMenu::goToAnOffset()
{
    write("a\xC3\xA9\r\nb");  // a, e with an accent, a line ending of two characters, b
    select(1, 1);
    for (const auto &[typed, place] : {std::pair("2", 1), std::pair("3", 1), std::pair("4", 3), std::pair("5", 3), std::pair("6", 5), std::pair("7", 6), std::pair("99", 6)}) {
        QPointer<GoToWindow> window = goTo();
        button<QRadioButton>(window, "Offset")->click();
        QCOMPARE(window->findChild<QLabel *>("here")->text(), QString::number(selected().start + 1));
        QCOMPARE(window->findChild<QLabel *>("last")->text(), QString("7"));
        QTest::keyClicks(window->findChild<QLineEdit *>("wanted"), typed);
        button<QPushButton>(window, "Go")->click();
        QCOMPARE(selected(), Range({place, place}));
        QTRY_VERIFY(window == nullptr);
    }
}

void TestSearchMenu::bracketsBelongTogether()
{
    write("x((a[1]))y (");
    select(1, 1);
    run(Command::GoToMatchingBrace);
    QCOMPARE(selected(), Range({9, 9}));
    run(Command::GoToMatchingBrace);
    QCOMPARE(selected(), Range({2, 2}));
    run(Command::GoToMatchingBrace);
    QCOMPARE(selected(), Range({9, 9}));
    select(5, 5);
    run(Command::SelectBetweenBraces);
    QCOMPARE(selected(), Range({4, 7}));
    select(12, 12);  // without a partner
    run(Command::GoToMatchingBrace);
    QCOMPARE(selected(), Range({12, 12}));
    run(Command::SelectBetweenBraces);
    QCOMPARE(selected(), Range({12, 12}));
}

void TestSearchMenu::aBracketInACommentIsNoPartner()
{
    // So long that its end was never in view.
    QByteArray text = "{\n";
    for (int line = 0; line < 3000; ++line)
        text += "  f();  // }\n";
    text += "}\n";
    write(text);
    m_window->documentTabs()->current()->setLanguage("cpp");
    select(0, 0);
    run(Command::GoToMatchingBrace);
    QCOMPARE(selected(), Range({text.size() - 1, text.size() - 1}));
}

void TestSearchMenu::charactersInARange()
{
    write("ab\xC3\xA9\xE2\x82\xAC" "c\r\nd");  // e with an accent, the euro sign
    select(0, 0);
    run(Command::FindCharactersInRange);
    CharacterRangeWindow *window = m_window->characterRangeWindow();
    QPushButton *find = button<QPushButton>(window, "Find");
    find->click();
    QCOMPARE(selected(), Range({2, 4}));
    find->click();
    QCOMPARE(selected(), Range({4, 7}));
    find->click();
    QCOMPARE(selected(), Range({4, 7}));
    QCOMPARE(window->result()->message(), QString("No such character was found."));
    button<QCheckBox>(window, "Wrap around")->click();
    find->click();
    QCOMPARE(selected(), Range({2, 4}));
    QCOMPARE(window->result()->message(), QString("Reached end of text, continued from the top"));
    button<QRadioButton>(window, "Up")->click();
    find->click();
    QCOMPARE(selected(), Range({4, 7}));
    auto *first = window->findChild<QLineEdit *>("first");
    auto *last = window->findChild<QLineEdit *>("last");
    QVERIFY(!first->isEnabled() && !last->isEnabled());
    button<QRadioButton>(window, "Custom range (0-255):")->click();
    QVERIFY(first->isEnabled() && last->isEnabled());
    first->setText("233");
    last->setText("233");
    find->click();
    QCOMPARE(selected(), Range({2, 4}));
    // A line ending of two characters is found as one, and the search goes on behind it.
    button<QRadioButton>(window, "Down")->click();
    first->setText("10");
    last->setText("13");
    find->click();
    QCOMPARE(selected(), Range({8, 10}));
    button<QRadioButton>(window, "ASCII characters (0-127)")->click();
    find->click();
    QCOMPARE(selected(), Range({10, 11}));
    QVERIFY(window->isVisible());
    button<QPushButton>(window, "Close")->click();
    QVERIFY(!window->isVisible());
}

void TestSearchMenu::wrongNumbersAreTold()
{
    write("abc");
    run(Command::FindCharactersInRange);
    CharacterRangeWindow *window = m_window->characterRangeWindow();
    button<QRadioButton>(window, "Custom range (0-255):")->click();
    for (const auto &[first, last] : {std::pair("", ""), std::pair("9", "5"), std::pair("0", "256"), std::pair("a", "5"), std::pair("-1", "5")}) {
        window->findChild<QLineEdit *>("first")->setText(first);
        window->findChild<QLineEdit *>("last")->setText(last);
        button<QPushButton>(window, "Find")->click();
        QCOMPARE(window->result()->message(), QString("Type numbers from 0 to 255, the smaller one first."));
        QCOMPARE(selected(), Range({0, 0}));
    }
}

QTEST_MAIN(TestSearchMenu)
#include "test_search_menu.moc"
