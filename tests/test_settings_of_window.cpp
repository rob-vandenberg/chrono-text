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
#include "chrono/dialog/c_window_blocker.h"
#include "application_setup.h"
#include "chrono/dialog/c_dialog_box.h"
#include "dialog_boxes.h"
#include "documents/document.h"
#include "documents/document_status_bar.h"
#include "documents/document_tab_bar.h"
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "documents/status_bar_menu.h"
#include "main_window.h"
#include "menu_table.h"
#include "preferences.h"
#include "search/finder.h"
#include "settings/appearance.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/theme.h"
#include "settings_pages/tabs_page.h"
#include "settings_pages/toolbar_and_menus_page.h"
#include "chrono/sections_window/c_settings_window.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QFile>
#include <QLabel>
#include <QPushButton>
#include <QSettings>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTimer>
#include <QToolButton>
#include <QtTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_settings_of_window.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v1.3.181: Smaller tabs
// v1.2.174: Paths are shown as Windows writes them
// v1.2.156: The boxes are a CDialogBox
// v1.0.133: Uses the Chrono C++ library
// v0.3.128: Multi-instance after Tabs; the tray and sounds moved away
// v0.2.125: Mute all sounds works
// v0.2.117: Localization stands between Search and Languages
// v0.2.116: The boxes of the status bar work at once
// v0.2.98: Toolbar and menus stands before Tabs
// v0.2.88: The menu bar and the panels that open again
// v0.2.87: The toolbar works
// v0.2.84: The preview at the document map
// v0.2.82: The settings of the tabs that work now
// v0.1.67: Inactive tabs without room for buttons
// v0.1.60: The page Edit theme is gone
// v0.1.57: The sub-sections Styles and File types; the new grey settings
// v0.1.55: The section Files
// v0.1.54: Initial release

using namespace chrono_text;

namespace {

// Answers the next question with the button of this text.
void answerNext(QObject *context, const QString &button)
{
    QTimer::singleShot(0, context, [button] {
        auto *box = qobject_cast<CDialogBox *>(CWindowBlocker::current());
        QVERIFY(box != nullptr);
        for (QPushButton *each : buttonsOf(*box)) {
            if (each->text().remove('&') == button) {
                each->click();
                return;
            }
        }
        box->reject();
        QFAIL("no such button");
    });
}

} // namespace

class TestSettingsOfWindow : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void thePagesStandUnderWindow();
    void whatComesLaterIsGrey();
    void onlyTheActiveTabHasItsButtons();
    void aPinnedTabKeepsItsPin();
    void anInactiveTabHasNoRoomForButtons();
    void theTitleStandsInTheCenter();
    void theButtonsCanBeSwitchedOff();
    void theButtonsOnEveryTab();
    void theBarAndTheColorOfTheOthers();
    void aDoubleClickCloses();
    void aDoubleClickAsksAboutUnsavedText();
    void aDoubleClickNeedsBothClicksOnTheTab();
    void theSecondClickIsNotOneOnAButton();
    void closingTheLastTabLeaves_data();
    void closingTheLastTabLeaves();
    void cancelStaysInTheProgram();
    void theStatusBarHidesAndTellsItsMessages();
    void theBoxesAreThoseOfTheStatusBarMenu();
    void theTitleHasOnlyTheFileName();
    void everythingIsKeptForTheNextStart();
    void discardAndRestoreDefaults();

private:
    void startProgram();
    void endProgram();
    TabsPage *tabsPage();
    ToolbarAndMenusPage *menusPage();
    DocumentTabs *tabs() const { return m_window->documentTabs(); }
    DocumentTabBar *bar() const { return tabs()->tabBar(); }
    QToolButton *button(int tab, const char *name) const { return bar()->tabButton(tab, QTabBar::RightSide)->findChild<QToolButton *>(name); }
    bool has(int tab, const char *name) const { return !button(tab, name)->isHidden(); }
    void newTabs(int count);
    void doubleClick(int tab);
    void pointAt(int tab);

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
    std::unique_ptr<Preferences> m_preferences;
};

void TestSettingsOfWindow::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    setUpApplication();
    QApplication::setQuitOnLastWindowClosed(false);
}

void TestSettingsOfWindow::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    startProgram();
}

void TestSettingsOfWindow::cleanup()
{
    endProgram();
    m_folder.reset();
}

void TestSettingsOfWindow::startProgram()
{
    endProgram();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.conf"), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), m_folder->filePath("backup"));
    m_preferences = std::make_unique<Preferences>(*m_window, *m_appearance, *m_settings);
    m_window->resize(900, 600);
    m_window->show();
}

void TestSettingsOfWindow::endProgram()
{
    if (m_preferences != nullptr && m_preferences->window() != nullptr)
        m_preferences->window()->closeWithoutAsking();
    m_preferences.reset();
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    setProgramScale(100);
}

TabsPage *TestSettingsOfWindow::tabsPage()
{
    m_preferences->open();
    return m_preferences->window()->findChild<TabsPage *>();
}

ToolbarAndMenusPage *TestSettingsOfWindow::menusPage()
{
    m_preferences->open();
    return m_preferences->window()->findChild<ToolbarAndMenusPage *>();
}

void TestSettingsOfWindow::newTabs(int count)
{
    while (tabs()->count() < count)
        m_window->actionFor(Command::New)->trigger();
    QCoreApplication::processEvents();
}

void TestSettingsOfWindow::doubleClick(int tab)
{
    const QPoint place = bar()->tabRect(tab).center();
    QTest::mouseClick(bar(), Qt::LeftButton, {}, place);
    QTest::mouseDClick(bar(), Qt::LeftButton, {}, place);
}

void TestSettingsOfWindow::pointAt(int tab)
{
    const QPointF place = tab < 0 ? QPointF(-1, -1) : QPointF(bar()->tabRect(tab).center());
    QHoverEvent move(tab < 0 ? QEvent::HoverLeave : QEvent::HoverMove, place, bar()->mapToGlobal(place), place);
    QApplication::sendEvent(bar(), &move);
}

void TestSettingsOfWindow::thePagesStandUnderWindow()
{
    m_preferences->open();
    const CSettingsWindow *window = m_preferences->window();
    QCOMPARE(window->section(12)->title(), QString("Window"));
    QCOMPARE(window->section(13)->title(), QString("Toolbar and menus"));
    QCOMPARE(window->section(14)->title(), QString("Tabs"));
    QCOMPARE(window->section(15)->title(), QString("Multi-instance"));
    QCOMPARE(window->section(16)->title(), QString("Files"));
    const auto headings = [window](int section) {
        QStringList all;
        for (int group = 0; group < window->section(section)->groupCount(); ++group)
            all << window->section(section)->groupHeading(group)->text();
        return all;
    };
    QCOMPARE(headings(14), QStringList({"Tab bar", "The active tab", "Buttons", "Closing", "Ctrl+Tab", "Preview"}));
    QCOMPARE(headings(13), QStringList({"Toolbar", "Menu bar", "Status bar", "Title bar", "Side panels that open again at the next start"}));
    QCOMPARE(headings(15), QStringList({"More than one instance", "System tray"}));
}

void TestSettingsOfWindow::whatComesLaterIsGrey()
{
    QStringList works;
    for (const QWidget *page : {static_cast<QWidget *>(tabsPage()), static_cast<QWidget *>(menusPage())}) {
        for (const QCheckBox *box : page->findChildren<QCheckBox *>()) {
            if (box->isEnabledTo(page))
                works << box->text() + (box->isChecked() ? " on" : " off");
        }
    }
    QCOMPARE(works, QStringList({"Hide off", "Several rows off", "Vertical off", "Small tabs on", "Lock the order off", "The other set of state icons off", "Draw a colored bar on it on", "Give the other tabs another color on", "Close button on", "Pin button on", "Only the pin of pinned tabs off", "Show buttons on inactive tabs off",
                                 "Double click closes a tab off", "Closing the last tab leaves the program off", "Show a list on", "Most recently used first on", "When pointing at a tab off", "At the document map off", "Show the toolbar on", "Show the menu bar on", "Show the buttons for a new tab, the list of tabs and closing the tab on", "Show the status bar on", "Text type on",
                                 "Length on", "Position on", "Line endings on", "Encoding on", "Edit mode on", "Only the file name off", "Clipboard History off", "Document List off", "Character Panel off", "Folder as Workspace off", "Document Map off", "Function List off"}));
}

void TestSettingsOfWindow::onlyTheActiveTabHasItsButtons()
{
    newTabs(3);
    QVERIFY(has(2, "close") && has(2, "pin"));
    QVERIFY(!has(0, "close") && !has(0, "pin") && !has(1, "close") && !has(1, "pin"));
    bar()->setCurrentIndex(0);
    QVERIFY(has(0, "close") && has(0, "pin") && !has(2, "close") && !has(2, "pin"));
}

void TestSettingsOfWindow::aPinnedTabKeepsItsPin()
{
    newTabs(2);
    button(1, "pin")->click();
    bar()->setCurrentIndex(0);
    QVERIFY(has(1, "pin"));
    QVERIFY(!has(1, "close"));
}

void TestSettingsOfWindow::anInactiveTabHasNoRoomForButtons()
{
    newTabs(3);
    for (Document *document : tabs()->documents())
        document->setPath(m_folder->filePath("a rather long name of a file.txt"));  // wider than the smallest tab
    const auto width = [this](int tab) { return bar()->tabRect(tab).width(); };
    const int active = width(2);
    const int inactive = width(0);
    const int oneButton = button(2, "pin")->sizeHint().width();
    QVERIFY(active >= inactive + 2 * oneButton);
    pointAt(0);
    QVERIFY(!has(0, "close") && !has(0, "pin"));
    QCOMPARE(width(0), inactive);
    bar()->setCurrentIndex(0);
    QCOMPARE(width(0), active);
    QCOMPARE(width(2), inactive);
    button(0, "pin")->click();
    bar()->setCurrentIndex(1);
    QVERIFY(width(0) >= inactive + oneButton && width(0) < active);  // the pin only
    tabsPage()->otherButtonsBox()->setChecked(true);
    QCOMPARE(QList<int>({width(0), width(1), width(2)}), QList<int>({active, active, active}));
}

void TestSettingsOfWindow::theTitleStandsInTheCenter()
{
    newTabs(2);
    tabs()->documents()[0]->setPath(m_folder->filePath("nnnnn"));  // as much empty room at its left as at its right; a digit has more at its right
    for (const int scale : {100, 150, 200}) {
        chrono_text::setProgramScale(scale);
        QCoreApplication::processEvents();
        const QImage image = bar()->grab().toImage();
        const QRect tab = bar()->tabRect(0).adjusted(3, 3, -3, -3);  // without its border
        const QColor background = image.pixelColor(tab.topLeft());
        int first = tab.right();
        int last = tab.left();
        for (int x = tab.left(); x <= tab.right(); ++x) {
            for (int y = tab.top(); y <= tab.bottom(); ++y) {
                if (std::abs(image.pixelColor(x, y).lightness() - background.lightness()) > 60) {
                    first = std::min(first, x);
                    last = std::max(last, x);
                }
            }
        }
        QVERIFY(first < last);
        const int left = first - tab.left();
        const int right = tab.right() - last;
        QVERIFY2(std::abs(left - right) <= 2 * scale / 100, qPrintable(QString("%1%: %2 and %3").arg(scale).arg(left).arg(right)));
    }
    chrono_text::setProgramScale(100);
}

void TestSettingsOfWindow::theButtonsCanBeSwitchedOff()
{
    newTabs(2);
    for (Document *document : tabs()->documents())
        document->setPath(m_folder->filePath("a rather long name of a file.txt"));  // wider than the smallest tab
    TabsPage *page = tabsPage();
    const int both = bar()->tabRect(1).width();
    page->pinButtonBox()->setChecked(false);
    QVERIFY(!has(1, "pin") && has(1, "close"));
    const int one = bar()->tabRect(1).width();
    QVERIFY(one < both);
    page->closeButtonBox()->setChecked(false);
    QVERIFY(!has(1, "pin") && !has(1, "close"));
    QVERIFY(bar()->tabRect(1).width() < one);
    QVERIFY(!page->otherButtonsBox()->isEnabled());
    page->pinButtonBox()->setChecked(true);
    page->closeButtonBox()->setChecked(true);
    QVERIFY(page->otherButtonsBox()->isEnabled());
    QCOMPARE(bar()->tabRect(1).width(), both);
}

void TestSettingsOfWindow::theButtonsOnEveryTab()
{
    newTabs(3);
    tabsPage()->otherButtonsBox()->setChecked(true);
    for (int tab = 0; tab < 3; ++tab)
        QVERIFY(has(tab, "close") && has(tab, "pin"));
    newTabs(4);
    QVERIFY(has(0, "close") && has(3, "close"));
}

void TestSettingsOfWindow::theBarAndTheColorOfTheOthers()
{
    newTabs(2);
    const auto colorAt = [this](int tab, bool isTop) {
        const QImage image = bar()->grab().toImage();
        const QRect place = bar()->tabRect(tab);
        return image.pixelColor(place.left() + 6, isTop ? place.top() + 1 : place.bottom() - 4);
    };
    const QColor barColor = bar()->palette().color(QPalette::Highlight);
    QCOMPARE(colorAt(1, true), barColor);
    QVERIFY(colorAt(0, false) != colorAt(1, false));
    tabsPage()->barBox()->setChecked(false);
    QVERIFY(colorAt(1, true) != barColor);
    tabsPage()->dimmedBox()->setChecked(false);
    QCOMPARE(colorAt(0, false), colorAt(1, false));
    tabsPage()->barBox()->setChecked(true);
    QCOMPARE(colorAt(1, true), barColor);
}

void TestSettingsOfWindow::aDoubleClickCloses()
{
    newTabs(3);
    doubleClick(0);
    QCOMPARE(tabs()->count(), 3);  // off at first
    tabsPage()->doubleClickBox()->setChecked(true);
    const Document *gone = tabs()->documents()[0];
    doubleClick(0);
    QCOMPARE(tabs()->count(), 2);
    QVERIFY(tabs()->documents()[0] != gone);
}

void TestSettingsOfWindow::aDoubleClickAsksAboutUnsavedText()
{
    newTabs(2);
    tabsPage()->doubleClickBox()->setChecked(true);
    tabs()->documents()[1]->textArea()->send(SCI_INSERTTEXT, 0, reinterpret_cast<Scintilla::sptr_t>("kept"));
    answerNext(this, "Cancel");
    doubleClick(1);
    QCOMPARE(tabs()->count(), 2);
    QCOMPARE(tabs()->documents()[1]->bytes(), QByteArray("kept"));
}

void TestSettingsOfWindow::aDoubleClickNeedsBothClicksOnTheTab()
{
    newTabs(3);
    tabsPage()->doubleClickBox()->setChecked(true);
    const QPoint place = bar()->tabRect(0).center();
    QTest::mouseClick(bar(), Qt::LeftButton, {}, place);
    button(0, "close")->click();  // the next tab comes under the mouse
    QCOMPARE(tabs()->count(), 2);
    QTest::mouseDClick(bar(), Qt::LeftButton, {}, place);
    QCOMPARE(tabs()->count(), 2);
}

void TestSettingsOfWindow::theSecondClickIsNotOneOnAButton()
{
    newTabs(3);
    // The first click makes the tab the active one: its close button comes under the mouse, which stands still.
    const auto twice = [this](int tab) {
        const QPointF place = bar()->mapToGlobal(QPointF(bar()->tabRect(tab).center()));
        const auto send = [place](QWidget *to, QEvent::Type type, quint64 time) {
            QMouseEvent event(type, to->mapFromGlobal(place), place, Qt::LeftButton, type == QEvent::MouseButtonRelease ? Qt::NoButton : Qt::LeftButton, {});
            event.setTimestamp(time);
            QApplication::sendEvent(to, &event);
        };
        constexpr quint64 now = 1'000'000;
        send(bar(), QEvent::MouseButtonPress, now);
        send(bar(), QEvent::MouseButtonRelease, now + 50);
        QCOMPARE(bar()->currentIndex(), tab);
        QToolButton *close = button(tab, "close");
        send(close, QEvent::MouseButtonDblClick, now + 150);
        send(close, QEvent::MouseButtonRelease, now + 200);
        QCoreApplication::processEvents();
    };
    twice(1);
    QCOMPARE(tabs()->count(), 3);
    tabsPage()->doubleClickBox()->setChecked(true);
    const Document *gone = tabs()->documents()[0];
    twice(0);
    QCOMPARE(tabs()->count(), 2);
    QVERIFY(tabs()->documents()[0] != gone);
    button(bar()->currentIndex(), "close")->click();  // one click of its own does
    QCOMPARE(tabs()->count(), 1);
}

void TestSettingsOfWindow::closingTheLastTabLeaves_data()
{
    QTest::addColumn<int>("command");
    QTest::addColumn<int>("count");
    QTest::newRow("Close, the empty new tab") << static_cast<int>(Command::Close) << 1;
    QTest::newRow("Close All") << static_cast<int>(Command::CloseAll) << 3;
    QTest::newRow("Close All but Pinned") << static_cast<int>(Command::CloseAllButPinned) << 2;
    QTest::newRow("Close All Unchanged") << static_cast<int>(Command::CloseAllUnchanged) << 1;
}

void TestSettingsOfWindow::closingTheLastTabLeaves()
{
    QFETCH(int, command);
    QFETCH(int, count);
    newTabs(count);
    m_window->actionFor(static_cast<Command>(command))->trigger();
    QCoreApplication::processEvents();
    QVERIFY(m_window->isVisible());  // off at first: a new tab instead
    newTabs(count);
    tabsPage()->lastTabBox()->setChecked(true);
    m_preferences->window()->okButton()->click();
    if (count > 1) {  // a tab left: the program stays
        m_window->actionFor(Command::Close)->trigger();
        QCoreApplication::processEvents();
        QVERIFY(m_window->isVisible());
    }
    m_window->actionFor(static_cast<Command>(command))->trigger();
    QTRY_VERIFY(!m_window->isVisible());
    startProgram();
    QCOMPARE(tabs()->count(), 1);
    QVERIFY(tabs()->current()->isEmptyUnchangedNew());
}

void TestSettingsOfWindow::cancelStaysInTheProgram()
{
    tabsPage()->lastTabBox()->setChecked(true);
    m_preferences->window()->okButton()->click();
    m_window->textArea()->send(SCI_INSERTTEXT, 0, reinterpret_cast<Scintilla::sptr_t>("kept"));
    answerNext(this, "Cancel");
    m_window->actionFor(Command::Close)->trigger();
    QCoreApplication::processEvents();
    QVERIFY(m_window->isVisible());
    QCOMPARE(tabs()->current()->bytes(), QByteArray("kept"));
    answerNext(this, "No");
    button(0, "close")->click();
    QTRY_VERIFY(!m_window->isVisible());
}

void TestSettingsOfWindow::theStatusBarHidesAndTellsItsMessages()
{
    const QStatusBar *statusBar = m_window->statusBar();
    ToolbarAndMenusPage *page = menusPage();
    page->statusBarBox()->setChecked(false);
    QVERIFY(!statusBar->isVisible());
    for (const QCheckBox *box : page->partBoxes())
        QVERIFY(!box->isEnabled());
    m_window->statusBar()->showMessage("told", 200);
    QVERIFY(statusBar->isVisible());
    QTRY_VERIFY(!statusBar->isVisible());
    // The text doesn't move while it comes and goes.
    m_window->textArea()->send(SCI_SETTEXT, 0, reinterpret_cast<Scintilla::sptr_t>(QByteArray(300, '\n').constData()));
    m_window->textArea()->send(SCI_SETFIRSTVISIBLELINE, 100);
    QCoreApplication::processEvents();
    m_window->statusBar()->showMessage("told");
    QCoreApplication::processEvents();
    QCOMPARE(m_window->textArea()->send(SCI_GETFIRSTVISIBLELINE), 100);
    m_window->statusBar()->clearMessage();
    QCoreApplication::processEvents();
    QCOMPARE(m_window->textArea()->send(SCI_GETFIRSTVISIBLELINE), 100);
    QVERIFY(!statusBar->isVisible());
    page->statusBarBox()->setChecked(true);
    QVERIFY(statusBar->isVisible());
    QVERIFY(page->partBoxes().front()->isEnabled());
}

void TestSettingsOfWindow::theBoxesAreThoseOfTheStatusBarMenu()
{
    StatusBarMenu *menu = m_window->documentStatusBar()->boxes();
    ToolbarAndMenusPage *page = menusPage();
    QStringList texts;
    for (const QCheckBox *box : page->partBoxes())
        texts << box->text();
    menu->popup(QPoint(0, 0));
    for (int index = 0; index < menu->actions().size(); ++index)
        QCOMPARE(menu->actions()[index]->text(), texts[index]);
    QCOMPARE(texts, QStringList({"Text type", "Length", "Position", "Line endings", "Encoding", "Edit mode"}));
    // From the menu to the page: kept at once, and no change of the page.
    menu->actions()[1]->trigger();
    QVERIFY(!page->partBoxes()[1]->isChecked());
    QVERIFY(!page->hasChanges());
    QCOMPARE(m_settings->value("status-bar/length").toBool(), false);
    menu->close();
    // From the page to the menu and the status bar at once; kept by Apply.
    page->partBoxes()[4]->setChecked(false);
    QVERIFY(!menu->actions()[4]->isChecked());
    QVERIFY(!menu->isShown(StatusBarMenu::sections()[4].first));
    QVERIFY(page->hasChanges());
    QVERIFY(m_settings->value("status-bar/encoding", true).toBool());
    page->revert();
    QVERIFY(menu->actions()[4]->isChecked());
    QVERIFY(!menu->actions()[1]->isChecked());
    page->partBoxes()[4]->setChecked(false);
    m_preferences->window()->applyButton()->click();
    QVERIFY(!m_settings->value("status-bar/encoding", true).toBool());
}

void TestSettingsOfWindow::theTitleHasOnlyTheFileName()
{
    const QString path = m_folder->filePath("notes.txt");
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("text");
    file.close();
    m_window->fileCommands()->openPaths({path});
    QCOMPARE(m_window->windowTitle(), shownPath(path) + " - Chrono Text");
    menusPage()->titleBox()->setChecked(true);
    QCOMPARE(m_window->windowTitle(), QString("notes.txt - Chrono Text"));
    m_window->textArea()->send(SCI_INSERTTEXT, 0, reinterpret_cast<Scintilla::sptr_t>("x"));
    QCOMPARE(m_window->windowTitle(), QString("*notes.txt - Chrono Text"));
    menusPage()->titleBox()->setChecked(false);
    QCOMPARE(m_window->windowTitle(), "*" + shownPath(path) + " - Chrono Text");
}

void TestSettingsOfWindow::everythingIsKeptForTheNextStart()
{
    TabsPage *page = tabsPage();
    for (QCheckBox *box : {page->barBox(), page->dimmedBox(), page->closeButtonBox()})
        box->setChecked(false);
    for (QCheckBox *box : {page->otherButtonsBox(), page->doubleClickBox(), page->lastTabBox()})
        box->setChecked(true);
    menusPage()->statusBarBox()->setChecked(false);
    menusPage()->titleBox()->setChecked(true);
    m_preferences->window()->okButton()->click();
    startProgram();
    const TabSettings kept = tabs()->settings();
    const TabSettings wanted{false, false, false, true, true, true, true};
    QVERIFY(kept == wanted);
    QVERIFY(!m_window->statusBar()->isVisible());
    QVERIFY(m_window->hasShortTitle());
    newTabs(2);
    QVERIFY(has(0, "pin") && !has(0, "close"));
    QVERIFY(!tabsPage()->barBox()->isChecked() && !tabsPage()->hasChanges() && !menusPage()->hasChanges());
}

void TestSettingsOfWindow::discardAndRestoreDefaults()
{
    newTabs(2);
    tabsPage()->closeButtonBox()->setChecked(false);
    menusPage()->statusBarBox()->setChecked(false);
    menusPage()->titleBox()->setChecked(true);
    answerNext(this, "Discard");
    m_preferences->window()->cancelButton()->click();
    QVERIFY(tabs()->settings() == TabSettings());
    QVERIFY(has(1, "close"));
    QVERIFY(m_window->statusBar()->isVisible());
    QVERIFY(!m_window->hasShortTitle());
    tabsPage()->pinButtonBox()->setChecked(false);
    menusPage()->partBoxes()[0]->setChecked(false);
    menusPage()->statusBarBox()->setChecked(false);
    tabsPage()->restoreDefaults();
    menusPage()->restoreDefaults();
    QVERIFY(tabs()->settings() == TabSettings());
    QVERIFY(m_window->statusBar()->isVisible());
    QVERIFY(menusPage()->partBoxes()[0]->isChecked());
    QVERIFY(!tabsPage()->hasChanges() && !menusPage()->hasChanges());
}

QTEST_MAIN(TestSettingsOfWindow)
#include "test_settings_of_window.moc"

