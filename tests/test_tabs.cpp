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
#include "main_window.h"
#include "settings/appearance.h"
#include "chrono/look/exact_font.h"
#include "chrono/look/window_colours.h"
#include "chrono_library.h"
#include "tabs/tab_board.h"
#include "tabs/tab_commands.h"
#include "tabs/tab_look.h"
#include "tabs/tab_preview.h"
#include "tabs/tab_switcher.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QDir>
#include <QAction>
#include <QClipboard>
#include <QContextMenuEvent>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QMenu>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>
#include <QToolButton>
#include <QTreeWidget>
#include <QWindow>

#include <cmath>
#include <functional>
#include <memory>

// --- Version ------------------------------------------------------------
// test_tabs.cpp 1.3.181

// --- Version history ----------------------------------------------------
// v1.3.181: Smaller tabs
// v1.2.172: Also runs on Windows
// v1.1.153: The colours of the tabs, in every form and in both themes
// v1.0.133: Uses the Chrono C++ library
// v0.2.91: Print works
// v0.2.89: Rename works
// v0.2.82: Initial release

using namespace chrono_text;

// View › Tab, the menu of a tab, the tab bar's settings, Ctrl+Tab and the preview.
class TestTabs : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpApplication(); }  // the font of the program
    void init();
    void cleanup();

    void theSubmenuChooses();
    void theSubmenuMoves();
    void aColorStaysAndComesBack();
    void colorsAreReadable_data();
    void colorsAreReadable();
    void theTabsHaveTheColorsOfTheTheme_data();
    void theTabsHaveTheColorsOfTheTheme();
    void theMenuOfATab();
    void theMenuKeyOpensTheMenu_data();
    void theMenuKeyOpensTheMenu();
    void middleClickAndDoubleClick_data();
    void middleClickAndDoubleClick();
    void hiddenTabs();
    void severalRows();
    void aColumn();
    void theButtonsWorkOnTheBoard_data();
    void theButtonsWorkOnTheBoard();
    void dragging_data();
    void dragging();
    void bigAndSmallTabs_data();
    void bigAndSmallTabs();
    void nothingTouchesTheBorder_data();
    void nothingTouchesTheBorder();
    void longNames_data();
    void longNames();
    void onlyPinnedTabsHaveAPin();
    void controlTabShowsAList();
    void controlTabWithoutAList();
    void controlTabInTheOrderOfTheTabs();
    void thePreview();

private:
    DocumentTabs *tabs() const { return m_window->documentTabs(); }
    DocumentTabBar *bar() const { return tabs()->tabBar(); }
    TabBoard *board() const { return tabs()->tabBoard(); }
    QTreeWidget *list() const { return m_window->tabCommands()->switcher()->list(); }
    void start();
    void open(int count);  // file 1.txt and so on; the last one is current
    void run(Command command) const { m_window->actionFor(command)->trigger(); }
    void use(const std::function<void(TabSettings &)> &change) const;
    QString names() const;  // the order
    QString currentName() const { return tabs()->current()->displayName(); }
    QMenu *menu() const { return m_window->findChild<QMenu *>("tab-menu"); }
    static QAction *item(const QMenu *menu, const QString &text);
    void press(int key, Qt::KeyboardModifiers modifiers) const { QTest::keyPress(m_window->windowHandle(), static_cast<Qt::Key>(key), modifiers); }
    void releaseControl() const { QTest::keyRelease(m_window->windowHandle(), Qt::Key_Control); }

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
};

void TestTabs::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    start();
}

void TestTabs::cleanup()
{
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_folder.reset();
}

void TestTabs::start()
{
    if (m_window)
        m_window->close();
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.ini"), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), m_folder->filePath("backup"));
    m_window->resize(900, 600);
    m_window->show();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
}

void TestTabs::open(int count)
{
    Document *empty = tabs()->current();
    for (int number = 1; number <= count; ++number) {
        const QString path = m_folder->filePath(QString("file %1.txt").arg(number));
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(QByteArray("line of file\n").repeated(40));
        file.close();
        Document *document = tabs()->createDocument();
        document->setPath(path);
        document->setTextFromFile(QByteArray("line of file\n").repeated(40));
        document->rememberDiskState();
        tabs()->append(document);
        tabs()->setCurrent(document);
    }
    tabs()->remove(empty);
    QCoreApplication::processEvents();
}

void TestTabs::use(const std::function<void(TabSettings &)> &change) const
{
    TabSettings settings = tabs()->settings();
    change(settings);
    tabs()->setSettings(settings);
    QCoreApplication::processEvents();
}

QString TestTabs::names() const
{
    QString all;
    for (const Document *document : tabs()->documents())
        all += document->displayName().mid(5, 1);
    return all;
}

QAction *TestTabs::item(const QMenu *menu, const QString &text)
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

void TestTabs::theSubmenuChooses()
{
    open(4);
    run(Command::Tab2);
    QCOMPARE(currentName(), QString("file 2.txt"));
    run(Command::Tab9);  // there is none
    QCOMPARE(currentName(), QString("file 2.txt"));
    run(Command::LastTab);
    QCOMPARE(currentName(), QString("file 4.txt"));
    run(Command::NextTab);
    QCOMPARE(currentName(), QString("file 1.txt"));
    run(Command::PreviousTab);
    QCOMPARE(currentName(), QString("file 4.txt"));
    run(Command::FirstTab);
    QCOMPARE(currentName(), QString("file 1.txt"));
    QTest::keyClick(m_window->windowHandle(), Qt::Key_3, Qt::ControlModifier | Qt::KeypadModifier);
    QCOMPARE(currentName(), QString("file 3.txt"));
}

void TestTabs::theSubmenuMoves()
{
    open(4);
    run(Command::MoveTabForward);  // the last one already
    QCOMPARE(names(), QString("1234"));
    run(Command::MoveTabBackward);
    QCOMPARE(names(), QString("1243"));
    run(Command::MoveTabToStart);
    QCOMPARE(names(), QString("4123"));
    run(Command::MoveTabForward);
    QCOMPARE(names(), QString("1423"));
    run(Command::MoveTabToEnd);
    QCOMPARE(names(), QString("1234"));
    QCOMPARE(currentName(), QString("file 4.txt"));
}

void TestTabs::aColorStaysAndComesBack()
{
    open(2);
    const auto shown = [this](int index) {
        const QRect tab = bar()->tabRect(index);
        return bar()->grab().toImage().pixelColor(tab.left() + 4, tab.center().y());
    };
    const QColor plain = shown(1);
    run(Command::TabColor3);
    const QColor color = m_window->tabCommands()->colors()[2];
    QCOMPARE(shown(1), color);
    run(Command::FirstTab);
    QVERIFY(shown(1) != plain && shown(1) != shown(0));
    start();
    QCOMPARE(tabs()->documents()[1]->tabColor(), 3);
    QCOMPARE(tabs()->documents()[0]->tabColor(), 0);
    run(Command::LastTab);
    run(Command::RemoveTabColor);
    QCOMPARE(shown(1), plain);
}

void TestTabs::colorsAreReadable_data()
{
    QTest::addColumn<bool>("isDark");
    QTest::newRow("light") << false;
    QTest::newRow("dark") << true;
}

void TestTabs::colorsAreReadable()
{
    QFETCH(bool, isDark);
    m_appearance->setTheme(isDark ? Theme::Dark : Theme::Light);
    QCoreApplication::processEvents();
    const QPalette palette = tabs()->palette();
    QTRY_COMPARE(tab_look::contrast(m_window->tabCommands()->colors()[0], Qt::black) < 10, isDark);
    for (const QColor &color : m_window->tabCommands()->colors())
        QVERIFY(tab_look::contrast(color, palette.color(QPalette::WindowText)) >= 4.5);
}

void TestTabs::theTabsHaveTheColorsOfTheTheme_data()
{
    QTest::addColumn<bool>("isDark");
    QTest::newRow("light") << false;
    QTest::newRow("dark") << true;
}

void TestTabs::theTabsHaveTheColorsOfTheTheme()
{
    QFETCH(bool, isDark);
    m_appearance->setTheme(isDark ? Theme::Dark : Theme::Light);
    open(3);
    const ColourTable colours = isDark ? ColourTable::dark() : ColourTable::light();
    const auto check = [&colours](QWidget *drawnOn, const std::function<QRect(int)> &placeOf, bool isDimmed) {
        const QImage picture = drawnOn->grab().toImage();
        for (int index = 0; index < 3; ++index) {
            const QRect tab = placeOf(index);
            QVERIFY(picture.rect().contains(tab));
            QCOMPARE(picture.pixelColor(tab.left() + 5, tab.bottom() - 4), colours.colour(index == 2 || !isDimmed ? ColourRole::SelectedTab : ColourRole::Tab));
        }
    };
    const auto inBar = [this](int index) { return bar()->tabRect(index); };
    const auto onBoard = [this](int index) { return board()->tabRect(index); };
    check(bar(), inBar, true);
    use([](TabSettings &settings) { settings.othersAreDimmed = false; });
    check(bar(), inBar, false);
    use([](TabSettings &settings) { settings.othersAreDimmed = settings.hasRows = true; });
    check(board()->viewport(), onBoard, true);
    use([](TabSettings &settings) { settings.isVertical = true; });
    QTRY_COMPARE(board()->tabRect(0).top(), 0);  // once the column has its height
    check(board()->viewport(), onBoard, true);
}

void TestTabs::theMenuOfATab()
{
    open(3);
    const QPoint place = bar()->tabRect(0).center();
    QContextMenuEvent beside(QContextMenuEvent::Mouse, QPoint(bar()->width() - 2, 5), bar()->mapToGlobal(QPoint(bar()->width() - 2, 5)));
    QCoreApplication::sendEvent(bar(), &beside);
    QVERIFY(menu() == nullptr);
    QContextMenuEvent event(QContextMenuEvent::Mouse, place, bar()->mapToGlobal(place));
    QCoreApplication::sendEvent(bar(), &event);
    QCOMPARE(currentName(), QString("file 1.txt"));
    QVERIFY(menu() != nullptr && menu()->isVisible());
    QVERIFY(item(menu(), "Print...")->isEnabled() && item(menu(), "Rename...")->isEnabled());
    item(menu(), "Copy Name")->trigger();
    QCOMPARE(QGuiApplication::clipboard()->text(), QString("file 1.txt"));
    item(menu(), "Pin")->trigger();
    QVERIFY(tabs()->current()->isPinned());
    item(menu(), "Read-Only")->trigger();
    QVERIFY(tabs()->current()->isReadOnly());
    item(menu(), "Apply Color 2")->trigger();
    QCOMPARE(tabs()->current()->tabColor(), 2);
    menu()->close();
    QTRY_VERIFY(menu() == nullptr);
    QCoreApplication::sendEvent(bar(), &event);
    QVERIFY(item(menu(), "Unpin") != nullptr);
    QVERIFY(item(menu(), "Read-Only")->isChecked());
    item(menu(), "Close All but This")->trigger();
    QCOMPARE(names(), QString("1"));
}

void TestTabs::theMenuKeyOpensTheMenu_data()
{
    QTest::addColumn<int>("key");
    QTest::addColumn<bool>("isBoard");
    QTest::newRow("menu key") << int(Qt::Key_Menu) << false;
    QTest::newRow("Shift+F10") << int(Qt::Key_F10) << false;
    QTest::newRow("menu key, rows") << int(Qt::Key_Menu) << true;
    QTest::newRow("Shift+F10, rows") << int(Qt::Key_F10) << true;
}

void TestTabs::theMenuKeyOpensTheMenu()
{
    QFETCH(int, key);
    QFETCH(bool, isBoard);
    open(2);
    use([isBoard](TabSettings &settings) { settings.hasRows = isBoard; });
    isBoard ? board()->setFocus() : bar()->setFocus();
    if (key == Qt::Key_F10) {
        QTest::keyClick(m_window->windowHandle(), Qt::Key_F10, Qt::ShiftModifier);
    } else {  // what Qt makes of it on a real screen
        QWidget *where = isBoard ? board()->viewport() : static_cast<QWidget *>(bar());
        QContextMenuEvent event(QContextMenuEvent::Keyboard, QPoint(3, 3), where->mapToGlobal(QPoint(3, 3)));
        QCoreApplication::sendEvent(where, &event);
    }
    QVERIFY(menu() != nullptr && menu()->isVisible());
    QCOMPARE(currentName(), QString("file 2.txt"));
}

void TestTabs::middleClickAndDoubleClick_data()
{
    QTest::addColumn<bool>("isBoard");
    QTest::newRow("one row") << false;
    QTest::newRow("several rows") << true;
}

void TestTabs::middleClickAndDoubleClick()
{
    QFETCH(bool, isBoard);
    open(3);
    use([isBoard](TabSettings &settings) { settings.hasRows = isBoard; });
    QWidget *where = isBoard ? board()->viewport() : bar();
    const auto tab = [&](int index) { return isBoard ? board()->tabRect(index) : bar()->tabRect(index); };
    QTest::mouseClick(where, Qt::MiddleButton, {}, tab(1).center());
    QCOMPARE(names(), QString("13"));
    QCOMPARE(tab(1).topLeft(), QPoint(tab(0).right() + 1, tab(0).top()));  // no gap
    QVERIFY(tab(2).isNull());
    QTest::mouseClick(where, Qt::LeftButton, {}, tab(0).center());
    QTest::mouseDClick(where, Qt::LeftButton, {}, tab(0).center());
    QCOMPARE(tabs()->count(), 2);
    QCOMPARE(currentName(), QString("file 1.txt"));
    const QPoint beside(where->width() - 3, tab(0).center().y());
    QTest::mouseClick(where, Qt::LeftButton, {}, beside);
    QTest::mouseDClick(where, Qt::LeftButton, {}, beside);
    QCOMPARE(tabs()->count(), 3);
    QVERIFY(tabs()->current()->isNew());
}

void TestTabs::hiddenTabs()
{
    open(2);
    use([](TabSettings &settings) { settings.isHidden = true; });
    QVERIFY(!bar()->isVisible() && !board()->isVisible());
    QVERIFY(m_window->windowTitle().contains("file 2.txt"));
    use([](TabSettings &settings) { settings.isVertical = true; });
    QVERIFY(!bar()->isVisible() && !board()->isVisible());
    use([](TabSettings &settings) { settings = {}; });
    QVERIFY(bar()->isVisible() && !board()->isVisible());
}

void TestTabs::severalRows()
{
    open(30);
    use([](TabSettings &settings) { settings.hasRows = true; });
    QVERIFY(!bar()->isVisible() && board()->isVisible());
    QCOMPARE(board()->y(), 0);
    QVERIFY(board()->tabRect(29).top() > board()->tabRect(0).top());
    const int high = board()->height();
    for (int index = 0; index < 30; ++index)
        QVERIFY(board()->viewport()->rect().contains(board()->tabRect(index)));
    m_window->resize(1600, 600);
    QCoreApplication::processEvents();
    QVERIFY(board()->height() < high);
    // Not over the whole window: then they scroll, and the current one is in view.
    open(120);
    m_window->resize(500, 400);
    QCoreApplication::processEvents();
    QVERIFY(board()->height() <= m_window->height() / 2);
    run(Command::FirstTab);
    QVERIFY(board()->viewport()->rect().contains(board()->tabRect(0)));
    run(Command::LastTab);
    QVERIFY(board()->viewport()->rect().contains(board()->tabRect(tabs()->count() - 1)));
}

void TestTabs::aColumn()
{
    open(4);
    use([](TabSettings &settings) { settings.hasRows = true; });
    use([](TabSettings &settings) { settings.isVertical = true; });
    QVERIFY(board()->isVisible() && !bar()->isVisible());
    QCOMPARE(board()->width(), tabs()->columnWidth());
    QCOMPARE(board()->tabRect(0).width(), board()->viewport()->width());
    QTRY_COMPARE(board()->tabRect(0).top(), 0);  // once the column has its height
    QCOMPARE(board()->tabRect(1).top(), board()->tabRect(0).bottom() + 1);
    const QPoint text = m_window->textArea()->mapTo(tabs(), QPoint());
    QVERIFY(text.x() >= board()->width());
    QVERIFY(text.y() < 5);  // the border around the text, and no empty row
    QTest::mouseClick(board()->viewport(), Qt::LeftButton, {}, board()->tabRect(2).center());
    QCOMPARE(currentName(), QString("file 3.txt"));
    // The width is dragged, and is there at the next start.
    const QPoint line(board()->mapTo(m_window.get(), QPoint(board()->width() + 1, 100)));
    QWidget *handle = m_window->childAt(line);
    QTest::mousePress(handle, Qt::LeftButton, {}, QPoint(1, 100));
    QTest::mouseMove(handle, QPoint(61, 100));
    QTest::mouseRelease(handle, Qt::LeftButton, {}, QPoint(1, 100));
    const int width = board()->width();
    QVERIFY(width >= 250);
    keepTabSettings(*m_settings, tabs()->settings());
    start();
    QCoreApplication::processEvents();
    QCOMPARE(board()->width(), width);
}

void TestTabs::theButtonsWorkOnTheBoard_data()
{
    QTest::addColumn<bool>("isColumn");
    QTest::newRow("rows") << false;
    QTest::newRow("column") << true;
}

void TestTabs::theButtonsWorkOnTheBoard()
{
    QFETCH(bool, isColumn);
    open(3);
    use([isColumn](TabSettings &settings) { (isColumn ? settings.isVertical : settings.hasRows) = true; });
    QWidget *where = board()->viewport();
    QVERIFY(board()->buttonRect(0, "close").isEmpty() && board()->buttonRect(0, "pin").isEmpty());  // only the active tab has them
    QTest::mouseClick(where, Qt::LeftButton, {}, board()->buttonRect(2, "pin").center());
    QVERIFY(tabs()->current()->isPinned());
    QTest::mouseClick(where, Qt::LeftButton, {}, board()->tabRect(0).center());
    QVERIFY(!board()->buttonRect(2, "pin").isEmpty() && board()->buttonRect(2, "close").isEmpty());
    QTest::mouseClick(where, Qt::LeftButton, {}, board()->buttonRect(0, "close").center());
    QCOMPARE(names(), QString("23"));
    // The dot comes in front of the name.
    m_window->textArea()->send(SCI_INSERTTEXT, 0, reinterpret_cast<Scintilla::sptr_t>("x"));
    QCoreApplication::processEvents();
    const QImage picture = where->grab().toImage();
    const QRect tab = board()->tabRect(0);
    bool hasDot = false;
    for (int x = tab.left(); x < tab.center().x(); ++x)
        hasDot = hasDot || picture.pixelColor(x, tab.center().y()) == QColor(0x50, 0x50, 0xFF);
    QVERIFY(hasDot);
}

void TestTabs::dragging_data()
{
    QTest::addColumn<bool>("isColumn");
    QTest::addColumn<bool>("isLocked");
    QTest::newRow("rows") << false << false;
    QTest::newRow("column") << true << false;
    QTest::newRow("column, locked") << true << true;
}

void TestTabs::dragging()
{
    QFETCH(bool, isColumn);
    QFETCH(bool, isLocked);
    open(3);
    use([=](TabSettings &settings) {
        (isColumn ? settings.isVertical : settings.hasRows) = true;
        settings.isLocked = isLocked;
    });
    QCOMPARE(bar()->isMovable(), !isLocked);
    QWidget *where = board()->viewport();
    const QPoint from = board()->tabRect(0).center();
    const QPoint to = board()->tabRect(2).bottomRight() - QPoint(3, 3);
    QTest::mousePress(where, Qt::LeftButton, {}, from);
    for (const QPoint &place : {(from + to) / 2, board()->tabRect(1).bottomRight() - QPoint(3, 3), to}) {
        QMouseEvent move(QEvent::MouseMove, place, where->mapToGlobal(place), Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(where, &move);
    }
    QTest::mouseRelease(where, Qt::LeftButton, {}, to);
    QCOMPARE(names(), isLocked ? QString("123") : QString("231"));
    QCOMPARE(currentName(), QString("file 1.txt"));
}

void TestTabs::bigAndSmallTabs_data()
{
    QTest::addColumn<int>("scale");
    for (const int scale : {100, 150, 200})
        QTest::addRow("%d%%", scale) << scale;
}

void TestTabs::bigAndSmallTabs()
{
    QFETCH(int, scale);
    open(2);
    m_appearance->setScale(scale);
    QCoreApplication::processEvents();
    const auto size = [scale](int width, int height) { return QSize(width * scale / 100, height * scale / 100); };
    const double text = exactPixelSize(QApplication::font());
    // Small is the default. The names are short, so the smallest width counts.
    QCOMPARE(bar()->tabRect(0).size(), size(120, 28));
    QVERIFY(std::abs(exactPixelSize(bar()->font()) - text * 0.94) < 0.02);
    use([](TabSettings &settings) { settings.isSmall = false; });
    QCOMPARE(bar()->tabRect(0).size(), size(140, 32));
    QCOMPARE(exactPixelSize(bar()->font()), text);
    // The same in several rows; in a column the width is that of the column.
    for (const bool isSmall : {false, true}) {
        use([isSmall](TabSettings &settings) { settings.isSmall = isSmall; settings.hasRows = true; settings.isVertical = false; });
        QCOMPARE(board()->tabRect(0).size(), isSmall ? size(120, 28) : size(140, 32));
        use([](TabSettings &settings) { settings.isVertical = true; });
        QCOMPARE(board()->tabRect(0).size(), QSize(board()->viewport()->width(), size(0, isSmall ? 28 : 32).height()));
    }
}

void TestTabs::nothingTouchesTheBorder_data()
{
    QTest::addColumn<int>("scale");
    QTest::addColumn<bool>("isSmall");
    for (const int scale : {100, 125, 150, 175, 200}) {
        QTest::addRow("small, %d%%", scale) << scale << true;
        QTest::addRow("big, %d%%", scale) << scale << false;
    }
}

void TestTabs::nothingTouchesTheBorder()
{
    QFETCH(int, scale);
    QFETCH(bool, isSmall);
    open(2);
    m_appearance->setScale(scale);
    use([isSmall](TabSettings &settings) { settings.isSmall = isSmall; });
    const int least = 6 * scale / 100;
    for (const QString &name : {QString("a.txt"), QString("a rather long name of a file that is open.txt")}) {
        for (Document *document : tabs()->documents()) {
            document->setPath(m_folder->filePath(name));
            document->setPinned(true);
        }
        m_window->textArea()->send(SCI_INSERTTEXT, 0, reinterpret_cast<Scintilla::sptr_t>("x"));  // the dot
        QCoreApplication::processEvents();
        for (int index = 0; index < bar()->count(); ++index) {
            const QRect tab = bar()->tabRect(index);
            int start = tab.left() + least;
            if (const QWidget *dot = bar()->tabButton(index, QTabBar::LeftSide)) {
                QVERIFY(dot->x() >= start);
                start = dot->geometry().right() + 1;
            }
            const QRect buttons = bar()->tabButton(index, QTabBar::RightSide)->geometry();
            QVERIFY(buttons.right() < tab.right() + 1 - least + 1);
            QVERIFY(buttons.top() >= tab.top() && buttons.bottom() <= tab.bottom());
            QStyleOptionTab look = bar()->lookOf(index);
            look.rect = tab;
            const QRect room = bar()->style()->subElementRect(QStyle::SE_TabBarTabText, &look, bar());
            QVERIFY(room.height() >= bar()->fontMetrics().height());  // else the tails of g and p are cut
            QVERIFY(room.width() >= bar()->fontMetrics().horizontalAdvance(name));
            QVERIFY2(buttons.left() - start >= bar()->fontMetrics().horizontalAdvance(name), qPrintable(name));
        }
    }
}

void TestTabs::longNames_data()
{
    QTest::addColumn<QString>("name");
    QTest::addColumn<int>("longest");
    QTest::addColumn<QString>("shown");
    QTest::newRow("no limit") << "a very long name.txt" << 0 << "a very long name.txt";
    QTest::newRow("short enough") << "name.txt" << 8 << "name.txt";
    QTest::newRow("cut") << "a very long name.txt" << 12 << "a ver....txt";
    QTest::newRow("no extension") << "a very long name" << 8 << "a ver...";
    QTest::newRow("a long extension") << "a.very_long_extension" << 8 << "a.ver...";
    QTest::newRow("no room for dots") << "name.txt" << 2 << "na";
}

void TestTabs::longNames()
{
    QFETCH(QString, name);
    QFETCH(int, longest);
    QFETCH(QString, shown);
    QCOMPARE(tab_look::shortened(name, longest), shown);
    open(1);
    tabs()->current()->setPath(m_folder->filePath(name));
    use([longest](TabSettings &settings) { settings.longestName = longest; });
    QCOMPARE(bar()->tabText(0), shown);
    QVERIFY(bar()->tabToolTip(0).endsWith(name));
}

void TestTabs::onlyPinnedTabsHaveAPin()
{
    open(2);
    const auto hasPin = [this](int index) { return !bar()->tabButton(index, QTabBar::RightSide)->findChild<QToolButton *>("pin")->isHidden(); };
    use([](TabSettings &settings) { settings.onlyPinnedHavePins = true; });
    QVERIFY(!hasPin(0) && !hasPin(1));
    tabs()->documents()[0]->setPinned(true);
    QVERIFY(hasPin(0) && !hasPin(1));
}

void TestTabs::controlTabShowsAList()
{
    open(4);
    run(Command::Tab2);  // used last: 2, 4, 3, 1
    m_window->textArea()->setFocus();
    press(Qt::Key_Tab, Qt::ControlModifier);
    QVERIFY(list()->isVisible());
    QCOMPARE(list()->topLevelItemCount(), 4);
    QCOMPARE(list()->currentItem()->text(0), QString("file 4.txt"));
    QCOMPARE(list()->currentItem()->text(1), QDir::toNativeSeparators(QFileInfo(tabs()->current()->path()).path()));
    QCOMPARE(currentName(), QString("file 2.txt"));
    press(Qt::Key_Tab, Qt::ControlModifier);
    QCOMPARE(list()->currentItem()->text(0), QString("file 3.txt"));
    press(Qt::Key_Backtab, Qt::ControlModifier | Qt::ShiftModifier);
    press(Qt::Key_Down, Qt::ControlModifier);
    press(Qt::Key_Up, Qt::ControlModifier);
    QCOMPARE(list()->currentItem()->text(0), QString("file 4.txt"));
    releaseControl();
    QVERIFY(!list()->isVisible());
    QCOMPARE(currentName(), QString("file 4.txt"));
    press(Qt::Key_Tab, Qt::ControlModifier);  // back to the one before
    releaseControl();
    QCOMPARE(currentName(), QString("file 2.txt"));
    press(Qt::Key_Tab, Qt::ControlModifier);
    press(Qt::Key_Escape, Qt::ControlModifier);
    QVERIFY(!list()->isVisible());
    releaseControl();
    QCOMPARE(currentName(), QString("file 2.txt"));
    press(Qt::Key_Tab, Qt::ControlModifier);
    QTest::mouseClick(list()->viewport(), Qt::LeftButton, {}, list()->visualItemRect(list()->topLevelItem(3)).center());
    QVERIFY(!list()->isVisible());
    QCOMPARE(currentName(), QString("file 1.txt"));
    QCOMPARE(tabs()->current()->bytes(), QByteArray("line of file\n").repeated(40));  // no key came through
}

void TestTabs::controlTabWithoutAList()
{
    open(4);
    use([](TabSettings &settings) { settings.switchesWithList = false; });
    run(Command::Tab2);  // used last: 2, 4, 3, 1
    press(Qt::Key_Tab, Qt::ControlModifier);
    QVERIFY(!list()->isVisible());
    QCOMPARE(currentName(), QString("file 4.txt"));
    press(Qt::Key_Tab, Qt::ControlModifier);
    QCOMPARE(currentName(), QString("file 3.txt"));
    releaseControl();
    press(Qt::Key_Tab, Qt::ControlModifier);
    releaseControl();
    QCOMPARE(currentName(), QString("file 2.txt"));
}

void TestTabs::controlTabInTheOrderOfTheTabs()
{
    open(4);
    use([](TabSettings &settings) {
        settings.switchesWithList = false;
        settings.switchesToRecent = false;
    });
    press(Qt::Key_Tab, Qt::ControlModifier);
    releaseControl();
    QCOMPARE(currentName(), QString("file 1.txt"));
    press(Qt::Key_Backtab, Qt::ControlModifier | Qt::ShiftModifier);
    press(Qt::Key_Backtab, Qt::ControlModifier | Qt::ShiftModifier);
    releaseControl();
    QCOMPARE(currentName(), QString("file 3.txt"));
}

void TestTabs::thePreview()
{
    open(2);
    const TabPreview *preview = m_window->tabCommands()->preview();
    const auto point = [this](int index) { emit bar()->pointedAt(index, QRect(bar()->mapToGlobal(bar()->tabRect(index).topLeft()), bar()->tabRect(index).size())); };
    point(0);
    QTest::qWait(600);
    QVERIFY(!preview->isVisible());  // off at first
    use([](TabSettings &settings) { settings.hasPreviews = true; });
    point(1);
    QTest::qWait(600);
    QVERIFY(!preview->isVisible());  // the active one
    point(0);
    QVERIFY(!preview->isVisible());
    QTRY_VERIFY(preview->isVisible());
    QVERIFY(m_window->rect().contains(preview->geometry()));
    QVERIFY(preview->findChildren<QLabel *>()[1]->text().endsWith("file 1.txt"));
    QCOMPARE(currentName(), QString("file 2.txt"));
    point(-1);
    QVERIFY(!preview->isVisible());
}

QTEST_MAIN(TestTabs)
#include "test_tabs.moc"
