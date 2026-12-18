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
#include "menu_bar_view.h"
#include "preferences.h"
#include "settings/appearance.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/theme.h"
#include "settings_pages/toolbar_and_menus_page.h"
#include "chrono/sections_window/c_settings_window.h"
#include "view/window_modes.h"
#include "tabs/tab_buttons.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QMenu>
#include <QMenuBar>
#include <QPushButton>
#include <QSettings>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTest>
#include <QToolButton>

#include <memory>

// --- Version ------------------------------------------------------------
// test_menu_bar.cpp 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.2.88: Initial release

using namespace chrono_text;

// The menu bar that can be hidden, and the buttons at its right end.
class TestMenuBar : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }
    void init();
    void cleanup();

    void hiddenItComesBackWhileInUse();
    void theKeysOfTheCommandsKeepWorking();
    void itTellsOnceHowToGetItBack();
    void theModesHideIt();
    void theButtons();
    void theListOfOpenFiles();
    void theButtonsStayInANarrowWindow();

private:
    QMenuBar *bar() const { return m_window->menuBar(); }
    bool isShown() const { return bar()->height() > 1; }
    ScintillaEditBase *area() const { return m_window->textArea(); }
    void setLook(bool isShown, bool hasButtons = true) const { m_window->menuBarView()->setLook({.isShown = isShown, .hasButtons = hasButtons}); }
    // As the desktop sends it: to the window, which gives it to the widget with the focus.
    void press(Qt::Key key, Qt::KeyboardModifiers modifiers = {});
    void alt();
    void start();

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
};

void TestMenuBar::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    start();
}

void TestMenuBar::cleanup()
{
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_folder.reset();
    setProgramScale(100);
}

void TestMenuBar::start()
{
    if (m_window)
        QVERIFY(m_window->close());
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.ini"), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), m_folder->filePath("backup"));
    m_window->resize(1200, 400);
    m_window->show();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
}

void TestMenuBar::alt()
{
    QTest::keyPress(m_window->windowHandle(), Qt::Key_Alt, Qt::AltModifier);
    QTest::keyRelease(m_window->windowHandle(), Qt::Key_Alt);
    QCoreApplication::processEvents();
}

void TestMenuBar::press(Qt::Key key, Qt::KeyboardModifiers modifiers)
{
    QWidget *popup = QApplication::activePopupWidget();
    QTest::keyClick((popup != nullptr ? popup : m_window.get())->windowHandle(), key, modifiers);
    QCoreApplication::processEvents();
}

void TestMenuBar::hiddenItComesBackWhileInUse()
{
    QVERIFY(isShown());
    setLook(false);
    QTRY_VERIFY(!isShown());
    alt();
    QTRY_VERIFY(isShown() && bar()->hasFocus());
    QCOMPARE(bar()->activeAction(), bar()->actions().front());
    press(Qt::Key_Escape);
    QTRY_VERIFY(!isShown() && area()->hasFocus());
    press(Qt::Key_F10);
    QTRY_VERIFY(isShown());
    // Until something is chosen.
    press(Qt::Key_Down);
    QTRY_VERIFY(QApplication::activePopupWidget() != nullptr);
    QVERIFY(isShown());
    press(Qt::Key_Return);  // File › New
    QCOMPARE(m_window->documentTabs()->count(), 2);
    QTRY_VERIFY(!isShown() && area()->hasFocus());
    // Alt with the letter of a menu.
    press(Qt::Key_V, Qt::AltModifier);
    QTRY_VERIFY(QApplication::activePopupWidget() != nullptr);
    QVERIFY(isShown());
    QCOMPARE(qobject_cast<QMenu *>(QApplication::activePopupWidget())->title(), QString("&View"));
    QVERIFY(QApplication::activePopupWidget()->y() >= bar()->mapToGlobal(QPoint(0, bar()->height())).y() - 2);  // under the menu bar
    press(Qt::Key_Right);
    QCOMPARE(qobject_cast<QMenu *>(QApplication::activePopupWidget())->title(), bar()->actions()[4]->text());
    press(Qt::Key_Escape);
    press(Qt::Key_Escape);
    QTRY_VERIFY(!isShown());
    setLook(true);
    QTRY_VERIFY(isShown());
}

void TestMenuBar::theKeysOfTheCommandsKeepWorking()
{
    setLook(false);
    QTRY_VERIFY(!isShown());
    press(Qt::Key_N, Qt::ControlModifier);
    QCOMPARE(m_window->documentTabs()->count(), 2);
    press(Qt::Key_W, Qt::ControlModifier);
    QCOMPARE(m_window->documentTabs()->count(), 1);
}

void TestMenuBar::itTellsOnceHowToGetItBack()
{
    {
        Preferences preferences(*m_window, *m_appearance, *m_settings);
        emit m_window->toolbarSettingsAsked();
        auto *page = preferences.window()->findChild<ToolbarAndMenusPage *>();
        page->menuBarBox()->setChecked(false);
        QTRY_VERIFY(!isShown());
        page->tabButtonsBox()->setChecked(false);
        QVERIFY(page->hasChanges());
        QVERIFY(m_window->statusBar()->currentMessage().isEmpty());
        preferences.window()->okButton()->click();
        QVERIFY(m_window->statusBar()->currentMessage().contains("Alt or F10"));
    }
    m_window->statusBar()->clearMessage();
    m_window->menuBarView()->keepLook();
    QVERIFY(m_window->statusBar()->currentMessage().isEmpty());
    start();
    QTRY_VERIFY(!isShown());
    QVERIFY(!m_window->menuBarView()->look().hasButtons);
}

void TestMenuBar::theModesHideIt()
{
    setLook(false);
    m_window->actionFor(Command::FullScreen)->trigger();
    m_window->actionFor(Command::FullScreen)->trigger();
    QCoreApplication::processEvents();
    QVERIFY(!isShown());  // it was hidden before
    setLook(true);
    m_window->actionFor(Command::FullScreen)->trigger();
    QTRY_VERIFY(!isShown());
    m_window->actionFor(Command::FullScreen)->trigger();
    QTRY_VERIFY(isShown());
}

void TestMenuBar::theButtons()
{
    const TabButtons *buttons = m_window->tabButtons();
    QVERIFY(buttons->isVisible() && buttons->geometry().right() >= m_window->width() - 5);
    QVERIFY(buttons->geometry().bottom() <= bar()->height());
    QCOMPARE(buttons->newButton()->toolTip(), QString("New (Ctrl+N)"));
    QTest::mouseClick(buttons->newButton(), Qt::LeftButton);
    QCOMPARE(m_window->documentTabs()->count(), 2);
    QVERIFY(area()->hasFocus());
    QTest::mouseClick(buttons->closeButton(), Qt::LeftButton);
    QCOMPARE(m_window->documentTabs()->count(), 1);
    setLook(true, false);
    QVERIFY(!buttons->isVisible());
    setLook(true, true);
    QCoreApplication::processEvents();
    QVERIFY(buttons->isVisible() && buttons->geometry().right() >= m_window->width() - 5);
}

void TestMenuBar::theListOfOpenFiles()
{
    m_window->fileCommands()->newFile();
    Document *third = m_window->fileCommands()->newFile();
    QCOMPARE(m_window->documentTabs()->current(), third);
    const auto list = [this] {
        m_window->tabButtons()->listButton()->click();
        return qobject_cast<QMenu *>(QApplication::activePopupWidget());
    };
    QMenu *menu = list();
    QVERIFY(menu != nullptr);
    QStringList names;
    for (const QAction *item : menu->actions())
        names += item->text() + (item->isChecked() ? "*" : "");
    QCOMPARE(names, QStringList({"new 1", "new 2", "new 3*"}));
    menu->actions()[1]->trigger();
    menu->close();
    QCOMPARE(m_window->documentTabs()->current()->displayName(), QString("new 2"));
    QVERIFY(area()->hasFocus());
}

void TestMenuBar::theButtonsStayInANarrowWindow()
{
    m_window->resize(320, 300);
    QCoreApplication::processEvents();
    QCOMPARE(m_window->width(), 320);
    const TabButtons *buttons = m_window->tabButtons();
    QVERIFY(buttons->isVisible());
    QVERIFY(buttons->x() >= 0 && buttons->geometry().right() <= 320 && buttons->geometry().right() >= 310);
    // The first menu still shows, and stops before the buttons.
    QVERIFY(bar()->actionGeometry(bar()->actions().front()).right() < buttons->x());
}

QTEST_MAIN(TestMenuBar)
#include "test_menu_bar.moc"
