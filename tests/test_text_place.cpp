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
#include "main_window.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>

#include <functional>
#include <memory>

// --- Version ------------------------------------------------------------
// test_text_place.cpp 0.1.47

// --- Version history ----------------------------------------------------
// v0.1.47: Initial release

using namespace chrono_text;

namespace {

// What a user sees of a tab.
struct Place
{
    Scintilla::sptr_t caret = 0;
    Scintilla::sptr_t anchor = 0;
    Scintilla::sptr_t firstLine = 0;
    Scintilla::sptr_t offset = 0;
    bool operator==(const Place &) const = default;
};

char *toString(const Place &place)
{
    return qstrdup(qPrintable(QString("caret %1, anchor %2, first line %3, offset %4").arg(place.caret).arg(place.anchor).arg(place.firstLine).arg(place.offset)));
}

constexpr QSize usualSize(900, 600);

// 300 lines of 200 characters and a line ending each.
QByteArray longText()
{
    return (QByteArray("0123456789").repeated(20) + "\n").repeated(300);
}

} // namespace

// Every tab comes back at the next start exactly as the user left it: the part in view, the caret and the selection.
class TestTextPlace : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void aCaretInALineDoesNotScrollSideways();
    void thePartInViewComesBack();
    void theSelectionComesBack_data();
    void theSelectionComesBack();
    void severalCaretsComeBackAsTheMainOne();
    void aCaretOutOfViewStaysOutOfView();
    void everyTabHasItsOwnPlace();
    void aTabThatWasNotShownKeepsItsPlace();
    void aSmallerWindowShowsTheSameStart();
    void aFileThatBecameShorterHasNoError();
    void aFileWithShorterLinesIsInView();
    void theCaretNeverStandsInsideACharacter();
    void anOlderListOpensAtTheCaret();

private:
    void start(QSize size = usualSize);
    void exitProgram();
    ScintillaEditBase *area() const { return m_window->textArea(); }
    Scintilla::sptr_t ask(unsigned int message, Scintilla::uptr_t first = 0, Scintilla::sptr_t second = 0) const { return area()->send(message, first, second); }
    void write(const QByteArray &text) const { ask(SCI_ADDTEXT, static_cast<Scintilla::uptr_t>(text.size()), reinterpret_cast<Scintilla::sptr_t>(text.constData())); }
    Place place() const
    {
        const auto main = static_cast<Scintilla::uptr_t>(ask(SCI_GETMAINSELECTION));
        return {ask(SCI_GETSELECTIONNCARET, main), ask(SCI_GETSELECTIONNANCHOR, main), ask(SCI_GETFIRSTVISIBLELINE), ask(SCI_GETXOFFSET)};
    }
    // As the user leaves it: the selection, and then a scroll that doesn't follow it.
    void leaveAt(const Place &place) const
    {
        ask(SCI_SETSEL, static_cast<Scintilla::uptr_t>(place.anchor), place.caret);
        ask(SCI_SETFIRSTVISIBLELINE, static_cast<Scintilla::uptr_t>(place.firstLine));
        ask(SCI_SETXOFFSET, static_cast<Scintilla::uptr_t>(place.offset));
        QCoreApplication::processEvents();
        QCOMPARE(this->place(), place);
    }
    bool isCaretInView() const
    {
        const auto x = ask(SCI_POINTXFROMPOSITION, 0, place().caret);
        const auto y = ask(SCI_POINTYFROMPOSITION, 0, place().caret);
        return x >= 0 && x < area()->viewport()->width() && y >= 0 && y < area()->viewport()->height();
    }
    QString file(const QString &name) const { return m_folder->filePath(name); }
    void writeFile(const QString &name, const QByteArray &bytes) const
    {
        QFile out(file(name));
        QVERIFY(out.open(QIODevice::WriteOnly));
        out.write(bytes);
    }
    void changeList(const std::function<void(QJsonObject &tab)> &change) const;

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<MainWindow> m_window;
};

void TestTextPlace::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    setUpApplication();
}

void TestTextPlace::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    start();
}

void TestTextPlace::cleanup()
{
    m_window.reset();
    m_folder.reset();
}

void TestTextPlace::start(QSize size)
{
    m_window = std::make_unique<MainWindow>(nullptr, file("backup"));
    m_window->fileCommands()->setAsker([](QWidget *, const Question &question) { return question.answers.front(); });
    m_window->resize(size);  // after the tabs are there, as in the program
    m_window->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
    QCoreApplication::processEvents();
}

void TestTextPlace::exitProgram()
{
    QVERIFY(m_window->close());
    m_window.reset();
}

void TestTextPlace::changeList(const std::function<void(QJsonObject &tab)> &change) const
{
    QFile list(file("backup/session.json"));
    QVERIFY(list.open(QIODevice::ReadOnly));
    QJsonObject whole = QJsonDocument::fromJson(list.readAll()).object();
    list.close();
    QJsonArray tabs = whole["tabs"].toArray();
    for (qsizetype index = 0; index < tabs.size(); ++index) {
        QJsonObject tab = tabs[index].toObject();
        change(tab);
        tabs[index] = tab;
    }
    whole["tabs"] = tabs;
    QVERIFY(list.open(QIODevice::WriteOnly));
    list.write(QJsonDocument(whole).toJson());
}

void TestTextPlace::aCaretInALineDoesNotScrollSideways()
{
    write("a line of some length, as people type them\nsecond\n");
    leaveAt({30, 30, 0, 0});
    exitProgram();
    start();
    QCOMPARE(place(), Place({30, 30, 0, 0}));
}

void TestTextPlace::thePartInViewComesBack()
{
    write(longText());
    for (const Place &left : {Place{201 * 100 + 150, 201 * 100 + 150, 90, 700}, Place{201 * 299 + 3, 201 * 299 + 3, 290, 0}, Place{0, 0, 0, 0}}) {
        leaveAt(left);  // only scrolled and moved: nothing else changed since the last exit
        exitProgram();
        start();
        QCOMPARE(place(), left);
    }
    // Also far to the right, past where the scroll bar reaches at first.
    ask(SCI_CLEARALL);
    write(QByteArray(2000, 'x') + "\n");
    ask(SCI_GOTOPOS, 1990);
    const Place far = place();
    QVERIFY(far.offset > 2000);
    exitProgram();
    start();
    QCOMPARE(place(), far);
}

void TestTextPlace::theSelectionComesBack_data()
{
    QTest::addColumn<int>("caret");
    QTest::addColumn<int>("anchor");
    QTest::newRow("to the right") << 2035 << 2012;
    QTest::newRow("to the left") << 2012 << 2035;
    QTest::newRow("several lines") << 201 * 12 + 5 << 201 * 10 + 7;
}

void TestTextPlace::theSelectionComesBack()
{
    QFETCH(int, caret);
    QFETCH(int, anchor);
    write(longText());
    leaveAt({caret, anchor, 8, 35});
    exitProgram();
    start();
    QCOMPARE(place(), Place({caret, anchor, 8, 35}));
}

void TestTextPlace::severalCaretsComeBackAsTheMainOne()
{
    write("one two three\none two three\n");
    ask(SCI_SETSELECTION, 3, 0);
    ask(SCI_ADDSELECTION, 7, 4);
    QCOMPARE(ask(SCI_GETSELECTIONS), 2);
    const Place main = place();
    exitProgram();
    start();
    QCOMPARE(ask(SCI_GETSELECTIONS), 1);
    QCOMPARE(place(), main);
    ask(SCI_SETRECTANGULARSELECTIONANCHOR, 0);
    ask(SCI_SETRECTANGULARSELECTIONCARET, 17);
    const Place row = place();
    exitProgram();
    start();
    QCOMPARE(ask(SCI_GETSELECTIONS), 1);
    QCOMPARE(ask(SCI_SELECTIONISRECTANGLE), 0);
    QCOMPARE(place(), row);
}

void TestTextPlace::aCaretOutOfViewStaysOutOfView()
{
    write(longText());
    leaveAt({5, 5, 200, 0});
    exitProgram();
    start();
    QCOMPARE(place(), Place({5, 5, 200, 0}));
    QVERIFY(!isCaretInView());
    QTest::keyClick(area(), Qt::Key_Down);  // the first key scrolls to it, and keeps its column
    QVERIFY(isCaretInView());
    QCOMPARE(place().caret, 201 + 5);
}

void TestTextPlace::everyTabHasItsOwnPlace()
{
    writeFile("a.txt", longText());
    writeFile("b.txt", longText());
    write(longText());  // a new file, unsaved
    leaveAt({2030, 2030, 7, 21});
    Document *saved = m_window->fileCommands()->openPath(file("a.txt"));
    leaveAt({20130, 20100, 95, 140});
    Document *changed = m_window->fileCommands()->openPath(file("b.txt"));
    write("typed");
    leaveAt({40000, 40000, 40, 0});
    m_window->documentTabs()->setCurrent(saved);
    QVERIFY(changed->isUnsaved() && !saved->isUnsaved());
    exitProgram();
    start();
    const std::vector<Document *> tabs = m_window->documentTabs()->documents();
    QCOMPARE(place(), Place({20130, 20100, 95, 140}));
    m_window->documentTabs()->setCurrent(tabs[0]);
    QCoreApplication::processEvents();
    QCOMPARE(place(), Place({2030, 2030, 7, 21}));
    m_window->documentTabs()->setCurrent(tabs[2]);
    QCoreApplication::processEvents();
    QCOMPARE(place(), Place({40000, 40000, 40, 0}));
    // Back on a tab that was shown before: where it was left now, not where it started.
    leaveAt({10, 10, 3, 0});
    m_window->documentTabs()->setCurrent(tabs[0]);
    m_window->documentTabs()->setCurrent(tabs[2]);
    QCoreApplication::processEvents();
    QCOMPARE(place(), Place({10, 10, 3, 0}));
}

void TestTextPlace::aTabThatWasNotShownKeepsItsPlace()
{
    write(longText());
    leaveAt({2030, 2012, 7, 21});
    m_window->fileCommands()->newFile();
    write("other");
    for (int starts = 0; starts < 3; ++starts) {  // the first tab is never looked at
        exitProgram();
        start();
    }
    m_window->documentTabs()->setCurrent(m_window->documentTabs()->documents()[0]);
    QCoreApplication::processEvents();
    QCOMPARE(place(), Place({2030, 2012, 7, 21}));
}

void TestTextPlace::aSmallerWindowShowsTheSameStart()
{
    write(longText());
    leaveAt({201 * 115 + 10, 201 * 115 + 10, 90, 60});
    QVERIFY(isCaretInView());
    exitProgram();
    start({400, 250});
    QCOMPARE(place(), Place({201 * 115 + 10, 201 * 115 + 10, 90, 60}));
    QVERIFY(!isCaretInView());
    m_window->resize(usualSize);
    QCoreApplication::processEvents();
    QCOMPARE(place(), Place({201 * 115 + 10, 201 * 115 + 10, 90, 60}));
}

void TestTextPlace::aFileThatBecameShorterHasNoError()
{
    writeFile("a.txt", longText());
    m_window->fileCommands()->openPath(file("a.txt"));
    leaveAt({20130, 20100, 95, 140});
    exitProgram();
    writeFile("a.txt", "short\ntext");
    start();
    QCOMPARE(ask(SCI_GETLENGTH), 10);
    QCOMPARE(place().caret, 10);
    QCOMPARE(place().anchor, 10);
    QVERIFY(place().firstLine <= 1);
    QCOMPARE(place().offset, 0);  // at 140 there would be nothing to see
    exitProgram();
    writeFile("a.txt", "");
    start();
    QCOMPARE(place(), Place({0, 0, 0, 0}));
}

void TestTextPlace::aFileWithShorterLinesIsInView()
{
    writeFile("a.txt", longText());
    m_window->fileCommands()->openPath(file("a.txt"));
    leaveAt({900, 900, 2, 600});
    exitProgram();
    writeFile("a.txt", QByteArray("some words\n").repeated(5000));
    start();
    QCOMPARE(place(), Place({900, 900, 2, 0}));
    exitProgram();
    // Changed, but there is still text to see there.
    writeFile("a.txt", longText() + "more");
    changeList([](QJsonObject &tab) {
        if (tab["path"].toString().endsWith("a.txt"))
            tab["xOffset"] = 600;
    });
    start();
    QCOMPARE(place().offset, 600);
}

void TestTextPlace::theCaretNeverStandsInsideACharacter()
{
    writeFile("a.txt", "abcdef");
    m_window->fileCommands()->openPath(file("a.txt"));
    leaveAt({2, 2, 0, 0});
    exitProgram();
    writeFile("a.txt", "a\xE2\x82\xAC" "bc");  // a euro sign from 1 to 4
    start();
    QVERIFY2(place().caret == 1 || place().caret == 4, qPrintable(QString::number(place().caret)));
    QCOMPARE(place().anchor, place().caret);
}

void TestTextPlace::anOlderListOpensAtTheCaret()
{
    const auto makeOlder = [this] {
        changeList([](QJsonObject &tab) {
            const QJsonValue caret = tab["caret"];
            for (const QString &key : tab.keys()) {
                if (!QStringList({"path", "new", "pinned", "encoding", "lineEnding", "language", "languageChosen", "caret", "unsaved", "backup", "missing", "modified", "size"}).contains(key))
                    tab.remove(key);
            }
            QVERIFY(caret.isDouble());
        });
    };
    write(longText());
    leaveAt({201 * 150 + 30, 201 * 150 + 10, 140, 50});
    exitProgram();
    makeOlder();
    start();
    QCOMPARE(place().caret, 201 * 150 + 30);
    QCOMPARE(place().anchor, 201 * 150 + 30);
    QCOMPARE(place().offset, 0);
    QVERIFY(isCaretInView());
    leaveAt({201 * 150 + 190, 201 * 150 + 190, 140, 50});
    exitProgram();
    makeOlder();
    start({500, 400});
    QVERIFY(isCaretInView());  // far in the line: there it scrolls sideways
    QVERIFY(place().offset > 0);
}

QTEST_MAIN(TestTextPlace)
#include "test_text_place.moc"
