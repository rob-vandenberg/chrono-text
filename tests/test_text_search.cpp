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
#include "documents/text_styler.h"
#include "editor_themes/text_theme.h"
#include "search/extended_text.h"
#include "search/match_background.h"
#include "search/match_counter.h"
#include "search/text_search.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QSignalSpy>
#include <QStandardPaths>
#include <QtTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_text_search.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: Every part of the text area can differ per language
// v1.2.160: Files with clear names and places
// v0.1.45: Initial release

using namespace chrono_text;

using text_search::Range;

// Searching in a text area: what is found, what Extended stands for, counting, and the background of the matches.
class TestTextSearch : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void extendedStandsForOtherCharacters_data();
    void extendedStandsForOtherCharacters();
    void everyAlphabetHasItsCapitals();
    void caseWordsAndDirectionCount();
    void lineEndingsAreFoundOneAfterTheOther_data();
    void lineEndingsAreFoundOneAfterTheOther();
    void aMatchOutOfViewComesInTheMiddle();
    void foldedLinesOpenAroundAMatch();
    void severalSelectionsLeaveOne();
    void countingFindsEveryMatch();
    void countingStopsWhenTheTextChanges();
    void everyMatchInViewHasABackground();
    void theBackgroundCanBeSeenInEveryTheme();

private:
    void write(const QByteArray &text) const { m_tabs->current()->setTextFromFile(text); }
    ScintillaEditBase *area() const { return m_tabs->current()->textArea(); }
    Scintilla::sptr_t ask(unsigned int message, Scintilla::uptr_t first = 0, Scintilla::sptr_t second = 0) const
    {
        return area()->send(message, first, second);
    }
    static text_search::Query query(const QString &text, SearchMode mode = SearchMode::Normal, bool matchesCase = false, bool isWholeWord = false)
    {
        SearchOptions options;
        options.text = text;
        options.mode = mode;
        options.matchesCase = matchesCase;
        options.isWholeWord = isWholeWord;
        return text_search::queryFor(options);
    }
    std::optional<Range> first(const text_search::Query &wanted) const { return text_search::find(area(), wanted, 0, ask(SCI_GETLENGTH)); }
    qint64 counted(const text_search::Query &wanted, std::vector<Range> ranges) const
    {
        MatchCounter counter;
        QSignalSpy finished(&counter, &MatchCounter::finished);
        counter.start(area(), wanted, std::move(ranges));
        if (finished.isEmpty() && !finished.wait())
            return -1;
        return finished.first().first().toLongLong();
    }
    bool hasBackground(Scintilla::uptr_t position) const { return ask(SCI_INDICATORVALUEAT, MatchBackground::indicator, static_cast<Scintilla::sptr_t>(position)) != 0; }

    std::unique_ptr<DocumentTabs> m_tabs;
    TextStyler *m_styler = nullptr;
};

void TestTextSearch::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    setUpApplication();
}

void TestTextSearch::init()
{
    m_tabs = std::make_unique<DocumentTabs>();
    m_styler = new TextStyler(m_tabs.get(), TextMode::Light);
    m_tabs->append(m_tabs->createDocument());
    m_tabs->resize(600, 400);
    m_tabs->show();
}

void TestTextSearch::cleanup()
{
    m_tabs.reset();
}

void TestTextSearch::extendedStandsForOtherCharacters_data()
{
    QTest::addColumn<QString>("typed");
    QTest::addColumn<QString>("meant");
    const auto row = [](const char *typed, const QString &meant) { QTest::newRow(typed) << QString(typed) << meant; };
    row("plain", "plain");
    row("a\\nb\\rc\\td", "a\nb\rc\td");
    row("\\0", QString(QChar(0)));
    row("\\\\n", "\\n");
    row("\\x41\\x7A", "Az");
    row("\\d065", "A");
    row("\\o101", "A");
    row("\\b01000001", "A");
    row("\\u20ac\\u0041", QString(QChar(0x20ac)) + "A");
    // What isn't one of them stays as typed.
    row("\\q", "\\q");
    row("\\x4", "\\x4");
    row("\\xG1", "\\xG1");
    row("\\d300", "\\d300");
    row("\\d+12", "\\d+12");
    row("\\o181", "\\o181");
    row("end\\", "end\\");
}

void TestTextSearch::extendedStandsForOtherCharacters()
{
    QFETCH(QString, typed);
    QFETCH(QString, meant);
    QCOMPARE(extendedText(typed), meant);
}

void TestTextSearch::everyAlphabetHasItsCapitals()
{
    for (const auto &[text, searched] : {std::pair("CAF\u00c9", "caf\u00e9"), std::pair("\u041c\u0418\u0420", "\u043c\u0438\u0440"),
                                         std::pair("\u039b\u03cc\u03b3\u03bf\u03c2", "\u039b\u038c\u0393\u039f\u03a3")}) {
        write(text);
        QCOMPARE(first(query(searched)), Range(0, ask(SCI_GETLENGTH)));
        QVERIFY(!first(query(searched, SearchMode::Normal, true)));
    }
}

void TestTextSearch::caseWordsAndDirectionCount()
{
    write("Cat concat cat");
    QCOMPARE(first(query("cat")), Range(0, 3));
    QCOMPARE(first(query("cat", SearchMode::Normal, true)), Range(7, 10));
    QCOMPARE(first(query("cat", SearchMode::Normal, true, true)), Range(11, 14));
    QCOMPARE(text_search::find(area(), query("cat"), 11, 0), Range(7, 10));
    QVERIFY(!first(query("\\x63at")));  // Normal: as typed
    QCOMPARE(first(query("\\x63at", SearchMode::Extended)), Range(0, 3));
    QVERIFY(!first(query("")));
}

void TestTextSearch::lineEndingsAreFoundOneAfterTheOther_data()
{
    QTest::addColumn<QByteArray>("text");
    QTest::addColumn<QString>("searched");
    QTest::newRow("LF in CR LF") << QByteArray("a\r\nb\r\nc\r\n") << "\\n";
    QTest::newRow("CR in CR LF") << QByteArray("a\r\nb\r\nc\r\n") << "\\r";
    QTest::newRow("CR LF") << QByteArray("a\r\nb\r\nc\r\n") << "\\r\\n";
    QTest::newRow("LF") << QByteArray("a\nb\nc\n") << "\\n";
}

void TestTextSearch::lineEndingsAreFoundOneAfterTheOther()
{
    QFETCH(QByteArray, text);
    QFETCH(QString, searched);
    write(text);
    const text_search::Query wanted = query(searched, SearchMode::Extended);
    int found = 0;
    Range last{-1, 0};
    while (const auto match = text_search::find(area(), wanted, text_search::selection(area()).end, ask(SCI_GETLENGTH))) {
        QVERIFY(match->start > last.start);
        text_search::select(area(), *match);
        last = *match;
        ++found;
        QVERIFY(found <= 3);
    }
    QCOMPARE(found, 3);
    QCOMPARE(counted(wanted, {{0, ask(SCI_GETLENGTH)}}), 3);
}

void TestTextSearch::aMatchOutOfViewComesInTheMiddle()
{
    QByteArray text;
    for (int line = 0; line < 1000; ++line)
        text += line == 500 ? "needle\n" : line == 2 ? "near\n" : "hay\n";
    write(text);
    QCoreApplication::processEvents();
    text_search::select(area(), *first(query("near")));
    QCOMPARE(ask(SCI_GETFIRSTVISIBLELINE), 0);  // in view: nothing scrolls
    text_search::select(area(), *first(query("needle")));
    const auto middle = ask(SCI_GETFIRSTVISIBLELINE) + ask(SCI_LINESONSCREEN) / 2;
    QVERIFY2(std::abs(middle - 500) <= 1, qPrintable(QString::number(middle)));
    text_search::select(area(), *first(query("near")));
    QCOMPARE(ask(SCI_GETFIRSTVISIBLELINE), 0);
    write(QByteArray(3000, 'x') + "needle");
    text_search::select(area(), *first(query("needle")));
    const auto x = ask(SCI_POINTXFROMPOSITION, 0, 3000);
    QVERIFY(x > 0 && x < area()->viewport()->width());
}

void TestTextSearch::foldedLinesOpenAroundAMatch()
{
    m_tabs->current()->setLanguage("cpp");
    write("int f()\n{\n  inside\n}\n");
    ask(SCI_COLOURISE, 0, -1);
    ask(SCI_SETFOLDLEVEL, 1, SC_FOLDLEVELBASE | SC_FOLDLEVELHEADERFLAG);
    ask(SCI_SETFOLDLEVEL, 2, SC_FOLDLEVELBASE + 1);
    ask(SCI_FOLDLINE, 1, SC_FOLDACTION_CONTRACT);
    QCOMPARE(ask(SCI_GETLINEVISIBLE, 2), 0);
    text_search::select(area(), *first(query("inside")));
    QCOMPARE(ask(SCI_GETLINEVISIBLE, 2), 1);
}

void TestTextSearch::severalSelectionsLeaveOne()
{
    write("one two\none two\n");
    ask(SCI_SETSELECTIONMODE, SC_SEL_RECTANGLE);
    ask(SCI_SETRECTANGULARSELECTIONANCHOR, 0);
    ask(SCI_SETRECTANGULARSELECTIONCARET, 11);
    QCOMPARE(text_search::selections(area()), std::vector<Range>({{0, 3}, {8, 11}}));
    text_search::select(area(), *first(query("two")));
    QCOMPARE(ask(SCI_GETSELECTIONS), 1);
    QCOMPARE(ask(SCI_SELECTIONISRECTANGLE), 0);
    QCOMPARE(text_search::selection(area()), Range(4, 7));
}

void TestTextSearch::countingFindsEveryMatch()
{
    // Over more than one piece, with matches across the places where one piece ends.
    write(QByteArray("abc").repeated(100'000));
    const auto length = ask(SCI_GETLENGTH);
    QCOMPARE(counted(query("abc"), {{0, length}}), 100'000);
    QCOMPARE(counted(query("CA"), {{0, length}}), 99'999);
    QCOMPARE(counted(query("abc"), {{0, 7}, {9, 15}}), 4);  // only whole ones in each
    QCOMPARE(counted(query("abc"), {}), 0);
    QCOMPARE(ask(SCI_GETMODIFY), 0);
    QCOMPARE(ask(SCI_CANUNDO), 0);
}

void TestTextSearch::countingStopsWhenTheTextChanges()
{
    write(QByteArray("abc ").repeated(20'000'000));
    MatchCounter counter;
    QSignalSpy finished(&counter, &MatchCounter::finished);
    QSignalSpy interrupted(&counter, &MatchCounter::interrupted);
    counter.start(area(), query("abc"), {{0, ask(SCI_GETLENGTH)}});
    QVERIFY(counter.isCounting());
    ask(SCI_INSERTTEXT, 0, reinterpret_cast<Scintilla::sptr_t>("x"));
    QVERIFY(!counter.isCounting());
    QCOMPARE(interrupted.size(), 1);
    QCOMPARE(finished.size(), 0);
}

void TestTextSearch::everyMatchInViewHasABackground()
{
    MatchBackground background(m_tabs.get(), m_styler);
    write("cat dog\nCAT\n" + QByteArray("hay\n").repeated(500) + "cat\n");
    const auto last = static_cast<Scintilla::uptr_t>(ask(SCI_GETLENGTH) - 4);
    background.show(query("cat"));
    QTRY_VERIFY(hasBackground(0) && hasBackground(8));
    QVERIFY(!hasBackground(4));
    QVERIFY(!hasBackground(last));  // not in view yet
    ask(SCI_DOCUMENTEND);
    QTRY_VERIFY(hasBackground(last));
    ask(SCI_DOCUMENTSTART);
    QTRY_VERIFY(hasBackground(0));
    text_search::select(area(), {0, 3});  // selected: the colour of a selection
    QTRY_VERIFY(!hasBackground(0) && hasBackground(8));
    ask(SCI_INSERTTEXT, 8, reinterpret_cast<Scintilla::sptr_t>("cat "));
    QTRY_VERIFY(hasBackground(8) && hasBackground(12) && !hasBackground(11));
    ask(SCI_INSERTTEXT, 9, reinterpret_cast<Scintilla::sptr_t>("X"));
    QTRY_VERIFY(!hasBackground(8) && !hasBackground(9) && hasBackground(13));
    background.show(query("dog"));
    QTRY_VERIFY(!hasBackground(13) && hasBackground(4));
    background.show({});
    QVERIFY(!hasBackground(4));
    // Another tab.
    Document *before = m_tabs->current();
    background.show(query("dog"));
    QTRY_VERIFY(hasBackground(4));
    m_tabs->append(m_tabs->createDocument());
    m_tabs->setCurrent(m_tabs->documents().back());
    QCOMPARE(before->textArea()->send(SCI_INDICATORVALUEAT, MatchBackground::indicator, 4), 0);
    write("a dog");
    QTRY_VERIFY(hasBackground(2));
}

void TestTextSearch::theBackgroundCanBeSeenInEveryTheme()
{
    for (const QString &name : text_themes::names()) {
        m_styler->setTheme(name);
        const QColor shown = MatchBackground::colourIn(m_styler->theme());
        const QColor behind = *m_styler->theme().global("Default Style")->background;
        const int difference = std::abs(shown.red() - behind.red()) + std::abs(shown.green() - behind.green()) + std::abs(shown.blue() - behind.blue());
        QVERIFY2(difference >= 60, qPrintable(name));
    }
}

QTEST_MAIN(TestTextSearch)
#include "test_text_search.moc"
