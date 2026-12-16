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
#include "documents/bookmarks.h"
#include "documents/document.h"
#include "documents/document_tab_bar.h"
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "documents/questions.h"
#include "documents/session_store.h"
#include "highlights/same_word.h"
#include "highlights/text_highlights.h"
#include "main_window.h"
#include "settings/appearance.h"
#include "settings/theme.h"
#include "tabs/area_splitter.h"
#include "tabs/tab_board.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QContextMenuEvent>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMenu>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>

#include <cstdlib>
#include <memory>
#include <optional>

// --- Version ------------------------------------------------------------
// test_tab_areas.cpp 0.2.83

// --- Version history ----------------------------------------------------
// v0.2.83: Initial release

using namespace chrono_text;

// Two areas of tabs: moving and cloning a tab, the line between them, scrolling together and the next start.
class TestTabAreas : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void aTabMovesAndComesBack();
    void theSecondAreaAloneBecomesTheFirst();
    void aCloneSharesTheText();
    void aCloneHidesTheSameLines();
    void closingACloneAsksNothing();
    void movingACloneClosesIt();
    void theCommandsFollowTheFocus();
    void commandsForAllTakeACloneOnce();
    void everyDocumentLooksTheSameInBoth();
    void theLine();
    void dragging_data();
    void dragging();
    void scrollingTogether();
    void zoomingTogether();
    void sameWordInTheOtherArea();
    void theModesShowOneArea();
    void theNextStart();
    void unsavedTextsAfterACrash();
    void anOlderSessionOpens();
    void savedFilesOnlyAfterTheAnswers();
    void theSecondAreaWithoutTheFirst();

private:
    DocumentTabs *tabs() const { return m_window->documentTabs(); }
    ScintillaEditBase *area(int which) const { return tabs()->textAreaIn(which); }
    void start(bool isCrash = false);
    QAction *action(Command command) const { return m_window->actionFor(command); }
    void run(Command command) const;
    // a.txt, b.txt and so on; the last one is current.
    void open(int count, int lines = 200);
    Document *named(char letter) const;
    QString names(int which) const;  // the letters of its tabs; the current one is a capital
    static QByteArray text(const ScintillaEditBase *area);
    static void type(const ScintillaEditBase *area, const char *typed) { area->send(SCI_REPLACESEL, 0, reinterpret_cast<Scintilla::sptr_t>(typed)); }
    QString path(const QString &name) const { return m_folder->filePath(name); }

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
    QStringList m_questions;
    std::optional<Answer> m_answer;  // none: the first one
};

void TestTabAreas::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    m_questions.clear();
    m_answer.reset();
    start();
}

void TestTabAreas::cleanup()
{
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_folder.reset();
}

void TestTabAreas::start(bool isCrash)
{
    if (m_window && !isCrash)
        QVERIFY(m_window->close());
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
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
    QCoreApplication::processEvents();
}

void TestTabAreas::run(Command command) const
{
    QVERIFY(action(command)->isEnabled());
    action(command)->trigger();
    QCoreApplication::processEvents();
}

void TestTabAreas::open(int count, int lines)
{
    for (int number = 0; number < count; ++number) {
        const QString name = path(QString(QChar('a' + number)) + ".txt");
        QFile file(name);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(QByteArray("word of line\n").repeated(lines));
        file.close();
        QVERIFY(m_window->fileCommands()->openPath(name) != nullptr);
    }
    QCoreApplication::processEvents();
}

Document *TestTabAreas::named(char letter) const
{
    for (Document *document : tabs()->documents()) {
        if (document->displayName().startsWith(QChar(letter)))
            return document;
    }
    return nullptr;
}

QString TestTabAreas::names(int which) const
{
    QString all;
    for (const Document *document : tabs()->documentsIn(which))
        all += document == tabs()->currentIn(which) ? document->displayName().at(0).toUpper() : document->displayName().at(0);
    return all;
}

QByteArray TestTabAreas::text(const ScintillaEditBase *area)
{
    const auto length = static_cast<qsizetype>(area->send(SCI_GETLENGTH));
    QByteArray all(length + 1, 0);
    area->send(SCI_GETTEXT, static_cast<Scintilla::uptr_t>(length + 1), reinterpret_cast<Scintilla::sptr_t>(all.data()));
    return all.first(length);
}

void TestTabAreas::aTabMovesAndComesBack()
{
    open(1);
    QVERIFY(!action(Command::MoveToOtherView)->isEnabled());  // the only tab
    for (const Command command : {Command::FocusOtherView, Command::SynchronizeVertical, Command::SynchronizeHorizontal, Command::SynchronizeZoom})
        QVERIFY(!action(command)->isEnabled());
    open(3);
    Document *moved = named('c');
    type(moved->textArea(), "mine ");
    run(Command::MoveToOtherView);
    QCOMPARE(names(0), QString("aB"));
    QCOMPARE(names(1), QString("C"));
    QCOMPARE(tabs()->current(), moved);
    QVERIFY(area(0)->isVisible() && area(1)->isVisible());
    QVERIFY(area(1)->hasFocus());
    QVERIFY(moved->isUnsaved());
    QCOMPARE(tabs()->count(), 3);
    QVERIFY(action(Command::FocusOtherView)->isEnabled());
    run(Command::MoveToOtherView);
    QCOMPARE(names(0), QString("abC"));
    QVERIFY(!tabs()->isSplit());
    QVERIFY(area(0)->hasFocus());
    QVERIFY(text(area(0)).startsWith("mine word"));
    QVERIFY(m_questions.isEmpty());
}

void TestTabAreas::theSecondAreaAloneBecomesTheFirst()
{
    open(3);
    run(Command::MoveToOtherView);
    tabs()->useArea(0);
    run(Command::Close);
    QCOMPARE(names(0), QString("A"));
    run(Command::Close);
    QCOMPARE(names(0), QString("C"));
    QVERIFY(!tabs()->isSplit());
    QVERIFY(area(0)->isVisible() && area(0)->hasFocus());
    QVERIFY(!action(Command::FocusOtherView)->isEnabled());
}

void TestTabAreas::aCloneSharesTheText()
{
    open(2);
    Document *document = named('b');
    bookmarks::add(document->textArea(), {4});
    run(Command::CloneToOtherView);
    QCOMPARE(names(0), QString("aB"));
    QCOMPARE(names(1), QString("B"));
    QVERIFY(!action(Command::CloneToOtherView)->isEnabled());
    QVERIFY(area(1)->hasFocus());
    const Scintilla::sptr_t caret = area(0)->send(SCI_GETCURRENTPOS);
    area(1)->send(SCI_DOCUMENTEND);
    type(area(1), "typed here");
    QVERIFY(text(area(0)).endsWith("typed here"));
    QCOMPARE(area(0)->send(SCI_GETCURRENTPOS), caret);
    QVERIFY(document->isUnsaved());
    QCOMPARE(bookmarks::lines(area(1)), std::vector<bookmarks::Line>{4});
    // One Undo.
    tabs()->useArea(0);
    run(Command::Undo);
    QVERIFY(!text(area(1)).endsWith("typed here"));
    QVERIFY(!document->isUnsaved());
    // Each its own zoom and folding; wrapping is the document's.
    area(1)->send(SCI_SETZOOM, 5);
    QCOMPARE(area(0)->send(SCI_GETZOOM), Scintilla::sptr_t(0));
    run(Command::WordWrap);
    QCOMPARE(area(0)->send(SCI_GETWRAPMODE), area(1)->send(SCI_GETWRAPMODE));
    QCOMPARE(area(1)->send(SCI_GETWRAPMODE), Scintilla::sptr_t(SC_WRAP_WORD));
    // Saving it once is enough for both.
    type(area(0), "x");
    run(Command::Save);
    QVERIFY(!document->isUnsaved());
}

void TestTabAreas::aCloneHidesTheSameLines()
{
    open(1);
    area(0)->send(SCI_SETSEL, static_cast<Scintilla::uptr_t>(area(0)->send(SCI_POSITIONFROMLINE, 3)), area(0)->send(SCI_POSITIONFROMLINE, 5) - 1);
    run(Command::HideLines);
    const auto shows = [this](int which, int line) { return area(which)->send(SCI_GETLINEVISIBLE, static_cast<Scintilla::uptr_t>(line)) != 0; };
    QVERIFY(!shows(0, 4));
    run(Command::CloneToOtherView);
    QVERIFY(!shows(1, 4) && !shows(0, 4) && shows(1, 6));
    area(1)->send(SCI_SETSEL, static_cast<Scintilla::uptr_t>(area(1)->send(SCI_POSITIONFROMLINE, 10)), area(1)->send(SCI_POSITIONFROMLINE, 12) - 1);
    run(Command::HideLines);
    QVERIFY(!shows(0, 11) && !shows(1, 11));
    // Shown again in one, they are in the other too.
    area(0)->send(SCI_GOTOLINE, 4);
    QCoreApplication::processEvents();
    QTRY_VERIFY(shows(0, 4) && shows(1, 4));
    QVERIFY(!shows(0, 11) && !shows(1, 11));
}

void TestTabAreas::closingACloneAsksNothing()
{
    open(2);
    run(Command::CloneToOtherView);
    type(area(1), "mine ");
    run(Command::Close);
    QVERIFY(m_questions.isEmpty());
    QVERIFY(!tabs()->isSplit());
    QCOMPARE(names(0), QString("aB"));
    QVERIFY(text(area(0)).startsWith("mine "));
    QVERIFY(named('b')->isUnsaved());
    QVERIFY(area(0)->hasFocus());
    // The other way round, by the button of the first tab.
    run(Command::CloneToOtherView);
    tabs()->useArea(0);
    tabs()->closeClone(named('b'), 0);
    QCoreApplication::processEvents();
    QCOMPARE(names(0), QString("A"));
    QCOMPARE(names(1), QString("B"));
    QVERIFY(text(area(1)).startsWith("mine "));
    // The last one asks.
    tabs()->useArea(1);
    m_answer = Answer::Cancel;
    run(Command::Close);
    QCOMPARE(m_questions.size(), 1);
    QCOMPARE(names(1), QString("B"));
}

void TestTabAreas::movingACloneClosesIt()
{
    open(2);
    run(Command::CloneToOtherView);
    tabs()->useArea(0);
    run(Command::MoveToOtherView);
    QCOMPARE(names(0), QString("A"));
    QCOMPARE(names(1), QString("B"));
    QCOMPARE(tabs()->current(), named('b'));
    QCOMPARE(named('b')->textAreas().size(), std::size_t(1));
    type(area(1), "x");
    QVERIFY(named('b')->isUnsaved());
}

void TestTabAreas::theCommandsFollowTheFocus()
{
    open(2);
    run(Command::CloneToOtherView);
    area(0)->send(SCI_GOTOLINE, 20);
    area(1)->send(SCI_GOTOLINE, 50);
    area(0)->setFocus();
    QCOMPARE(tabs()->areaInUse(), 0);
    run(Command::ToggleBookmark);
    QCOMPARE(bookmarks::lines(area(1)), std::vector<bookmarks::Line>{20});
    run(Command::FocusOtherView);
    QVERIFY(area(1)->hasFocus());
    run(Command::ToggleBookmark);
    QCOMPARE(bookmarks::lines(area(0)), (std::vector<bookmarks::Line>{20, 50}));
    run(Command::ZoomIn);
    QCOMPARE(area(0)->send(SCI_GETZOOM), Scintilla::sptr_t(0));
    QCOMPARE(area(1)->send(SCI_GETZOOM), Scintilla::sptr_t(1));
    // A new tab and the tabs' own commands are of the area in use.
    run(Command::New);
    QCOMPARE(names(1), QString("bN"));
    run(Command::MoveTabToStart);
    QCOMPARE(names(1), QString("Nb"));
    QCOMPARE(names(0), QString("aB"));
    // A press on a tab of the other one.
    QTabBar *other = nullptr;
    for (DocumentTabBar *each : tabs()->findChildren<DocumentTabBar *>()) {
        if (each != tabs()->tabBar())
            other = each;
    }
    QVERIFY(other != nullptr);
    QTest::mouseClick(other, Qt::LeftButton, {}, other->tabRect(0).center());
    QCOMPARE(names(0), QString("Ab"));
    QCOMPARE(tabs()->areaInUse(), 0);
    QCOMPARE(tabs()->current(), named('a'));
    QCOMPARE(m_window->windowTitle(), path("a.txt") + " - Chrono Text");
}

void TestTabAreas::commandsForAllTakeACloneOnce()
{
    open(3);
    run(Command::MoveToOtherView);
    tabs()->setCurrent(named('b'));
    run(Command::CloneToOtherView);
    QCOMPARE(names(0), QString("aB"));
    QCOMPARE(names(1), QString("cB"));
    QCOMPARE(tabs()->count(), 3);
    QCOMPARE(tabs()->documents(), (std::vector<Document *>{named('a'), named('b'), named('c')}));
    type(named('b')->textArea(), "mine ");
    type(named('c')->textArea(), "mine ");
    run(Command::SaveAll);
    QVERIFY(!named('b')->isUnsaved() && !named('c')->isUnsaved());
    type(named('b')->textArea(), "more ");
    m_questions.clear();
    m_answer = Answer::No;
    run(Command::CloseAll);
    QCOMPARE(m_questions.size(), 1);
    QVERIFY(!tabs()->isSplit());
    QCOMPARE(tabs()->count(), 1);
    QCOMPARE(tabs()->current()->isNew(), true);
}

void TestTabAreas::everyDocumentLooksTheSameInBoth()
{
    const QString name = path("code.cpp");
    QFile file(name);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("int main()\n{\n    return 0;\n}\n");
    file.close();
    Document *document = m_window->fileCommands()->openPath(name);
    run(Command::CloneToOtherView);
    const auto looks = [this](unsigned int message, int value) {
        return area(0)->send(message, static_cast<Scintilla::uptr_t>(value)) == area(1)->send(message, static_cast<Scintilla::uptr_t>(value));
    };
    const auto isEqual = [&looks] {
        for (int style = 0; style < 40; ++style) {
            if (!looks(SCI_STYLEGETFORE, style) || !looks(SCI_STYLEGETBACK, style) || !looks(SCI_STYLEGETBOLD, style) || !looks(SCI_STYLEGETSIZE, style))
                return false;
        }
        for (int margin = 0; margin < 5; ++margin) {
            if (!looks(SCI_GETMARGINWIDTHN, margin))
                return false;
        }
        return looks(SCI_GETVIEWWS, 0) && looks(SCI_GETINDENTATIONGUIDES, 0);
    };
    QVERIFY(isEqual());
    document->setLanguage("python", true);
    QVERIFY(isEqual());
    run(Command::ShowSpaces);
    QVERIFY(area(0)->send(SCI_GETVIEWWS) != SCWS_INVISIBLE);
    QVERIFY(isEqual());
}

void TestTabAreas::theLine()
{
    open(2);
    run(Command::MoveToOtherView);
    auto *line = tabs()->findChild<AreaSplitter *>();
    QCOMPARE(line->orientation(), Qt::Horizontal);
    const auto width = [this](int which) { return area(which)->mapTo(tabs(), QPoint(0, 0)); };
    QVERIFY(width(0).x() < width(1).x());
    QVERIFY(std::abs(area(0)->width() - area(1)->width()) <= 1);
    QWidget *handle = line->handle(1);
    QTest::mousePress(handle, Qt::LeftButton, {}, QPoint(1, 100));
    const QPoint to(250 - handle->x(), 100);
    QMouseEvent move(QEvent::MouseMove, to, handle->mapToGlobal(to), Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(handle, &move);
    QTest::mouseRelease(handle, Qt::LeftButton, {}, QPoint(1, 100));
    QCoreApplication::processEvents();
    QVERIFY(area(0)->width() < area(1)->width() - 300);
    QVERIFY(std::abs(m_settings->value("tabs/areas-share").toDouble() - 0.25) < 0.02);
    // The menu of the line.
    const auto choose = [line](int item) {
        QContextMenuEvent event(QContextMenuEvent::Mouse, QPoint(1, 100), line->handle(1)->mapToGlobal(QPoint(1, 100)));
        QCoreApplication::sendEvent(line->handle(1), &event);
        auto *menu = line->findChild<QMenu *>("area-menu");
        QVERIFY(menu != nullptr);
        QCOMPARE(menu->actions().size(), 2);
        menu->actions().at(item)->trigger();
        menu->close();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QCoreApplication::processEvents();
    };
    choose(0);  // to the right: the first one above
    QCOMPARE(line->orientation(), Qt::Vertical);
    QVERIFY(width(0).y() < width(1).y());
    choose(0);
    QCOMPARE(line->orientation(), Qt::Horizontal);
    QVERIFY(width(0).x() > width(1).x());
    QVERIFY(area(0)->width() < area(1)->width() - 300);  // its part stays
    choose(1);
    QCOMPARE(line->orientation(), Qt::Vertical);
    start();
    line = tabs()->findChild<AreaSplitter *>();
    QCOMPARE(line->orientation(), Qt::Vertical);
    QVERIFY(width(0).y() < width(1).y());
    QVERIFY(area(0)->height() < area(1)->height() - 100);
    QTest::mouseDClick(line->handle(1), Qt::LeftButton, {}, QPoint(100, 1));
    QCoreApplication::processEvents();
    QVERIFY(std::abs(area(0)->height() - area(1)->height()) <= 1);
}

void TestTabAreas::dragging_data()
{
    QTest::addColumn<bool>("hasRows");
    QTest::addColumn<bool>("isLocked");
    QTest::newRow("row") << false << false;
    QTest::newRow("rows") << true << false;
    QTest::newRow("locked") << false << true;
}

void TestTabAreas::dragging()
{
    QFETCH(bool, hasRows);
    QFETCH(bool, isLocked);
    open(3);
    run(Command::MoveToOtherView);
    tabs()->useArea(0);
    TabSettings settings = tabs()->settings();
    settings.hasRows = hasRows;
    settings.isLocked = isLocked;
    tabs()->setSettings(settings);
    QCoreApplication::processEvents();
    DocumentTabBar *here = tabs()->tabBar();
    QWidget *from = hasRows ? tabs()->tabBoard()->viewport() : static_cast<QWidget *>(here);
    const QPoint start = hasRows ? tabs()->tabBoard()->tabRect(0).center() : here->tabRect(0).center();
    tabs()->useArea(1);
    QWidget *to = hasRows ? tabs()->tabBoard()->viewport() : static_cast<QWidget *>(tabs()->tabBar());
    const QPoint end = from->mapFromGlobal(to->mapToGlobal((hasRows ? tabs()->tabBoard()->tabRect(0) : tabs()->tabBar()->tabRect(0)).center()));
    QTest::mousePress(from, Qt::LeftButton, {}, start);
    for (const QPoint &place : {start + QPoint(20, 0), (start + end) / 2, end}) {
        QMouseEvent move(QEvent::MouseMove, place, from->mapToGlobal(place), Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(from, &move);
    }
    QCOMPARE(from->cursor().shape() == Qt::DragMoveCursor, !isLocked);
    QTest::mouseRelease(from, Qt::LeftButton, {}, end);
    QCoreApplication::processEvents();
    QCOMPARE(names(0), isLocked ? QString("Ab") : QString("B"));
    QCOMPARE(names(1), isLocked ? QString("C") : QString("Ac"));
    QVERIFY(from->cursor().shape() != Qt::DragMoveCursor);
}

void TestTabAreas::scrollingTogether()
{
    open(2);
    run(Command::MoveToOtherView);
    const auto first = [this](int which) { return static_cast<int>(area(which)->send(SCI_GETFIRSTVISIBLELINE)); };
    const auto scroll = [this](int which, int line) {
        area(which)->send(SCI_SETFIRSTVISIBLELINE, static_cast<Scintilla::uptr_t>(line));
        area(which)->grab();
        QCoreApplication::processEvents();
    };
    scroll(0, 10);
    scroll(1, 30);
    QCOMPARE(first(0), 10);
    run(Command::SynchronizeVertical);
    QVERIFY(action(Command::SynchronizeVertical)->isChecked());
    scroll(0, 25);
    QCOMPARE(first(1), 45);
    scroll(1, 60);
    QCOMPARE(first(0), 40);
    // At its start it waits for the other.
    scroll(0, 0);
    QCOMPARE(first(1), 20);
    scroll(1, 5);
    QCOMPARE(first(0), 0);
    scroll(1, 22);
    QCOMPARE(first(0), 2);
    run(Command::SynchronizeVertical);
    scroll(0, 50);
    QCOMPARE(first(1), 22);
    // Sideways, in columns.
    run(Command::SynchronizeHorizontal);
    const auto column = [this](int which) {
        return area(which)->send(SCI_TEXTWIDTH, STYLE_DEFAULT, reinterpret_cast<Scintilla::sptr_t>("0"));
    };
    area(0)->send(SCI_SETXOFFSET, static_cast<Scintilla::uptr_t>(column(0) * 6));
    area(0)->grab();
    QCoreApplication::processEvents();
    QCOMPARE(area(1)->send(SCI_GETXOFFSET), column(1) * 6);
    // Without a second area both are off.
    run(Command::MoveToOtherView);
    QVERIFY(!action(Command::SynchronizeHorizontal)->isChecked() && !action(Command::SynchronizeHorizontal)->isEnabled());
}

void TestTabAreas::zoomingTogether()
{
    open(2);
    run(Command::MoveToOtherView);
    run(Command::ZoomIn);
    QCOMPARE(area(0)->send(SCI_GETZOOM), Scintilla::sptr_t(0));
    run(Command::SynchronizeZoom);
    QCOMPARE(area(0)->send(SCI_GETZOOM), Scintilla::sptr_t(1));
    tabs()->useArea(0);
    run(Command::ZoomIn);
    QCOMPARE(area(1)->send(SCI_GETZOOM), Scintilla::sptr_t(2));
    run(Command::RestoreDefaultZoom);
    QCOMPARE(area(1)->send(SCI_GETZOOM), Scintilla::sptr_t(0));
}

void TestTabAreas::sameWordInTheOtherArea()
{
    open(2);
    run(Command::CloneToOtherView);
    auto *highlights = m_window->textHighlights();
    HighlightRules rules = highlights->rules();
    rules.showsSameWord = true;
    rules.sameWordIsWhole = true;
    highlights->setRules(rules);
    const auto marked = [this](int which, int indicator) {
        const auto number = static_cast<Scintilla::uptr_t>(indicator);
        return area(which)->send(SCI_INDICATORVALUEAT, number, 14) != 0 && area(which)->send(SCI_INDICGETSTYLE, number) != INDIC_HIDDEN;
    };
    area(1)->send(SCI_SETSEL, 0, 4);
    QTRY_VERIFY(marked(1, SameWord::indicator));
    // The marks are in the text both show: the other one hides them.
    QVERIFY(!marked(0, SameWord::indicator) && !marked(0, SameWord::otherIndicator));
    rules.sameWordIsInOther = true;
    highlights->setRules(rules);
    QTRY_VERIFY(marked(0, SameWord::otherIndicator));
    QVERIFY(marked(1, SameWord::indicator) && !marked(1, SameWord::otherIndicator));
    tabs()->useArea(0);
    area(0)->send(SCI_SETSEL, 0, 4);
    QTRY_VERIFY(marked(0, SameWord::indicator) && marked(1, SameWord::otherIndicator));
    QVERIFY(!marked(1, SameWord::indicator) && !marked(0, SameWord::otherIndicator));
}

void TestTabAreas::theModesShowOneArea()
{
    open(2);
    run(Command::MoveToOtherView);
    for (const Command mode : {Command::PostIt, Command::DistractionFree}) {
        run(mode);
        QVERIFY(!area(0)->isVisible() && area(1)->isVisible());
        run(Command::FocusOtherView);
        QVERIFY(area(0)->isVisible() && !area(1)->isVisible());
        QVERIFY(area(0)->hasFocus());
        run(Command::FocusOtherView);
        run(mode);
        QVERIFY(area(0)->isVisible() && area(1)->isVisible());
        QVERIFY(std::abs(area(0)->width() - area(1)->width()) <= 1);
    }
    run(Command::FullScreen);
    QVERIFY(area(0)->isVisible() && area(1)->isVisible());
    run(Command::FullScreen);
}

void TestTabAreas::theNextStart()
{
    open(4);
    run(Command::MoveToOtherView);         // d
    tabs()->setCurrent(named('b'));
    run(Command::CloneToOtherView);        // b in both
    area(1)->send(SCI_GOTOLINE, 100);
    area(0)->send(SCI_GOTOLINE, 7);
    tabs()->setCurrent(named('a'), 0);
    tabs()->setCurrent(named('b'), 1);
    type(area(1), "mine ");
    tabs()->useArea(0);
    QCOMPARE(names(0), QString("Abc"));
    QCOMPARE(names(1), QString("dB"));
    start();
    QVERIFY(m_questions.isEmpty());
    QCOMPARE(names(0), QString("Abc"));
    QCOMPARE(names(1), QString("dB"));
    QCOMPARE(tabs()->areaInUse(), 0);
    QVERIFY(tabs()->isCloned(named('b')) && named('b')->isUnsaved());
    QCOMPARE(tabs()->count(), 4);
    const auto lineOf = [](const ScintillaEditBase *text) { return static_cast<int>(text->send(SCI_LINEFROMPOSITION, static_cast<Scintilla::uptr_t>(text->send(SCI_GETCURRENTPOS)))); };
    QCOMPARE(lineOf(area(1)), 100);
    QCOMPARE(lineOf(tabs()->textAreaOf(named('b'), 0)), 7);
    QVERIFY(area(1)->send(SCI_GETFIRSTVISIBLELINE) > 50);
    QVERIFY(text(area(1)).contains("\nmine word"));
    tabs()->useArea(1);
    start();
    QCOMPARE(tabs()->areaInUse(), 1);
    QCOMPARE(tabs()->current(), named('b'));
    QCOMPARE(names(0), QString("Abc"));
}

void TestTabAreas::unsavedTextsAfterACrash()
{
    open(2);
    run(Command::CloneToOtherView);
    type(area(1), "mine ");
    run(Command::New);
    type(area(1), "only here");
    m_window->findChild<SessionStore *>()->storeIfChanged();
    start(true);
    QCOMPARE(names(0), QString("aB"));
    QCOMPARE(names(1), QString("bN"));
    QCOMPARE(text(area(1)), QByteArray("only here"));
    QVERIFY(text(area(0)).startsWith("mine "));
    QVERIFY(named('b')->isUnsaved());
}

void TestTabAreas::anOlderSessionOpens()
{
    open(3);
    run(Command::MoveToOtherView);
    QVERIFY(m_window->close());
    m_window.reset();
    QFile list(path("backup/session.json"));
    QVERIFY(list.open(QIODevice::ReadOnly));
    QJsonObject kept = QJsonDocument::fromJson(list.readAll()).object();
    list.close();
    for (const char *name : {"second", "inUse", "otherCurrent"}) {
        QVERIFY(kept.contains(QLatin1String(name)));
        kept.remove(QLatin1String(name));
    }
    QVERIFY(list.open(QIODevice::WriteOnly));
    list.write(QJsonDocument(kept).toJson());
    list.close();
    start();
    QVERIFY(!tabs()->isSplit());
    QCOMPARE(names(0), QString("abC"));
}

void TestTabAreas::savedFilesOnlyAfterTheAnswers()
{
    FileSettings files = m_window->fileCommands()->settings();
    files.restoresUnsaved = false;
    keepFileSettings(*m_settings, files);
    m_window->fileCommands()->setSettings(files);
    open(2);
    run(Command::CloneToOtherView);
    type(area(1), "mine ");
    run(Command::New);
    type(area(1), "thrown away");
    m_answer = Answer::No;
    QVERIFY(m_window->close());
    QCOMPARE(m_questions.size(), 2);  // the clone once
    start(true);
    QCOMPARE(names(0), QString("aB"));
    QCOMPARE(names(1), QString("B"));
    QVERIFY(text(area(0)).startsWith("word "));
}

void TestTabAreas::theSecondAreaWithoutTheFirst()
{
    open(2);
    tabs()->setCurrent(named('a'));
    run(Command::Close);
    run(Command::New);
    type(area(0), "x");
    tabs()->setCurrent(named('b'));
    run(Command::MoveToOtherView);
    QCOMPARE(names(1), QString("B"));
    tabs()->useArea(0);
    run(Command::Undo);
    run(Command::Close);
    QCOMPARE(names(0), QString("B"));
    QVERIFY(!tabs()->isSplit());
    start();
    QCOMPARE(names(0), QString("B"));
    QVERIFY(!tabs()->isSplit());
}

QTEST_MAIN(TestTabAreas)
#include "test_tab_areas.moc"
