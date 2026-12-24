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

#include "files_on_disk/shown_path.h"
#include "application_setup.h"
#include "document_list/document_list_panel.h"
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "documents/questions.h"
#include "main_window.h"
#include "settings/appearance.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/theme.h"
#include "chrono/look/window_colours.h"
#include "tabs/tab_commands.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QClipboard>
#include <QContextMenuEvent>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHeaderView>
#include <QMenu>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>

#include <memory>
#include <optional>

// --- Version ------------------------------------------------------------
// test_document_list.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Paths are shown as Windows writes them
// v1.1.153: A chosen row with a tab color shows as chosen
// v1.0.133: Uses the Chrono C++ library
// v0.2.85: Delete in the list
// v0.2.84: Initial release

using namespace chrono_text;

// View › Document List: the open files in a panel.
class TestDocumentList : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void itShowsTheOpenFiles();
    void itFollowsTheTabs();
    void aChosenRowWithAColorShowsAsChosen();
    void clickAndEnterOpen();
    void middleClickCloses();
    void theHeadSorts();
    void theHeadMenu();
    void severalAreClosedTogether();
    void severalAreSavedAndCopied();
    void severalMoveTogether();
    void closingAllButTheChosen();
    void theMenuOfOneRow();
    void twoAreas();
    void theLastRowIsInView();
    void itsWidthsAreKept();

private:
    DocumentTabs *tabs() const { return m_window->documentTabs(); }
    ScintillaEditBase *area() const { return m_window->textArea(); }
    void start();
    void run(Command command) const
    {
        m_window->actionFor(command)->trigger();
        QCoreApplication::processEvents();
    }
    Document *open(const QString &name, const QByteArray &text) const;
    DocumentList *list() const { return m_window->documentListPanel()->list(); }
    QTreeWidgetItem *row(const QString &name) const;
    // "name|extension", one per row; "-" is the line; * is chosen.
    QString rows() const;
    void click(const QString &name, Qt::KeyboardModifiers modifiers = {}, Qt::MouseButton button = Qt::LeftButton) const;
    QMenu *menuOn(const QString &name) const;
    static QAction *item(const QMenu *menu, const QString &text);
    void choose(const QString &name, const QString &text) const;

    QStringList m_questions;
    std::optional<Answer> m_answer;

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
};

void TestDocumentList::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    start();
}

void TestDocumentList::cleanup()
{
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_folder.reset();
    setProgramScale(100);
}

void TestDocumentList::start()
{
    if (m_window)
        QVERIFY(m_window->close());
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.ini"), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), m_folder->filePath("backup"));
    m_questions.clear();
    m_answer.reset();
    m_window->fileCommands()->setAsker([this](QWidget *, const Question &question) {
        m_questions << question.text;
        return m_answer.value_or(question.answers.front());
    });
    m_window->resize(1000, 600);
    m_window->show();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
    run(Command::DocumentList);
    QCoreApplication::processEvents();
}

Document *TestDocumentList::open(const QString &name, const QByteArray &text) const
{
    QDir(m_folder->path()).mkpath(QFileInfo(m_folder->filePath(name)).path());
    QFile file(m_folder->filePath(name));
    if (!file.open(QIODevice::WriteOnly))
        qFatal("%s", qPrintable(name));
    file.write(text);
    file.close();
    Document *document = m_window->fileCommands()->openPath(QFileInfo(file).absoluteFilePath());
    QCoreApplication::processEvents();
    return document;
}

QTreeWidgetItem *TestDocumentList::row(const QString &name) const
{
    QCoreApplication::processEvents();
    for (int index = 0; index < list()->topLevelItemCount(); ++index) {
        if (list()->topLevelItem(index)->text(0) == name)
            return list()->topLevelItem(index);
    }
    qFatal("%s", qPrintable(name));
}

QString TestDocumentList::rows() const
{
    QCoreApplication::processEvents();
    QStringList all;
    for (int index = 0; index < list()->topLevelItemCount(); ++index) {
        const QTreeWidgetItem *each = list()->topLevelItem(index);
        all << (list()->tabOf(each).first == nullptr ? QString("-") : each->text(0) + (each->isSelected() ? "*" : ""));
    }
    return all.join(' ');
}

void TestDocumentList::click(const QString &name, Qt::KeyboardModifiers modifiers, Qt::MouseButton button) const
{
    QTest::mouseClick(list()->viewport(), button, modifiers, list()->visualItemRect(row(name)).center());
    QCoreApplication::processEvents();
}

QMenu *TestDocumentList::menuOn(const QString &name) const
{
    const QPoint place = list()->visualItemRect(row(name)).center();
    QTest::mousePress(list()->viewport(), Qt::RightButton, {}, place);
    QTest::mouseRelease(list()->viewport(), Qt::RightButton, {}, place);
    QContextMenuEvent event(QContextMenuEvent::Mouse, place, list()->viewport()->mapToGlobal(place));
    QCoreApplication::sendEvent(list()->viewport(), &event);
    return m_window->findChild<QMenu *>("tab-menu");
}

QAction *TestDocumentList::item(const QMenu *menu, const QString &text)
{
    for (QAction *action : menu->actions()) {
        if (action->text().remove('&') == text)
            return action;
        if (action->menu() != nullptr) {
            if (QAction *found = item(action->menu(), text))
                return found;
        }
    }
    return nullptr;
}

void TestDocumentList::choose(const QString &name, const QString &text) const
{
    QMenu *menu = menuOn(name);
    QVERIFY(menu != nullptr);
    QAction *action = item(menu, text);
    QVERIFY2(action != nullptr && action->isEnabled(), qPrintable(text));
    action->trigger();
    menu->close();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QCoreApplication::processEvents();
}

void TestDocumentList::itShowsTheOpenFiles()
{
    QVERIFY(m_window->actionFor(Command::DocumentList)->isChecked());
    QCOMPARE(m_window->dockWidgetArea(m_window->documentListPanel()), Qt::LeftDockWidgetArea);
    QCOMPARE(rows(), QString("new 1*"));
    QCOMPARE(row("new 1")->text(1) + row("new 1")->text(2), QString());
    open("one/notes.final.txt", "a");
    open(".hidden", "b");
    QCOMPARE(rows(), QString("notes.final .hidden*"));
    QCOMPARE(row("notes.final")->text(1), QString("txt"));
    QCOMPARE(row("notes.final")->text(2), shownPath(QFileInfo(m_folder->filePath("one")).absoluteFilePath()));
    QCOMPARE(row(".hidden")->text(1), QString());
    for (int column = 0; column < 3; ++column)
        QCOMPARE(row("notes.final")->toolTip(column), shownPath(QFileInfo(m_folder->filePath("one/notes.final.txt")).absoluteFilePath()));
    run(Command::DocumentList);
    QVERIFY(!m_window->documentListPanel()->isVisible());
    QVERIFY(area()->hasFocus());
}

void TestDocumentList::itFollowsTheTabs()
{
    open("a.txt", "a");
    Document *second = open("b.txt", "b");
    open("c.txt", "c");
    const auto image = [this] { return row("b")->icon(0).pixmap(16).toImage(); };
    const QImage before = image();
    second->textArea()->send(SCI_ADDTEXT, 1, reinterpret_cast<Scintilla::sptr_t>("x"));
    QVERIFY(image() != before);
    second->setTabColor(2);
    QCOMPARE(row("b")->background(0).color(), m_window->tabCommands()->colors()[1]);
    QCOMPARE(row("b")->background(2).color(), m_window->tabCommands()->colors()[1]);
    tabs()->setCurrent(second);
    QCOMPARE(rows(), QString("a b* c"));
    run(Command::MoveTabToEnd);
    QCOMPARE(rows(), QString("a c b*"));
    // Hidden, it does nothing; shown again, it is as it should be.
    run(Command::DocumentList);
    tabs()->remove(second);
    run(Command::DocumentList);
    QCOMPARE(rows(), QString("a c*"));
}

void TestDocumentList::aChosenRowWithAColorShowsAsChosen()
{
    Document *first = open("a.txt", "a");
    Document *second = open("b.txt", "b");
    second->setTabColor(2);
    const auto shown = [this](const QString &name) {
        const QRect place = list()->visualItemRect(row(name));
        return list()->viewport()->grab().toImage().pixelColor(place.right() - 3, place.center().y());
    };
    tabs()->setCurrent(second);
    area()->setFocus();
    QCoreApplication::processEvents();
    QCOMPARE(shown("b"), coloursOf(list()).colour(ColourRole::SelectedFill));
    tabs()->setCurrent(first);
    QCoreApplication::processEvents();
    QCOMPARE(shown("b"), m_window->tabCommands()->colors()[1]);
}

void TestDocumentList::clickAndEnterOpen()
{
    open("a.txt", "a");
    open("b.txt", "b");
    open("c.txt", "c");
    click("a");
    QCOMPARE(tabs()->current()->displayName(), QString("a.txt"));
    QCOMPARE(rows(), QString("a* b c"));
    QVERIFY(area()->hasFocus());
    list()->setFocus();
    QTest::keyClick(list(), Qt::Key_Down);
    QCOMPARE(tabs()->current()->displayName(), QString("a.txt"));
    QTest::keyClick(list(), Qt::Key_Return);
    QCOMPARE(tabs()->current()->displayName(), QString("b.txt"));
    QVERIFY(area()->hasFocus());
    // A choice of several opens nothing.
    click("c", Qt::ControlModifier);
    QCOMPARE(tabs()->current()->displayName(), QString("b.txt"));
    QCOMPARE(rows(), QString("a b* c*"));
    tabs()->current()->textArea()->send(SCI_ADDTEXT, 1, reinterpret_cast<Scintilla::sptr_t>("x"));
    QCOMPARE(rows(), QString("a b* c*"));  // a change of state leaves it
    list()->setFocus();
    const QByteArray text = tabs()->current()->bytes();
    QTest::keyClick(list(), Qt::Key_Delete);
    QCOMPARE(tabs()->current()->bytes(), text);  // Delete of the Edit menu is for the text
    QTest::keyClick(list(), Qt::Key_Escape);
    QVERIFY(area()->hasFocus());
    // The empty room.
    const QPoint below(20, list()->viewport()->height() - 5);
    QTest::mouseClick(list()->viewport(), Qt::LeftButton, {}, below);
    QTest::mouseDClick(list()->viewport(), Qt::LeftButton, {}, below);
    QCOMPARE(rows(), QString("a b c new 1*"));
    QCOMPARE(tabs()->count(), 4);
}

void TestDocumentList::middleClickCloses()
{
    open("a.txt", "a");
    open("b.txt", "b");
    open("c.txt", "c");
    click("a", {}, Qt::MiddleButton);
    QCOMPARE(rows(), QString("b c*"));
    tabs()->current()->textArea()->send(SCI_ADDTEXT, 1, reinterpret_cast<Scintilla::sptr_t>("x"));
    m_answer = Answer::Cancel;
    click("c", {}, Qt::MiddleButton);
    QCOMPARE(m_questions.size(), 1);
    QCOMPARE(rows(), QString("b c*"));
    m_answer = Answer::No;
    click("c", {}, Qt::MiddleButton);
    QCOMPARE(rows(), QString("b*"));
    click("b", {}, Qt::MiddleButton);
    QCOMPARE(rows(), QString("new 1*"));
    click("new 1", {}, Qt::MiddleButton);
    QCOMPARE(rows(), QString("new 1*"));
}

void TestDocumentList::theHeadSorts()
{
    open("z/b.txt", "");
    open("y/a10.log", "");
    open("x/a2.txt", "");
    const auto press = [this](int column) {
        QHeaderView *head = list()->header();
        QTest::mouseClick(head->viewport(), Qt::LeftButton, {}, QPoint(head->sectionViewportPosition(column) + 10, 5));
    };
    press(0);
    QCOMPARE(rows(), QString("a2* a10 b"));
    QVERIFY(list()->header()->isSortIndicatorShown());
    press(0);
    QCOMPARE(rows(), QString("b a10 a2*"));
    press(0);
    QCOMPARE(rows(), QString("b a10 a2*"));
    QVERIFY(!list()->header()->isSortIndicatorShown());
    press(1);
    QCOMPARE(rows(), QString("a10 b a2*"));
    press(2);
    QCOMPARE(rows(), QString("a2* a10 b"));
    QCOMPARE(tabs()->documents()[0]->displayName(), QString("b.txt"));  // the tabs stay
}

void TestDocumentList::theHeadMenu()
{
    open("a.txt", "");
    open("b.txt", "");
    run(Command::MoveToOtherView);
    QCOMPARE(rows(), QString("a - b*"));
    const auto tick = [this](int which) {
        QMenu *menu = list()->showHeadMenu(list()->mapToGlobal(QPoint(5, 5)));
        QVERIFY(menu->actions()[which]->isChecked());
        menu->actions()[which]->trigger();
        menu->close();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    };
    tick(0);
    QVERIFY(list()->isColumnHidden(1));
    QCOMPARE(rows(), QString("a.txt - b.txt*"));
    tick(1);
    QVERIFY(list()->isColumnHidden(2));
    tick(3);
    QCOMPARE(rows(), QString("a.txt b.txt*"));
    // A clone has one row, with the menu of a tab; chosen with others it is closed in both areas.
    tabs()->setCurrent(tabs()->documents()[0]);
    run(Command::CloneToOtherView);
    QCOMPARE(rows(), QString("a.txt* b.txt"));
    QMenu *menu = menuOn("a.txt");
    QVERIFY(item(menu, "Close All to the Right")->isEnabled() && !item(menu, "Clone to Other View")->isEnabled());
    menu->close();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    open("c.txt", "");
    click("a.txt");
    click("c.txt", Qt::ControlModifier);
    choose("c.txt", "Close");
    QCOMPARE(rows(), QString("b.txt*"));
    open("a.txt", "");
    tabs()->move(tabs()->current(), 0);
    tabs()->setCurrent(tabs()->documents()[1]);
    QCOMPARE(rows(), QString("a.txt b.txt*"));
    start();
    QCOMPARE(rows(), QString("a.txt b.txt*"));
    QVERIFY(list()->isColumnHidden(1) && list()->isColumnHidden(2));
}

void TestDocumentList::severalAreClosedTogether()
{
    for (const char *name : {"a.txt", "b.txt", "c.txt", "d.txt"})
        open(name, "text")->textArea()->send(SCI_ADDTEXT, 1, reinterpret_cast<Scintilla::sptr_t>("x"));
    click("a");
    click("c", Qt::ShiftModifier);
    QCOMPARE(rows(), QString("a* b* c* d"));
    m_answer = Answer::NoToAll;
    choose("b", "Close");
    QCOMPARE(m_questions.size(), 1);
    QCOMPARE(rows(), QString("d*"));
}

void TestDocumentList::severalAreSavedAndCopied()
{
    for (const char *name : {"a.txt", "b.txt", "c.txt"})
        open(name, "text")->textArea()->send(SCI_ADDTEXT, 1, reinterpret_cast<Scintilla::sptr_t>("x"));
    click("a");
    click("c", Qt::ControlModifier);
    choose("c", "Save");
    QCOMPARE(rows(), QString("a* b c*"));  // they stay chosen
    const std::vector<Document *> all = tabs()->documents();
    QVERIFY(!all[0]->isUnsaved() && all[1]->isUnsaved() && !all[2]->isUnsaved());
    QCOMPARE(tabs()->current(), all[0]);
    choose("a", "Copy Name");
    QCOMPARE(QGuiApplication::clipboard()->text(), QString("a.txt\nc.txt"));
    choose("a", "Copy Full Path");
    QCOMPARE(QGuiApplication::clipboard()->text(), shownPath(all[0]->path()) + "\n" + shownPath(all[2]->path()));
    choose("a", "Copy Folder");
    QCOMPARE(QGuiApplication::clipboard()->text(), shownPath(QFileInfo(all[0]->path()).absolutePath()));
    choose("a", "Pin");
    choose("a", "Read-Only");
    choose("a", "Apply Color 3");
    for (const int index : {0, 2}) {
        const Document *document = all[static_cast<std::size_t>(index)];
        QVERIFY(document->isPinned() && document->isReadOnly() && document->tabColor() == 3);
    }
    QVERIFY(!all[1]->isPinned() && !all[1]->isReadOnly() && all[1]->tabColor() == 0);
    QMenu *menu = menuOn("a");
    QVERIFY(item(menu, "Unpin") != nullptr && item(menu, "Read-Only")->isChecked());
    QVERIFY(!item(menu, "Close All to the Left")->isEnabled());
    menu->close();
}

void TestDocumentList::severalMoveTogether()
{
    for (const char *name : {"a.txt", "b.txt", "c.txt", "d.txt"})
        open(name, "text");
    click("a");
    click("c", Qt::ControlModifier);
    choose("a", "Move to End");
    QCOMPARE(rows(), QString("b d a* c*"));
    choose("a", "Move to Start");
    QCOMPARE(rows(), QString("a* c* b d"));
    choose("a", "Move to Other View");
    QCOMPARE(rows().remove('*'), QString("b d - a c"));
    QCOMPARE(tabs()->count(), 4);
}

void TestDocumentList::closingAllButTheChosen()
{
    for (const char *name : {"a.txt", "b.txt", "c.txt", "d.txt"})
        open(name, "text");
    click("a");
    click("c", Qt::ControlModifier);
    choose("a", "Close All but This");
    QCOMPARE(rows().remove('*'), QString("a c"));
}

void TestDocumentList::theMenuOfOneRow()
{
    open("a.txt", "a");
    open("b.txt", "b");
    open("c.txt", "c");
    QMenu *menu = menuOn("b");
    QVERIFY(menu != nullptr);
    QCOMPARE(tabs()->current()->displayName(), QString("b.txt"));
    QVERIFY(item(menu, "Close All to the Left")->isEnabled());
    item(menu, "Close")->trigger();
    menu->close();
    QCOMPARE(rows(), QString("a c*"));
}

void TestDocumentList::twoAreas()
{
    open("a.txt", "a");
    open("b.txt", "b");
    run(Command::CloneToOtherView);
    QCOMPARE(rows(), QString("a b - b*"));
    tabs()->useArea(0);
    QCOMPARE(rows(), QString("a b* - b"));
    // The second row of b, in its own area.
    const QTreeWidgetItem *second = list()->topLevelItem(3);
    QTest::mouseClick(list()->viewport(), Qt::LeftButton, {}, list()->visualItemRect(second).center());
    QCoreApplication::processEvents();
    QCOMPARE(tabs()->areaInUse(), 1);
    QCOMPARE(rows(), QString("a b - b*"));
    second = list()->topLevelItem(3);
    QTest::mouseClick(list()->viewport(), Qt::MiddleButton, {}, list()->visualItemRect(second).center());
    QCOMPARE(rows(), QString("a b*"));
    QVERIFY(m_questions.isEmpty());
}

void TestDocumentList::theLastRowIsInView()
{
    for (int number = 0; number < 60; ++number)
        tabs()->append(tabs()->createDocument());
    const std::vector<Document *> all = tabs()->documents();
    for (const std::size_t index : {std::size_t(60), std::size_t(0), std::size_t(40)}) {
        tabs()->setCurrent(all[index]);
        QCoreApplication::processEvents();
        QVERIFY(list()->viewport()->rect().contains(list()->visualItemRect(list()->topLevelItem(static_cast<int>(index))).center()));
    }
}

void TestDocumentList::itsWidthsAreKept()
{
    open("a.txt", "a");
    list()->header()->resizeSection(0, 77);
    list()->header()->resizeSection(1, 61);
    start();
    QCOMPARE(list()->columnWidth(0), 77);
    QCOMPARE(list()->columnWidth(1), 61);
    setProgramScale(200);
    QCoreApplication::processEvents();
    QCOMPARE(list()->columnWidth(0), 154);
}

QTEST_MAIN(TestDocumentList)
#include "test_document_list.moc"
