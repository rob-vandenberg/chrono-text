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

#include "chrono/dialog/c_window_blocker.h"
#include "application_setup.h"
#include "chrono/dialog/c_dialog_box.h"
#include "dialog_boxes.h"
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "main_window.h"
#include "menu_table.h"
#include "preferences.h"
#include "search/find_window.h"
#include "search/finder.h"
#include "settings/appearance.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/theme.h"
#include "settings_pages/multi_instance_page.h"
#include "settings_pages/search_page.h"
#include "chrono/sections_window/c_search_field.h"
#include "chrono/sections_window/c_settings_window.h"
#include "sounds.h"
#include "system_tray.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QButtonGroup>
#include <QCheckBox>
#include <QClipboard>
#include <QListWidget>
#include <QMenu>
#include <QPushButton>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_system_tray.cpp 1.2.156

// --- Version history ----------------------------------------------------
// v1.2.156: The boxes are a CDialogBox
// v1.0.133: Uses the Chrono C++ library
// v0.3.130: Find in Files in the tray menu, and its lines
// v0.3.128: The system tray is on Window › Multi-instance, the sounds on Search
// v0.2.125: Initial release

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

bool hasTray = true;  // what the desktop answers in these tests

} // namespace

class TestSystemTray : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void theChoicesAndTheirDefault();
    void withoutATrayTheGroupIsNotShownAndDoesNothing();
    void minimizingHidesIntoTheTray();
    void closingHidesIntoTheTrayButExitEnds();
    void nothingKeepsTheUsualWindow();
    void aClickShowsTheWindowAndTheIconGoes();
    void theMenu();
    void findInFilesFromTheTray();
    void newTabFromTheTray();
    void newAndPasteUsesAnEmptyNewTab();
    void newAndPasteOpensATabForText();
    void closeTrayIconWhileTheWindowShows();
    void closeTrayIconEndsTheHiddenProgram();
    void closeTrayIconThatIsCancelledShowsTheWindow();
    void startedInTheTrayTheIconStays();
    void theOptionIsRead();
    void theChoicesAreKeptForTheNextStart();
    void findingNothingBeeps();
    void noChangeToGoToBeeps();
    void muteSilencesEveryBeep();
    void restoreDefaults();

private:
    void startProgram(bool hasBackup = true);
    void endProgram();
    MultiInstancePage *page();
    SearchPage *soundsPage();
    void choose(TrayUse use);
    SystemTray *tray() const { return m_window->systemTray(); }
    DocumentTabs *tabs() const { return m_window->documentTabs(); }

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
    std::unique_ptr<Preferences> m_preferences;
    int m_beeps = 0;
};

void TestSystemTray::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    setUpApplication();
    QApplication::setQuitOnLastWindowClosed(false);
    SystemTray::setAvailability([] { return hasTray; });
    sounds::setBeeper([this] { ++m_beeps; });
}

void TestSystemTray::init()
{
    hasTray = true;
    m_beeps = 0;
    m_folder = std::make_unique<QTemporaryDir>();
    startProgram();
}

void TestSystemTray::cleanup()
{
    endProgram();
    m_folder.reset();
    QVERIFY(!QApplication::quitOnLastWindowClosed());  // as the test set it: the icon gives it back
}

void TestSystemTray::startProgram(bool hasBackup)
{
    endProgram();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.conf"), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), hasBackup ? m_folder->filePath("backup") : QString());
    m_preferences = std::make_unique<Preferences>(*m_window, *m_appearance, *m_settings);
    m_window->resize(900, 600);
    m_window->show();
}

void TestSystemTray::endProgram()
{
    if (m_preferences != nullptr && m_preferences->window() != nullptr)
        m_preferences->window()->closeWithoutAsking();
    m_preferences.reset();
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    setProgramScale(100);
}

MultiInstancePage *TestSystemTray::page()
{
    m_preferences->open();
    return m_preferences->window()->findChild<MultiInstancePage *>();
}

SearchPage *TestSystemTray::soundsPage()
{
    m_preferences->open();
    return m_preferences->window()->findChild<SearchPage *>();
}

void TestSystemTray::choose(TrayUse use)
{
    page()->trayChoice()->button(static_cast<int>(use))->click();
    m_preferences->window()->okButton()->click();
}

void TestSystemTray::theChoicesAndTheirDefault()
{
    QStringList texts;
    for (QAbstractButton *button : page()->trayChoice()->buttons())
        texts << button->text();
    QCOMPARE(texts, QStringList({"Nothing", "Minimize to the tray", "Close to the tray", "Both"}));
    QCOMPARE(page()->trayChoice()->checkedId(), 0);
    QVERIFY(page()->trayChoice()->button(0)->isVisibleTo(page()));
    QVERIFY(page()->trayChoice()->button(0)->isEnabledTo(page()));
    // The Settings search finds the tray on its page.
    page();
    CSettingsWindow *window = m_preferences->window();
    for (const char *words : {"System tray", "Minimize to the tray"}) {
        window->searchField()->setText(words);
        QStringList rows;
        for (int row = 0; row < window->sectionList()->count(); ++row)
            rows << window->sectionList()->item(row)->text();
        QCOMPARE(rows, QStringList({"Window", "Multi-instance"}));
    }
    window->searchField()->clear();
    QCOMPARE(soundsPage()->muteBox()->text(), QString("Mute all sounds"));
    QVERIFY(!soundsPage()->muteBox()->isChecked());
    QVERIFY(soundsPage()->muteBox()->isEnabledTo(soundsPage()));
}

void TestSystemTray::withoutATrayTheGroupIsNotShownAndDoesNothing()
{
    hasTray = false;
    startProgram();
    QVERIFY(!page()->trayChoice()->button(0)->isVisibleTo(page()));
    QVERIFY(soundsPage()->muteBox()->isVisibleTo(soundsPage()));
    SystemTray::writeUse(*m_settings, TrayUse::Both);
    startProgram();
    m_window->showMinimized();
    QTest::qWait(50);
    QVERIFY(m_window->isVisible());
    QVERIFY(!tray()->isIconShown());
    QVERIFY(m_window->close());
}

void TestSystemTray::minimizingHidesIntoTheTray()
{
    choose(TrayUse::Minimize);
    m_window->showMinimized();
    QTRY_VERIFY(!m_window->isVisible());
    QVERIFY(tray()->isIconShown());
    QVERIFY(!QApplication::quitOnLastWindowClosed());
    tray()->activate();
    QVERIFY(m_window->isVisible());
    QVERIFY(!m_window->isMinimized());
    QVERIFY(!tray()->isIconShown());
    // Closing still closes.
    QVERIFY(m_window->close());
}

void TestSystemTray::closingHidesIntoTheTrayButExitEnds()
{
    choose(TrayUse::Close);
    QVERIFY(!m_window->close());
    QVERIFY(!m_window->isVisible());
    QVERIFY(tray()->isIconShown());
    tray()->activate();
    QVERIFY(m_window->isVisible());
    m_window->showMinimized();  // minimizing stays minimizing
    QTest::qWait(50);
    QVERIFY(m_window->isVisible());
    QVERIFY(!tray()->isIconShown());
    m_window->actionFor(Command::Exit)->trigger();
    QVERIFY(!m_window->isVisible());
    QVERIFY(!tray()->isIconShown());
}

void TestSystemTray::nothingKeepsTheUsualWindow()
{
    m_window->showMinimized();
    QTest::qWait(50);
    QVERIFY(m_window->isVisible());
    QVERIFY(!tray()->isIconShown());
    QVERIFY(m_window->close());
    QVERIFY(!tray()->isIconShown());
}

void TestSystemTray::aClickShowsTheWindowAndTheIconGoes()
{
    choose(TrayUse::Both);
    m_window->showMaximized();
    QVERIFY(!m_window->close());
    QVERIFY(!m_window->isVisible());
    emit tray()->icon()->activated(QSystemTrayIcon::Trigger);
    QVERIFY(m_window->isVisible());
    QVERIFY(m_window->isMaximized());  // as it was
    QVERIFY(!tray()->isIconShown());
}

void TestSystemTray::theMenu()
{
    choose(TrayUse::Close);
    m_window->close();
    QVERIFY(tray()->icon()->contextMenu() == tray()->menu());
    QStringList texts;
    for (const QAction *action : tray()->menu()->actions()) {
        texts << (action->isSeparator() ? QStringLiteral("-") : action->text());
    }
    QCOMPARE(texts, QStringList({"Activate", "-", "New", "New and Paste", "Open...", "Find in Files...", "-", "Close Tray Icon"}));
    tray()->menu()->actions().constFirst()->trigger();  // Activate
    QVERIFY(m_window->isVisible());
    QVERIFY(!tray()->isIconShown());
}

void TestSystemTray::findInFilesFromTheTray()
{
    choose(TrayUse::Close);
    m_window->close();
    tray()->findInFiles();
    QVERIFY(m_window->isVisible());
    QVERIFY(!tray()->isIconShown());
    FindWindow *find = nullptr;
    QTRY_VERIFY((find = m_window->findChild<FindWindow *>()) != nullptr && find->isVisible());
    QCOMPARE(find->tab(), FindWindow::Tab::Files);
    find->close();
}

void TestSystemTray::newTabFromTheTray()
{
    choose(TrayUse::Close);
    m_window->close();
    const int before = tabs()->count();
    tray()->newTab();
    QVERIFY(m_window->isVisible());
    QCOMPARE(tabs()->count(), before + 1);
    QVERIFY(tabs()->current()->isEmptyUnchangedNew());
}

void TestSystemTray::newAndPasteUsesAnEmptyNewTab()
{
    choose(TrayUse::Close);
    QVERIFY(tabs()->current()->isEmptyUnchangedNew());
    QApplication::clipboard()->setText("pasted");
    m_window->close();
    const int before = tabs()->count();
    emit tray()->icon()->activated(QSystemTrayIcon::MiddleClick);
    QVERIFY(m_window->isVisible());
    QCOMPARE(tabs()->count(), before);
    QCOMPARE(tabs()->current()->bytes(), QByteArray("pasted"));
}

void TestSystemTray::newAndPasteOpensATabForText()
{
    choose(TrayUse::Close);
    m_window->textArea()->send(SCI_INSERTTEXT, 0, reinterpret_cast<Scintilla::sptr_t>("kept"));
    QApplication::clipboard()->setText("pasted");
    m_window->close();
    const int before = tabs()->count();
    tray()->newAndPaste();
    QCOMPARE(tabs()->count(), before + 1);
    QCOMPARE(tabs()->current()->bytes(), QByteArray("pasted"));
    QCOMPARE(tabs()->documents().front()->bytes(), QByteArray("kept"));
}

void TestSystemTray::closeTrayIconWhileTheWindowShows()
{
    choose(TrayUse::Close);
    m_window->close();
    tray()->startInTray();  // the icon stays when the window shows
    tray()->activate();
    QVERIFY(tray()->isIconShown());
    const QSignalSpy exited(tray(), &SystemTray::exited);
    tray()->closeIcon();
    QVERIFY(!tray()->isIconShown());
    QVERIFY(m_window->isVisible());
    QCOMPARE(exited.count(), 0);
}

void TestSystemTray::closeTrayIconEndsTheHiddenProgram()
{
    choose(TrayUse::Close);
    m_window->close();
    const QSignalSpy exited(tray(), &SystemTray::exited);
    tray()->closeIcon();
    QVERIFY(!tray()->isIconShown());
    QVERIFY(!m_window->isVisible());
    QCOMPARE(exited.count(), 1);
}

void TestSystemTray::closeTrayIconThatIsCancelledShowsTheWindow()
{
    startProgram(false);  // without a backup the unsaved text is asked about
    choose(TrayUse::Close);
    m_window->textArea()->send(SCI_INSERTTEXT, 0, reinterpret_cast<Scintilla::sptr_t>("unsaved"));
    m_window->close();
    QVERIFY(!m_window->isVisible());
    const QSignalSpy exited(tray(), &SystemTray::exited);
    answerNext(this, "Cancel");
    tray()->closeIcon();
    QVERIFY(m_window->isVisible());  // never running unseen
    QVERIFY(!tray()->isIconShown());
    QCOMPARE(exited.count(), 0);
    QCOMPARE(tabs()->current()->bytes(), QByteArray("unsaved"));
    answerNext(this, "No");
    m_window->actionFor(Command::Exit)->trigger();
    QVERIFY(!m_window->isVisible());
}

void TestSystemTray::startedInTheTrayTheIconStays()
{
    m_window->hide();
    tray()->startInTray();
    QVERIFY(tray()->isIconShown());
    QVERIFY(!m_window->isVisible());
    tray()->activate();
    QVERIFY(m_window->isVisible());
    QVERIFY(tray()->isIconShown());
    // With Nothing chosen, closing the window ends the program, and the icon with it.
    QVERIFY(m_window->close());
    QVERIFY(!tray()->isIconShown());
}

void TestSystemTray::theOptionIsRead()
{
    QVERIFY(trayAsked({"chrono-text", "-systemtray"}));
    QVERIFY(trayAsked({"chrono-text", "notes.txt", "-systemtray"}));
    QVERIFY(!trayAsked({"chrono-text", "notes.txt"}));
    QVERIFY(!trayAsked({"-systemtray"}));  // the program's own name
    QCOMPARE(filesAsked({"chrono-text", "-systemtray"}), QStringList());
}

void TestSystemTray::theChoicesAreKeptForTheNextStart()
{
    page()->trayChoice()->button(static_cast<int>(TrayUse::Both))->click();
    soundsPage()->muteBox()->setChecked(true);
    m_preferences->window()->okButton()->click();
    startProgram();
    QCOMPARE(tray()->use(), TrayUse::Both);
    QVERIFY(sounds::isMuted());
    QCOMPARE(page()->trayChoice()->checkedId(), static_cast<int>(TrayUse::Both));
    QVERIFY(soundsPage()->muteBox()->isChecked());
    QVERIFY(!page()->hasChanges());
    QVERIFY(!soundsPage()->hasChanges());
}

void TestSystemTray::findingNothingBeeps()
{
    m_window->textArea()->send(SCI_INSERTTEXT, 0, reinterpret_cast<Scintilla::sptr_t>("dog"));
    m_window->actionFor(Command::Find)->trigger();
    m_window->finder()->window()->setText("cat");
    m_window->finder()->findNext();
    QCOMPARE(m_beeps, 1);
    m_window->finder()->window()->setText("dog");
    m_window->finder()->findNext();
    QCOMPARE(m_beeps, 1);  // found: no beep
}

void TestSystemTray::noChangeToGoToBeeps()
{
    m_window->actionFor(Command::NextChange)->trigger();
    QCOMPARE(m_beeps, 1);
    m_window->actionFor(Command::PreviousChange)->trigger();
    QCOMPARE(m_beeps, 2);
    m_window->textArea()->send(SCI_INSERTTEXT, 0, reinterpret_cast<Scintilla::sptr_t>("a\nb\n"));
    m_window->actionFor(Command::NextChange)->trigger();
    m_window->actionFor(Command::PreviousChange)->trigger();
    QCOMPARE(m_beeps, 2);  // a change was found
}

void TestSystemTray::muteSilencesEveryBeep()
{
    soundsPage()->muteBox()->setChecked(true);  // at once, before OK
    m_window->actionFor(Command::NextChange)->trigger();
    m_window->textArea()->send(SCI_INSERTTEXT, 0, reinterpret_cast<Scintilla::sptr_t>("dog"));
    m_window->actionFor(Command::Find)->trigger();
    m_window->finder()->window()->setText("cat");
    m_window->finder()->findNext();
    QCOMPARE(m_beeps, 0);
    soundsPage()->muteBox()->setChecked(false);
    m_window->actionFor(Command::NextChange)->trigger();
    QCOMPARE(m_beeps, 0);  // the text changed: there is a change to go to
    m_window->finder()->findNext();
    QCOMPARE(m_beeps, 1);
}

void TestSystemTray::restoreDefaults()
{
    page()->trayChoice()->button(static_cast<int>(TrayUse::Both))->click();
    soundsPage()->muteBox()->setChecked(true);
    page()->restoreDefaults();
    soundsPage()->restoreDefaults();
    QCOMPARE(tray()->use(), TrayUse::Nothing);
    QVERIFY(!sounds::isMuted());
    QVERIFY(!page()->hasChanges());
}

QTEST_MAIN(TestSystemTray)
#include "test_system_tray.moc"
