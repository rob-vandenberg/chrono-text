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
#include "compare/compare_commands.h"
#include "compare/compare_look.h"
#include "compare/compare_view.h"
#include "compare/comparisons.h"
#include "compare/navigation_bar.h"
#include "documents/document.h"
#include "documents/document_tab_bar.h"
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "documents/line_gaps.h"
#include "documents/questions.h"
#include "documents/text_styler.h"
#include "main_window.h"
#include "settings/appearance.h"
#include "chrono/look/theme.h"
#include "chrono_library.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QClipboard>
#include <QGuiApplication>
#include <QFile>
#include <QProcess>
#include <QScrollBar>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QWheelEvent>
#include <cstdlib>
#include <memory>
#include <optional>

// --- Version ------------------------------------------------------------
// test_compare_view.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

using namespace chrono_text;

// Comparing in the window: the tabs, the lines that stand level, the commands and the messages.
class TestCompareView : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void twoFiles();
    void theOtherWayRound();
    void theFirstFile();
    void theTabsGoBack();
    void theUsersOwnAreasStay();
    void areasMadeAfterAComparisonStay();
    void severalComparisons();
    void closingATab();
    void anotherFileBesideAPair();
    void levelLines_data();
    void levelLines();
    void levelWithWrappedLines();
    void levelWithFoldedLines();
    void levelAfterAnEdit();
    void rowsWithoutTheSpace();
    void scrollingTogether();
    void theFileStaysAsItWas();
    void goingAround();
    void outdated();
    void outdatedBySaving();
    void changedOnTheDisk();
    void selectedLinesOfAClone();
    void comparingAgain();
    void equalFiles();
    void equalFilesClose();
    void encodings();
    void messages();
    void ticks();
    void sinceTheLastSave();
    void aTemporaryTabIsForgotten();
    void theOldTextStaysReadOnly();
    void anOldTextAsTheFirstFile();
    void closingAllWithAQuestion();
    void theClipboard();
    void selectedLines();
    void selectedLinesAreReplaced();
    void selectedLinesThatMatch();
    void linesAddedAtTheEnd();
    void backToTheFile();
    void manyChangesAtOnce();
    void sideways();
    void printedInTheColorsOfTheTheme();
    void anotherEncodingSinceTheLastSave();
    void git();
    void theBar();
    void theBarScrolls();
    void theSettings();
    void theScrollBarsAreAsBefore();
    void theActiveTabIsTheNewOne();
private:
    void start();
    DocumentTabs *tabs() const { return m_window->documentTabs(); }
    CompareCommands *compare() const { return m_window->compareCommands(); }
    Comparison *inView() const { return compare()->comparisons()->inView(); }
    ScintillaEditBase *area(int side) const { return inView()->area(side); }
    void run(Command command) const;
    bool isUsable(Command command) const { return m_window->actionFor(command)->isEnabled(); }
    void write(const QString &name, const QByteArray &bytes) const;
    QByteArray read(const QString &name) const;
    void open(const QString &name, const QByteArray &bytes) const;
    // The names of the tabs of an area, the current one between brackets.
    QString names(int which) const;
    static void type(ScintillaEditBase *area, int line, const QByteArray &text);
    static int askArea(const ScintillaEditBase *area, unsigned int message, int value = 0) { return static_cast<int>(area->send(message, static_cast<Scintilla::uptr_t>(value))); }
    // Where a line is on the screen.
    static int screenTop(const ScintillaEditBase *area, std::ptrdiff_t line);
    // Every pair of lines that should be, and how many of them were in view.
    int levelPairs() const;
    static QByteArray numbered(int count);
    QString path(const QString &name) const { return m_folder->filePath(name); }

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
    QStringList m_questions;
    std::optional<Answer> m_answer;  // none: the first one
};

void TestCompareView::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    m_questions.clear();
    m_answer.reset();
    start();
}

void TestCompareView::cleanup()
{
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_folder.reset();
}

void TestCompareView::start()
{
    m_settings = std::make_unique<QSettings>(path("settings.ini"), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), path("backup"));
    m_window->fileCommands()->setAsker([this](QWidget *, const Question &question) {
        m_questions << question.text;
        return m_answer.value_or(question.answers.front());
    });
    m_window->resize(1000, 600);
    m_window->show();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
}

void TestCompareView::run(Command command) const
{
    QVERIFY(isUsable(command));
    m_window->actionFor(command)->trigger();
    QCoreApplication::processEvents();
}

void TestCompareView::write(const QString &name, const QByteArray &bytes) const
{
    QFile file(path(name));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(bytes);
}

QByteArray TestCompareView::read(const QString &name) const
{
    QFile file(path(name));
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

void TestCompareView::open(const QString &name, const QByteArray &bytes) const
{
    write(name, bytes);
    QVERIFY(m_window->fileCommands()->openPath(path(name)) != nullptr);
    QCoreApplication::processEvents();
}

QString TestCompareView::names(int which) const
{
    QStringList all;
    for (const Document *document : tabs()->documentsIn(which)) {
        const QString name = document->displayName().remove(".txt");
        all << (document == tabs()->currentIn(which) ? '[' + name + ']' : name);
    }
    return all.join(' ');
}

void TestCompareView::type(ScintillaEditBase *area, int line, const QByteArray &text)
{
    const auto start = area->send(SCI_POSITIONFROMLINE, static_cast<Scintilla::uptr_t>(line));
    area->send(SCI_INSERTTEXT, static_cast<Scintilla::uptr_t>(start), reinterpret_cast<Scintilla::sptr_t>(text.constData()));
    QTest::qWait(50);
}

int TestCompareView::screenTop(const ScintillaEditBase *area, std::ptrdiff_t line)
{
    const auto start = area->send(SCI_POSITIONFROMLINE, static_cast<Scintilla::uptr_t>(line));
    return area->viewport()->mapToGlobal(QPoint(0, static_cast<int>(area->send(SCI_POINTYFROMPOSITION, 0, start)))).y();
}

int TestCompareView::levelPairs() const
{
    int seen = 0;
    const int height = area(0)->viewport()->window()->height();
    for (const auto &[old, now] : inView()->levels()) {
        if (askArea(area(0), SCI_GETLINEVISIBLE, static_cast<int>(old)) == 0 || askArea(area(1), SCI_GETLINEVISIBLE, static_cast<int>(now)) == 0)
            continue;
        const int first = screenTop(area(0), old);
        const int second = screenTop(area(1), now);
        const int top = area(0)->mapToGlobal(QPoint()).y();
        if (first < top - height || first > top + 2 * height)
            continue;  // far from view: not laid out yet
        if (first != second) {
            qWarning() << "line" << old + 1 << "at" << first << "and line" << now + 1 << "at" << second;
            return -1;
        }
        ++seen;
    }
    return seen;
}

QByteArray TestCompareView::numbered(int count)
{
    QByteArray text;
    for (int line = 1; line <= count; ++line)
        text += "line " + QByteArray::number(line) + '\n';
    return text;
}

void TestCompareView::twoFiles()
{
    open("a.txt", "one\ntwo\nthree\n");
    open("b.txt", "one\n2\nthree\nfour\n");
    QCOMPARE(names(0), "a [b]");
    QVERIFY(!isUsable(Command::CompareClear) && !isUsable(Command::CompareNext) && !isUsable(Command::CompareClearAll));
    run(Command::CompareFiles);
    QVERIFY(inView() != nullptr);
    // The older one, that wasn't active, at the left; the active one stays active.
    QCOMPARE(names(0), "[a]");
    QCOMPARE(names(1), "[b]");
    QCOMPARE(tabs()->current()->displayName(), "b.txt");
    QCOMPARE(inView()->counts().added, 2);
    QCOMPARE(inView()->counts().removed, 1);
    QCOMPARE(static_cast<int>(inView()->differences().size()), 2);
    QCOMPARE(compare()->number(), 1);
    QVERIFY(isUsable(Command::CompareClear) && isUsable(Command::CompareNext) && isUsable(Command::CompareClearAll));
    QVERIFY(m_questions.isEmpty());
}

void TestCompareView::theOtherWayRound()
{
    CompareSettings settings;
    settings.firstIsNew = true;
    settings.showsOldLast = true;
    settings.takesNextTab = true;
    compare()->setSettings(settings);
    open("a.txt", "one\ntwo\n");
    open("b.txt", "one\ntwo\nthree\n");
    open("c.txt", "x\n");
    tabs()->setCurrent(tabs()->documentsIn(0).at(0));
    run(Command::CompareFiles);
    // The one after it is the old one, and stands at the right.
    QCOMPARE(inView()->document(0)->displayName(), "b.txt");
    QCOMPARE(inView()->document(1)->displayName(), "a.txt");
    QCOMPARE(names(1), "[b]");
}

void TestCompareView::theFirstFile()
{
    for (const char *name : {"a.txt", "b.txt", "c.txt"})
        open(name, QByteArray(name) + "\nsame\n");
    tabs()->setCurrent(tabs()->documentsIn(0).at(0));
    run(Command::CompareSetFirst);
    QCOMPARE(compare()->comparisons()->first()->displayName(), "a.txt");
    // With itself
    run(Command::CompareFiles);
    QCOMPARE(m_questions.takeLast(), "File \"a.txt\" can't be compared with itself.");
    tabs()->setCurrent(tabs()->documentsIn(0).at(2));
    run(Command::CompareFiles);
    QCOMPARE(inView()->document(0)->displayName(), "a.txt");
    QCOMPARE(inView()->document(1)->displayName(), "c.txt");
    QVERIFY(compare()->comparisons()->first() == nullptr);
}

void TestCompareView::theTabsGoBack()
{
    for (const char *name : {"a.txt", "b.txt", "c.txt", "d.txt"})
        open(name, QByteArray(name) + "\nsame\n");
    tabs()->setCurrent(tabs()->documentsIn(0).at(2));
    run(Command::CompareFiles);
    QCOMPARE(names(0), "a [b] d");
    QCOMPARE(names(1), "[c]");
    run(Command::CompareClear);
    QVERIFY(inView() == nullptr);
    QVERIFY(!tabs()->isSplit());
    QCOMPARE(names(0), "a b [c] d");
    // Nothing of it is left in the text areas.
    for (const Document *document : tabs()->documents()) {
        QCOMPARE(askArea(document->textArea(), SCI_MARKERNEXT, 0), -1);
        QCOMPARE(askArea(document->textArea(), SCI_GETMARGINWIDTHN, compare_look::margin), 0);
        QVERIFY(LineGaps::find(document->textArea()) == nullptr);
        QVERIFY(document->textArea()->verticalScrollBar()->parentWidget()->isVisibleTo(document->textArea()) || !document->textArea()->isVisible());
    }
}

void TestCompareView::theUsersOwnAreasStay()
{
    for (const char *name : {"a.txt", "b.txt", "c.txt"})
        open(name, QByteArray(name) + "\nsame\n");
    run(Command::MoveToOtherView);
    QCOMPARE(names(0), "a [b]");
    QCOMPARE(names(1), "[c]");
    run(Command::CompareFiles);  // with the one across
    QCOMPARE(inView()->document(0)->displayName(), "b.txt");
    run(Command::CompareClear);
    QCOMPARE(names(0), "a [b]");
    QCOMPARE(names(1), "[c]");
}

void TestCompareView::areasMadeAfterAComparisonStay()
{
    open("a.txt", "1\n");
    open("b.txt", "2\n");
    run(Command::CompareFiles);
    run(Command::CompareClear);
    QVERIFY(!tabs()->isSplit());
    run(Command::MoveToOtherView);
    QVERIFY(tabs()->isSplit());
    QCOMPARE(tabs()->homeLists()[1].size(), std::size_t(1));
    run(Command::CompareFiles);
    run(Command::CompareClear);
    QVERIFY(tabs()->isSplit());
    QCOMPARE(names(0), "[a]");
}

void TestCompareView::severalComparisons()
{
    for (const char *name : {"a.txt", "b.txt", "c.txt", "d.txt"})
        open(name, QByteArray(name) + "\nsame\n");
    tabs()->setCurrent(tabs()->documentsIn(0).at(1));
    run(Command::CompareFiles);
    tabs()->setCurrent(tabs()->documentsIn(0).at(2));
    run(Command::CompareFiles);
    QCOMPARE(static_cast<int>(compare()->comparisons()->all().size()), 2);
    QCOMPARE(inView()->document(1)->displayName(), "d.txt");
    // The other one comes back as soon as one of its tabs is chosen.
    tabs()->setCurrent(compare()->comparisons()->all().front()->document(0));
    QTRY_VERIFY(inView() != nullptr);
    QCOMPARE(inView()->document(1)->displayName(), "b.txt");
    run(Command::CompareClearAll);
    QVERIFY(compare()->comparisons()->all().empty());
    QVERIFY(!tabs()->isSplit());
    QCOMPARE(names(0).remove('[').remove(']'), "a b c d");
}

// A file the user looks at beside one of the two stays there, until the other one of the two is asked for.
void TestCompareView::anotherFileBesideAPair()
{
    for (const char *name : {"a.txt", "b.txt", "c.txt", "d.txt"})
        open(name, QByteArray(name) + "\nsame\n");
    Document *other = tabs()->documentsIn(0).at(2);
    Document *last = tabs()->documentsIn(0).at(3);
    tabs()->setCurrent(tabs()->documentsIn(0).at(1));
    run(Command::CompareFiles);
    tabs()->setCurrent(last);
    tabs()->moveToOther();
    Document *second = compare()->comparisons()->all().front()->document(1);
    tabs()->setCurrent(second);
    QVERIFY(inView() != nullptr);
    tabs()->setCurrent(other);
    QCOMPARE(tabs()->areaInUse(), 0);
    QVERIFY(inView() == nullptr);
    // Into the text of the second one, and on its tab
    tabs()->useArea(1);
    QCOMPARE(tabs()->currentIn(0), other);
    QVERIFY(inView() == nullptr);
    run(Command::CompareFiles);
    QVERIFY(inView() != nullptr);
    QCOMPARE(tabs()->currentIn(0), inView()->document(0));
    tabs()->setCurrent(other);
    DocumentTabBar *bar = nullptr;
    for (DocumentTabBar *each : tabs()->findChildren<DocumentTabBar *>()) {
        if (bar == nullptr || each->mapToGlobal(QPoint()).x() > bar->mapToGlobal(QPoint()).x())  // that of the second area, at the right
            bar = each;
    }
    QVERIFY(bar != nullptr);
    // Another tab of that area: nothing jumps at the other side.
    const int own = bar->currentIndex();
    QTest::mouseClick(bar, Qt::LeftButton, Qt::NoModifier, bar->tabRect(1 - own).center());
    QCOMPARE(tabs()->current(), last);
    QCOMPARE(tabs()->currentIn(0), other);
    QTest::mouseClick(bar, Qt::LeftButton, Qt::NoModifier, bar->tabRect(own).center());
    QVERIFY(inView() != nullptr);
    tabs()->setCurrent(other);
    QTest::mouseClick(bar, Qt::LeftButton, Qt::NoModifier, bar->tabRect(own).center());
    QVERIFY(inView() != nullptr);
    QCOMPARE(tabs()->current(), second);
}

void TestCompareView::closingATab()
{
    open("a.txt", "a\n");
    open("b.txt", "b\n");
    open("c.txt", "c\n");
    run(Command::CompareFiles);
    run(Command::Close);
    QCoreApplication::processEvents();
    QVERIFY(compare()->comparisons()->all().empty());
    QCOMPARE(names(0), "a [b]");
    QVERIFY(!tabs()->isSplit());
}

void TestCompareView::levelLines_data()
{
    QTest::addColumn<QByteArray>("old");
    QTest::addColumn<QByteArray>("now");
    const QByteArray text = numbered(60);
    QTest::newRow("missing below") << text << QByteArray(text).replace("line 5\n", {}).replace("line 9\n", "line 9\nnew\nnew\nnew\n");
    QTest::newRow("missing above line 1 of the old text") << text << "first\nsecond\nthird\n" + text;
    QTest::newRow("missing above line 1 of the new text") << "first\nsecond\nthird\n" + text << text;
    QTest::newRow("another text above line 1") << "x y z\nother things\n" + text << "completely different words here\n" + text;
    QTest::newRow("a long part") << text << numbered(20) + QByteArray("many new lines\n").repeated(200) + text.mid(numbered(20).size());
}

void TestCompareView::levelLines()
{
    QFETCH(QByteArray, old);
    QFETCH(QByteArray, now);
    open("a.txt", old);
    open("b.txt", now);
    run(Command::CompareFiles);
    QTest::qWait(50);
    CompareView *view = compare()->comparisons()->view();
    QVERIFY(view->lastTop() > 0);
    for (const std::int64_t top : {std::int64_t(0), std::int64_t(1), view->lastTop() / 2, view->lastTop()}) {
        view->scrollTo(top);
        QCoreApplication::processEvents();
        QCOMPARE(view->top(), top);
        // Halfway the long part no line has a partner in view.
        QVERIFY(top == view->lastTop() / 2 ? levelPairs() >= 0 : levelPairs() > 0);
    }
}

void TestCompareView::levelWithWrappedLines()
{
    const QByteArray longLine = QByteArray("a long line that goes on ").repeated(12) + '\n';
    open("a.txt", "top\n" + longLine + numbered(50));
    open("b.txt", "top\n" + longLine + "one more\n" + longLine.left(200) + '\n' + numbered(50));
    run(Command::CompareFiles);
    // In one text alone, and then in both.
    run(Command::WordWrap);
    QTest::qWait(100);
    QVERIFY(askArea(area(1), SCI_WRAPCOUNT, 1) > 1);
    QVERIFY(levelPairs() > 5);
    tabs()->setCurrent(inView()->document(0));
    if (askArea(area(0), SCI_WRAPCOUNT, 1) == 1)
        run(Command::WordWrap);
    QTest::qWait(100);
    QVERIFY(askArea(area(0), SCI_WRAPCOUNT, 1) > 1);
    QVERIFY(levelPairs() > 5);
    m_window->resize(700, 500);
    QTest::qWait(100);
    QVERIFY(levelPairs() > 5);
}

void TestCompareView::levelWithFoldedLines()
{
    const QByteArray function = "int first()\n{\n    one();\n    two();\n    three();\n}\n";
    write("a.cpp", function + numbered(30));
    write("b.cpp", function + "// new\n" + numbered(30));
    m_window->fileCommands()->openPaths({path("a.cpp"), path("b.cpp")});
    run(Command::CompareFiles);
    area(0)->send(SCI_COLOURISE, 0, -1);
    area(0)->send(SCI_FOLDLINE, 1, SC_FOLDACTION_CONTRACT);
    QCOMPARE(askArea(area(0), SCI_GETLINEVISIBLE, 2), 0);
    QTest::qWait(100);
    QVERIFY(levelPairs() > 5);
}

void TestCompareView::levelAfterAnEdit()
{
    open("a.txt", numbered(60));
    open("b.txt", "extra\n" + numbered(60));
    run(Command::CompareFiles);
    type(area(1), 5, "typed\ntyped\n");
    QVERIFY(levelPairs() > 5);
    area(1)->send(SCI_UNDO);
    QTest::qWait(50);
    QVERIFY(levelPairs() > 5);
}

// The Document Map knows nothing of the empty space.
void TestCompareView::rowsWithoutTheSpace()
{
    open("a.txt", numbered(60).replace("line 10\n", {}).replace("line 11\n", {}).replace("line 30\n", {}).replace("line 50\n", {}));
    open("b.txt", numbered(60));
    run(Command::CompareFiles);
    ScintillaEditBase *shorter = area(0)->send(SCI_GETLINECOUNT) < area(1)->send(SCI_GETLINECOUNT) ? area(0) : area(1);
    const LineGaps *gaps = LineGaps::find(shorter);
    QVERIFY(gaps != nullptr);
    QCOMPARE(gaps->gaps().size(), std::size_t(3));
    QCOMPARE(gaps->rows(), 4);
    for (int line = 0; line < shorter->send(SCI_GETLINECOUNT); ++line) {
        const auto shown = static_cast<std::int64_t>(shorter->send(SCI_VISIBLEFROMDOCLINE, static_cast<Scintilla::uptr_t>(line)));
        QCOMPARE(gaps->textRow(shown), line);
        QCOMPARE(gaps->shownRow(line), shown);
    }
}

void TestCompareView::scrollingTogether()
{
    open("a.txt", numbered(400));
    open("b.txt", QByteArray("new\n").repeated(10) + numbered(400));
    run(Command::CompareFiles);
    area(1)->send(SCI_SETFIRSTVISIBLELINE, 100);
    QTest::qWait(50);
    QCOMPARE(askArea(area(0), SCI_GETFIRSTVISIBLELINE), 90);
    QVERIFY(levelPairs() > 5);
    area(0)->send(SCI_SETFIRSTVISIBLELINE, 200);
    QTest::qWait(50);
    QCOMPARE(askArea(area(1), SCI_GETFIRSTVISIBLELINE), 210);
}

void TestCompareView::theFileStaysAsItWas()
{
    const QByteArray old = QByteArray("one\r\ntwo\r\n\r\nfour\twith a tab  \r\nlast");
    const QByteArray now = QByteArray("zero\r\n0\r\none\r\n2\r\nlast");
    open("a.txt", old);
    open("b.txt", now);
    run(Command::CompareFiles);
    for (int side : {0, 1}) {
        QVERIFY(askArea(area(side), SCI_GETMODIFY) == 0);
        QCOMPARE(askArea(area(side), SCI_CANUNDO), 0);
    }
    type(area(0), 0, "typed ");
    type(area(1), 0, "typed ");
    run(Command::SaveAll);
    QCOMPARE(read("a.txt"), "typed " + old);
    QCOMPARE(read("b.txt"), "typed " + now);
    area(0)->send(SCI_UNDO);
    run(Command::SaveAll);
    run(Command::CompareClear);
    QCOMPARE(read("a.txt"), old);
}

void TestCompareView::goingAround()
{
    open("a.txt", numbered(100));
    open("b.txt", numbered(100).replace("line 10\n", "changed 10\n").replace("line 50\n", {}).replace("line 90\n", "line 90\nnew\n"));
    run(Command::CompareFiles);
    QCOMPARE(compare()->number(), 1);
    run(Command::ComparePrevious);  // stays, with a sound
    QCOMPARE(compare()->number(), 1);
    run(Command::CompareNext);
    QCOMPARE(compare()->number(), 2);
    run(Command::CompareLast);
    QCOMPARE(compare()->number(), 3);
    run(Command::CompareNext);
    QCOMPARE(compare()->number(), 3);
    CompareSettings settings;
    settings.wrapsAround = true;
    compare()->setSettings(settings);
    run(Command::CompareNext);
    QCOMPARE(compare()->number(), 1);
    run(Command::ComparePrevious);
    QCOMPARE(compare()->number(), 3);
    run(Command::CompareFirst);
    QCOMPARE(compare()->number(), 1);
}

// Another program wrote the file, and the text wasn't changed.
void TestCompareView::changedOnTheDisk()
{
    open("a.txt", "one\ntwo\n");
    Document *document = tabs()->current();
    QFile file(document->path());
    QVERIFY(file.open(QIODevice::WriteOnly) && file.write("one\n2\n") > 0);
    file.close();
    run(Command::CompareLastSave);
    QVERIFY(inView() != nullptr);
    QVERIFY(!inView()->isOutdated());
    run(Command::CompareFiles);
    QVERIFY(!inView()->isOutdated());
}

// Another tick compares the same old text again, which the file on the disk isn't any more.
void TestCompareView::outdatedBySaving()
{
    open("a.txt", "one\ntwo\n");
    Document *document = tabs()->current();
    type(document->textArea(), 0, "typed\n");
    run(Command::CompareLastSave);
    run(Command::Save);
    QVERIFY(inView()->isOutdated());
    run(Command::CompareIgnoreCase);
    QVERIFY(inView()->isOutdated());
    run(Command::CompareIgnoreCase);
    type(document->textArea(), 0, "more\n");
    run(Command::CompareFiles);
    QVERIFY(!inView()->isOutdated());
    QCOMPARE(inView()->counts().added, 1);
}

// The lines selected in the tab that stands beside the active one, not in the other tab of the same file.
void TestCompareView::selectedLinesOfAClone()
{
    open("a.txt", "one\ntwo\n");
    Document *first = tabs()->current();
    open("b.txt", "1\n2\n3\n");
    Document *second = tabs()->current();
    tabs()->cloneToOther();
    ScintillaEditBase *beside = tabs()->textAreaOf(second, 1);
    beside->send(SCI_SETSEL, 2, 5);
    tabs()->useArea(0);
    tabs()->setCurrent(first, 0);
    first->textArea()->send(SCI_SETSEL, 0, 3);
    run(Command::CompareSelections);
    QVERIFY2(m_questions.isEmpty(), qPrintable(m_questions.join('\n')));
    QVERIFY(inView() != nullptr);
    const int side = inView()->sideOf(second);
    QCOMPARE(inView()->ranges()[static_cast<std::size_t>(side)].first, 1);
    QCOMPARE(inView()->ranges()[static_cast<std::size_t>(side)].count, 2);
}

void TestCompareView::outdated()
{
    open("a.txt", "one\ntwo\n");
    open("b.txt", "one\n2\n");
    run(Command::CompareFiles);
    QVERIFY(!inView()->isOutdated());
    type(area(1), 0, "x");
    QVERIFY(inView()->isOutdated());
    const auto *sign = m_window->findChild<QWidget *>("compare-sign");
    QVERIFY(sign->isVisible());
    QVERIFY(sign->toolTip().contains("changed after"));
    run(Command::CompareFiles);
    QVERIFY(!inView()->isOutdated());
    run(Command::CompareClear);
    QVERIFY(!sign->isVisible());
}

void TestCompareView::comparingAgain()
{
    open("a.txt", "one\ntwo\nthree\n");
    open("b.txt", "one\n2\nthree\n");
    run(Command::CompareFiles);
    type(area(1), 3, "four\n");
    run(Command::CompareFiles);
    QCOMPARE(static_cast<int>(compare()->comparisons()->all().size()), 1);
    QCOMPARE(inView()->counts().added, 2);
    // Without a difference it ends after the message.
    m_answer = Answer::No;
    area(1)->send(SCI_SETTEXT, 0, reinterpret_cast<Scintilla::sptr_t>("one\ntwo\nthree\n"));
    run(Command::CompareFiles);
    QCOMPARE(static_cast<int>(m_questions.size()), 1);
    QVERIFY(m_questions.first().startsWith("Files \"a.txt\" and \"b.txt\" match."));
    QVERIFY(inView() == nullptr);
    QCOMPARE(names(0), "a [b]");
}

void TestCompareView::equalFiles()
{
    open("a.txt", "one\n");
    open("b.txt", "one\n");
    m_answer = Answer::No;
    run(Command::CompareFiles);
    QCOMPARE(m_questions, QStringList("Files \"a.txt\" and \"b.txt\" match.\n\nClose compared files?"));
    QVERIFY(inView() == nullptr);
    QCOMPARE(names(0), "a [b]");
}

void TestCompareView::equalFilesClose()
{
    open("a.txt", "one\n");
    open("b.txt", "one\n");
    open("c.txt", "one\n");
    m_answer = Answer::Yes;
    run(Command::CompareFiles);
    QCOMPARE(names(0), "[a]");
}

void TestCompareView::encodings()
{
    open("a.txt", "one\n");
    open("b.txt", "\xEF\xBB\xBFone\ntwo\n");
    m_answer = Answer::Cancel;
    run(Command::CompareFiles);
    QCOMPARE(static_cast<int>(m_questions.size()), 1);
    QVERIFY(m_questions.first().startsWith("The files have different encodings"));
    QVERIFY(inView() == nullptr);
    m_answer = Answer::Compare;
    run(Command::CompareFiles);
    QVERIFY(inView() != nullptr);
    run(Command::CompareClear);
    m_questions.clear();
    CompareSettings settings;
    settings.warnsAboutEncodings = false;
    compare()->setSettings(settings);
    run(Command::CompareFiles);
    QVERIFY(m_questions.isEmpty());
    QVERIFY(inView() != nullptr);
}

void TestCompareView::messages()
{
    open("a.txt", "one\n");
    run(Command::CompareFiles);
    QCOMPARE(m_questions.takeLast(), "Only one file opened - nothing to compare.");
    run(Command::CompareLastSave);
    QCOMPARE(m_questions.takeLast(), "File \"a.txt\" has not been modified since last Save.");
    run(Command::CompareGit);
    QCOMPARE(m_questions.takeLast(), "No Git data found.");
    run(Command::CompareSvn);
    QCOMPARE(m_questions.takeLast(), "No SVN data found.");
    QGuiApplication::clipboard()->clear();
    run(Command::CompareClipboard);
    QCOMPARE(m_questions.takeLast(), "There is no text on the clipboard.");
    run(Command::New);
    run(Command::CompareLastSave);
    QCOMPARE(m_questions.takeLast(), "File is not written to disk - nothing to compare with.");
    QVERIFY(m_questions.isEmpty());
}

void TestCompareView::ticks()
{
    open("a.txt", "one two\nthree\n\nfour\n");
    open("b.txt", "one  two\nThree\nfour\n5\n");
    run(Command::CompareFiles);
    const auto differences = [this] { return static_cast<int>(inView()->differences().size()); };
    const int all = differences();
    run(Command::CompareIgnoreSpaces);
    QCOMPARE(inView()->lines(0).at(0).kind, LineKind::Equal);
    run(Command::CompareIgnoreCase);
    QCOMPARE(inView()->lines(0).at(1).kind, LineKind::Equal);
    run(Command::CompareIgnoreEmptyLines);
    QCOMPARE(differences(), 1);
    QVERIFY(all > 1);
    // They are there again at the next start.
    m_settings->sync();
    QVERIFY(keptCompareTicks(m_settings.get()).ticks.ignoresCase);
    run(Command::CompareIgnoreSpaces);
    run(Command::CompareIgnoreCase);
    run(Command::CompareIgnoreEmptyLines);
    QCOMPARE(differences(), all);
}

void TestCompareView::sinceTheLastSave()
{
    open("a.txt", "one\ntwo\n");
    ScintillaEditBase *typed = tabs()->current()->textArea();
    type(typed, 1, "typed\n");
    run(Command::CompareLastSave);
    QVERIFY(inView() != nullptr);
    QCOMPARE(inView()->document(0)->displayName(), "a.txt ** Last Save");
    QVERIFY(inView()->document(0)->textArea()->send(SCI_GETREADONLY) != 0);
    QCOMPARE(inView()->counts().added, 1);
    QCOMPARE(names(1), "[a]");
    // Another save, then comparing again: with the file as it is on the disk now.
    run(Command::Save);
    type(typed, 0, "more\n");
    run(Command::CompareFiles);
    QCOMPARE(inView()->counts().added, 1);
    QCOMPARE(inView()->lines(1).at(0).kind, LineKind::Alone);
    run(Command::CompareClear);
    QCOMPARE(names(0), "[a]");
    QCOMPARE(static_cast<int>(tabs()->documents().size()), 1);
}

void TestCompareView::aTemporaryTabIsForgotten()
{
    open("a.txt", "one\ntwo\n");
    type(tabs()->current()->textArea(), 1, "typed\n");
    run(Command::CompareLastSave);
    QVERIFY(m_window->close());
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    start();
    QCOMPARE(names(0), "[a]");
    QVERIFY(!tabs()->isSplit());
}

void TestCompareView::theOldTextStaysReadOnly()
{
    open("a.txt", "one\ntwo\n");
    type(tabs()->current()->textArea(), 1, "typed\n");
    run(Command::CompareLastSave);
    Document *old = inView()->document(0);
    tabs()->setCurrent(old);
    QVERIFY(!m_window->actionFor(Command::ReadOnlyCurrent)->isEnabled());
    old->setReadOnly(false);
    QVERIFY(old->isReadOnly());
    tabs()->setCurrent(inView()->document(1));
    QVERIFY(m_window->actionFor(Command::ReadOnlyCurrent)->isEnabled());
}

void TestCompareView::anOldTextAsTheFirstFile()
{
    open("b.txt", "one\ntwo\nthree\n");
    Document *other = tabs()->current();
    open("a.txt", "one\ntwo\n");
    type(tabs()->current()->textArea(), 1, "typed\n");
    run(Command::CompareLastSave);
    Document *old = inView()->document(0);
    tabs()->setCurrent(old);
    run(Command::CompareSetFirst);
    tabs()->setCurrent(other);
    run(Command::CompareFiles);
    QCOMPARE(compare()->comparisons()->all().size(), std::size_t(1));
    QCOMPARE(inView()->document(0), old);
    QCOMPARE(inView()->document(1), other);
    QCOMPARE(inView()->counts().added, 1);
    run(Command::CompareClear);
    QCOMPARE(tabs()->count(), 2);  // the old text closed
    QVERIFY(!tabs()->isSplit());
}

// The old text stands behind the other tabs: it goes while the question about the second file is open.
void TestCompareView::closingAllWithAQuestion()
{
    CompareSettings settings;
    settings.showsOldLast = true;
    compare()->setSettings(settings);
    open("a.txt", "one\ntwo\n");
    Document *compared = tabs()->current();
    open("b.txt", "one\n");
    type(tabs()->current()->textArea(), 0, "typed\n");
    tabs()->setCurrent(compared);
    type(compared->textArea(), 1, "typed\n");
    run(Command::CompareLastSave);
    m_window->fileCommands()->setAsker([](QWidget *, const Question &) {
        QTest::qWait(50);  // as a window that waits for the user
        return Answer::No;
    });
    run(Command::CloseAll);
    QCOMPARE(tabs()->count(), 1);
    QVERIFY(!tabs()->isSplit());
}

void TestCompareView::theClipboard()
{
    open("a.txt", "one\ntwo\nthree\n");
    QGuiApplication::clipboard()->setText("one\n2\nthree\n");
    run(Command::CompareClipboard);
    QVERIFY(inView() != nullptr);
    QCOMPARE(inView()->counts().added, 1);
    QCOMPARE(inView()->counts().removed, 1);
    run(Command::CompareClear);
    // The selected lines alone
    tabs()->current()->textArea()->send(SCI_SETSEL, 4, 8);
    QGuiApplication::clipboard()->setText("2\n");
    run(Command::CompareClipboard);
    QVERIFY(inView()->isPart());
    QCOMPARE(static_cast<int>(inView()->differences().size()), 1);
    QCOMPARE(inView()->lines(1).at(0).partner, -1);
    run(Command::CompareClear);
    tabs()->current()->textArea()->send(SCI_SETSEL, 4, 8);
    QGuiApplication::clipboard()->setText("two\n");
    run(Command::CompareClipboard);
    QVERIFY2(m_questions.last().startsWith("The selected lines of "), qPrintable(m_questions.last()));
    QVERIFY(inView() == nullptr);
}
void TestCompareView::selectedLines()
{
    open("a.txt", "head\none\ntwo\nthree\nfoot\n");
    ScintillaEditBase *first = tabs()->current()->textArea();
    open("b.txt", "one\n2\nthree\n");
    run(Command::CompareSelections);
    QCOMPARE(m_questions.takeLast(), "File \"a.txt\" has no selected lines.");
    first->send(SCI_SETSEL, 6, 18);
    tabs()->current()->textArea()->send(SCI_SETSEL, 0, 12);
    run(Command::CompareSelections);
    QVERIFY(inView() != nullptr);
    QVERIFY(inView()->isPart());
    QCOMPARE(inView()->counts().removed + inView()->counts().changed + inView()->counts().added, 2);
    QTest::qWait(50);
    QCOMPARE(screenTop(area(0), 1), screenTop(area(1), 0));
    QCOMPARE(screenTop(area(0), 3), screenTop(area(1), 2));
}

void TestCompareView::selectedLinesAreReplaced()
{
    open("a.txt", "head\none\ntwo\nthree\nfoot\n");
    ScintillaEditBase *first = tabs()->current()->textArea();
    open("b.txt", "1\n2\n3\nother foot\n");
    first->send(SCI_SETSEL, 5, 19);
    tabs()->current()->textArea()->send(SCI_SETSEL, 0, 6);
    run(Command::CompareSelections);
    QVERIFY(inView()->isPart());
    // The lines of the one in place of those of the other, and one more before them.
    const int side = area(0) == first ? 1 : 0;
    const auto range = [this](int which) { return inView()->ranges().at(static_cast<std::size_t>(which)); };
    ScintillaEditBase *second = area(side);
    second->send(SCI_SETSEL, 0, 6);
    second->sends(SCI_REPLACESEL, 0, "one\ntwo\nthree\n");
    QCOMPARE(range(side).first, 0);
    QCOMPARE(range(side).count, 3);
    second->sends(SCI_INSERTTEXT, 0, "new\n");
    QCOMPARE(range(side).count, 4);
    first->sends(SCI_INSERTTEXT, 4, "\nmore");  // behind the line above them
    QCOMPARE(range(1 - side).first, 2);
    QCOMPARE(range(1 - side).count, 3);
    run(Command::CompareFiles);
    QCOMPARE(inView()->differences().size(), std::size_t(1));
    // Read again from the disk: the lines at the same place.
    Document *document = inView()->document(1 - side);
    document->setTextFromFile("a\nb\nc\nd\ne\nf\n");
    QCOMPARE(range(1 - side).first, 2);
    QCOMPARE(range(1 - side).count, 3);
}

void TestCompareView::selectedLinesThatMatch()
{
    open("a.txt", "one\ntwo\n");
    open("b.txt", "one\n2\n");
    run(Command::CompareFiles);
    area(0)->send(SCI_SETSEL, 0, 3);
    area(1)->send(SCI_SETSEL, 0, 3);
    run(Command::CompareSelections);
    QVERIFY(!m_questions.isEmpty());
    QVERIFY(inView() == nullptr);
    for (const Document *document : tabs()->documents())
        QCOMPARE(document->textArea()->send(SCI_MARKERGET, 1), 0);
}

void TestCompareView::linesAddedAtTheEnd()
{
    open("a.txt", "one\ntwo\n");
    open("b.txt", "one\n2\n");
    run(Command::CompareFiles);
    area(1)->sends(SCI_APPENDTEXT, 11, "three\nfour\n");
    run(Command::CompareIgnoreCase);
    QVERIFY(!inView()->isPart());
    QCOMPARE(inView()->counts().added, 3);
    run(Command::CompareIgnoreCase);
}

// All matches replaced in a large file: every one adds a line, and Undo takes them all away.
void TestCompareView::manyChangesAtOnce()
{
    QByteArray text;
    constexpr int lines = 60000;
    for (int line = 0; line < lines; ++line)
        text += "row " + QByteArray::number(line) + "\n";
    open("a.txt", "old\n" + text);
    open("b.txt", text + "new\n");
    run(Command::CompareFiles);
    ScintillaEditBase *changed = area(1);
    const auto before = inView()->lines(1).size();
    changed->send(SCI_BEGINUNDOACTION);
    constexpr int changes = 20000;
    for (int each = 0; each < changes; ++each)
        changed->sends(SCI_INSERTTEXT, static_cast<uptr_t>(changed->send(SCI_POSITIONFROMLINE, static_cast<uptr_t>(each * 3 + 1))), "more\n");
    changed->send(SCI_ENDUNDOACTION);
    QCOMPARE(inView()->lines(1).size(), before + changes);
    // Row 1 was line 1, and is the line below the first one that came; the other text has it one lower.
    QCOMPARE(inView()->lines(1)[2].partner, 2);
    QCOMPARE(inView()->lines(0)[2].partner, 2);
    QCOMPARE(inView()->lines(0)[3].partner, 3);
    QCOMPARE(inView()->lines(0)[4].partner, 5);
    QCOMPARE(inView()->lines(1)[1].partner, -1);
    QTest::qWait(0);
    changed->send(SCI_UNDO);
    QCOMPARE(inView()->lines(1).size(), before);
    QCOMPARE(inView()->lines(1)[40000].partner, 40001);
    QCOMPARE(inView()->lines(0)[40001].partner, 40000);
}

// Two fingers on a touchpad never go exactly sideways.
void TestCompareView::sideways()
{
    open("a.txt", numbered(300) + QByteArray(3000, 'x') + "\n");
    open("b.txt", numbered(300) + QByteArray(3000, 'y') + "\n");
    run(Command::CompareFiles);
    const auto top = area(1)->send(SCI_GETFIRSTVISIBLELINE);
    const QPointF place = area(1)->viewport()->rect().center();
    QWheelEvent swipe(place, area(1)->viewport()->mapToGlobal(place), QPoint(), QPoint(-240, -20), Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
    QCoreApplication::sendEvent(area(1)->viewport(), &swipe);
    QTRY_VERIFY(area(1)->send(SCI_GETXOFFSET) > 0);
    QTRY_COMPARE(area(0)->send(SCI_GETXOFFSET), area(1)->send(SCI_GETXOFFSET));
    QCOMPARE(area(1)->send(SCI_GETFIRSTVISIBLELINE), top);
}

// The letters a comparison makes darker or lighter are printed as the theme has them.
void TestCompareView::printedInTheColorsOfTheTheme()
{
    open("a.cpp", "int a;\n");
    open("b.cpp", "int b;\n");
    ScintillaEditBase *text = tabs()->current()->textArea();
    run(Command::CompareFiles);
    CompareLook *look = text->findChild<CompareLook *>(Qt::FindDirectChildrenOnly);
    QVERIFY(look != nullptr);
    // A letter that is just readable on the paper, and not on the marks.
    constexpr int style = 5;
    const auto pale = text->send(SCI_STYLEGETBACK, STYLE_DEFAULT) == 0xFFFFFF ? 0x767676 : 0x7A7A7A;
    text->send(SCI_STYLESETFORE, style, pale);
    const TextTheme &theme = m_window->textStyler()->theme();
    for (int time = 0; time < 2; ++time) {
        look->show(theme, false);
        QVERIFY(text->send(SCI_STYLEGETFORE, style) != pale);
        QCOMPARE(CompareLook::lettersOf(text, style), pale);
    }
}

void TestCompareView::backToTheFile()
{
    open("a.txt", "1\n");
    open("b.txt", "one\n");
    Document *compared = tabs()->current();
    open("c.txt", "3\n");
    for (const bool isClosed : {false, true}) {
        tabs()->setCurrent(compared);
        type(compared->textArea(), 0, "typed\n");
        run(Command::CompareLastSave);
        tabs()->setCurrent(inView()->document(0));
        run(isClosed ? Command::Close : Command::CompareClear);
        QTRY_COMPARE(tabs()->count(), 3);
        QCOMPARE(tabs()->current(), compared);
    }
}

void TestCompareView::anotherEncodingSinceTheLastSave()
{
    open("a.txt", "one\ntwo\n");
    Document *document = tabs()->current();
    document->setEncoding("UTF-16 Little Endian");
    type(document->textArea(), 1, "typed\n");
    run(Command::CompareLastSave);
    QVERIFY(inView() != nullptr);
    QCOMPARE(inView()->counts().added, 1);
    QCOMPARE(inView()->counts().removed + inView()->counts().changed, 0);
}

void TestCompareView::git()
{
    if (QStandardPaths::findExecutable("git").isEmpty())
        QSKIP("Git isn't on this computer");
    write("a.txt", "one\ntwo\n");
    write("no-settings", {});
    const auto git = [this](const QStringList &arguments) {
        QProcess process;
        QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
        environment.insert("GIT_CONFIG_NOSYSTEM", "1");
        environment.insert("GIT_CONFIG_GLOBAL", path("no-settings"));
        process.setProcessEnvironment(environment);
        process.setWorkingDirectory(m_folder->path());
        process.start("git", QStringList{"-c", "user.name=Test", "-c", "user.email=test@example.org", "-c", "core.autocrlf=false"} + arguments);
        return process.waitForFinished(10000) && process.exitCode() == 0;
    };
    QVERIFY(git({"init", "-q"}) && git({"add", "a.txt"}) && git({"commit", "-q", "-m", "first"}));
    open("a.txt", "one\ntwo\n");
    run(Command::CompareGit);
    QCOMPARE(m_questions.takeLast(), "File \"a.txt\" has no changes against Git.");
    type(tabs()->current()->textArea(), 0, "zero\n");
    run(Command::CompareGit);
    QCOMPARE(inView()->document(0)->displayName(), "a.txt ** Git");
    QCOMPARE(inView()->counts().added, 1);
    // Selected lines stay the compared ones, also in the old text, and also when that is another one by now.
    area(0)->send(SCI_SETSEL, 4, 7);
    area(1)->send(SCI_SETSEL, 9, 12);
    type(area(1), 9, "x");
    area(1)->send(SCI_SETSEL, 9, 13);
    run(Command::CompareSelections);
    for (const bool isNewer : {false, true}) {
        if (isNewer) {
            write("a.txt", "one\nzwei\nthree\n");
            QVERIFY(git({"commit", "-q", "-a", "-m", "second"}));
        }
        run(Command::CompareFiles);
        QCOMPARE(inView()->ranges()[0].first, 1);
        QCOMPARE(inView()->ranges()[0].count, 1);
        QCOMPARE(inView()->counts().removed + inView()->counts().changed, 1);
    }
    run(Command::CompareClear);
    // The same as Git has: nothing of the comparison is left.
    run(Command::CompareGit);
    QVERIFY(inView() != nullptr);
    ScintillaEditBase *text = tabs()->current()->textArea();
    text->send(SCI_CLEARALL);
    text->sends(SCI_APPENDTEXT, 15, "one\nzwei\nthree\n");
    run(Command::CompareGit);
    QCOMPARE(m_questions.takeLast(), "File \"a.txt\" has no changes against Git.");
    QVERIFY(inView() == nullptr);
    QCOMPARE(tabs()->count(), 1);
}
void TestCompareView::theScrollBarsAreAsBefore()
{
    open("a.txt", "short\n");
    ScintillaEditBase *first = tabs()->current()->textArea();
    open("b.txt", QByteArray(500, 'x') + "\n");
    ScintillaEditBase *second = tabs()->current()->textArea();
    second->send(SCI_SETSCROLLWIDTH, 5000);
    const auto before = first->send(SCI_GETSCROLLWIDTH);
    run(Command::CompareFiles);
    QTRY_COMPARE(first->send(SCI_GETSCROLLWIDTH), 5000);
    run(Command::CompareClear);
    QCOMPARE(first->send(SCI_GETSCROLLWIDTH), before);
    QCOMPARE(second->send(SCI_GETSCROLLWIDTH), 5000);
    QCOMPARE(first->horizontalScrollBarPolicy(), Qt::ScrollBarAsNeeded);
    QCOMPARE(second->horizontalScrollBarPolicy(), Qt::ScrollBarAsNeeded);
}

// Without a first file "First is: New file" says nothing.
void TestCompareView::theActiveTabIsTheNewOne()
{
    CompareSettings settings;
    settings.firstIsNew = true;
    compare()->setSettings(settings);
    open("a.txt", "1\n");
    Document *first = tabs()->current();
    open("b.txt", "2\n");
    Document *second = tabs()->current();
    run(Command::CompareFiles);
    QCOMPARE(inView()->document(1), second);
    run(Command::CompareClear);
    tabs()->setCurrent(first);
    run(Command::CompareSetFirst);
    tabs()->setCurrent(second);
    run(Command::CompareFiles);
    QCOMPARE(inView()->document(1), first);
}

void TestCompareView::theBar()
{
    NavigationBar *bar = m_window->navigationBar();
    open("a.txt", numbered(100));
    open("b.txt", "new\n" + numbered(100));
    QVERIFY(!bar->isVisible());
    run(Command::CompareFiles);
    QVERIFY(bar->isVisible());
    run(Command::CompareNavigationBar);
    QVERIFY(!bar->isVisible());
    run(Command::CompareNavigationBar);
    QVERIFY(bar->isVisible());
    run(Command::CompareClear);
    QVERIFY(!bar->isVisible());
}

void TestCompareView::theBarScrolls()
{
    open("a.txt", numbered(2000));
    open("b.txt", numbered(2000) + "new\n");
    run(Command::CompareFiles);
    run(Command::CompareFirst);
    CompareView *view = compare()->comparisons()->view();
    view->scrollTo(0);
    NavigationBar *bar = m_window->navigationBar();
    QTest::mouseClick(bar, Qt::LeftButton, Qt::NoModifier, QPoint(bar->width() / 2, bar->height() / 2));
    QCoreApplication::processEvents();
    QVERIFY2(std::abs(view->top() + view->rowsInView() / 2 - 1000) < 40, qPrintable(QString::number(view->top())));
}

void TestCompareView::theSettings()
{
    CompareSettings settings{.firstIsNew = true, .showsOldLast = true, .takesNextTab = true, .warnsAboutEncodings = false, .wrapsAround = true, .goesToFirstAgain = true, .hasCompactBar = false};
    keepCompareSettings(*m_settings, settings);
    QVERIFY(keptCompareSettings(m_settings.get()) == settings);
    QVERIFY(keptCompareSettings(nullptr) == CompareSettings());
}

QTEST_MAIN(TestCompareView)
#include "test_compare_view.moc"
