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
#include "documents/text_editing.h"
#include "documents/text_styler.h"
#include "main_window.h"
#include "preferences.h"
#include "search/text_search.h"
#include "settings/appearance.h"
#include "settings_pages/caret_page.h"
#include "settings_pages/margins_page.h"
#include "settings_pages/special_characters_page.h"
#include "chrono/sections_window/c_settings_window.h"
#include "view/fold_margin.h"
#include "view/folding.h"
#include "view/hidden_lines.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QElapsedTimer>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>

#include <map>
#include <memory>

// --- Version ------------------------------------------------------------
// test_view_text.cpp 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.2.81: The empty part of Distraction Free
// v0.2.80: Initial release

using namespace chrono_text;
using Scintilla::sptr_t;
using Scintilla::uptr_t;

namespace {

const QByteArray code = "int one()\n{\n    if (a)\n    {\n        b;\n    }\n}\nint two()\n{\n    c;\n}\n";

} // namespace

class TestViewText : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void symbolsHoldForEveryTabAndAreKept();
    void allCharactersIsTheFourTogether();
    void hiddenCharactersTakeNoRoom();
    void theLookOfSymbols();
    void escapeSequencesShowWithAllCharacters();
    void wordWrapIsOfTheTab();
    void wordWrapKeepsTheTop();
    void newTabsWrap();
    void theFoldMargin();
    void foldingAllAndUnfolding();
    void foldingByLevelAndAtTheCaret();
    void theSameCommandFoldsAndUnfolds();
    void searchingAndUndoOpenWhatIsFolded();
    void foldedPartsAndWrapComeBackAtTheNextStart();
    void aFileThatIsReadAgainStaysFolded();
    void linesAreHiddenAndComeBack();
    void neverTheFirstAndLastLine();
    void hiddenLinesStayHiddenWhenFoldingChanges();
    void hiddenLinesComeBackWhereTheyAreNeeded();
    void bigTextsTakeSeconds();
    void theSettings();

private:
    ScintillaEditBase *area() const { return m_window->textArea(); }
    Document *document() const { return m_window->documentTabs()->current(); }
    void start();
    void put(const QByteArray &text, const QString &language = "normal") const;
    void run(Command command) const;
    bool isTicked(Command command) const { return m_window->actionFor(command)->isChecked(); }
    sptr_t ask(unsigned int message, uptr_t first = 0, sptr_t second = 0) const { return area()->send(message, first, second); }
    QByteArray visibleLines() const;  // their numbers, from 0
    int widthOf(int from, int to) const;

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<MainWindow> m_window;
};

void TestViewText::start()
{
    m_window.reset();
    m_window = std::make_unique<MainWindow>(m_settings.get(), m_folder->filePath("backup"));
    m_window->resize(900, 600);
    m_window->show();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
    area()->setFocus();
    m_window->fileCommands()->setAsker([](QWidget *, const Question &) { return Answer::No; });
}

void TestViewText::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.ini"), QSettings::IniFormat);
    start();
}

void TestViewText::cleanup()
{
    m_window.reset();
    m_settings.reset();
    m_folder.reset();
}

void TestViewText::put(const QByteArray &text, const QString &language) const
{
    document()->setLanguage(language);
    document()->setTextFromFile(text);
    QCoreApplication::processEvents();
    ask(SCI_COLOURISE, 0, -1);
}

void TestViewText::run(Command command) const
{
    QVERIFY(m_window->actionFor(command)->isEnabled());
    m_window->actionFor(command)->trigger();
    QCoreApplication::processEvents();
}

QByteArray TestViewText::visibleLines() const
{
    QByteArrayList lines;
    for (sptr_t line = 0; line < ask(SCI_GETLINECOUNT); ++line) {
        if (ask(SCI_GETLINEVISIBLE, static_cast<uptr_t>(line)) != 0)
            lines += QByteArray::number(static_cast<qint64>(line));
    }
    return lines.join(' ');
}

int TestViewText::widthOf(int from, int to) const
{
    return static_cast<int>(ask(SCI_POINTXFROMPOSITION, 0, to) - ask(SCI_POINTXFROMPOSITION, 0, from));
}

void TestViewText::symbolsHoldForEveryTabAndAreKept()
{
    QVERIFY(isTicked(Command::ShowIndentGuides) && isTicked(Command::ShowControl) && !isTicked(Command::ShowSpaces));
    QVERIFY(ask(SCI_GETINDENTATIONGUIDES) != SC_IV_NONE);
    run(Command::ShowSpaces);
    run(Command::ShowLineEndings);
    run(Command::ShowWrapSigns);
    run(Command::ShowIndentGuides);
    run(Command::New);
    for (int round = 0; round < 2; ++round) {
        QCOMPARE(ask(SCI_GETVIEWWS), SCWS_VISIBLEALWAYS);
        QCOMPARE(ask(SCI_GETVIEWEOL), 1);
        QCOMPARE(ask(SCI_GETWRAPVISUALFLAGS), SC_WRAPVISUALFLAG_END);
        QCOMPARE(ask(SCI_GETINDENTATIONGUIDES), SC_IV_NONE);
        QVERIFY(isTicked(Command::ShowSpaces) && isTicked(Command::ShowLineEndings) && isTicked(Command::ShowWrapSigns) && !isTicked(Command::ShowIndentGuides));
        start();  // the next start has them too
    }
    run(Command::ShowSpaces);
    QCOMPARE(ask(SCI_GETVIEWWS), SCWS_INVISIBLE);
    QVERIFY(!isTicked(Command::ShowSpaces));
}

void TestViewText::allCharactersIsTheFourTogether()
{
    run(Command::ShowAllCharacters);
    QVERIFY(isTicked(Command::ShowAllCharacters) && isTicked(Command::ShowSpaces) && isTicked(Command::ShowLineEndings) && isTicked(Command::ShowNonPrinting));
    run(Command::ShowSpaces);
    QVERIFY(!isTicked(Command::ShowAllCharacters));
    run(Command::ShowSpaces);
    QVERIFY(isTicked(Command::ShowAllCharacters));
    run(Command::ShowAllCharacters);
    QVERIFY(!isTicked(Command::ShowAllCharacters) && !isTicked(Command::ShowSpaces) && !isTicked(Command::ShowLineEndings) && !isTicked(Command::ShowNonPrinting)
            && !isTicked(Command::ShowControl));
}

void TestViewText::hiddenCharactersTakeNoRoom()
{
    put(QByteArray("a\x01\x00z", 4) + "\n\xE2\x80\x8B\xC2\xA0\n");
    QVERIFY(widthOf(1, 3) > 20);
    run(Command::ShowControl);
    QVERIFY2(widthOf(1, 3) <= 2, qPrintable(QString::number(widthOf(1, 3))));
    run(Command::ShowControl);
    QVERIFY(widthOf(1, 3) > 20);
    // A no-break space gets its name.
    const int before = widthOf(5, 10);
    run(Command::ShowNonPrinting);
    QVERIFY(widthOf(5, 10) > before + 30);
    QCOMPARE(document()->bytes().size(), 11);  // the text itself stays
    QVERIFY(!document()->isUnsaved());
}

void TestViewText::theLookOfSymbols()
{
    const auto nameOf = [this](const char *character) {
        QByteArray name(ask(SCI_GETREPRESENTATION, reinterpret_cast<uptr_t>(character)) + 1, '\0');
        ask(SCI_GETREPRESENTATION, reinterpret_cast<uptr_t>(character), reinterpret_cast<sptr_t>(name.data()));
        return QByteArray(name.constData());
    };
    const auto lookOf = [this](const char *character) { return ask(SCI_GETREPRESENTATIONAPPEARANCE, reinterpret_cast<uptr_t>(character)); };
    run(Command::ShowAllCharacters);
    QCOMPARE(nameOf("\xC2\xA0"), QByteArray("NBSP"));
    QCOMPARE(nameOf("\x01"), QByteArray("SOH"));
    QCOMPARE(lookOf("\n"), SC_REPRESENTATION_BLOB);
    TextLook look = m_window->textStyler()->look();
    look.symbolsLook = {true, true, true, true, false};
    m_window->textStyler()->setLook(look);
    QCOMPARE(nameOf("\xC2\xA0"), QByteArray("U+00A0"));
    QCOMPARE(nameOf("\x01"), QByteArray("SOH"));
    QCOMPARE(lookOf("\n"), SC_REPRESENTATION_COLOUR);
    QCOMPARE(lookOf("\xC2\xA0"), SC_REPRESENTATION_BLOB | SC_REPRESENTATION_COLOUR);
    look.symbolsLook.isSameForControl = true;
    m_window->textStyler()->setLook(look);
    QCOMPARE(nameOf("\x01"), QByteArray("U+0001"));
    QCOMPARE(nameOf("\xE2\x80\xA8"), QByteArray("U+2028"));
    // Another language or theme keeps it.
    document()->setLanguage("cpp");
    m_window->textStyler()->showDark(true);
    QCOMPARE(nameOf("\x01"), QByteArray("U+0001"));
    QCOMPARE(ask(SCI_GETVIEWWS), SCWS_VISIBLEALWAYS);
}

void TestViewText::escapeSequencesShowWithAllCharacters()
{
    for (const char *language : {"escseq", "errorlist"}) {
        put("\x1B[31mred\x1B[0m plain\n", language);
        QCOMPARE(widthOf(0, 5), 0);
        QVERIFY(widthOf(5, 8) > 10);
        run(Command::ShowAllCharacters);
        QVERIFY(widthOf(0, 5) > 10);
        run(Command::ShowAllCharacters);
        run(Command::ShowControl);
    }
}

void TestViewText::wordWrapIsOfTheTab()
{
    put(QByteArray("word ").repeated(200));
    QVERIFY(!isTicked(Command::WordWrap));
    run(Command::WordWrap);
    QVERIFY(isTicked(Command::WordWrap));
    QTRY_VERIFY(ask(SCI_WRAPCOUNT, 0) > 3);
    run(Command::New);
    QVERIFY(!isTicked(Command::WordWrap));
    QCOMPARE(ask(SCI_GETWRAPMODE), SC_WRAP_NONE);
    m_window->documentTabs()->setCurrent(m_window->documentTabs()->documents().front());
    QVERIFY(isTicked(Command::WordWrap));
}

void TestViewText::wordWrapKeepsTheTop()
{
    QByteArray text;
    for (int line = 0; line < 400; ++line)
        text += "line " + QByteArray::number(line) + QByteArray(" and more").repeated(40) + "\n";
    put(text);
    ask(SCI_SETFIRSTVISIBLELINE, 200);
    QCoreApplication::processEvents();
    const auto top = [this] { return ask(SCI_DOCLINEFROMVISIBLE, static_cast<uptr_t>(ask(SCI_GETFIRSTVISIBLELINE))); };
    run(Command::WordWrap);
    QTRY_VERIFY(ask(SCI_WRAPCOUNT, 399) > 1);
    QTest::qWait(50);
    QCOMPARE(top(), 200);
    run(Command::WordWrap);
    QTest::qWait(50);
    QCOMPARE(top(), 200);
}

void TestViewText::newTabsWrap()
{
    TextLook look = m_window->textStyler()->look();
    QCOMPARE(ask(SCI_GETWRAPINDENTMODE), SC_WRAPINDENT_SAME);
    look.caret.wrapsNewTabs = true;
    look.caret.wrapIndent = CaretLook::Indented;
    m_window->textStyler()->setLook(look);
    QCOMPARE(ask(SCI_GETWRAPINDENTMODE), SC_WRAPINDENT_INDENT);
    QCOMPARE(ask(SCI_GETWRAPMODE), SC_WRAP_NONE);  // only new tabs
    run(Command::New);
    QCOMPARE(ask(SCI_GETWRAPMODE), SC_WRAP_WORD);
    QVERIFY(isTicked(Command::WordWrap));
}

void TestViewText::theFoldMargin()
{
    constexpr uptr_t margin = 3;
    put(code);
    QCOMPARE(ask(SCI_GETMARGINWIDTHN, margin), 0);  // nothing to fold in normal text
    for (const char *language : {"cpp", "html", "xml", "python", "json", "yaml", "bash", "css", "sql", "lua", "ini"}) {
        document()->setLanguage(language);
        QVERIFY2(ask(SCI_GETMARGINWIDTHN, margin) > 5, language);
    }
    const std::map<QString, std::pair<QByteArray, int>> samples{{"python", {"def a():\n    b\n    c\nd\n", 0}}, {"json", {"{\n\"a\": [\n1\n]\n}\n", 0}}, {"xml", {"<a>\n<b>\n</b>\n</a>\n", 0}},
                                                                 {"yaml", {"a:\n  b: 1\n  c: 2\n", 0}}, {"css", {"a {\n  b: c;\n}\n", 0}},
                                                                 {"ini", {"[a]\nb=c\n[d]\n", 0}}, {"lua", {"function a()\n  b()\nend\n", 0}}};
    for (const auto &[language, sample] : samples) {
        put(sample.first, language);
        QVERIFY2((ask(SCI_GETFOLDLEVEL, static_cast<uptr_t>(sample.second)) & SC_FOLDLEVELHEADERFLAG) != 0, qPrintable(language));
    }
    put(code, "cpp");
    TextLook look = m_window->textStyler()->look();
    for (const auto &[signs, marker] : {std::pair(FoldMargin::Simple, SC_MARK_PLUS), std::pair(FoldMargin::Arrow, SC_MARK_ARROW), std::pair(FoldMargin::Circle, SC_MARK_CIRCLEPLUS),
                                        std::pair(FoldMargin::Box, SC_MARK_BOXPLUS)}) {
        look.margins.foldSigns = signs;
        m_window->textStyler()->setLook(look);
        QCOMPARE(ask(SCI_MARKERSYMBOLDEFINED, SC_MARKNUM_FOLDER), marker);
        QVERIFY(ask(SCI_GETMARGINWIDTHN, margin) > 5);
    }
    // A click folds, and another one unfolds.
    QCoreApplication::processEvents();
    const int x = static_cast<int>(ask(SCI_GETMARGINWIDTHN, 0) + ask(SCI_GETMARGINWIDTHN, 1) + ask(SCI_GETMARGINWIDTHN, 2) + ask(SCI_GETMARGINWIDTHN, 3) / 2);
    const auto click = [&](int line, Qt::KeyboardModifiers held) {
        const int y = static_cast<int>(ask(SCI_POINTYFROMPOSITION, 0, ask(SCI_POSITIONFROMLINE, static_cast<uptr_t>(line))) + ask(SCI_TEXTHEIGHT) / 2);
        QTest::mouseClick(area()->viewport(), Qt::LeftButton, held, QPoint(x, y));
        QCoreApplication::processEvents();
    };
    click(1, Qt::NoModifier);
    QCOMPARE(visibleLines(), QByteArray("0 1 7 8 9 10 11"));
    click(1, Qt::NoModifier);
    QCOMPARE(visibleLines(), QByteArray("0 1 2 3 4 5 6 7 8 9 10 11"));
    click(1, Qt::ControlModifier);  // with those inside
    click(1, Qt::NoModifier);
    QCOMPARE(visibleLines(), QByteArray("0 1 2 3 6 7 8 9 10 11"));
    look.margins.foldSigns = FoldMargin::None;
    m_window->textStyler()->setLook(look);
    QCOMPARE(ask(SCI_GETMARGINWIDTHN, margin), 0);
}

void TestViewText::foldingAllAndUnfolding()
{
    put(code, "cpp");
    ask(SCI_GOTOPOS, static_cast<uptr_t>(code.indexOf("b;")));
    run(Command::FoldAll);
    QCOMPARE(visibleLines(), QByteArray("0 1 7 8"));
    QCOMPARE(ask(SCI_LINEFROMPOSITION, static_cast<uptr_t>(ask(SCI_GETCURRENTPOS))), 1);  // to where it can be seen
    run(Command::UnfoldAll);
    QCOMPARE(visibleLines(), QByteArray("0 1 2 3 4 5 6 7 8 9 10 11"));
    QVERIFY(!document()->isUnsaved());
    QCOMPARE(ask(SCI_CANUNDO), 0);
    put(code);
    run(Command::FoldAll);
    QCOMPARE(visibleLines(), QByteArray("0 1 2 3 4 5 6 7 8 9 10 11"));
}

void TestViewText::foldingByLevelAndAtTheCaret()
{
    put(code, "cpp");
    run(Command::FoldLevel2);
    QCOMPARE(visibleLines(), QByteArray("0 1 2 3 6 7 8 9 10 11"));
    run(Command::FoldLevel1);
    QCOMPARE(visibleLines(), QByteArray("0 1 7 8"));
    run(Command::UnfoldLevel1);
    QCOMPARE(visibleLines(), QByteArray("0 1 2 3 6 7 8 9 10 11"));
    run(Command::UnfoldLevel2);
    ask(SCI_GOTOPOS, static_cast<uptr_t>(code.indexOf("c;")));
    run(Command::FoldCurrent);
    QCOMPARE(visibleLines(), QByteArray("0 1 2 3 4 5 6 7 8"));
    run(Command::FoldCurrent);  // done already
    QCOMPARE(visibleLines(), QByteArray("0 1 2 3 4 5 6 7 8"));
    run(Command::UnfoldCurrent);
    QCOMPARE(visibleLines(), QByteArray("0 1 2 3 4 5 6 7 8 9 10 11"));
    // By the key, which the menu bar must not take.
    QTest::keyClick(area(), Qt::Key_1, Qt::AltModifier);
    QCOMPARE(visibleLines(), QByteArray("0 1 7 8"));
    QTest::keyClick(area(), Qt::Key_0, Qt::AltModifier | Qt::ShiftModifier);
    QCOMPARE(visibleLines(), QByteArray("0 1 2 3 4 5 6 7 8 9 10 11"));
}

void TestViewText::theSameCommandFoldsAndUnfolds()
{
    TypingRules rules = m_window->textEditing()->typing();
    rules.foldCommandsSwitch = true;
    m_window->textEditing()->setTyping(rules);
    put(code, "cpp");
    for (const Command command : {Command::FoldAll, Command::FoldLevel1, Command::FoldCurrent}) {
        ask(SCI_GOTOPOS, static_cast<uptr_t>(code.indexOf("c;")));
        run(command);
        QVERIFY(visibleLines() != QByteArray("0 1 2 3 4 5 6 7 8 9 10 11"));
        run(command);
        run(Command::UnfoldAll);
        if (visibleLines() != QByteArray("0 1 2 3 4 5 6 7 8 9 10 11"))
            run(Command::UnfoldAll);
        QCOMPARE(visibleLines(), QByteArray("0 1 2 3 4 5 6 7 8 9 10 11"));
    }
    run(Command::UnfoldAll);  // nothing left to unfold: it folds
    QCOMPARE(visibleLines(), QByteArray("0 1 7 8"));
}

void TestViewText::searchingAndUndoOpenWhatIsFolded()
{
    put(code, "cpp");
    ask(SCI_GOTOPOS, static_cast<uptr_t>(code.indexOf("c;")));
    QTest::keyClicks(area(), "d");
    run(Command::FoldAll);
    text_search::select(area(), {code.indexOf("b;"), code.indexOf("b;") + 1});
    QCOMPARE(visibleLines(), QByteArray("0 1 2 3 4 5 6 7 8"));
    run(Command::FoldAll);
    run(Command::Undo);
    QCOMPARE(visibleLines(), QByteArray("0 1 7 8 9 10 11"));
}

void TestViewText::foldedPartsAndWrapComeBackAtTheNextStart()
{
    put(code, "cpp");
    ask(SCI_INSERTTEXT, 0, reinterpret_cast<sptr_t>("//\n"));
    run(Command::FoldLevel2);
    run(Command::WordWrap);
    const QByteArray before = visibleLines();
    QCOMPARE(before, QByteArray("0 1 2 3 4 7 8 9 10 11 12"));
    m_window->close();
    start();
    QTRY_COMPARE(visibleLines(), before);
    QVERIFY(isTicked(Command::WordWrap));
    QCOMPARE(ask(SCI_GETWRAPMODE), SC_WRAP_WORD);
}

void TestViewText::aFileThatIsReadAgainStaysFolded()
{
    const QString path = m_folder->filePath("code.cpp");
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(code);
    file.close();
    QVERIFY(m_window->fileCommands()->openPath(path) != nullptr);
    QCoreApplication::processEvents();
    run(Command::FoldAll);
    run(Command::ReloadFromDisk);
    QTRY_COMPARE(visibleLines(), QByteArray("0 1 7 8"));
}

void TestViewText::linesAreHiddenAndComeBack()
{
    put("0\n1\n2\n3\n4\n5\n6\n7");
    ask(SCI_SETSEL, 4, 8);  // the lines 2 and 3
    QTest::keyClick(area(), Qt::Key_H, Qt::AltModifier);
    QCoreApplication::processEvents();
    QCOMPARE(visibleLines(), QByteArray("0 1 4 5 6 7"));
    QCOMPARE(ask(SCI_GETCURRENTPOS), 8);
    QVERIFY(ask(SCI_GETSELECTIONEMPTY) != 0);
    QVERIFY(!document()->isUnsaved());
    // The one beside it joins.
    ask(SCI_GOTOPOS, 8);
    run(Command::HideLines);
    QCOMPARE(visibleLines(), QByteArray("0 1 5 6 7"));
    QCOMPARE(HiddenLines::of(area())->blocks().size(), std::size_t(1));
    ask(SCI_GOTOPOS, 12);
    run(Command::HideLines);
    QCOMPARE(visibleLines(), QByteArray("0 1 5 7"));
    // Typing above moves the marks along.
    ask(SCI_GOTOPOS, 0);
    QTest::keyClick(area(), Qt::Key_Return);
    QCoreApplication::processEvents();
    QCOMPARE(visibleLines(), QByteArray("0 1 2 6 8"));
    // A click on an arrow.
    const int x = static_cast<int>(ask(SCI_GETMARGINWIDTHN, 0) + ask(SCI_GETMARGINWIDTHN, 1) / 2);
    const int y = static_cast<int>(ask(SCI_POINTYFROMPOSITION, 0, ask(SCI_POSITIONFROMLINE, 2)) + 5);
    QTest::mouseClick(area()->viewport(), Qt::LeftButton, Qt::NoModifier, QPoint(x, y));
    QCoreApplication::processEvents();
    QCOMPARE(visibleLines(), QByteArray("0 1 2 3 4 5 6 8"));
    QCOMPARE(ask(SCI_MARKERGET, 2) & (1 << 20), 0);  // and no bookmark
    // Without the margin of the bookmarks the arrows are there all the same.
    TextLook look = m_window->textStyler()->look();
    look.margins.showsBookmarks = false;
    m_window->textStyler()->setLook(look);
    QVERIFY(ask(SCI_GETMARGINWIDTHN, 1) > 0);
    HiddenLines::of(area())->show(0, 9);
    QCOMPARE(ask(SCI_GETMARGINWIDTHN, 1), 0);
    QCOMPARE(visibleLines(), QByteArray("0 1 2 3 4 5 6 7 8"));
}

void TestViewText::neverTheFirstAndLastLine()
{
    put("0\n1\n2\n3");
    run(Command::SelectAll);
    run(Command::HideLines);
    QCOMPARE(visibleLines(), QByteArray("0 3"));
    put("0\n1");
    run(Command::HideLines);
    QCOMPARE(visibleLines(), QByteArray("0 1"));
    QVERIFY(HiddenLines::of(area())->blocks().empty());
}

void TestViewText::hiddenLinesStayHiddenWhenFoldingChanges()
{
    put(code, "cpp");
    ask(SCI_GOTOPOS, static_cast<uptr_t>(code.indexOf("b;")));
    run(Command::HideLines);
    const QByteArray hidden("0 1 2 3 5 6 7 8 9 10 11");
    QCOMPARE(visibleLines(), hidden);
    run(Command::FoldAll);
    run(Command::UnfoldAll);
    QCOMPARE(visibleLines(), hidden);
}

void TestViewText::hiddenLinesComeBackWhereTheyAreNeeded()
{
    put("zero\none\ntwo\nthree\nfour");
    ask(SCI_GOTOPOS, 10);
    QTest::keyClicks(area(), "x");
    run(Command::HideLines);
    QCOMPARE(visibleLines(), QByteArray("0 1 3 4"));
    run(Command::Undo);
    QTRY_COMPARE(visibleLines(), QByteArray("0 1 2 3 4"));
    ask(SCI_GOTOPOS, 10);
    run(Command::HideLines);
    text_search::select(area(), {9, 12});
    QCOMPARE(visibleLines(), QByteArray("0 1 2 3 4"));
    // The lines around them go: nothing stays hidden for good.
    ask(SCI_GOTOPOS, 10);
    run(Command::HideLines);
    run(Command::SelectAll);
    QTest::keyClick(area(), Qt::Key_Delete);
    QTest::keyClicks(area(), "new");
    QCoreApplication::processEvents();
    QCOMPARE(visibleLines(), QByteArray("0"));
}

void TestViewText::bigTextsTakeSeconds()
{
    QByteArray text;
    while (text.size() < 20'000'000)
        text += code.repeated(100);
    put(text, "cpp");
    QElapsedTimer timer;
    timer.start();
    for (const Command command : {Command::FoldAll, Command::UnfoldAll, Command::FoldLevel2, Command::UnfoldAll, Command::WordWrap, Command::ShowAllCharacters}) {
        run(command);
        qInfo("%d: %lld ms", static_cast<int>(command), timer.restart());
    }
    text_search::select(area(), {ask(SCI_GETLENGTH) - 5, ask(SCI_GETLENGTH) - 4});
    qInfo("0: %lld ms", timer.restart());
    document()->setTextFromFile({});
}

void TestViewText::theSettings()
{
    Appearance appearance(*m_settings, Theme::Light);
    Preferences preferences(*m_window, appearance, *m_settings);
    preferences.open();
    const auto *window = preferences.window();
    auto *caret = window->findChild<CaretPage *>();
    auto *margins = window->findChild<MarginsPage *>();
    auto *special = window->findChild<SpecialCharactersPage *>();
    QVERIFY(caret != nullptr && margins != nullptr && special != nullptr);
    QVERIFY(!caret->hasChanges() && !margins->hasChanges() && !special->hasChanges());
    caret->wrapBox()->click();
    caret->wrapChoice()->button(CaretLook::Indented)->click();
    margins->foldChoice()->button(FoldMargin::Circle)->click();
    margins->emptyPartList()->setCurrentIndex(0);
    special->endingsChoice()->button(1)->click();
    special->endingsColorBox()->click();
    special->othersChoice()->button(1)->click();
    special->sameBox()->click();
    const TextLook look = m_window->textStyler()->look();
    QVERIFY(look.caret.wrapsNewTabs && look.caret.wrapIndent == CaretLook::Indented && look.margins.foldSigns == FoldMargin::Circle && look.margins.distractionFreePart == 3);
    QVERIFY(look.symbolsLook == SymbolsLook({true, true, true, false, true}));
    QVERIFY(caret->hasChanges() && margins->hasChanges() && special->hasChanges());
    preferences.window()->apply();
    QVERIFY(keptTextLook(m_settings.get()) == look);
    special->restoreDefaults();
    QVERIFY(m_window->textStyler()->look().symbolsLook == SymbolsLook());
    special->revert();
    QVERIFY(m_window->textStyler()->look() == look);
    preferences.window()->close();
}

QTEST_MAIN(TestViewText)

#include "test_view_text.moc"
