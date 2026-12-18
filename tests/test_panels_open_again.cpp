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
#include "document_list/document_list_panel.h"
#include "document_map/document_map_panel.h"
#include "function_list/function_list_panel.h"
#include "workspace/workspace_panel.h"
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
// test_panels_open_again.cpp 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.2.88: Initial release

using namespace chrono_text;

// The panels that open again at the next start: Window › Toolbar and menus, Side panels.
class TestPanelsOpenAgain : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }
    void init();
    void cleanup();

    void withoutATickTheyStayClosed();
    void withATickTheyOpenAgain();
    void theOneInFrontIsInFrontAgain();
    void aLooseOneComesBackLoose();
    void leftInAMode();
    void theirSettings();

private:
    void run(Command command) const { m_window->actionFor(command)->trigger(); }
    bool hasTextTheKeyboard() const { return m_window->textArea()->hasFocus(); }
    void start();

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
};

void TestPanelsOpenAgain::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    start();
}

void TestPanelsOpenAgain::cleanup()
{
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_folder.reset();
    setProgramScale(100);
}

void TestPanelsOpenAgain::start()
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

void TestPanelsOpenAgain::withoutATickTheyStayClosed()
{
    run(Command::DocumentList);
    start();
    QTest::qWait(100);
    for (const DockPanel *panel : m_window->reopeningPanels())
        QVERIFY(!panel->isVisible() && !panel->reopens());
}

void TestPanelsOpenAgain::withATickTheyOpenAgain()
{
    for (DockPanel *panel : m_window->reopeningPanels()) {
        panel->setReopens(true);
        panel->keepReopens();
    }
    run(Command::DocumentList);
    run(Command::FunctionList);
    m_window->resizeDocks({m_window->documentListPanel(), m_window->functionListPanel()}, {230, 310}, Qt::Horizontal);
    QCoreApplication::processEvents();
    start();
    QVERIFY(m_window->textArea()->isVisible());
    QTRY_VERIFY(m_window->documentListPanel()->isVisible() && m_window->functionListPanel()->isVisible());
    QVERIFY(!m_window->workspacePanel()->isVisible() && !m_window->documentMapPanel()->isVisible());
    QTRY_COMPARE(m_window->documentListPanel()->width(), 230);
    QTRY_COMPARE(m_window->functionListPanel()->width(), 310);
    QVERIFY(m_window->actionFor(Command::FunctionList)->isChecked());
    QVERIFY(hasTextTheKeyboard());
    // Closed, it stays closed.
    run(Command::FunctionList);
    start();
    QTRY_VERIFY(m_window->documentListPanel()->isVisible());
    QVERIFY(!m_window->functionListPanel()->isVisible());
}

void TestPanelsOpenAgain::theOneInFrontIsInFrontAgain()
{
    for (DockPanel *panel : m_window->reopeningPanels()) {
        panel->setReopens(true);
        panel->keepReopens();
    }
    run(Command::FunctionList);
    run(Command::DocumentMap);
    m_window->functionListPanel()->raise();
    QTRY_VERIFY(!m_window->functionListPanel()->visibleRegion().isEmpty());
    start();
    QTRY_VERIFY(m_window->functionListPanel()->isVisible() && m_window->documentMapPanel()->isVisible());
    QTRY_VERIFY(!m_window->functionListPanel()->visibleRegion().isEmpty());
    QVERIFY(m_window->documentMapPanel()->visibleRegion().isEmpty());
}

void TestPanelsOpenAgain::aLooseOneComesBackLoose()
{
    DockPanel *panel = m_window->documentListPanel();
    panel->setReopens(true);
    panel->keepReopens();
    run(Command::DocumentList);
    panel->looseButton()->click();
    panel->resize(260, 210);
    QCoreApplication::processEvents();
    start();
    panel = m_window->documentListPanel();
    QTRY_VERIFY(panel->isVisible());
    QVERIFY(panel->isFloating());
    QCOMPARE(panel->size(), QSize(260, 210));
}

void TestPanelsOpenAgain::leftInAMode()
{
    for (DockPanel *panel : m_window->reopeningPanels()) {
        panel->setReopens(true);
        panel->keepReopens();
    }
    run(Command::DocumentList);
    run(Command::FunctionList);
    run(Command::DocumentMap);
    m_window->functionListPanel()->raise();
    QTRY_VERIFY(!m_window->functionListPanel()->visibleRegion().isEmpty());
    run(Command::FullScreen);
    QVERIFY(!m_window->documentListPanel()->isVisible());
    start();
    QTRY_VERIFY(m_window->documentListPanel()->isVisible() && m_window->documentMapPanel()->isVisible());
    QTRY_VERIFY(!m_window->functionListPanel()->visibleRegion().isEmpty());
    QVERIFY(m_window->documentMapPanel()->visibleRegion().isEmpty());
}

void TestPanelsOpenAgain::theirSettings()
{
    Preferences preferences(*m_window, *m_appearance, *m_settings);
    emit m_window->toolbarSettingsAsked();
    auto *page = preferences.window()->findChild<ToolbarAndMenusPage *>();
    QStringList names;
    for (const QCheckBox *box : page->panelBoxes()) {
        QVERIFY(box->isEnabled() && !box->isChecked());
        names += box->text();
    }
    QCOMPARE(names, QStringList({"Clipboard History", "Document List", "Character Panel", "Folder as Workspace", "Document Map", "Function List"}));
    page->panelBoxes()[5]->setChecked(true);
    QVERIFY(m_window->functionListPanel()->reopens() && page->hasChanges());
    page->revert();
    QVERIFY(!m_window->functionListPanel()->reopens());
    page->panelBoxes()[5]->setChecked(true);
    preferences.window()->okButton()->click();
    QVERIFY(m_window->functionListPanel()->isKeptReopening(*m_settings));
}

QTEST_MAIN(TestPanelsOpenAgain)
#include "test_panels_open_again.moc"
