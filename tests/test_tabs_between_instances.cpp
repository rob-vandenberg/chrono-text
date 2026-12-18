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
#include "documents/document_tab_bar.h"
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "documents/questions.h"
#include "main_window.h"
#include "menu_table.h"
#include "settings/program_scale.h"
#include "settings/settings_folder.h"
#include "tabs/instance_tabs.h"
#include "tabs/tab_menu.h"
#include "window_place.h"

#include <ScintillaEditBase.h>

#include <QAction>
#include <QApplication>
#include <QDrag>
#include <QDropEvent>
#include <QFile>
#include <QMenu>
#include <QMimeData>
#include <QMouseEvent>
#include <QPointer>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

#include <deque>
#include <memory>

// --- Version ------------------------------------------------------------
// test_tabs_between_instances.cpp 0.3.127

// --- Version history ----------------------------------------------------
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
    void theyAreGreyForANewOrChangedFile();
    void openInNewInstanceKeepsTheTab();
    void moveToNewInstanceTakesTheTabAway();
    void movingTheLastTabClosesTheWindow();
    void aStartThatFailsIsToldAndTheTabStays();
    void aTabDraggedWhereNoWindowIsStartsANewInstance();
    void withCtrlTheDraggedTabStaysToo();
    void aTabTakenByAnotherWindowLeavesOrStays();
    void anEscapedDragChangesNothing();
    void onlyASavedTabUnchangedIsDraggedOut();
    void aTabFromAnotherInstanceOpensHere();
    void thePlaceOfTheNewWindowIsAnOption();
    void theNewWindowOpensWhereTheTabWasLetGo();

private:
    std::unique_ptr<MainWindow> startWindow();
    QString path(const QString &name) const { return m_folder->filePath(name); }
    Document *open(MainWindow &window, const QString &name);
    QStringList names(const MainWindow &window) const;
    // The window's drag ends as `end` says, without a drag.
    void dragEndsWith(MainWindow &window, const InstanceTabs::DragEnd &end);

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::vector<QStringList> m_started;
    bool m_canStart = true;
    int m_drags = 0;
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
        // What the drag carries: the full path of the file.
        const QByteArray carried = drag->mimeData()->data(InstanceTabs::mimeType());
        if (carried.isEmpty())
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

void TestTabsBetweenInstances::theyAreGreyForANewOrChangedFile()
{
    const std::unique_ptr<MainWindow> window = startWindow();
    QAction *move = window->actionFor(Command::MoveToNewInstance);
    QAction *openThere = window->actionFor(Command::OpenInNewInstance);
    // A new file, never saved.
    QVERIFY(window->documentTabs()->current()->isNew());
    QVERIFY(!move->isEnabled());
    QVERIFY(!openThere->isEnabled());
    Document *document = open(*window, QStringLiteral("a.txt"));
    QVERIFY(move->isEnabled());
    QVERIFY(openThere->isEnabled());
    // Changed: grey, and the command does nothing.
    window->documentTabs()->textAreaOf(document, window->documentTabs()->areaInUse())->send(SCI_APPENDTEXT, 1, reinterpret_cast<sptr_t>("x"));
    QVERIFY(document->isUnsaved());
    QVERIFY(!move->isEnabled());
    QVERIFY(!openThere->isEnabled());
    window->actionFor(Command::MoveToNewInstance)->trigger();
    QVERIFY(m_started.empty());
    QCOMPARE(window->documentTabs()->current(), document);
    // Saved again: usable.
    window->actionFor(Command::Save)->trigger();
    QVERIFY(!document->isUnsaved());
    QVERIFY(move->isEnabled());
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
    // Copied there, with Ctrl: it stays here too.
    dragEndsWith(*window, {.action = Qt::CopyAction, .isCancelled = false, .isCtrlHeld = true, .place = {1500, 700}});
    emit window->documentTabs()->draggedOut(dragged, 0);
    QCoreApplication::processEvents();
    QCOMPARE(names(*window), (QStringList{QStringLiteral("a.txt"), QStringLiteral("b.txt")}));
    // Moved there: it leaves. No instance is started for either.
    dragEndsWith(*window, {.action = Qt::MoveAction, .isCancelled = false, .isCtrlHeld = false, .place = {1500, 700}});
    emit window->documentTabs()->draggedOut(dragged, 0);
    QCoreApplication::processEvents();
    QCOMPARE(names(*window), QStringList{QStringLiteral("a.txt")});
    QVERIFY(m_started.empty());
    QVERIFY(window->isVisible());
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

void TestTabsBetweenInstances::onlyASavedTabUnchangedIsDraggedOut()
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
    // The new file, never saved: no drag to another instance.
    dragOut(1);
    QCOMPARE(m_drags, 0);
    // The saved file goes as a drag that carries its path.
    QCOMPARE(window->documentTabs()->documents().front(), saved);
    dragOut(0);
    QCOMPARE(m_drags, 1);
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

QTEST_MAIN(TestTabsBetweenInstances)
#include "test_tabs_between_instances.moc"

