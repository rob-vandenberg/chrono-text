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
#include "documents/column_editor.h"
#include "documents/status_bar_menu.h"
#include "main_window.h"
#include "menu_table.h"
#include "preferences.h"
#include "search/find_window.h"
#include "search/finder.h"
#include "settings/appearance.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/sections_window/c_settings_window.h"

#include <ScintillaEditBase.h>

#include <QAbstractItemView>
#include <QLabel>
#include <QPushButton>
#include <QComboBox>
#include <QContextMenuEvent>
#include <QMenu>
#include <QMenuBar>
#include <QScreen>
#include <QScrollArea>
#include <QSettings>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTimer>
#include <QToolButton>
#include <QtTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_popup_placement.cpp 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.1.57: The sub-sections Styles and File types
// v0.1.56: The sections Languages and Printing
// v0.1.55: The section Files
// v0.1.54: The section Window
// v0.1.48: Initial release

using namespace chrono_text;

namespace {

QRect onScreen(const QWidget *widget, const QRect &part)
{
    return {widget->mapToGlobal(part.topLeft()), part.size()};
}

QRect placeOf(const QWidget *widget)
{
    return onScreen(widget, widget->rect());
}

QRect screenRoom()
{
    return QGuiApplication::primaryScreen()->availableGeometry();
}

} // namespace

// Every menu, submenu and dropdown list opens inside its own window when it fits there.
class TestPopupPlacement : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void aMenuAtTheMouse_data() { scales(); }
    void aMenuAtTheMouse();
    void theMenuInTheText_data() { scales(); }
    void theMenuInTheText();
    void theMenusOfTheStatusBar_data() { scales(); }
    void theMenusOfTheStatusBar();
    void theMenusOfTheMenuBar_data() { scales(); }
    void theMenusOfTheMenuBar();
    void theSubmenus_data() { scales(); }
    void theSubmenus();
    void theListsOfADialog_data() { scales(); }
    void theListsOfADialog();
    void theMenuOfAButton_data() { scales(); }
    void theMenuOfAButton();
    void theListsOfTheProgram_data() { scales(); }
    void theListsOfTheProgram();
    void openingChoosesNothing();

private:
    static void scales();
    void show(QSize size, QPoint at = {100, 100}) const;
    // A right click there; the menu it opens.
    static QMenu *rightClick(QWidget *widget, QPoint at);
    static QMenu *openMenu() { return qobject_cast<QMenu *>(QApplication::activePopupWidget()); }
    static QRect openList(QComboBox *field);

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
    std::unique_ptr<Preferences> m_preferences;
};

void TestPopupPlacement::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    setUpApplication();
}

void TestPopupPlacement::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.conf"), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get());
    m_preferences = std::make_unique<Preferences>(*m_window, *m_appearance, *m_settings);
    if (QTest::currentDataTag() != nullptr)
        setProgramScale(QByteArray(QTest::currentDataTag()).chopped(1).toInt());
}

void TestPopupPlacement::cleanup()
{
    while (QWidget *popup = QApplication::activePopupWidget())
        popup->close();
    m_preferences.reset();
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_folder.reset();
    setProgramScale(100);
}

void TestPopupPlacement::scales()
{
    QTest::addColumn<int>("scale");
    for (const int scale : {100, 150, 200})
        QTest::addRow("%d%%", scale) << scale;
}

void TestPopupPlacement::show(QSize size, QPoint at) const
{
    m_window->resize(size);
    m_window->move(at);
    m_window->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
    QCoreApplication::processEvents();
}

QMenu *TestPopupPlacement::rightClick(QWidget *widget, QPoint at)
{
    QTest::mousePress(widget, Qt::RightButton, {}, at);
    QContextMenuEvent event(QContextMenuEvent::Mouse, at, widget->mapToGlobal(at));
    QApplication::sendEvent(widget, &event);
    QMenu *menu = openMenu();
    if (menu != nullptr)  // the button goes up after the menu opened: it chooses nothing
        QTest::mouseRelease(menu, Qt::RightButton, {}, menu->mapFromGlobal(widget->mapToGlobal(at)));
    return openMenu();
}

QRect TestPopupPlacement::openList(QComboBox *field)
{
    field->showPopup();
    QCoreApplication::processEvents();
    return placeOf(field->view()->window());
}

void TestPopupPlacement::aMenuAtTheMouse()
{
    show({900, 800});
    QWidget *window = m_window.get();
    QMenu menu(window);
    for (int item = 0; item < 5; ++item)
        menu.addAction("an item");
    const QSize size = menu.sizeHint();
    const auto openAt = [&](QPoint at) {
        menu.close();
        QTest::mouseClick(window, Qt::RightButton, {}, at);
        const QPoint mouse = window->mapToGlobal(at);
        menu.popup(mouse);
        return menu.geometry().translated(-mouse);
    };
    const int right = window->width() - 10;
    const int bottom = window->height() - 10;
    QCOMPARE(openAt({50, 60}), QRect(QPoint(0, 0), size));
    QCOMPARE(openAt({50, bottom}), QRect(QPoint(0, -size.height()), size));
    QCOMPARE(openAt({right, 60}), QRect(QPoint(-size.width(), 0), size));
    QCOMPARE(openAt({right, bottom}), QRect(QPoint(-size.width(), -size.height()), size));
    // Exactly enough room, and one pixel less.
    QCOMPARE(openAt({window->width() - size.width(), window->height() - size.height()}), QRect(QPoint(0, 0), size));
    QCOMPARE(openAt({window->width() - size.width() + 1, window->height() - size.height() + 1}), QRect(QPoint(-size.width(), -size.height()), size));
    // A window that is too small in one direction: there the menu stays where it was, and may stick out.
    QDialog small;
    small.resize(size.width() * 2 + 20, size.height() - 10);
    small.move(300, 300);
    small.show();
    menu.close();
    const QPoint at(small.width() - 5, 20);
    QTest::mouseClick(&small, Qt::RightButton, {}, at);
    menu.popup(small.mapToGlobal(at));
    QCOMPARE(menu.geometry(), QRect(small.mapToGlobal(at) - QPoint(size.width(), 0), size));
    menu.close();
    // Without a click, where the program asks for it.
    window->move(100, 50);
    window->resize(900, 600);
    QCoreApplication::processEvents();
    const QPoint asked = window->mapToGlobal(QPoint(window->width() - 10, window->height() - 10));
    QTest::keyClick(window, Qt::Key_Shift);
    menu.popup(asked);
    QCOMPARE(menu.geometry(), QRect(asked - QPoint(size.width(), size.height()), size));
    menu.close();
    // A window that sticks out of the screen: the menu stays on the screen and beside the mouse.
    window->move(screenRoom().right() - 400, screenRoom().bottom() - 300);
    QCoreApplication::processEvents();
    const QPoint edge = window->mapFromGlobal(screenRoom().bottomRight() - QPoint(5, 5));
    QCOMPARE(openAt(edge), QRect(QPoint(-size.width(), -size.height()), size));
    QVERIFY(screenRoom().contains(menu.geometry()));
}

void TestPopupPlacement::theMenuInTheText()
{
    show({900, 800});
    QWidget *text = m_window->textArea()->viewport();
    const auto check = [&](QPoint at, bool isLeft, bool isUp) {
        const QPoint mouse = text->mapToGlobal(at);
        QRect place;
        // This menu waits for its answer: it is looked at and closed while it waits.
        QTimer::singleShot(0, this, [&place] {
            if (QMenu *menu = openMenu(); menu != nullptr) {
                place = menu->geometry();
                menu->close();
            }
        });
        QContextMenuEvent event(QContextMenuEvent::Mouse, at, mouse);
        QApplication::sendEvent(text, &event);
        QVERIFY(!place.isEmpty());
        QCOMPARE(place.left(), isLeft ? mouse.x() - place.width() : mouse.x());
        QCOMPARE(place.top(), isUp ? mouse.y() - place.height() : mouse.y());
        QVERIFY(placeOf(m_window.get()).contains(place));
    };
    const QPoint corner(text->width() - 8, text->height() - 8);
    check({100, 20}, false, false);
    check({corner.x(), 20}, true, false);
    check({100, corner.y()}, false, true);
    check(corner, true, true);
}

void TestPopupPlacement::theMenusOfTheStatusBar()
{
    show({1200, 900});
    auto *sections = m_window->findChild<StatusBarSections *>();
    const QRect window = placeOf(m_window.get());
    const auto check = [&](QPoint mouse) {
        QMenu *menu = openMenu();
        QVERIFY(menu != nullptr);
        const QRect place = menu->geometry();
        QVERIFY2(window.contains(place), qPrintable(QDebug::toString(place)));
        QCOMPARE(place.top(), mouse.y() - place.height());
        QVERIFY(place.left() == mouse.x() || place.left() == mouse.x() - place.width());
    };
    for (const int x : {10, m_window->statusBar()->width() - 5}) {
        const QPoint at(x, m_window->statusBar()->height() / 2);
        rightClick(m_window->statusBar(), at);
        check(m_window->statusBar()->mapToGlobal(at));
        // It stays open and in its place while ticking.
        QMenu *menu = openMenu();
        const QRect before = menu->geometry();
        for (int click = 0; click < 2; ++click) {
            QTest::mouseClick(menu, Qt::LeftButton, {}, menu->actionGeometry(menu->actions()[1]).center());
            QVERIFY(menu->isVisible());
            QCOMPARE(menu->geometry(), before);
        }
        menu->close();
    }
    for (const auto section : {StatusBarSections::Language, StatusBarSections::LineEnding, StatusBarSections::Encoding}) {
        const QPoint at = sections->label(section)->geometry().center();
        QTest::mouseClick(sections, Qt::LeftButton, {}, at);
        QMenu *menu = openMenu();
        QVERIFY(menu != nullptr);
        if (menu->height() < window.height() - 40)
            check(sections->mapToGlobal(at));
        menu->close();
    }
}

void TestPopupPlacement::theMenusOfTheMenuBar()
{
    show({1900, 1000}, {0, 0});
    QMenuBar *bar = m_window->menuBar();
    int flipped = 0;
    for (const int width : {1900, 1000, 700, 500, 400}) {
        m_window->resize(width, 1000);
        QCoreApplication::processEvents();
        const QRect window = placeOf(m_window.get());
        for (QAction *action : bar->actions()) {
            const QRect word = onScreen(bar, bar->actionGeometry(action));
            // A word without room lies behind the button that shows the rest of the menu bar.
            const auto *rest = bar->findChild<QToolButton *>("qt_menubar_ext_button");
            const bool isHidden = rest != nullptr && rest->isVisible() && placeOf(rest).left() <= word.right();
            if (action->menu() == nullptr || !window.contains(word) || word.isEmpty() || isHidden)
                continue;
            QTest::mousePress(bar, Qt::LeftButton, {}, bar->actionGeometry(action).center());
            const QMenu *menu = action->menu();
            QVERIFY2(menu->isVisible(), qPrintable(QString("%1 %2").arg(action->text()).arg(width)));
            const QRect place = menu->geometry();
            if (place.height() < screenRoom().bottom() - word.bottom() - 10) {  // Qt lays a taller one over its word
                QVERIFY2(!place.intersects(word), qPrintable(action->text() + QDebug::toString(place) + QDebug::toString(word)));
                QCOMPARE(place.top(), word.bottom() + 1);
            }
            if (word.left() + place.width() <= window.right() + 1) {
                QCOMPARE(place.left(), word.left());
            } else if (word.right() + 1 - place.width() >= window.left()) {
                QCOMPARE(place.right(), word.right());
                ++flipped;
            }
            QVERIFY(screenRoom().contains(place));
            action->menu()->close();
            bar->setActiveAction(nullptr);
        }
    }
    QVERIFY(flipped > 0);
}

void TestPopupPlacement::theSubmenus()
{
    show({1300, 900});
    QMenu top(m_window.get());
    for (int item = 0; item < 4; ++item)
        top.addAction("an item");
    QMenu *sub = top.addMenu("more");
    for (int item = 0; item < 8; ++item)
        sub->addAction("an item of it");
    QMenu *deeper = sub->addMenu("and more");
    for (int item = 0; item < 8; ++item)
        deeper->addAction("the deepest");
    const auto openAt = [&](QPoint at) {
        top.close();
        QTest::mouseClick(m_window.get(), Qt::RightButton, {}, at);
        top.popup(m_window->mapToGlobal(at));
        QTest::keyClick(&top, Qt::Key_Up);  // the last item
        QTest::keyClick(&top, Qt::Key_Right);
        QVERIFY(sub->isVisible());
        QTest::keyClick(sub, Qt::Key_Up);
        QTest::keyClick(sub, Qt::Key_Right);
        QVERIFY(deeper->isVisible());
    };
    const QRect window = placeOf(m_window.get());
    // Room enough: on the right, at their rows.
    openAt({50, 50});
    const int overlap = top.geometry().right() + 1 - sub->geometry().left();
    QVERIFY(std::abs(overlap) < 10);
    const QRect row = onScreen(&top, top.actionGeometry(sub->menuAction()));
    QVERIFY(std::abs(sub->geometry().top() - row.top()) < 10);
    // The right edge: to the left of the menu it belongs to, over its edge as far as on the right.
    openAt({window.width() - top.width() - 5, 50});
    QCOMPARE(sub->geometry().right() + 1 - top.geometry().left(), overlap);
    QVERIFY(window.contains(sub->geometry()));
    // The corner: the menu and its submenus open up and to the left, and all lie inside.
    openAt({window.width() - 5, window.height() - 5});
    for (const QMenu *menu : {&top, sub, deeper})
        QVERIFY(window.contains(menu->geometry()));
    QVERIFY(sub->geometry().right() < top.geometry().center().x());
    // The bottom: up as far as needed.
    top.close();
    openAt({50, window.height() - top.height() - 2});
    QCOMPARE(top.geometry().left(), window.left() + 50);
    QCOMPARE(sub->geometry().bottom(), window.bottom());
    QVERIFY(sub->geometry().left() > top.geometry().center().x());
    // The keys work as before: Left closes only the submenu.
    QTest::keyClick(deeper, Qt::Key_Left);
    QVERIFY(!deeper->isVisible() && sub->isVisible() && top.isVisible());
    top.close();
}

void TestPopupPlacement::theListsOfADialog()
{
    QDialog dialog;
    dialog.resize(600, 800);
    dialog.move(200, 100);
    QComboBox plain(&dialog);
    QComboBox editable(&dialog);
    editable.setEditable(true);
    for (QComboBox *field : {&plain, &editable}) {
        for (int item = 0; item < 8; ++item)
            field->addItem(QString("value %1").arg(item));
        field->view()->setMinimumWidth(300);  // wider than its field
        field->resize(120, field->sizeHint().height());
        field->setCurrentIndex(0);
    }
    dialog.show();
    const QRect window = placeOf(&dialog);
    for (QComboBox *field : {&plain, &editable}) {
        const auto openAt = [&](QPoint at) {
            field->hidePopup();
            field->move(at);
            QCoreApplication::processEvents();
            return openList(field);
        };
        const int right = dialog.width() - field->width() - 4;
        const int bottom = dialog.height() - field->height() - 4;
        QRect list = openAt({20, 30});
        QCOMPARE(list.left(), placeOf(field).left());
        QVERIFY(window.contains(list));
        // The bottom: above its field.
        list = openAt({20, bottom});
        QCOMPARE(list.left(), placeOf(field).left());
        QVERIFY(std::abs(list.bottom() + 1 - placeOf(field).top()) <= 1);  // Qt itself may lay the two frames over each other
        // The right: the right edges lined up.
        list = openAt({right, 30});
        QCOMPARE(list.right(), placeOf(field).right());
        QVERIFY(window.contains(list));
        // The corner, with the keys: they work as before.
        list = openAt({right, bottom});
        QCOMPARE(list.right(), placeOf(field).right());
        QVERIFY(std::abs(list.bottom() + 1 - placeOf(field).top()) <= 1);  // Qt itself may lay the two frames over each other
        QTest::keyClick(field->view(), Qt::Key_Down);
        QTest::keyClick(field->view(), Qt::Key_Return);
        QCOMPARE(field->currentIndex(), 1);
        field->setCurrentIndex(0);
    }
    // Too small a window: the list sticks out, as before, and lies on the screen.
    dialog.resize(250, plain.height() + 20);
    plain.move(5, 5);
    editable.hide();
    const QRect list = openList(&plain);
    QVERIFY(!placeOf(&dialog).contains(list));
    QVERIFY(screenRoom().contains(list));
    plain.hidePopup();
    // A window half off the screen.
    dialog.resize(600, 800);
    plain.move(300, 400);
    dialog.move(screenRoom().right() - 430, screenRoom().bottom() - 440);
    QCoreApplication::processEvents();
    const QRect atEdge = openList(&plain);
    QVERIFY(screenRoom().contains(atEdge));
    QCOMPARE(atEdge.right(), placeOf(&plain).right());
    QVERIFY(std::abs(atEdge.bottom() + 1 - placeOf(&plain).top()) <= 1);
}

void TestPopupPlacement::theMenuOfAButton()
{
    QDialog dialog;
    dialog.resize(600, 700);
    dialog.move(200, 100);
    QToolButton button(&dialog);
    button.setPopupMode(QToolButton::InstantPopup);
    QMenu menu;
    for (int item = 0; item < 4; ++item)
        menu.addAction("an item of the button");
    button.setMenu(&menu);
    button.resize(30, 30);
    dialog.show();
    const auto openAt = [&](QPoint at) {
        button.move(at);
        QRect place;
        QTimer::singleShot(0, this, [&] {  // the button waits for its menu
            place = menu.geometry();
            menu.close();
        });
        QTest::mouseClick(&button, Qt::LeftButton);
        return place;
    };
    QRect place = openAt({20, 20});
    QCOMPARE(place.topLeft(), placeOf(&button).bottomLeft() + QPoint(0, 1));
    place = openAt({560, 660});
    QCOMPARE(place.bottomRight(), placeOf(&button).topRight() - QPoint(0, 1));
}

void TestPopupPlacement::theListsOfTheProgram()
{
    show({1200, 900});
    int lists = 0;
    const auto checkAll = [&](QWidget *window) {
        for (QComboBox *field : window->findChildren<QComboBox *>()) {
            if (!field->isVisible() || field->count() == 0)
                continue;
            for (QWidget *above = field->parentWidget(); above != nullptr; above = above->parentWidget()) {
                if (auto *scrolled = qobject_cast<QScrollArea *>(above); scrolled != nullptr)
                    scrolled->ensureWidgetVisible(field);
            }
            const QRect list = openList(field);
            if (list.height() < window->height() / 2)
                QVERIFY2(placeOf(window).contains(list), qPrintable(field->objectName() + QDebug::toString(list)));
            QVERIFY(screenRoom().contains(list));
            field->hidePopup();
            ++lists;
        }
    };
    m_window->actionFor(Command::Find)->trigger();
    FindWindow *find = m_window->finder()->window();
    for (QComboBox *field : find->findChildren<QComboBox *>()) {
        for (int item = 0; item < 3; ++item)
            field->addItem(QString("word %1").arg(item));
    }
    checkAll(find);
    find->reject();
    m_window->actionFor(Command::ColumnEditor)->trigger();
    checkAll(m_window->columnEditor());
    m_window->columnEditor()->close();
    m_window->actionFor(Command::Preferences)->trigger();
    CSettingsWindow *settings = m_preferences->window();
    QVERIFY(settings != nullptr);
    for (int section = 0; settings->section(section) != nullptr && section < 27; ++section) {
        settings->setCurrentSection(section);
        QCoreApplication::processEvents();
        checkAll(settings);
    }
    QVERIFY2(lists >= 6, qPrintable(QString::number(lists)));
    settings->cancelButton()->click();
}

void TestPopupPlacement::openingChoosesNothing()
{
    QDialog dialog;
    dialog.resize(400, 300);
    dialog.move(200, 100);
    QComboBox field(&dialog);
    for (int item = 0; item < 8; ++item)
        field.addItem(QString("value %1").arg(item));
    field.setCurrentIndex(2);
    field.move(20, 300 - field.sizeHint().height() - 4);
    dialog.show();
    QSignalSpy chosen(&field, &QComboBox::activated);
    const QPoint middle = field.rect().center();
    QTest::mousePress(&field, Qt::LeftButton, {}, middle);
    QWidget *list = field.view()->window();
    QVERIFY(list->isVisible());
    QVERIFY(!placeOf(list).contains(field.mapToGlobal(middle)));
    QTest::mouseRelease(&field, Qt::LeftButton, {}, middle);
    QVERIFY(list->isVisible());
    QCOMPARE(chosen.count(), 0);
    QCOMPARE(field.currentIndex(), 2);
    field.hidePopup();
}

QTEST_MAIN(TestPopupPlacement)
#include "test_popup_placement.moc"
