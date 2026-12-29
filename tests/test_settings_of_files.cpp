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
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/encoding_detection.h"
#include "documents/file_commands.h"
#include "documents/recent_files.h"
#include "documents/recent_files_menu.h"
#include "main_window.h"
#include "menu_table.h"
#include "preferences.h"
#include "settings/appearance.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/theme.h"
#include "settings_pages/new_files_page.h"
#include "settings_pages/opening_page.h"
#include "settings_pages/recent_files_page.h"
#include "settings_pages/backup_page.h"
#include "settings_pages/large_files_page.h"
#include "settings_pages/startup_page.h"
#include "chrono/sections_window/c_settings_window.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QApplication>
#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QSettings>
#include <QSpinBox>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QtTest>

#include <deque>
#include <memory>

// --- Version ------------------------------------------------------------
// test_settings_of_files.cpp 2.0.202

// --- Version history ----------------------------------------------------
// v2.0.202: The recent files always in the submenu Open Recent Files..., below Open...
// v2.0.198: Compare
// v1.3.175: Which windows ask at a log out
// v1.2.174: Paths are shown as Windows writes them
// v1.2.156: Our own modal in place of Qt's
// v1.0.133: Uses the Chrono C++ library
// v0.3.128: The pages under Files stand one further, after Multi-instance
// v0.2.117: Localization stands between Search and Languages
// v0.2.116: Recent files: the most works at once, Cancel takes it back
// v0.2.93: The folder of the settings
// v0.2.92: Backup, large files and dropped folders
// v0.2.90: The extension of session files
// v0.2.85: Follow symbolic links in Folder as Workspace
// v0.1.60: The page Edit theme is gone
// v0.1.57: The sub-sections Styles and File types
// v0.1.55: Initial release

using namespace chrono_text;

class TestSettingsOfFiles : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void thePagesStandUnderFiles();
    void whatComesLaterIsGrey();
    void backupAndLargeFiles();
    void nothingIsAskedByDefault();
    void leavingAsksWithoutReopening_data();
    void leavingAsksWithoutReopening();
    void theSavedFilesComeBackWithoutTheUnsavedChanges();
    void cancelKeepsTheProgramAndTheTexts();
    void aCrashBringsTheTextsBackWhateverTheSettings();
    void switchedOffAndOnAgainThenACrash();
    void oldCopiesComeBackAfterSwitchingOff();
    void loggingOutAsksOnce();
    void theSecondsBetweenTwoCopies();
    void aFileThatCannotBeReached();
    void anUnreachableTabIsKeptForTheNextStart();
    void aNewFileAtEveryStart();
    void whereOpenAndSaveStart();
    void theExtensionOfSessions();
    void watchingAllFilesOrNone();
    void reloadingWithoutAsking();
    void theEncodingOfOpenedFiles();
    void saveAllAsks();
    void alwaysYesUnticksTheBox();
    void howANewFileStarts();
    void theFirstLineNamesTheTab();
    void theRecentFilesFollow();
    void theRecentFilesStandBelowOpen();
    void theMostRecentFilesWorksAtOnce();
    void aLowerNumberOfRecentFilesCanBeTakenBack();
    void aPathIsShortened_data();
    void aPathIsShortened();
    void missingRecentFilesGoAtTheStart();
    void everythingIsKeptForTheNextStart();
    void discardAndRestoreDefaults();

private:
    void startProgram();
    void endProgram();
    template <typename Page> Page *page()
    {
        m_preferences->open();
        return m_preferences->window()->findChild<Page *>();
    }
    void applySettings() { m_preferences->window()->applyButton()->click(); }
    DocumentTabs *tabs() const { return m_window->documentTabs(); }
    FileCommands *files() const { return m_window->fileCommands(); }
    QString path(const QString &name) const { return m_folder->filePath(name); }
    QStringList names() const;
    QStringList copies() const { return QDir(path("backup")).entryList({"*.txt"}, QDir::Files); }
    static void type(const Document *document, const char *text)
    {
        document->textArea()->send(SCI_ADDTEXT, qstrlen(text), reinterpret_cast<Scintilla::sptr_t>(text));
    }
    void write(const QString &name, const QByteArray &bytes) const;

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
    std::unique_ptr<Preferences> m_preferences;
    std::deque<Answer> m_answers;
    std::vector<Question> m_asked;
    QString m_openFolder;
    QString m_suggested;
    QString m_chosen;
};

void TestSettingsOfFiles::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    setUpApplication();
    QApplication::setQuitOnLastWindowClosed(false);
}

void TestSettingsOfFiles::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    m_answers.clear();
    m_chosen.clear();
    startProgram();
}

void TestSettingsOfFiles::cleanup()
{
    QVERIFY2(m_answers.empty(), "a question that was expected did not come");
    endProgram();
    m_folder.reset();
}

// Ends the program as a crash does, and starts it.
void TestSettingsOfFiles::startProgram()
{
    endProgram();
    m_asked.clear();
    m_settings = std::make_unique<QSettings>(path("settings.conf"), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), path("backup"));
    m_preferences = std::make_unique<Preferences>(*m_window, *m_appearance, *m_settings);
    files()->setAsker([this](QWidget *, const Question &question) {
        m_asked.push_back(question);
        if (m_answers.empty()) {
            qWarning() << "not expected:" << question.title << question.text;
            return question.answers.back();
        }
        const Answer answer = m_answers.front();
        m_answers.pop_front();
        return answer;
    });
    FileDialogs dialogs;
    dialogs.chooseFilesToOpen = [this](QWidget *, const QString &folder, const std::vector<FileType> &) {
        m_openFolder = folder;
        return m_chosen.isEmpty() ? QStringList() : QStringList{m_chosen};
    };
    dialogs.chooseSavePath = [this](QWidget *, const QString &, const QString &suggested, bool, const SaveTypes &) {
        m_suggested = suggested;
        return SaveChoice{m_chosen, false};
    };
    files()->setFileDialogs(dialogs);
    m_window->resize(900, 600);
    m_window->show();
}

void TestSettingsOfFiles::endProgram()
{
    if (m_preferences != nullptr && m_preferences->window() != nullptr)
        m_preferences->window()->closeWithoutAsking();
    m_preferences.reset();
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    setProgramScale(100);
}

QStringList TestSettingsOfFiles::names() const
{
    QStringList names;
    for (const Document *document : tabs()->documents())
        names << (document->isUnsaved() ? "*" : "") + document->displayName();
    return names;
}

void TestSettingsOfFiles::write(const QString &name, const QByteArray &bytes) const
{
    QFile file(path(name));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(bytes);
}

void TestSettingsOfFiles::thePagesStandUnderFiles()
{
    m_preferences->open();
    const CSettingsWindow *window = m_preferences->window();
    QStringList titles;
    for (int section = 16; section < 25; ++section)
        titles << window->section(section)->title();
    QCOMPARE(titles, QStringList({"Files", "Startup", "Opening and saving", "New files", "Backup", "Recent files", "Large files", "File types", "Search"}));
}

void TestSettingsOfFiles::whatComesLaterIsGrey()
{
    m_preferences->open();
    const CSettingsWindow *window = m_preferences->window();
    QStringList works;
    for (int section = 16; section < 23; ++section) {
        for (const QCheckBox *box : window->section(section)->findChildren<QCheckBox *>()) {
            if (box->isEnabledTo(window->section(section)))
                works << box->text() + (box->isChecked() ? " on" : " off");
        }
    }
    QCOMPARE(works, QStringList({"Reopen the files of last time on", "Restore unsaved changes too on", "Also show files that can't be reached off",
                                 "Always open a new file too off", "Keep the settings in another folder off", "Opens its files off", "Reload without asking off", "Go to the last line after it off", "Detect the encoding on",
                                 "Save As starts with All types off", "Ask before Save All on", "Follow symbolic links in Folder as Workspace off", "The first line becomes the tab's name off", "Open ANSI files as UTF-8 on",
                                 "Check at the start whether they exist off", "Limit what large files do on", "Turn word wrap off on", "Matching brackets off", "Completion off",
                                 "Highlighting the same word off", "Links off", "Open them without a warning off"}));
    QVERIFY(window->section(20)->canRestoreDefaults());
    QVERIFY(window->section(22)->canRestoreDefaults());
    QVERIFY(!window->section(23)->canRestoreDefaults());
    QCOMPARE(page<StartupPage>()->secondsBox()->value(), 7);
    QCOMPARE(page<RecentFilesPage>()->countBox()->value(), 10);
    QCOMPARE(page<RecentFilesPage>()->lengthBox()->value(), 60);
    QCOMPARE(page<RecentFilesPage>()->lengthBox()->minimum(), 1);
    QCOMPARE(page<RecentFilesPage>()->lengthBox()->maximum(), 259);
}

void TestSettingsOfFiles::backupAndLargeFiles()
{
    auto *backup = page<BackupPage>();
    const CSettingsWindow *window = m_preferences->window();
    QVERIFY(!backup->ownFolderBox()->isEnabledTo(backup) && !backup->folderField()->isEnabledTo(backup));
    backup->kindChoice()->button(2)->setChecked(true);
    QVERIFY(backup->ownFolderBox()->isEnabledTo(backup) && !backup->browseButton()->isEnabledTo(backup));
    backup->ownFolderBox()->setChecked(true);
    QVERIFY(backup->folderField()->isEnabledTo(backup) && backup->browseButton()->isEnabledTo(backup));
    backup->folderField()->setText("/somewhere");
    auto *large = page<LargeFilesPage>();
    QCOMPARE(large->fromBox()->value(), 200);
    QCOMPARE(large->fromBox()->maximum(), 2046);
    large->fromBox()->setValue(50);
    large->noWrapBox()->setChecked(false);
    for (QCheckBox *box : {large->matchingBox(), large->completionBox(), large->sameWordBox(), large->linksBox(), large->hugeBox()})
        box->setChecked(true);
    page<OpeningPage>()->droppedBox()->setChecked(true);
    applySettings();
    QVERIFY(window != nullptr);
    const FileSettings before = files()->settings();
    QVERIFY(m_window->close());
    startProgram();
    const FileSettings after = files()->settings();
    QVERIFY(after == before);
    QVERIFY(after.oldVersion == OldVersionRules::Kind::WithDate && after.hasOldVersionFolder && after.oldVersionFolder == "/somewhere");
    QVERIFY(after.largeFrom == 50 && !after.largeHasNoWrap && after.largeHasMatching && after.largeHasCompletion && after.largeHasSameWord && after.largeHasLinks);
    QVERIFY(after.opensHugeWithoutAsking && after.opensDroppedFolders);
    page<LargeFilesPage>()->limitBox()->setChecked(false);
    QVERIFY(!page<LargeFilesPage>()->fromBox()->isEnabledTo(page<LargeFilesPage>()));
}

void TestSettingsOfFiles::nothingIsAskedByDefault()
{
    write("a.txt", "a");
    files()->openPath(path("a.txt"));
    files()->newFile();
    type(tabs()->current(), "kept");
    QVERIFY(m_window->close());
    startProgram();
    QCOMPARE(names(), QStringList({"a.txt", "*new 1"}));
    QCOMPARE(tabs()->current()->bytes(), QByteArray("kept"));
}

void TestSettingsOfFiles::leavingAsksWithoutReopening_data()
{
    QTest::addColumn<bool>("saves");
    QTest::newRow("Yes") << true;
    QTest::newRow("No") << false;
}

void TestSettingsOfFiles::leavingAsksWithoutReopening()
{
    QFETCH(bool, saves);
    page<StartupPage>()->reopenBox()->setChecked(false);
    applySettings();
    write("a.txt", "a");
    write("b.txt", "b");
    files()->openPath(path("a.txt"));
    files()->openPath(path("b.txt"));
    type(tabs()->current(), "new ");
    m_answers = {saves ? Answer::Yes : Answer::No};
    QVERIFY(m_window->close());
    QCOMPARE(m_asked.size(), std::size_t(1));
    QFile file(path("b.txt"));
    QVERIFY(file.open(QIODevice::ReadOnly));
    QCOMPARE(file.readAll(), saves ? QByteArray("new b") : QByteArray("b"));
    QVERIFY(copies().isEmpty());
    startProgram();
    QCOMPARE(names(), QStringList({"new 1"}));
}

void TestSettingsOfFiles::theSavedFilesComeBackWithoutTheUnsavedChanges()
{
    page<StartupPage>()->restoreBox()->setChecked(false);
    applySettings();
    write("a.txt", "a");
    write("b.txt", "b");
    files()->openPath(path("a.txt"));
    files()->openPath(path("b.txt"));
    type(tabs()->current(), "thrown away ");
    files()->newFile();
    type(tabs()->current(), "thrown away too");
    m_answers = {Answer::NoToAll};
    QVERIFY(m_window->close());
    QVERIFY(copies().isEmpty());
    startProgram();
    QCOMPARE(names(), QStringList({"a.txt", "b.txt"}));
    QCOMPARE(tabs()->documents()[1]->bytes(), QByteArray("b"));
    QVERIFY(m_asked.empty());
}

void TestSettingsOfFiles::cancelKeepsTheProgramAndTheTexts()
{
    page<StartupPage>()->reopenBox()->setChecked(false);
    applySettings();
    type(tabs()->current(), "kept");
    m_answers = {Answer::Cancel};
    QVERIFY(!m_window->close());
    QVERIFY(m_window->isVisible());
    QCOMPARE(tabs()->current()->bytes(), QByteArray("kept"));
    QCOMPARE(copies().size(), 1);  // still there for a crash
    startProgram();                // one
    QCOMPARE(names(), QStringList({"*new 1"}));
}

void TestSettingsOfFiles::aCrashBringsTheTextsBackWhateverTheSettings()
{
    StartupPage *startup = page<StartupPage>();
    startup->secondsBox()->setValue(1);
    startup->reopenBox()->setChecked(false);
    applySettings();
    QVERIFY(startup->secondsBox()->isEnabled());
    write("a.txt", "a");
    files()->openPath(path("a.txt"));
    files()->newFile();
    type(tabs()->current(), "typed before the crash");
    QTRY_COMPARE_WITH_TIMEOUT(copies().size(), 1, 3000);
    startProgram();
    QCOMPARE(names(), QStringList({"*new 1"}));  // not the saved file: it isn't reopened
    QCOMPARE(tabs()->current()->bytes(), QByteArray("typed before the crash"));
    m_answers = {Answer::No};
    QVERIFY(m_window->close());
    startProgram();
    QCOMPARE(names(), QStringList({"new 1"}));
    QVERIFY(tabs()->current()->isEmptyUnchangedNew());
}

void TestSettingsOfFiles::switchedOffAndOnAgainThenACrash()
{
    StartupPage *startup = page<StartupPage>();
    startup->secondsBox()->setValue(1);
    type(tabs()->current(), "first");
    startup->restoreBox()->setChecked(false);
    applySettings();
    startup->reopenBox()->setChecked(false);
    applySettings();
    QTRY_COMPARE_WITH_TIMEOUT(copies().size(), 1, 3000);
    startup->reopenBox()->setChecked(true);
    startup->restoreBox()->setChecked(true);
    applySettings();
    QCOMPARE(copies().size(), 1);
    startProgram();
    QCOMPARE(tabs()->current()->bytes(), QByteArray("first"));
    QVERIFY(m_window->close());  // nothing is asked
    QVERIFY(m_asked.empty());
    startProgram();
    QCOMPARE(tabs()->current()->bytes(), QByteArray("first"));
}

void TestSettingsOfFiles::oldCopiesComeBackAfterSwitchingOff()
{
    type(tabs()->current(), "old");
    QVERIFY(m_window->close());
    endProgram();
    QSettings(path("settings.conf"), QSettings::IniFormat).setValue("files/reopen", false);
    startProgram();
    QCOMPARE(names(), QStringList({"*new 1"}));
    QCOMPARE(tabs()->current()->bytes(), QByteArray("old"));
    m_answers = {Answer::No};
    QVERIFY(m_window->close());
    QVERIFY(copies().isEmpty());
}

void TestSettingsOfFiles::loggingOutAsksOnce()
{
    // The first window keeps the texts, a later one can't.
    QVERIFY(!m_window->asksAtLogOut());
    QVERIFY(MainWindow(m_settings.get(), QString()).asksAtLogOut());
    page<StartupPage>()->reopenBox()->setChecked(false);
    applySettings();
    QVERIFY(m_window->asksAtLogOut());
    m_preferences->window()->close();
    type(tabs()->current(), "text");
    m_answers = {Answer::Cancel};
    QVERIFY(!m_window->askBeforeLogOut());
    QCOMPARE(copies().size(), 1);
    // The log out was stopped: the next Exit asks, also when the question of the log out was answered.
    m_answers = {Answer::No, Answer::Cancel};
    QVERIFY(m_window->askBeforeLogOut());
    QVERIFY(!m_window->close());
    // Answered, and then the desktop tells the program to quit.
    m_answers = {Answer::No};
    QVERIFY(m_window->askBeforeLogOut());
    QEvent quit(QEvent::Quit);
    static_cast<QObject *>(m_window.get())->eventFilter(qApp, &quit);
    QVERIFY(m_window->close());
    QVERIFY(copies().isEmpty());
}

void TestSettingsOfFiles::theSecondsBetweenTwoCopies()
{
    type(tabs()->current(), "text");
    QTest::qWait(1300);
    QVERIFY(copies().isEmpty());  // every 7 seconds
    page<StartupPage>()->secondsBox()->setValue(1);
    QTRY_COMPARE_WITH_TIMEOUT(copies().size(), 1, 3000);
}

void TestSettingsOfFiles::aFileThatCannotBeReached()
{
    page<StartupPage>()->unreachableBox()->setChecked(true);
    applySettings();
    write("a.txt", "one\ntwo\nthree");
    write("b.txt", "b");
    files()->openPath(path("a.txt"));
    tabs()->current()->textArea()->send(SCI_GOTOPOS, 5);
    files()->openPath(path("b.txt"));
    type(tabs()->current(), "unsaved ");
    QVERIFY(m_window->close());
    QVERIFY(QFile::rename(path("a.txt"), path("away")));
    QVERIFY(QFile::remove(path("b.txt")));
    startProgram();
    QCOMPARE(names(), QStringList({"a.txt", "*b.txt"}));  // unsaved text comes back as always
    QCOMPARE(tabs()->documents()[1]->bytes(), QByteArray("unsaved b"));
    Document *document = tabs()->documents()[0];
    tabs()->setCurrent(document);
    files()->checkCurrentOnDisk();
    QVERIFY(m_asked.empty());
    QVERIFY(document->isUnreachable());
    type(document, "nothing");
    QVERIFY(document->bytes().isEmpty());
    QVERIFY(QFile::rename(path("away"), path("a.txt")));
    files()->checkWatchedOnDisk();
    QCOMPARE(document->bytes(), QByteArray("one\ntwo\nthree"));
    QCOMPARE(document->textArea()->send(SCI_GETCURRENTPOS), 5);
    QVERIFY(document->mayChange());
    QVERIFY(!document->isUnsaved());
    QVERIFY(m_asked.empty() || m_asked.front().text.contains("b.txt"));
}

void TestSettingsOfFiles::anUnreachableTabIsKeptForTheNextStart()
{
    page<StartupPage>()->unreachableBox()->setChecked(true);
    applySettings();
    write("a.txt", "one\ntwo\nthree");
    files()->openPath(path("a.txt"));
    tabs()->current()->textArea()->send(SCI_GOTOPOS, 5);
    QVERIFY(m_window->close());
    QVERIFY(QFile::rename(path("a.txt"), path("away")));
    startProgram();
    QVERIFY(m_window->close());
    QVERIFY(QFile::rename(path("away"), path("a.txt")));
    startProgram();
    QCOMPARE(tabs()->current()->bytes(), QByteArray("one\ntwo\nthree"));
    QCOMPARE(tabs()->current()->textArea()->send(SCI_GETCURRENTPOS), 5);
    // Off: the question, as always.
    page<StartupPage>()->unreachableBox()->setChecked(false);
    applySettings();
    QVERIFY(m_window->close());
    QVERIFY(QFile::rename(path("a.txt"), path("away")));
    startProgram();
    m_answers = {Answer::No};
    files()->checkCurrentOnDisk();
    QCOMPARE(m_asked.front().title, QString("Keep non existing file"));
    QCOMPARE(names(), QStringList({"new 1"}));
}

void TestSettingsOfFiles::aNewFileAtEveryStart()
{
    page<StartupPage>()->newFileBox()->setChecked(true);
    applySettings();
    write("a.txt", "a");
    files()->openPath(path("a.txt"));
    for (int start = 0; start < 3; ++start) {
        QVERIFY(m_window->close());
        startProgram();
        QCOMPARE(names(), QStringList({"a.txt", "new 1"}));  // and no second one
        QCOMPARE(tabs()->current()->displayName(), QString("new 1"));
        tabs()->setCurrent(tabs()->documents()[0]);
    }
}

void TestSettingsOfFiles::whereOpenAndSaveStart()
{
    QVERIFY(QDir(m_folder->path()).mkdir("one"));
    QVERIFY(QDir(m_folder->path()).mkdir("two"));
    write("one/a.txt", "a");
    files()->open();
    QCOMPARE(m_openFolder, QString());  // a new file has no folder
    m_chosen = path("one/a.txt");
    files()->open();
    m_chosen.clear();
    files()->open();
    QCOMPARE(m_openFolder, path("one"));
    files()->newFile();
    OpeningPage *opening = page<OpeningPage>();
    QVERIFY(!opening->folderField()->isEnabled());
    QVERIFY(!opening->browseButton()->isEnabled());
    opening->folderChoice()->button(1)->setChecked(true);
    files()->open();
    QCOMPARE(m_openFolder, path("one"));
    files()->saveAs(tabs()->current());
    QCOMPARE(m_suggested, path("one/new 1"));
    opening->folderChoice()->button(2)->setChecked(true);
    QVERIFY(opening->folderField()->isEnabled());
    opening->folderField()->setText(path("two"));
    files()->open();
    QCOMPARE(m_openFolder, path("two"));
    files()->saveAs(tabs()->documents()[0]);
    QCOMPARE(m_suggested, path("two/a.txt"));
    opening->folderField()->setText(path("not there"));
    files()->saveAs(tabs()->documents()[0]);
    QCOMPARE(m_suggested, path("one/a.txt"));
}

void TestSettingsOfFiles::theExtensionOfSessions()
{
    OpeningPage *opening = page<OpeningPage>();
    QVERIFY(opening->sessionField()->isEnabled());
    QCOMPARE(opening->sessionField()->text(), QString());
    opening->sessionField()->setText("ses");
    QCOMPARE(files()->settings().sessionExtension, QString("ses"));
}

void TestSettingsOfFiles::watchingAllFilesOrNone()
{
    write("a.txt", "a");
    write("b.txt", "b");
    files()->openPath(path("a.txt"));
    files()->openPath(path("b.txt"));
    write("a.txt", "changed");
    files()->checkWatchedOnDisk();
    QVERIFY(m_asked.empty());  // only the current one
    OpeningPage *opening = page<OpeningPage>();
    opening->watchChoice()->button(1)->setChecked(true);
    m_answers = {Answer::Yes};
    files()->checkWatchedOnDisk();
    QCOMPARE(tabs()->documents()[0]->bytes(), QByteArray("changed"));
    QCOMPARE(tabs()->current()->displayName(), QString("b.txt"));  // back where the user was
    opening->watchChoice()->button(2)->setChecked(true);
    QVERIFY(!opening->reloadBox()->isEnabled());
    write("b.txt", "changed too");
    files()->checkWatchedOnDisk();
    files()->checkCurrentOnDisk();
    QCOMPARE(m_asked.size(), std::size_t(1));
    QCOMPARE(tabs()->current()->bytes(), QByteArray("b"));
}

void TestSettingsOfFiles::reloadingWithoutAsking()
{
    write("a.txt", "a");
    files()->openPath(path("a.txt"));
    OpeningPage *opening = page<OpeningPage>();
    opening->reloadBox()->setChecked(true);
    write("a.txt", "one\ntwo\nthree");
    files()->checkWatchedOnDisk();
    QVERIFY(m_asked.empty());
    QCOMPARE(tabs()->current()->bytes(), QByteArray("one\ntwo\nthree"));
    QCOMPARE(tabs()->current()->textArea()->send(SCI_GETCURRENTPOS), 0);
    opening->lastLineBox()->setChecked(true);
    write("a.txt", "one\ntwo\nthree\nfour");
    files()->checkWatchedOnDisk();
    QCOMPARE(tabs()->current()->textArea()->send(SCI_GETCURRENTPOS), 14);
    // Unsaved text is never thrown away without asking.
    type(tabs()->current(), "mine ");
    write("a.txt", "theirs");
    m_answers = {Answer::No};
    files()->checkWatchedOnDisk();
    QCOMPARE(tabs()->current()->bytes(), QByteArray("one\ntwo\nthree\nmine four"));
    QVERIFY(tabs()->current()->isUnsaved());
}

void TestSettingsOfFiles::theEncodingOfOpenedFiles()
{
    const QByteArray russian("\xCF\xF0\xE8\xE2\xE5\xF2, \xFD\xF2\xEE \xEE\xE1\xFB\xF7\xED\xFB\xE9 \xF0\xF3\xF1\xF1\xEA\xE8\xE9 \xF2\xE5\xEA\xF1\xF2");
    QVERIFY(detectEncoding(russian) != "ANSI");
    QCOMPARE(detectEncoding(russian, {.detectsCharacterSet = false}), QString("ANSI"));
    QCOMPARE(detectEncoding("caf\xC3\xA9", {.detectsCharacterSet = false}), QString("UTF-8"));
    const QByteArray utf16("h\0e\0l\0l\0o\0", 10);  // without a BOM; its bytes are valid UTF-8 too
    QCOMPARE(detectEncoding(utf16), QString("UTF-16 Little Endian"));
    QCOMPARE(detectEncoding(utf16, {.detectsCharacterSet = false}), QString("UTF-8"));
    write("russian.txt", russian);
    write("plain.txt", "plain");
    write("empty.txt", "");
    page<OpeningPage>()->detectBox()->setChecked(false);
    QCOMPARE(files()->openPath(path("russian.txt"))->encoding(), QString("ANSI"));
    page<NewFilesPage>()->asciiBox()->setChecked(false);
    QCOMPARE(files()->openPath(path("plain.txt"))->encoding(), QString("ANSI"));
    QCOMPARE(files()->openPath(path("empty.txt"))->encoding(), QString("UTF-8"));
}

void TestSettingsOfFiles::saveAllAsks()
{
    write("a.txt", "a");
    write("b.txt", "b");
    const Document *first = files()->openPath(path("a.txt"));
    const Document *second = files()->openPath(path("b.txt"));
    QVERIFY(files()->saveAll());  // nothing to save
    type(second, "1");
    QVERIFY(files()->saveAll());  // only the current one
    QVERIFY(m_asked.empty());
    type(first, "1");
    m_answers = {Answer::No};
    files()->saveAll();
    QVERIFY(first->isUnsaved());
    QCOMPARE(m_asked.front().title, QString("Save All"));
    QCOMPARE(m_asked.front().text, QString("Are you sure you want to save all modified files?"));
    QVERIFY(m_asked.front().answers == std::vector<Answer>({Answer::Yes, Answer::AlwaysYes, Answer::No}));
    QVERIFY(m_asked.front().defaultAnswer == Answer::Yes);
    m_answers = {Answer::Yes};
    QVERIFY(files()->saveAll());
    QVERIFY(!first->isUnsaved());
    type(first, "2");
    page<OpeningPage>()->saveAllBox()->setChecked(false);
    QVERIFY(files()->saveAll());
    QVERIFY(!first->isUnsaved());
}

void TestSettingsOfFiles::alwaysYesUnticksTheBox()
{
    write("a.txt", "a");
    const Document *first = files()->openPath(path("a.txt"));
    files()->newFile();
    OpeningPage *opening = page<OpeningPage>();
    opening->reloadBox()->setChecked(true);  // not applied
    type(first, "1");
    m_answers = {Answer::AlwaysYes};
    QVERIFY(files()->saveAll());
    QVERIFY(!first->isUnsaved());
    QVERIFY(!opening->saveAllBox()->isChecked());
    QVERIFY(opening->reloadBox()->isChecked());
    QVERIFY(opening->hasChanges());
    opening->revert();
    QVERIFY(!opening->reloadBox()->isChecked());
    QVERIFY(!opening->saveAllBox()->isChecked());
    QVERIFY(!opening->hasChanges());
    startProgram();
    QVERIFY(!files()->settings().asksBeforeSaveAll);
    QVERIFY(!files()->settings().reloadsWithoutAsking);
}

void TestSettingsOfFiles::howANewFileStarts()
{
    const Document *open = tabs()->current();
    NewFilesPage *newFiles = page<NewFilesPage>();
    QCOMPARE(newFiles->encodingList()->currentText(), QString("UTF-8"));
    QCOMPARE(newFiles->languageList()->currentIndex(), 0);
    newFiles->lineEndingChoice()->button(0)->setChecked(true);
    newFiles->encodingList()->setCurrentText("Windows-1251");
    newFiles->languageList()->setCurrentIndex(newFiles->languageList()->findData("python"));
    QCOMPARE(open->encoding(), QString("UTF-8"));
    QCOMPARE(open->language(), QString("normal"));
    Document *started = files()->newFile();
    QCOMPARE(started->encoding(), QString("Windows-1251"));
    QCOMPARE(started->language(), QString("python"));
    QCOMPARE(started->lineEnding(), SC_EOL_CRLF);
    QVERIFY(started->isEmptyUnchangedNew());
    m_chosen = path("script");
    QVERIFY(files()->saveAs(started));
    QCOMPARE(started->language(), QString("python"));
    m_chosen = path("page.html");
    Document *page = files()->newFile();
    QVERIFY(files()->saveAs(page));
    QCOMPARE(page->language(), QString("html"));
}

void TestSettingsOfFiles::theFirstLineNamesTheTab()
{
    Document *open = tabs()->current();
    type(open, "open already");
    page<NewFilesPage>()->firstLineBox()->setChecked(true);
    applySettings();
    QCOMPARE(open->displayName(), QString("new 1"));
    Document *document = files()->newFile();
    type(document, "  Shopping / today ");
    QCOMPARE(document->displayName(), QString("Shopping / today"));
    type(document, "\nmilk");
    QCOMPARE(document->displayName(), QString("Shopping / today"));
    files()->saveAs(document);
    QCOMPARE(m_suggested, QString("Shopping _ today"));
    QVERIFY(m_window->close());
    startProgram();
    QCOMPARE(names(), QStringList({"*new 1", "*Shopping / today"}));
    document = tabs()->documents()[1];
    document->textArea()->send(SCI_CLEARALL);
    QCOMPARE(document->displayName(), QString("new 2"));
    type(document, "name");
    m_chosen = path("saved.txt");
    QVERIFY(files()->saveAs(document));
    QCOMPARE(document->displayName(), QString("saved.txt"));
}

void TestSettingsOfFiles::theMostRecentFilesWorksAtOnce()
{
    for (int number = 1; number <= 12; ++number)
        m_window->recentFiles()->add(QString("/some/folder/%1.txt").arg(number));
    const RecentFilesMenu *menu = m_window->recentFilesMenu();
    QCOMPARE(menu->entryTexts().size(), 10);
    RecentFilesPage *recent = page<RecentFilesPage>();
    recent->countBox()->setValue(5);
    QCOMPARE(menu->entryTexts().size(), 5);
    // Cancel: the files are all still there.
    QTimer::singleShot(0, m_preferences->window(), [] {
        QWidget *question = CWindowBlocker::current();
        QVERIFY(question != nullptr);
        for (QPushButton *button : question->findChildren<QPushButton *>()) {
            if (button->text().remove('&') == "Discard")
                button->click();
        }
    });
    m_preferences->window()->cancelButton()->click();
    QCOMPARE(menu->entryTexts().size(), 10);
    // Apply forgets them.
    recent = page<RecentFilesPage>();
    recent->countBox()->setValue(5);
    applySettings();
    recent->countBox()->setValue(10);
    QCOMPARE(menu->entryTexts().size(), 5);
}

void TestSettingsOfFiles::theRecentFilesFollow()
{
    for (int number = 1; number <= 12; ++number)
        m_window->recentFiles()->add(QString("/some/folder/%1.txt").arg(number));
    const RecentFilesMenu *menu = m_window->recentFilesMenu();
    QCOMPARE(menu->entryTexts().size(), 10);
    QCOMPARE(menu->entryTexts()[9], "1&0: " + shownPath("/some/folder/3.txt"));
    const QKeySequence keys = menu->restoreAction()->shortcut();
    RecentFilesPage *recent = page<RecentFilesPage>();
    recent->countBox()->setValue(12);
    applySettings();
    m_window->recentFiles()->add("/some/folder/13.txt");
    m_window->recentFiles()->add("/some/folder/14.txt");
    QCOMPARE(menu->entryTexts().size(), 12);
    QCOMPARE(menu->entryTexts()[10], "11: " + shownPath("/some/folder/4.txt"));
    recent->shownChoice()->button(0)->setChecked(true);
    QCOMPARE(menu->entryTexts()[0], QString("&1: 14.txt"));
    recent->shownChoice()->button(2)->setChecked(true);
    recent->lengthBox()->setValue(12);
    QCOMPARE(menu->entryTexts()[0], "&1: ..." + shownPath("er/14.txt"));
    applySettings();
    m_settings->setValue("files/recent-submenu", false);  // of an older version: it changes nothing
    startProgram();
    menu = m_window->recentFilesMenu();
    QCOMPARE(menu->submenu()->actions().size(), 16);  // twelve files, a line and three commands
    QCOMPARE(menu->restoreAction()->shortcut(), keys);
    const auto *fileMenu = qobject_cast<QMenu *>(m_window->actionFor(Command::Exit)->parent());
    for (QAction *command : {menu->restoreAction(), menu->openAllAction(), menu->emptyAction()}) {
        QVERIFY(menu->submenu()->actions().contains(command));
        QVERIFY(!fileMenu->actions().contains(command));
    }
}

void TestSettingsOfFiles::theRecentFilesStandBelowOpen()
{
    const auto *fileMenu = qobject_cast<QMenu *>(m_window->actionFor(Command::Exit)->parent());
    const auto shown = [fileMenu] {
        QStringList texts;
        for (const QAction *each : fileMenu->actions()) {
            if (each->isVisible())
                texts.append(each->isSeparator() ? QString("-") : each->text().remove('&'));
        }
        return texts;
    };
    const QStringList without = shown();
    QCOMPARE(without.mid(0, 3), QStringList({"New", "Open...", "Open Containing Folder"}));
    QCOMPARE(without.mid(without.size() - 3), QStringList({"Print Now", "-", "Exit"}));
    QTemporaryDir folder;
    const QString path = folder.filePath("closed.txt");
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.close();
    m_window->recentFiles()->add(path);
    QStringList with = without;
    with.insert(2, "Open Recent Files...");
    QCOMPARE(shown(), with);
    // The key works from the submenu too; then the list is empty, and the submenu is gone.
    m_window->activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
    QTest::keyClick(m_window->textArea(), Qt::Key_T, Qt::ControlModifier | Qt::ShiftModifier);
    QVERIFY(m_window->recentFiles()->paths().isEmpty());
    QCOMPARE(shown(), without);
}

void TestSettingsOfFiles::aLowerNumberOfRecentFilesCanBeTakenBack()
{
    for (const char *file : {"/a", "/b", "/c"})
        m_window->recentFiles()->add(file);
    RecentFilesPage *recent = page<RecentFilesPage>();
    recent->countBox()->setValue(0);
    QVERIFY(m_window->recentFilesMenu()->entryTexts().isEmpty());
    m_window->recentFiles()->add("/d");
    recent->revert();
    QCOMPARE(m_window->recentFiles()->paths(), QStringList({"/d", "/c", "/b", "/a"}));
    recent->countBox()->setValue(2);
    applySettings();
    recent->countBox()->setValue(10);
    QCOMPARE(m_window->recentFiles()->paths(), QStringList({"/d", "/c"}));
}

void TestSettingsOfFiles::aPathIsShortened_data()
{
    QTest::addColumn<QString>("path");
    QTest::addColumn<int>("length");
    QTest::addColumn<QString>("shown");
    QTest::newRow("fits") << "/home/me/notes.txt" << 18 << "/home/me/notes.txt";
    QTest::newRow("its beginning gives way") << "/home/me/notes.txt" << 13 << ".../notes.txt";
    QTest::newRow("only the name") << "/home/me/notes.txt" << 11 << "notes.txt";
    QTest::newRow("the middle of the name") << "/home/me/holidays.txt" << 10 << "holi...txt";
    QTest::newRow("four") << "/home/me/notes.txt" << 4 << "n...";
    QTest::newRow("one") << "/home/me/notes.txt" << 1 << "n...";
}

void TestSettingsOfFiles::aPathIsShortened()
{
    QFETCH(QString, path);
    QFETCH(int, length);
    QFETCH(QString, shown);
    QCOMPARE(RecentFilesMenu::shortened(path, length), shown);
}

void TestSettingsOfFiles::missingRecentFilesGoAtTheStart()
{
    write("there.txt", "");
    m_window->recentFiles()->add(path("there.txt"));
    m_window->recentFiles()->add(path("gone.txt"));
    startProgram();
    QCOMPARE(m_window->recentFiles()->paths().size(), 2);
    page<RecentFilesPage>()->checkBox()->setChecked(true);
    applySettings();
    QCOMPARE(m_window->recentFiles()->paths().size(), 2);
    startProgram();
    QCOMPARE(m_window->recentFiles()->paths(), QStringList({path("there.txt")}));
}

void TestSettingsOfFiles::everythingIsKeptForTheNextStart()
{
    FileSettings other;
    other.reopensFiles = false;
    other.restoresUnsaved = false;
    other.backupSeconds = 30;
    other.showsUnreachable = true;
    other.opensNewFile = true;
    other.startFolder = FileSettings::StartFolder::This;
    other.folder = "/tmp";
    other.watch = FileSettings::Watch::AllFiles;
    other.reloadsWithoutAsking = true;
    other.goesToLastLine = true;
    other.detectsCharacterSet = false;
    other.asksBeforeSaveAll = false;
    other.lineEnding = FileSettings::LineEnding::Macintosh;
    other.encoding = "UTF-16 LE BOM";
    other.opensAsciiAsUtf8 = false;
    other.language = "cpp";
    other.firstLineNamesTab = true;
    other.recentFiles = 20;
    other.recentShown = FileSettings::RecentShown::Shortened;
    other.recentLength = 33;
    other.checksRecentFiles = true;
    files()->setSettings(other);
    m_preferences->open();  // the pages show what is in use
    page<StartupPage>()->secondsBox()->setValue(31);
    other.backupSeconds = 31;
    QVERIFY(files()->settings() == other);
    for (CSettingsSection *each : {static_cast<CSettingsSection *>(page<StartupPage>()), static_cast<CSettingsSection *>(page<OpeningPage>()),
                                   static_cast<CSettingsSection *>(page<NewFilesPage>()), static_cast<CSettingsSection *>(page<RecentFilesPage>())})
        each->save();
    startProgram();
    QVERIFY(files()->settings() == other);
    QVERIFY(!page<StartupPage>()->hasChanges() && !page<OpeningPage>()->hasChanges());
    QVERIFY(!page<NewFilesPage>()->hasChanges() && !page<RecentFilesPage>()->hasChanges());
    // What a person can break by hand in the settings file.
    m_settings->setValue("files/new-encoding", "nonsense");
    m_settings->setValue("files/backup-seconds", 0);
    m_settings->setValue("files/watch", 9);
    startProgram();
    QCOMPARE(files()->settings().encoding, QString("UTF-8"));
    QCOMPARE(files()->settings().backupSeconds, 1);
    QVERIFY(files()->settings().watch == FileSettings::Watch::CurrentFile);
}

void TestSettingsOfFiles::discardAndRestoreDefaults()
{
    page<StartupPage>()->reopenBox()->setChecked(false);
    QVERIFY(!page<StartupPage>()->restoreBox()->isEnabled());
    page<NewFilesPage>()->firstLineBox()->setChecked(true);
    QVERIFY(!files()->settings().reopensFiles);
    QVERIFY(m_preferences->window()->hasChanges());
    page<StartupPage>()->revert();
    QVERIFY(files()->settings().reopensFiles);
    QVERIFY(files()->settings().firstLineNamesTab);  // of another page
    page<OpeningPage>()->folderChoice()->button(2)->setChecked(true);
    page<RecentFilesPage>()->countBox()->setValue(3);
    page<OpeningPage>()->restoreDefaults();
    page<RecentFilesPage>()->restoreDefaults();
    page<NewFilesPage>()->restoreDefaults();
    QVERIFY(files()->settings() == FileSettings());
    QVERIFY(!m_preferences->window()->hasChanges());
}

QTEST_MAIN(TestSettingsOfFiles)
#include "test_settings_of_files.moc"

