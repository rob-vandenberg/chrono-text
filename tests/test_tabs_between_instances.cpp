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

#include "chrono/dialog/c_dialog_window.h"
#include "chrono/drag_and_drop/drop_answer.h"
#include "view/summary_window.h"
#include "application_setup.h"
#include "documents/document.h"
#include "documents/document_tab_bar.h"
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "documents/questions.h"
#include "main_window.h"
#include "menu_table.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "settings/settings_folder.h"
#include "tabs/instance_tabs.h"
#include "tabs/tab_menu.h"
#include "chrono/look/window_place.h"

#include <ScintillaEditBase.h>

#include <QAction>
#include <QApplication>
#include <QDrag>
#include <QDropEvent>
#include <QDir>
#include <QFile>
#include <QMenu>
#include <QMimeData>
#include <QMouseEvent>
#include <QPointer>
#include <QSettings>
#include <QTemporaryDir>
#include <QTimer>
#include <QWindow>
#include <QtTest>

#include <cstring>
#include <deque>
#include <memory>

// --- Version ------------------------------------------------------------
// test_tabs_between_instances.cpp 1.2.160

// --- Version history ----------------------------------------------------
// v1.2.160: Files with clear names and places
// v1.2.156: One refusal of a drop, and the word of the other window
// v1.0.133: Uses the Chrono C++ library
// v0.3.128: Unsaved and new tabs go too
// v0.3.127: Initial release


using namespace chrono_text;

// Tabs that go to another instance: View › Move/Clone Current Document › Move to New Instance and Open in New Instance, the same
// in the tab menu, a tab dragged out of the window, and a tab let go on this window from another instance. No instance is
// started: the tests put their own starter and drag in place.
class TestTabsBetweenInstances : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void bothCommandsAreInTheViewMenuAndTheTabMenu();
    void theyAreUsableForANewOrChangedFileToo();
    void openInNewInstanceKeepsTheTab();
    void moveToNewInstanceTakesTheTabAway();
    void movingTheLastTabClosesTheWindow();
    void aStartThatFailsIsToldAndTheTabStays();
    void aTabDraggedWhereNoWindowIsStartsANewInstance();
    void withCtrlTheDraggedTabStaysToo();
    void aTabTakenByAnotherWindowLeavesOrStays();
    void aTabIsRefusedWhileADialogIsOpenThere();
    void theOtherWindowsOfTheProgramRefuseATab();
    void whatQtProposesIsNoCopy();
    void aTabOnAnotherProgramGoesToANewWindow();
    void anEscapedDragChangesNothing();
    void aNewTabIsDraggedOutToo();
    void aTabFromAnotherInstanceOpensHere();
    void thePlaceOfTheNewWindowIsAnOption();
    void theNewWindowOpensWhereTheTabWasLetGo();
    void anUnsavedTabGoesToANewInstanceWithItsText();
    void aNewTabTakesTheNextFreeNumberThere();
    void withCtrlBothWindowsHoldTheUnsavedText();
    void anUnsavedTabDroppedOnAnotherWindowMovesThere();
    void itTakesThePlaceOfItsFileUnchangedThere();
    void itIsRefusedWhereItsFileHasChangesOfItsOwn();
    void aMoveThatFailsKeepsTheTabAndItsText();
    void theOtherWindowReadsTheTabAfterTheDragHasReturned();
    void aCopyThatCantBeReadIsRefusedFromTheStart();

private:
    std::unique_ptr<MainWindow> startWindow();
    QString path(const QString &name) const { return m_folder->filePath(name); }
    Document *open(MainWindow &window, const QString &name);
    QStringList names(const MainWindow &window) const;
    QString copies() const { return path(QStringLiteral("home/.local/share/chrono-text/backup")); }
    // The lists of tabs on their way to another instance.
    QStringList moving() const { return QDir(copies() + QStringLiteral("/moving")).entryList(QDir::Files); }
    static void type(MainWindow &window, Document *document, const char *text);
    static QByteArray textOf(MainWindow &window, Document *document);
    // The list of the last new instance that was started.
    QString movedList() const;
    // The window's drag is let go on `target`, which gets the drop as Qt would bring it.
    // The test platform proposes Copy whenever the drag offers it: a move offers only Move here, where a real drag offers both.
    void dropOn(MainWindow &window, MainWindow &target, Qt::DropActions possible = Qt::MoveAction, Qt::KeyboardModifiers held = Qt::NoModifier);
    // The window's drag ends as `end` says, without a drag.
    void dragEndsWith(MainWindow &window, const InstanceTabs::DragEnd &end);

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::vector<QStringList> m_started;
    bool m_canStart = true;
    int m_drags = 0;
    Qt::DropAction m_reported = Qt::IgnoreAction;  // what the last drop on a window gave
    std::deque<Answer> m_answers;
    std::vector<Question> m_asked;
};

void TestTabsBetweenInstances::initTestCase()
{
    setUpApplication();
    QApplication::setQuitOnLastWindowClosed(false);
}

void TestTabsBetweenInstances::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    // A made-up home: nothing of the user's own settings is read or written.
    qputenv("HOME", path("home").toUtf8());
    qputenv("XDG_CONFIG_HOME", path("home/.config").toUtf8());
    qputenv("XDG_DATA_HOME", path("home/.local/share").toUtf8());
    m_settings = std::make_unique<QSettings>(path("settings.conf"), QSettings::IniFormat);
    m_started.clear();
    m_canStart = true;
    m_drags = 0;
    m_answers.clear();
    m_asked.clear();
}

void TestTabsBetweenInstances::cleanup()
{
    QVERIFY2(m_answers.empty(), "a question that was expected did not come");
    m_settings.reset();
    settings_folder::end();
    setProgramScale(100);
    m_folder.reset();
}

std::unique_ptr<MainWindow> TestTabsBetweenInstances::startWindow()
{
    auto window = std::make_unique<MainWindow>(m_settings.get(), QString());
    window->showBackupFolder(copies());  // a later window: it keeps no tabs, but has the folder of the copies
    window->fileCommands()->setAsker([this](QWidget *, const Question &question) {
        m_asked.push_back(question);
        if (m_answers.empty()) {
            qWarning() << "not expected:" << question.title << question.text;
            return question.answers.back();
        }
        const Answer answer = m_answers.front();
        m_answers.pop_front();
        return answer;
    });
    window->instanceTabs()->setStarter([this](const QStringList &arguments) {
        m_started.push_back(arguments);
        return m_canStart;
    });
    window->instanceTabs()->setDragger([this](QDrag *) {
        ++m_drags;
        return InstanceTabs::DragEnd{.action = Qt::IgnoreAction, .isCancelled = true, .isCtrlHeld = false, .place = {}};
    });
    window->resize(900, 600);
    window->show();
    return window;
}

Document *TestTabsBetweenInstances::open(MainWindow &window, const QString &name)
{
    QFile file(path(name));
    if (!file.open(QIODevice::WriteOnly))
        return nullptr;
    file.write("text of " + name.toUtf8());
    file.close();
    window.fileCommands()->openPaths({path(name)});
    return window.documentTabs()->current();
}

QStringList TestTabsBetweenInstances::names(const MainWindow &window) const
{
    QStringList names;
    for (const Document *document : window.documentTabs()->documents())
        names << document->displayName();
    return names;
}

void TestTabsBetweenInstances::dragEndsWith(MainWindow &window, const InstanceTabs::DragEnd &end)
{
    window.instanceTabs()->setDragger([this, end](QDrag *drag) {
        ++m_drags;
        // What the drag carries: the full path of the file, or the list of its copy.
        if (drag->mimeData()->data(InstanceTabs::mimeType()).isEmpty() && drag->mimeData()->data(InstanceTabs::movedMimeType()).isEmpty())
            qWarning() << "the drag carries no file";
        return end;
    });
}

void TestTabsBetweenInstances::bothCommandsAreInTheViewMenuAndTheTabMenu()
{
    const std::unique_ptr<MainWindow> window = startWindow();
    open(*window, QStringLiteral("a.txt"));
    // The View menu: after Clone to Other View.
    QAction *clone = window->actionFor(Command::CloneToOtherView);
    QAction *move = window->actionFor(Command::MoveToNewInstance);
    QAction *openThere = window->actionFor(Command::OpenInNewInstance);
    QVERIFY(clone != nullptr && move != nullptr && openThere != nullptr);
    QCOMPARE(move->text(), QStringLiteral("Mo&ve to New Instance"));
    QCOMPARE(openThere->text(), QStringLiteral("&Open in New Instance"));
    QMenu *viewMove = nullptr;
    for (QMenu *menu : window->findChildren<QMenu *>()) {
        if (menu->actions().contains(clone))
            viewMove = menu;
    }
    QVERIFY(viewMove != nullptr);
    const QList<QAction *> viewItems = viewMove->actions();
    const qsizetype at = viewItems.indexOf(clone);
    QVERIFY(at + 2 < viewItems.size());
    QCOMPARE(viewItems[at + 1], move);
    QCOMPARE(viewItems[at + 2], openThere);
    // The tab menu: in Move Document, after Clone to Other View.
    std::map<Command, QAction *> actions;
    for (const Command command : {Command::CloneToOtherView, Command::MoveToNewInstance, Command::OpenInNewInstance})
        actions[command] = window->actionFor(command);
    QPointer<QMenu> menu = openTabMenu({.window = window.get(), .document = window->documentTabs()->current(), .actions = actions, .place = {100, 100}, .several = std::nullopt});
    QMenu *moveDocument = nullptr;
    for (QAction *item : menu->actions()) {
        if (item->menu() != nullptr && item->text().remove(QLatin1Char('&')) == QStringLiteral("Move Document"))
            moveDocument = item->menu();
    }
    QVERIFY(moveDocument != nullptr);
    QStringList texts;
    for (QAction *item : moveDocument->actions())
        texts << item->text();
    const qsizetype cloneAt = texts.indexOf(QStringLiteral("&Clone to Other View"));
    QVERIFY(cloneAt >= 0 && cloneAt + 2 < texts.size());
    QCOMPARE(texts[cloneAt + 1], QStringLiteral("Move to New &Instance"));
    QCOMPARE(texts[cloneAt + 2], QStringLiteral("&Open in New Instance"));
    QVERIFY(moveDocument->actions()[cloneAt + 1]->isEnabled());
    menu->close();
}

void TestTabsBetweenInstances::theyAreUsableForANewOrChangedFileToo()
{
    const std::unique_ptr<MainWindow> window = startWindow();
    QAction *move = window->actionFor(Command::MoveToNewInstance);
    QAction *openThere = window->actionFor(Command::OpenInNewInstance);
    // A new file, never saved.
    QVERIFY(window->documentTabs()->current()->isNew());
    QVERIFY(move->isEnabled());
    QVERIFY(openThere->isEnabled());
    Document *document = open(*window, QStringLiteral("a.txt"));
    type(*window, document, "x");
    QVERIFY(document->isUnsaved());
    QVERIFY(move->isEnabled());
    QVERIFY(openThere->isEnabled());
}

void TestTabsBetweenInstances::openInNewInstanceKeepsTheTab()
{
    const std::unique_ptr<MainWindow> window = startWindow();
    open(*window, QStringLiteral("a.txt"));
    open(*window, QStringLiteral("b.txt"));
    window->actionFor(Command::OpenInNewInstance)->trigger();
    QCOMPARE(m_started.size(), size_t(1));
    QCOMPARE(m_started[0], (QStringList{QStringLiteral("-multiInst"), path("b.txt")}));
    QCoreApplication::processEvents();
    QCOMPARE(names(*window), (QStringList{QStringLiteral("a.txt"), QStringLiteral("b.txt")}));
    QVERIFY(window->isVisible());
}

void TestTabsBetweenInstances::moveToNewInstanceTakesTheTabAway()
{
    const std::unique_ptr<MainWindow> window = startWindow();
    open(*window, QStringLiteral("a.txt"));
    open(*window, QStringLiteral("b.txt"));
    window->actionFor(Command::MoveToNewInstance)->trigger();
    QCOMPARE(m_started.size(), size_t(1));
    QCOMPARE(m_started[0], (QStringList{QStringLiteral("-multiInst"), path("b.txt")}));
    QCoreApplication::processEvents();
    QCOMPARE(names(*window), QStringList{QStringLiteral("a.txt")});
    QVERIFY(window->isVisible());
}

void TestTabsBetweenInstances::movingTheLastTabClosesTheWindow()
{
    const std::unique_ptr<MainWindow> window = startWindow();
    open(*window, QStringLiteral("a.txt"));
    QCOMPARE(names(*window), QStringList{QStringLiteral("a.txt")});
    window->actionFor(Command::MoveToNewInstance)->trigger();
    QCOMPARE(m_started.size(), size_t(1));
    QTRY_VERIFY(!window->isVisible());
}

void TestTabsBetweenInstances::aStartThatFailsIsToldAndTheTabStays()
{
    const std::unique_ptr<MainWindow> window = startWindow();
    open(*window, QStringLiteral("a.txt"));
    open(*window, QStringLiteral("b.txt"));
    m_canStart = false;
    m_answers = {Answer::Ok};
    window->actionFor(Command::MoveToNewInstance)->trigger();
    QCOMPARE(m_asked.size(), size_t(1));
    QCOMPARE(m_asked[0].text, QStringLiteral("A new instance of Chrono Text can't be started."));
    QCoreApplication::processEvents();
    QCOMPARE(names(*window), (QStringList{QStringLiteral("a.txt"), QStringLiteral("b.txt")}));
}

void TestTabsBetweenInstances::aTabDraggedWhereNoWindowIsStartsANewInstance()
{
    const std::unique_ptr<MainWindow> window = startWindow();
    open(*window, QStringLiteral("a.txt"));
    Document *dragged = open(*window, QStringLiteral("b.txt"));
    dragEndsWith(*window, {.action = Qt::IgnoreAction, .isCancelled = false, .isCtrlHeld = false, .place = {1500, 700}});
    emit window->documentTabs()->draggedOut(dragged, 0);
    QCOMPARE(m_drags, 1);
    QCoreApplication::processEvents();
    QCOMPARE(m_started.size(), size_t(1));
    // The place of the new window is given only on X11; these tests run without one.
    QCOMPARE(m_started[0], (QStringList{QStringLiteral("-multiInst"), path("b.txt")}));
    QCOMPARE(names(*window), QStringList{QStringLiteral("a.txt")});
}

void TestTabsBetweenInstances::withCtrlTheDraggedTabStaysToo()
{
    const std::unique_ptr<MainWindow> window = startWindow();
    open(*window, QStringLiteral("a.txt"));
    Document *dragged = open(*window, QStringLiteral("b.txt"));
    dragEndsWith(*window, {.action = Qt::IgnoreAction, .isCancelled = false, .isCtrlHeld = true, .place = {1500, 700}});
    emit window->documentTabs()->draggedOut(dragged, 0);
    QCoreApplication::processEvents();
    QCOMPARE(m_started.size(), size_t(1));
    QCOMPARE(names(*window), (QStringList{QStringLiteral("a.txt"), QStringLiteral("b.txt")}));
}

void TestTabsBetweenInstances::aTabTakenByAnotherWindowLeavesOrStays()
{
    const std::unique_ptr<MainWindow> window = startWindow();
    open(*window, QStringLiteral("a.txt"));
    Document *dragged = open(*window, QStringLiteral("b.txt"));
    const std::unique_ptr<MainWindow> there = startWindow();
    open(*there, QStringLiteral("c.txt"));
    // Copied there, with Ctrl: it stays here too.
    dropOn(*window, *there, Qt::MoveAction | Qt::CopyAction, Qt::ControlModifier);
    emit window->documentTabs()->draggedOut(dragged, 0);
    QTRY_COMPARE(names(*there), (QStringList{QStringLiteral("c.txt"), QStringLiteral("b.txt")}));
    QCoreApplication::processEvents();
    QCOMPARE(names(*window), (QStringList{QStringLiteral("a.txt"), QStringLiteral("b.txt")}));
    // Moved there: it leaves. No instance is started for either.
    dropOn(*window, *there);
    emit window->documentTabs()->draggedOut(dragged, 0);
    QTRY_COMPARE(names(*window), QStringList{QStringLiteral("a.txt")});
    QVERIFY(m_started.empty());
    QVERIFY(window->isVisible());
}

void TestTabsBetweenInstances::aTabIsRefusedWhileADialogIsOpenThere()
{
    const std::unique_ptr<MainWindow> window = startWindow();
    open(*window, QStringLiteral("a.txt"));
    Document *saved = open(*window, QStringLiteral("b.txt"));
    const std::unique_ptr<MainWindow> there = startWindow();
    open(*there, QStringLiteral("c.txt"));
    SummaryWindow box(QStringLiteral("Lines: 1"), there.get());
    box.setAttribute(Qt::WA_DeleteOnClose, false);
    box.show();
    const QStringList both{QStringLiteral("a.txt"), QStringLiteral("b.txt")};
    // A saved file, and then one with changes, which goes with a copy.
    for (const bool isChanged : {false, true}) {
        if (isChanged)
            type(*window, saved, "!");
        dropOn(*window, *there);
        emit window->documentTabs()->draggedOut(saved, 0);
        QCoreApplication::processEvents();
        QCOMPARE(m_reported, CDropSender::refusal);
        QCOMPARE(names(*window), both);
        QCOMPARE(names(*there), QStringList{QStringLiteral("c.txt")});
        QVERIFY(m_started.empty());
        QVERIFY(m_asked.empty());
        QVERIFY(moving().isEmpty());
    }
    // The dialog is closed: the same tab goes.
    box.close();
    dropOn(*window, *there);
    emit window->documentTabs()->draggedOut(saved, 0);
    QTRY_COMPARE(names(*window), QStringList{QStringLiteral("a.txt")});
    QCOMPARE(textOf(*there, there->documentTabs()->current()), QByteArray("text of b.txt!"));
}

void TestTabsBetweenInstances::whatQtProposesIsNoCopy()
{
    const std::unique_ptr<MainWindow> window = startWindow();
    open(*window, QStringLiteral("a.txt"));
    QMimeData data;
    data.setData(InstanceTabs::mimeType(), path("b.txt").toUtf8());
    for (const Qt::KeyboardModifiers held : {Qt::KeyboardModifiers(Qt::NoModifier), Qt::KeyboardModifiers(Qt::ControlModifier)}) {
        // As from another program on Wayland: both are possible, and Qt proposes the copy.
        QDragEnterEvent enter(QPoint(50, 50), Qt::MoveAction | Qt::CopyAction, &data, Qt::LeftButton, held);
        QCOMPARE(enter.proposedAction(), Qt::CopyAction);
        QApplication::sendEvent(window->documentTabs()->current()->textArea()->viewport(), &enter);
        QCOMPARE(enter.dropAction(), held == Qt::NoModifier ? Qt::MoveAction : Qt::CopyAction);
    }
}

void TestTabsBetweenInstances::theOtherWindowsOfTheProgramRefuseATab()
{
    const std::unique_ptr<MainWindow> window = startWindow();
    open(*window, QStringLiteral("a.txt"));
    Document *dragged = open(*window, QStringLiteral("b.txt"));
    const std::unique_ptr<MainWindow> there = startWindow();
    // Beside the other window, and beside its own.
    for (MainWindow *each : {there.get(), window.get()}) {
        CDialogWindow beside(each);
        beside.show();
        window->instanceTabs()->setDragger([this, &beside](QDrag *drag) {
            const Qt::DropActions possible = Qt::MoveAction | Qt::CopyAction | CDropSender::refusal;
            // Qt tells the window itself: nothing in it takes drops.
            QDragEnterEvent enter(QPoint(5, 5), possible, drag->mimeData(), Qt::LeftButton, Qt::NoModifier);
            QApplication::sendEvent(beside.windowHandle(), &enter);
            QDropEvent drop(QPointF(5, 5), possible, drag->mimeData(), Qt::LeftButton, Qt::NoModifier);
            QApplication::sendEvent(beside.windowHandle(), &drop);
            m_reported = drop.isAccepted() ? drop.dropAction() : Qt::IgnoreAction;
            return InstanceTabs::DragEnd{.action = m_reported, .isCancelled = false, .isCtrlHeld = false, .place = {1500, 700}};
        });
        emit window->documentTabs()->draggedOut(dragged, 0);
        QCoreApplication::processEvents();
        QCOMPARE(m_reported, CDropSender::refusal);
        QCOMPARE(names(*window), (QStringList{QStringLiteral("a.txt"), QStringLiteral("b.txt")}));
        QVERIFY(m_started.empty());
    }
}

void TestTabsBetweenInstances::aTabOnAnotherProgramGoesToANewWindow()
{
    // Another program can report every action; no window of ours says that it has the tab.
    for (const Qt::DropAction reported : {Qt::MoveAction, Qt::CopyAction, Qt::LinkAction}) {
        m_started.clear();
        const std::unique_ptr<MainWindow> window = startWindow();
        open(*window, QStringLiteral("a.txt"));
        Document *dragged = open(*window, QStringLiteral("b.txt"));
        dragEndsWith(*window, {.action = reported, .isCancelled = false, .isCtrlHeld = false, .place = {1500, 700}});
        emit window->documentTabs()->draggedOut(dragged, 0);
        QCoreApplication::processEvents();
        QCOMPARE(m_started.size(), 1);
        QCOMPARE(names(*window), QStringList{QStringLiteral("a.txt")});
    }
}

void TestTabsBetweenInstances::anEscapedDragChangesNothing()
{
    const std::unique_ptr<MainWindow> window = startWindow();
    open(*window, QStringLiteral("a.txt"));
    Document *dragged = open(*window, QStringLiteral("b.txt"));
    dragEndsWith(*window, {.action = Qt::IgnoreAction, .isCancelled = true, .isCtrlHeld = false, .place = {1500, 700}});
    emit window->documentTabs()->draggedOut(dragged, 0);
    QCoreApplication::processEvents();
    QVERIFY(m_started.empty());
    QCOMPARE(names(*window), (QStringList{QStringLiteral("a.txt"), QStringLiteral("b.txt")}));
}

void TestTabsBetweenInstances::aNewTabIsDraggedOutToo()
{
    const std::unique_ptr<MainWindow> window = startWindow();
    Document *saved = open(*window, QStringLiteral("a.txt"));
    window->fileCommands()->newFile();
    // A tab dragged with the mouse from its place to far outside the window: `index` of the tab bar.
    auto dragOut = [&window](int index) {
        DocumentTabBar *bar = nullptr;
        for (DocumentTabBar *each : window->findChildren<DocumentTabBar *>()) {
            if (each->isVisible() && each->count() > index)
                bar = each;
        }
        QVERIFY(bar != nullptr);
        const QPoint start = bar->tabRect(index).center();
        const QPoint outside = bar->mapFromGlobal(window->geometry().bottomRight() + QPoint(200, 200));
        QMouseEvent press(QEvent::MouseButtonPress, start, bar->mapToGlobal(start), Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(bar, &press);
        for (const QPoint &at : {start + QPoint(30, 0), outside}) {
            QMouseEvent moved(QEvent::MouseMove, at, bar->mapToGlobal(at), Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
            QApplication::sendEvent(bar, &moved);
        }
        QMouseEvent release(QEvent::MouseButtonRelease, outside, bar->mapToGlobal(outside), Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
        QApplication::sendEvent(bar, &release);
        QCoreApplication::processEvents();
    };
    // The new file, never saved, goes as a drag too.
    dragOut(1);
    QCOMPARE(m_drags, 1);
    QVERIFY(moving().isEmpty());  // the drag was cancelled: its copy is gone
    // The saved file goes as a drag that carries its path.
    QCOMPARE(window->documentTabs()->documents().front(), saved);
    dragOut(0);
    QCOMPARE(m_drags, 2);
}

void TestTabsBetweenInstances::aTabFromAnotherInstanceOpensHere()
{
    const std::unique_ptr<MainWindow> window = startWindow();
    open(*window, QStringLiteral("a.txt"));
    QFile file(path("b.txt"));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("text of b");
    file.close();
    QMimeData data;
    data.setData(InstanceTabs::mimeType(), path("b.txt").toUtf8());
    QWidget *target = window->documentTabs()->current()->textArea();
    const QPointF at(50, 50);
    // Ctrl: a copy.
    QDragEnterEvent withCtrl(at.toPoint(), Qt::MoveAction | Qt::CopyAction, &data, Qt::LeftButton, Qt::ControlModifier);
    QApplication::sendEvent(target, &withCtrl);
    QVERIFY(withCtrl.isAccepted());
    QCOMPARE(withCtrl.dropAction(), Qt::CopyAction);
    // Else a move: the tab leaves the other window.
    QDropEvent drop(at, Qt::MoveAction, &data, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(target, &drop);
    QVERIFY(drop.isAccepted());
    QCOMPARE(drop.dropAction(), Qt::MoveAction);
    QTRY_COMPARE(names(*window), (QStringList{QStringLiteral("a.txt"), QStringLiteral("b.txt")}));
}

void TestTabsBetweenInstances::thePlaceOfTheNewWindowIsAnOption()
{
    QCOMPARE(positionAsked({QStringLiteral("chrono-text"), QStringLiteral("-multiInst"), QStringLiteral("-position=120,-40"), QStringLiteral("a.txt")}), std::optional<QPoint>(QPoint(120, -40)));
    QCOMPARE(positionAsked({QStringLiteral("chrono-text"), QStringLiteral("a.txt")}), std::nullopt);
    QCOMPARE(movedTabAsked({QStringLiteral("chrono-text"), QStringLiteral("-multiInst"), QStringLiteral("-movedTab=/copies/moving/x.json")}), QStringLiteral("/copies/moving/x.json"));
    QCOMPARE(movedTabAsked({QStringLiteral("chrono-text"), QStringLiteral("a.txt")}), QString());
    QCOMPARE(filesAsked({QStringLiteral("chrono-text"), QStringLiteral("-movedTab=/copies/moving/x.json")}), QStringList());
    QCOMPARE(positionAsked({QStringLiteral("chrono-text"), QStringLiteral("-position=12")}), std::nullopt);
    QCOMPARE(positionAsked({QStringLiteral("chrono-text"), QStringLiteral("-position=a,b")}), std::nullopt);
}

void TestTabsBetweenInstances::theNewWindowOpensWhereTheTabWasLetGo()
{
    // A place kept from before is not used then.
    m_settings->setValue(QStringLiteral("test/place-position"), QPoint(10, 10));
    QWidget window;
    WindowPlace place(&window, *m_settings, QStringLiteral("test/place"), QSize(400, 300));
    place.setPlace(QPoint(300, 200));
    window.show();
    QCOMPARE(window.frameGeometry().topLeft(), QPoint(300, 200));
    // Let go near the edge of the screen: the window stays whole on it.
    QWidget nearEdge;
    WindowPlace placeNearEdge(&nearEdge, *m_settings, QStringLiteral("test/edge"), QSize(400, 300));
    placeNearEdge.setPlace(QPoint(1900, 1070));
    nearEdge.show();
    QVERIFY2(nearEdge.screen()->availableGeometry().contains(nearEdge.frameGeometry()), qPrintable(QStringLiteral("%1,%2 %3x%4").arg(nearEdge.frameGeometry().x()).arg(nearEdge.frameGeometry().y()).arg(nearEdge.frameGeometry().width()).arg(nearEdge.frameGeometry().height())));
}

void TestTabsBetweenInstances::type(MainWindow &window, Document *document, const char *text)
{
    window.documentTabs()->textAreaOf(document, window.documentTabs()->areaInUse())->send(SCI_APPENDTEXT, std::strlen(text), reinterpret_cast<sptr_t>(text));
}

QByteArray TestTabsBetweenInstances::textOf(MainWindow &window, Document *document)
{
    ScintillaEditBase *area = window.documentTabs()->textAreaOf(document, window.documentTabs()->areaInUse());
    const auto length = area->send(SCI_GETLENGTH);
    QByteArray text(static_cast<qsizetype>(length) + 1, '\0');
    area->send(SCI_GETTEXT, length + 1, reinterpret_cast<sptr_t>(text.data()));
    text.chop(1);
    return text;
}

QString TestTabsBetweenInstances::movedList() const
{
    if (m_started.empty())
        return {};
    for (const QString &each : m_started.back()) {
        if (each.startsWith(InstanceTabs::movedOption()))
            return each.mid(InstanceTabs::movedOption().size());
    }
    return {};
}

void TestTabsBetweenInstances::dropOn(MainWindow &window, MainWindow &target, Qt::DropActions possible, Qt::KeyboardModifiers held)
{
    window.instanceTabs()->setDragger([this, &target, possible, held](QDrag *drag) {
        ++m_drags;
        QWidget *area = target.documentTabs()->current()->textArea();
        // As a drag brings it: first it enters the window.
        QDragEnterEvent enter(QPoint(50, 50), possible | CDropSender::refusal, drag->mimeData(), Qt::LeftButton, held);
        QApplication::sendEvent(area, &enter);
        QDropEvent drop(QPointF(50, 50), possible | CDropSender::refusal, drag->mimeData(), Qt::LeftButton, held);
        QApplication::sendEvent(area, &drop);
        m_reported = drop.isAccepted() ? drop.dropAction() : Qt::IgnoreAction;
        return InstanceTabs::DragEnd{.action = m_reported, .isCancelled = false,
                                     .isCtrlHeld = held.testFlag(Qt::ControlModifier), .place = {1500, 700}};
    });
}

void TestTabsBetweenInstances::theOtherWindowReadsTheTabAfterTheDragHasReturned()
{
    // As on X11: the drag returns in the window it left before the other window has the drop.
    const std::unique_ptr<MainWindow> window = startWindow();
    open(*window, QStringLiteral("a.txt"));
    Document *document = open(*window, QStringLiteral("b.txt"));
    type(*window, document, "!");
    const std::unique_ptr<MainWindow> there = startWindow();
    open(*there, QStringLiteral("c.txt"));
    QPointer<QDrag> left;
    window->instanceTabs()->setDragger([this, &left, &there](QDrag *drag) {
        left = drag;
        QTimer::singleShot(100, there.get(), [this, &left, &there] {
            QVERIFY(left != nullptr);  // its data is still there for the other window
            QCOMPARE(moving().size(), 2);
            QWidget *area = there->documentTabs()->current()->textArea();
            const Qt::DropActions possible = Qt::MoveAction | CDropSender::refusal;
            QDragEnterEvent enter(QPoint(50, 50), possible, left->mimeData(), Qt::LeftButton, Qt::NoModifier);
            QApplication::sendEvent(area, &enter);
            QDropEvent drop(QPointF(50, 50), possible, left->mimeData(), Qt::LeftButton, Qt::NoModifier);
            QApplication::sendEvent(area, &drop);
            QVERIFY(drop.isAccepted());
        });
        return InstanceTabs::DragEnd{.action = Qt::MoveAction, .isCancelled = false, .isCtrlHeld = false, .place = {1500, 700}};
    });
    emit window->documentTabs()->draggedOut(document, 0);
    QTRY_COMPARE(names(*window), QStringList{QStringLiteral("a.txt")});
    QTRY_COMPARE(names(*there), (QStringList{QStringLiteral("c.txt"), QStringLiteral("b.txt")}));
    QCOMPARE(textOf(*there, there->documentTabs()->current()), QByteArray("text of b.txt!"));
    QVERIFY(moving().isEmpty());  // the window that took it removed the copy
    delete left;
}

void TestTabsBetweenInstances::aCopyThatCantBeReadIsRefusedFromTheStart()
{
    const std::unique_ptr<MainWindow> window = startWindow();
    open(*window, QStringLiteral("c.txt"));
    QMimeData data;
    data.setData(InstanceTabs::movedMimeType(), (copies() + QStringLiteral("/moving/gone.json")).toUtf8());
    QDragEnterEvent enter(QPoint(50, 50), Qt::MoveAction, &data, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(window->documentTabs()->current()->textArea(), &enter);
    QVERIFY(!enter.isAccepted());
    QCOMPARE(names(*window), QStringList{QStringLiteral("c.txt")});
}

void TestTabsBetweenInstances::anUnsavedTabGoesToANewInstanceWithItsText()
{
    const std::unique_ptr<MainWindow> window = startWindow();
    open(*window, QStringLiteral("a.txt"));
    Document *document = open(*window, QStringLiteral("b.txt"));
    type(*window, document, "\nmore");
    document->setLanguage(QStringLiteral("python"), true);
    document->setLineEnding(SC_EOL_CRLF);
    window->documentTabs()->textAreaOf(document, 0)->send(SCI_GOTOPOS, 4);
    const QString encoding = document->encoding();
    window->actionFor(Command::MoveToNewInstance)->trigger();
    // The new instance gets the list of the copy, not the file: the file has only what was saved.
    QCOMPARE(m_started.size(), std::size_t(1));
    QVERIFY(!m_started.back().contains(path("b.txt")));
    const QString list = movedList();
    QVERIFY(!list.isEmpty());
    QCOMPARE(moving().size(), 2);  // the list and the copy of the text
    QCOMPARE(names(*window), QStringList{QStringLiteral("a.txt")});
    QVERIFY(m_asked.empty());  // it left without a question
    // The new instance: its only tab, new and empty, gives way.
    const std::unique_ptr<MainWindow> there = startWindow();
    there->instanceTabs()->takeMoved(list);
    QCOMPARE(names(*there), QStringList{QStringLiteral("b.txt")});
    Document *arrived = there->documentTabs()->current();
    QCOMPARE(arrived->path(), path("b.txt"));
    QVERIFY(arrived->isUnsaved());
    QCOMPARE(textOf(*there, arrived), QByteArray("text of b.txt\nmore"));
    QCOMPARE(arrived->language(), QStringLiteral("python"));
    QVERIFY(arrived->isLanguageChosen());
    QCOMPARE(arrived->lineEnding(), SC_EOL_CRLF);
    QCOMPARE(arrived->encoding(), encoding);
    QTRY_COMPARE(there->documentTabs()->textAreaOf(arrived, 0)->send(SCI_GETCURRENTPOS), 4);
    QVERIFY(moving().isEmpty());  // taken: the copy is gone
}

void TestTabsBetweenInstances::aNewTabTakesTheNextFreeNumberThere()
{
    const std::unique_ptr<MainWindow> window = startWindow();
    type(*window, window->documentTabs()->current(), "hello");
    window->actionFor(Command::MoveToNewInstance)->trigger();
    const QString first = movedList();
    // The last tab left: the window closes, as for a saved tab.
    QTRY_VERIFY(!window->isVisible());
    const std::unique_ptr<MainWindow> there = startWindow();
    type(*there, there->documentTabs()->current(), "own text");
    there->instanceTabs()->takeMoved(first);
    QCOMPARE(names(*there), (QStringList{QStringLiteral("new 1"), QStringLiteral("new 2")}));
    QCOMPARE(textOf(*there, there->documentTabs()->current()), QByteArray("hello"));
    QVERIFY(there->documentTabs()->current()->isUnsaved());
}

void TestTabsBetweenInstances::withCtrlBothWindowsHoldTheUnsavedText()
{
    const std::unique_ptr<MainWindow> window = startWindow();
    open(*window, QStringLiteral("a.txt"));
    Document *document = open(*window, QStringLiteral("b.txt"));
    type(*window, document, "!");
    dragEndsWith(*window, {.action = Qt::IgnoreAction, .isCancelled = false, .isCtrlHeld = true, .place = {1500, 700}});
    emit window->documentTabs()->draggedOut(document, 0);
    QCoreApplication::processEvents();
    QCOMPARE(names(*window), (QStringList{QStringLiteral("a.txt"), QStringLiteral("b.txt")}));
    QVERIFY(document->isUnsaved());
    const std::unique_ptr<MainWindow> there = startWindow();
    there->instanceTabs()->takeMoved(movedList());
    QVERIFY(there->documentTabs()->current()->isUnsaved());
    QCOMPARE(textOf(*there, there->documentTabs()->current()), QByteArray("text of b.txt!"));
    // Each window asks about it on its own close.
    m_answers = {Answer::No};
    QVERIFY(there->fileCommands()->closeAll());
    QCOMPARE(m_asked.size(), std::size_t(1));
    QVERIFY(document->isUnsaved());
}

void TestTabsBetweenInstances::anUnsavedTabDroppedOnAnotherWindowMovesThere()
{
    const std::unique_ptr<MainWindow> window = startWindow();
    open(*window, QStringLiteral("a.txt"));
    Document *document = open(*window, QStringLiteral("b.txt"));
    type(*window, document, "!");
    const std::unique_ptr<MainWindow> there = startWindow();
    open(*there, QStringLiteral("c.txt"));
    dropOn(*window, *there);
    emit window->documentTabs()->draggedOut(document, 0);
    QTRY_COMPARE(names(*there), (QStringList{QStringLiteral("c.txt"), QStringLiteral("b.txt")}));
    QTRY_COMPARE(names(*window), QStringList{QStringLiteral("a.txt")});
    QVERIFY(there->documentTabs()->current()->isUnsaved());
    QCOMPARE(textOf(*there, there->documentTabs()->current()), QByteArray("text of b.txt!"));
    QVERIFY(m_started.empty());
    QVERIFY(m_asked.empty());
    QTRY_VERIFY(moving().isEmpty());
}

void TestTabsBetweenInstances::itTakesThePlaceOfItsFileUnchangedThere()
{
    const std::unique_ptr<MainWindow> window = startWindow();
    open(*window, QStringLiteral("a.txt"));
    Document *document = open(*window, QStringLiteral("b.txt"));
    type(*window, document, "!");
    const std::unique_ptr<MainWindow> there = startWindow();
    there->fileCommands()->openPaths({path("b.txt")});
    open(*there, QStringLiteral("c.txt"));
    dropOn(*window, *there);
    emit window->documentTabs()->draggedOut(document, 0);
    QTRY_COMPARE(names(*window), QStringList{QStringLiteral("a.txt")});
    QCOMPARE(names(*there), (QStringList{QStringLiteral("b.txt"), QStringLiteral("c.txt")}));
    Document *arrived = there->documentTabs()->documents().front();
    QVERIFY(arrived->isUnsaved());
    QCOMPARE(there->documentTabs()->current(), arrived);
    QCOMPARE(textOf(*there, arrived), QByteArray("text of b.txt!"));
}

void TestTabsBetweenInstances::itIsRefusedWhereItsFileHasChangesOfItsOwn()
{
    const std::unique_ptr<MainWindow> window = startWindow();
    open(*window, QStringLiteral("a.txt"));
    Document *document = open(*window, QStringLiteral("b.txt"));
    type(*window, document, "!");
    const std::unique_ptr<MainWindow> there = startWindow();
    there->fileCommands()->openPaths({path("b.txt")});
    Document *own = there->documentTabs()->current();
    type(*there, own, "?");
    m_answers = {Answer::Ok};
    dropOn(*window, *there, Qt::MoveAction | Qt::CopyAction);
    emit window->documentTabs()->draggedOut(document, 0);
    QTRY_COMPARE(m_asked.size(), std::size_t(1));
    QCOMPARE(m_asked.front().text, QStringLiteral("b.txt is open here with changes of its own."));
    QCOMPARE(m_asked.front().kind, Question::Kind::Warning);
    // The tab stays in its own window, with its text; nothing starts.
    QCOMPARE(names(*window), (QStringList{QStringLiteral("a.txt"), QStringLiteral("b.txt")}));
    QVERIFY(document->isUnsaved());
    QCOMPARE(textOf(*there, own), QByteArray("text of b.txt?"));
    QVERIFY(m_started.empty());
    QTRY_VERIFY(moving().isEmpty());
}

void TestTabsBetweenInstances::aMoveThatFailsKeepsTheTabAndItsText()
{
    const std::unique_ptr<MainWindow> window = startWindow();
    open(*window, QStringLiteral("a.txt"));
    Document *document = open(*window, QStringLiteral("b.txt"));
    type(*window, document, "!");
    m_canStart = false;
    m_answers = {Answer::Ok};
    window->actionFor(Command::MoveToNewInstance)->trigger();
    QCOMPARE(m_asked.size(), std::size_t(1));
    QCOMPARE(m_asked.front().text, QStringLiteral("A new instance of Chrono Text can't be started."));
    QCOMPARE(names(*window), (QStringList{QStringLiteral("a.txt"), QStringLiteral("b.txt")}));
    QVERIFY(document->isUnsaved());
    QCOMPARE(textOf(*window, document), QByteArray("text of b.txt!"));
    QVERIFY(moving().isEmpty());
}

QTEST_MAIN(TestTabsBetweenInstances)
#include "test_tabs_between_instances.moc"

