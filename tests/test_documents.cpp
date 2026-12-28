#include "files_on_disk/shown_path.h"
#include "documents/document.h"
#include "documents/document_tab_bar.h"
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "documents/file_dialogs.h"
#include "documents/recent_files.h"
#include "documents/recent_files_menu.h"
#include "documents/session_store.h"
#include "application_setup.h"
#include "main_window.h"
#include "chrono/look/toolbar_icon.h"
#include "chrono_library.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QCloseEvent>
#include <QDir>
#include <QFile>
#include <QSettings>
#include <QAction>
#include <QApplication>
#include <QPalette>
#include <QTemporaryDir>
#include <QtTest>

#include <deque>
#include <memory>

// --- Version ------------------------------------------------------------
// test_documents.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: The tab with the dot is wider than the least width
// v1.2.174: Paths are shown as Windows writes them
// v1.2.172: Also runs on Windows
// v1.0.133: Uses the Chrono C++ library
// v0.1.67: The dot for pending changes
// v0.1.57: The file types of the dialogs
// v0.0.27: The tab icons follow light and dark
// v0.0.17: An opened file replaces a lone unchanged new tab
// v0.0.13: The tabs and unsaved changes kept between starts
// v0.0.12: The recent files list, files changed or deleted on disk, Reload from Disk, the files given at start
// v0.0.11: Initial release

using namespace chrono_text;

namespace {

// Answers the questions in the order given, and keeps every question asked.
struct Answers {
    std::deque<Answer> next;
    std::vector<Question> asked;
};

void writeFile(const QString &path, const QByteArray &bytes)
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(bytes);
}

QByteArray fileBytes(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return file.readAll();
}

void type(Document *document, const char *text)
{
    document->textArea()->send(SCI_ADDTEXT, qstrlen(text), reinterpret_cast<Scintilla::sptr_t>(text));
}

QStringList tabNames(DocumentTabs *tabs)
{
    QStringList names;
    for (Document *document : tabs->documents())
        names.append(document->displayName());
    return names;
}

} // namespace

class TestDocuments : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void aNewFileTakesTheLowestFreeNumber();
    void anOpenFileOpensOnceInATabAtTheEnd();
    void onlyALoneUnchangedNewTabIsReplaced();
    void aMissingFileIsCreatedAfterAsking();
    void aFileInAMissingFolderCannotBeOpened();
    void aFolderOfMoreThan200FilesAsksFirst();
    void saveWritesTheFileAndClearsTheUnsavedMark();
    void saveOnANewFileAsksForAName();
    void saveAsUnderAPathOpenInAnotherTabIsRefused();
    void aReadOnlyFileIsNotSaved();
    void saveAsOverAReadOnlyFileIsRefused();
    void saveACopyKeepsTheTabAsItWas();
    void enterInsertsTheFilesOwnLineEnding();
    void saveAllSavesEveryChangedFile();
    void closeAsksWithThreeButtonsAndCancelKeepsTheTab();
    void afterClosingTheTabToTheRightBecomesCurrent();
    void closingTheLastTabLeavesANewTab();
    void closingAnotherTabKeepsTheCurrentOne();
    void closeAllAsksWithFiveButtonsAndNoToAllClosesEverything();
    void theCloseMultipleCommandsCloseTheirTabs();
    void theTitleShowsThePathAndTheUnsavedMark();
    void aTabShowsAnAmpersandAsItIs();
    void aDotMarksUnsavedChanges();
    void exitAsksAndCancelKeepsTheWindow();
    void theRecentListHoldsClosedFilesNewestFirst();
    void theRecentListKeepsTenAndSurvivesARestart();
    void theRecentCommandsOpenAndEmptyTheList();
    void aFileChangedOnDiskIsReloadedAfterAsking();
    void aChangedFileWithUnsavedChangesDefaultsToNo();
    void aDeletedFileCanBeKeptOrClosed();
    void aChangedFileThatCannotBeReadIsAskedOnce();
    void reloadFromDiskAsksOnlyWithUnsavedChanges();
    void theFilesGivenAtStartAreFullPathsWithoutOptions();
    void exitKeepsEveryTabWithoutAsking();
    void aKeptFileThatIsGoneAsksWhetherToKeepIt();
    void aBackupIsWrittenOnlyAfterAChange();
    void exitAsksWhenTheTabsCannotBeKept();
    void tabsKeptBeforeDoNotReturnAfterExitAsked();

private:
    QString path(const QString &name) const { return m_folder->filePath(name); }
    Document *current() const { return m_window->documentTabs()->current(); }
    DocumentTabs *tabs() const { return m_window->documentTabs(); }
    FileCommands *files() const { return m_window->fileCommands(); }

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<MainWindow> m_window;
    Answers m_answers;
    QString m_saveAnswer;
    std::vector<QString> m_saveTitles;
    bool m_openCopy = false;
};

void TestDocuments::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    QVERIFY(m_folder->isValid());
    m_window = std::make_unique<MainWindow>();
    m_answers = {};
    m_saveAnswer.clear();
    m_saveTitles.clear();
    m_openCopy = false;
    files()->setAsker([this](QWidget *, const Question &question) {
        m_answers.asked.push_back(question);
        if (m_answers.next.empty())
            return question.answers.front();
        const Answer answer = m_answers.next.front();
        m_answers.next.pop_front();
        return answer;
    });
    FileDialogs dialogs;
    dialogs.chooseFilesToOpen = [](QWidget *, const QString &, const std::vector<FileType> &) { return QStringList(); };
    dialogs.chooseSavePath = [this](QWidget *, const QString &title, const QString &, bool, const SaveTypes &) {
        m_saveTitles.push_back(title);
        return SaveChoice{m_saveAnswer, m_openCopy};
    };
    files()->setFileDialogs(dialogs);
}

void TestDocuments::cleanup()
{
    m_window.reset();
    m_folder.reset();
}

void TestDocuments::aNewFileTakesTheLowestFreeNumber()
{
    QCOMPARE(tabNames(tabs()), QStringList({"new 1"}));
    files()->newFile();
    files()->newFile();
    QCOMPARE(tabNames(tabs()), QStringList({"new 1", "new 2", "new 3"}));
    tabs()->setCurrent(tabs()->documents()[1]);
    QVERIFY(files()->close(current()));
    QVERIFY(m_answers.asked.empty());  // an empty, unchanged new file closes without asking
    files()->newFile();
    QCOMPARE(tabNames(tabs()), QStringList({"new 1", "new 3", "new 2"}));
    QCOMPARE(current()->displayName(), QString("new 2"));
}

void TestDocuments::anOpenFileOpensOnceInATabAtTheEnd()
{
    writeFile(path("a.txt"), "alpha");
    writeFile(path("b.txt"), "beta");
    files()->openPaths({path("a.txt"), path("b.txt")});
    QCOMPARE(tabNames(tabs()), QStringList({"a.txt", "b.txt"}));  // a.txt took the place of "new 1"
    QCOMPARE(current()->path(), path("b.txt"));
    QCOMPARE(current()->bytes(), QByteArray("beta"));
    QVERIFY(!current()->isUnsaved());
    files()->openPath(path("a.txt"));
    QCOMPARE(tabs()->count(), 2);
    QCOMPARE(current()->path(), path("a.txt"));
}

void TestDocuments::onlyALoneUnchangedNewTabIsReplaced()
{
    for (const char *name : {"a.txt", "b.txt", "c.txt"})
        writeFile(path(name), name);
    files()->newFile();  // File > New never replaces a tab
    QCOMPARE(tabs()->count(), 2);
    files()->openPath(path("a.txt"));  // two new tabs: neither is replaced
    QCOMPARE(tabs()->count(), 3);
    files()->closeAll();
    QCOMPARE(tabs()->count(), 1);
    type(current(), "kept");  // a new tab with text is not replaced
    files()->openPath(path("b.txt"));
    QCOMPARE(tabs()->count(), 2);
    m_answers.next = {Answer::No};  // "kept" is not saved
    QVERIFY(files()->closeAll());
    QCOMPARE(tabs()->count(), 1);
    files()->openPath(path("c.txt"));
    QCOMPARE(tabNames(tabs()), QStringList({"c.txt"}));
}

void TestDocuments::aMissingFileIsCreatedAfterAsking()
{
    m_answers.next = {Answer::Yes};
    QVERIFY(files()->openPath(path("missing.txt")) != nullptr);
    QCOMPARE(m_answers.asked.size(), std::size_t(1));
    QCOMPARE(m_answers.asked[0].title, QString("Create new file"));
    QCOMPARE(m_answers.asked[0].text, QString("\"%1\" doesn't exist. Create it?").arg(shownPath(path("missing.txt"))));
    QVERIFY(QFile::exists(path("missing.txt")));
    QCOMPARE(current()->displayName(), QString("missing.txt"));
}

void TestDocuments::aFileInAMissingFolderCannotBeOpened()
{
    QVERIFY(files()->openPath(path("nowhere/file.txt")) == nullptr);
    QCOMPARE(m_answers.asked.size(), std::size_t(1));
    QCOMPARE(m_answers.asked[0].title, QString("Cannot open file"));
    QCOMPARE(tabs()->count(), 1);
}

void TestDocuments::aFolderOfMoreThan200FilesAsksFirst()
{
    QDir(m_folder->path()).mkdir("many");
    for (int number = 0; number < 201; ++number)
        writeFile(path(QString("many/%1.txt").arg(number)), "x");
    m_answers.next = {Answer::No};
    files()->openPaths({path("many")});
    QCOMPARE(m_answers.asked.size(), std::size_t(1));
    QCOMPARE(m_answers.asked[0].text, QString("201 files are about to be opened.\nAre you sure to open them?"));
    QCOMPARE(tabs()->count(), 1);
}

void TestDocuments::saveWritesTheFileAndClearsTheUnsavedMark()
{
    writeFile(path("a.txt"), "alpha");
    Document *document = files()->openPath(path("a.txt"));
    document->textArea()->send(SCI_DOCUMENTEND);
    type(document, " beta");
    QVERIFY(document->isUnsaved());
    QVERIFY(files()->save(document));
    QCOMPARE(fileBytes(path("a.txt")), QByteArray("alpha beta"));
    QVERIFY(!document->isUnsaved());
}

void TestDocuments::saveOnANewFileAsksForAName()
{
    type(current(), "hello");
    m_saveAnswer = path("hello.txt");
    QVERIFY(files()->save(current()));
    QCOMPARE(m_saveTitles, std::vector<QString>{"Save As"});
    QCOMPARE(fileBytes(path("hello.txt")), QByteArray("hello"));
    QCOMPARE(current()->displayName(), QString("hello.txt"));
    QVERIFY(!current()->isUnsaved());
}

void TestDocuments::saveAsUnderAPathOpenInAnotherTabIsRefused()
{
    writeFile(path("a.txt"), "alpha");
    Document *opened = files()->openPath(path("a.txt"));
    Document *fresh = files()->newFile();
    type(fresh, "other");
    m_saveAnswer = path("a.txt");
    QVERIFY(!files()->saveAs(fresh));
    QCOMPARE(m_answers.asked.back().text, QString("The file is already opened in Chrono Text."));
    QCOMPARE(current(), opened);
    QCOMPARE(fileBytes(path("a.txt")), QByteArray("alpha"));
    QVERIFY(fresh->isUnsaved());
}

void TestDocuments::aReadOnlyFileIsNotSaved()
{
    writeFile(path("locked.txt"), "alpha");
    Document *document = files()->openPath(path("locked.txt"));
    QFile::setPermissions(path("locked.txt"), QFileDevice::ReadOwner);
    type(document, "x");
    QVERIFY(!files()->save(document));
    QCOMPARE(m_answers.asked.back().title, QString("Save Failed - File is Read-Only"));
    QVERIFY(document->isUnsaved());
    QCOMPARE(fileBytes(path("locked.txt")), QByteArray("alpha"));
    QFile::setPermissions(path("locked.txt"), QFileDevice::ReadOwner | QFileDevice::WriteOwner);
}

void TestDocuments::saveAsOverAReadOnlyFileIsRefused()
{
    writeFile(path("locked.txt"), "alpha");
    QFile::setPermissions(path("locked.txt"), QFileDevice::ReadOwner);
    type(current(), "new text");
    m_saveAnswer = path("locked.txt");
    QVERIFY(!files()->saveAs(current()));
    QCOMPARE(m_answers.asked.back().title, QString("Save Failed - File is Read-Only"));
    QCOMPARE(fileBytes(path("locked.txt")), QByteArray("alpha"));
    QVERIFY(current()->isNew());
    QFile::setPermissions(path("locked.txt"), QFileDevice::ReadOwner | QFileDevice::WriteOwner);
}

void TestDocuments::enterInsertsTheFilesOwnLineEnding()
{
    writeFile(path("windows.txt"), "one\r\ntwo");
    Document *document = files()->openPath(path("windows.txt"));
    document->textArea()->send(SCI_DOCUMENTEND);
    document->textArea()->send(SCI_NEWLINE);
    QVERIFY(files()->save(document));
    QCOMPARE(fileBytes(path("windows.txt")), QByteArray("one\r\ntwo\r\n"));
    QCOMPARE(files()->newFile()->textArea()->send(SCI_GETEOLMODE), Scintilla::sptr_t(SC_EOL_LF));
}

void TestDocuments::saveACopyKeepsTheTabAsItWas()
{
    type(current(), "copy me");
    m_saveAnswer = path("copy.txt");
    files()->saveCopyAs(current());
    QCOMPARE(m_saveTitles, std::vector<QString>{"Save a Copy As"});
    QCOMPARE(fileBytes(path("copy.txt")), QByteArray("copy me"));
    QCOMPARE(current()->displayName(), QString("new 1"));
    QVERIFY(current()->isUnsaved());
    QCOMPARE(tabs()->count(), 1);
}

void TestDocuments::saveAllSavesEveryChangedFile()
{
    writeFile(path("a.txt"), "a");
    writeFile(path("b.txt"), "b");
    Document *first = files()->openPath(path("a.txt"));
    Document *second = files()->openPath(path("b.txt"));
    type(first, "1");
    type(second, "2");
    QVERIFY(files()->saveAll());
    QCOMPARE(fileBytes(path("a.txt")), QByteArray("1a"));
    QCOMPARE(fileBytes(path("b.txt")), QByteArray("2b"));
    QVERIFY(m_saveTitles.empty());
}

void TestDocuments::closeAsksWithThreeButtonsAndCancelKeepsTheTab()
{
    writeFile(path("a.txt"), "a");
    Document *document = files()->openPath(path("a.txt"));
    type(document, "changed ");
    m_answers.next = {Answer::Cancel};
    QVERIFY(!files()->close(document));
    QCOMPARE(m_answers.asked.size(), std::size_t(1));
    QCOMPARE(m_answers.asked[0].title, QString("Save"));
    QCOMPARE(m_answers.asked[0].text, QString("Save file \"%1\" ?").arg(shownPath(path("a.txt"))));
    QCOMPARE(m_answers.asked[0].answers, (std::vector<Answer>{Answer::Yes, Answer::No, Answer::Cancel}));
    QCOMPARE(tabNames(tabs()), QStringList({"a.txt"}));
    m_answers.next = {Answer::No};
    QVERIFY(files()->close(document));
    QCOMPARE(tabs()->count(), 1);
    QVERIFY(current()->isNew());
    QCOMPARE(fileBytes(path("a.txt")), QByteArray("a"));
}

void TestDocuments::afterClosingTheTabToTheRightBecomesCurrent()
{
    files()->newFile();
    files()->newFile();
    tabs()->setCurrent(tabs()->documents()[1]);
    files()->close(current());
    QCOMPARE(current()->displayName(), QString("new 3"));
    files()->close(current());
    QCOMPARE(current()->displayName(), QString("new 1"));
}

void TestDocuments::closingTheLastTabLeavesANewTab()
{
    writeFile(path("a.txt"), "a");
    files()->openPath(path("a.txt"));
    QCOMPARE(tabNames(tabs()), QStringList({"a.txt"}));
    files()->close(current());
    QCOMPARE(tabNames(tabs()), QStringList({"new 1"}));
}

void TestDocuments::closingAnotherTabKeepsTheCurrentOne()
{
    writeFile(path("a.txt"), "a");
    Document *background = files()->openPath(path("a.txt"));
    type(background, "changed");
    Document *working = files()->newFile();
    files()->newFile();
    tabs()->setCurrent(working);
    m_answers.next = {Answer::No};
    QVERIFY(files()->close(background));
    QCOMPARE(current(), working);
}

void TestDocuments::closeAllAsksWithFiveButtonsAndNoToAllClosesEverything()
{
    writeFile(path("a.txt"), "a");
    writeFile(path("b.txt"), "b");
    type(files()->openPath(path("a.txt")), "1");
    type(files()->openPath(path("b.txt")), "2");
    m_answers.next = {Answer::NoToAll};
    QVERIFY(files()->closeAll());
    QCOMPARE(m_answers.asked.size(), std::size_t(1));
    QCOMPARE(m_answers.asked[0].answers.size(), std::size_t(5));
    QCOMPARE(tabNames(tabs()), QStringList({"new 1"}));
    QCOMPARE(fileBytes(path("a.txt")), QByteArray("a"));
    QCOMPARE(fileBytes(path("b.txt")), QByteArray("b"));
}

void TestDocuments::theCloseMultipleCommandsCloseTheirTabs()
{
    for (const char *name : {"a.txt", "b.txt", "c.txt", "d.txt"}) {
        writeFile(path(name), name);
        files()->openPath(path(name));
    }
    QCOMPARE(tabNames(tabs()), QStringList({"a.txt", "b.txt", "c.txt", "d.txt"}));
    tabs()->setCurrent(tabs()->documents()[1]);
    QVERIFY(files()->closeAllToLeft());
    QCOMPARE(tabNames(tabs()), QStringList({"b.txt", "c.txt", "d.txt"}));
    QVERIFY(files()->closeAllToRight());
    QCOMPARE(tabNames(tabs()), QStringList({"b.txt"}));

    files()->openPath(path("c.txt"));
    files()->openPath(path("d.txt"));
    tabs()->documents()[1]->setPinned(true);
    QVERIFY(files()->closeAllButPinned());
    QCOMPARE(tabNames(tabs()), QStringList({"c.txt"}));

    files()->openPath(path("d.txt"));
    type(current(), "changed");
    QVERIFY(files()->closeAllUnchanged());
    QCOMPARE(tabNames(tabs()), QStringList({"d.txt"}));

    files()->openPath(path("a.txt"));
    m_answers.next = {Answer::No};
    QVERIFY(files()->closeAllButActive());
    QCOMPARE(tabNames(tabs()), QStringList({"a.txt"}));
}

void TestDocuments::theTitleShowsThePathAndTheUnsavedMark()
{
    QCOMPARE(m_window->windowTitle(), QString("new 1 - Chrono Text"));
    writeFile(path("a.txt"), "a");
    Document *document = files()->openPath(path("a.txt"));
    QCOMPARE(m_window->windowTitle(), shownPath(path("a.txt")) + " - Chrono Text");
    type(document, "x");
    QCOMPARE(m_window->windowTitle(), "*" + shownPath(path("a.txt")) + " - Chrono Text");
    files()->save(document);
    QCOMPARE(m_window->windowTitle(), shownPath(path("a.txt")) + " - Chrono Text");
    files()->newFile();
    QCOMPARE(m_window->windowTitle(), current()->displayName() + " - Chrono Text");
}

void TestDocuments::aTabShowsAnAmpersandAsItIs()
{
    writeFile(path("a&b.txt"), "x");
    files()->openPath(path("a&b.txt"));
    QCOMPARE(tabs()->tabBar()->tabText(0), QString("a&&b.txt"));  // "&&" draws one "&", never a mnemonic
}

void TestDocuments::aDotMarksUnsavedChanges()
{
    // Wider than the least width of a tab.
    for (const char *name : {"saved with a longer name.txt", "locked.txt"})
        writeFile(path(name), "x");
    files()->openPath(path("saved with a longer name.txt"));
    files()->openPath(path("locked.txt"));
    Document *saved = tabs()->documents()[0];
    Document *locked = tabs()->documents()[1];
    const QTabBar *bar = tabs()->tabBar();
    const auto dot = [bar](int tab) { return bar->tabButton(tab, QTabBar::LeftSide); };
    const QPalette before = QApplication::palette();
    for (const int window : {0xf0, 0x2b}) {
        QPalette palette = before;
        palette.setColor(QPalette::Window, QColor(window, window, window));
        QApplication::setPalette(palette);
        QCoreApplication::processEvents();  // Qt tells the widgets through the event loop
        QVERIFY(dot(0) == nullptr && bar->tabIcon(0).isNull());
        const int without = bar->tabRect(0).width();
        type(saved, "y");
        QCOMPARE(dot(0)->size(), QSize(11, 11));
        QVERIFY(bar->tabRect(0).width() >= without + 11);
        // On a tab that is not the current one, also without the color that lies over those.
        QCOMPARE(bar->currentIndex(), 1);
        QCOMPARE(tabs()->tabBar()->grab().toImage().pixelColor(dot(0)->geometry().center()), QColor(0x50, 0x50, 0xFF));
        saved->textArea()->send(SCI_UNDO);
        QVERIFY(dot(0) == nullptr);
        QCOMPARE(bar->tabRect(0).width(), without);
    }
    QApplication::setPalette(before);
    QCoreApplication::processEvents();
    // A file that can't be written has its own icon, and the dot goes before it.
    QVERIFY(QFile::setPermissions(path("locked.txt"), QFile::ReadOwner));
    type(locked, "y");
    QVERIFY(dot(1) != nullptr && bar->tabIcon(1).isNull());
    locked->textArea()->send(SCI_UNDO);
}

void TestDocuments::exitAsksAndCancelKeepsTheWindow()
{
    type(current(), "unsaved");
    m_answers.next = {Answer::Cancel};
    QCloseEvent cancelled;
    QCoreApplication::sendEvent(m_window.get(), &cancelled);
    QVERIFY(!cancelled.isAccepted());
    QCOMPARE(m_answers.asked.size(), std::size_t(1));
    m_answers.next = {Answer::No};
    QCloseEvent accepted;
    QCoreApplication::sendEvent(m_window.get(), &accepted);
    QVERIFY(accepted.isAccepted());
}

namespace {

// Another program writes the file: new content, and a time the file did not have before.
void changeOnDisk(const QString &path, const QByteArray &bytes)
{
    writeFile(path, bytes);
    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadWrite));
    QVERIFY(file.setFileTime(QDateTime::currentDateTime().addSecs(60), QFileDevice::FileModificationTime));
}

} // namespace

void TestDocuments::theRecentListHoldsClosedFilesNewestFirst()
{
    for (const char *name : {"a.txt", "b&c.txt"}) {
        writeFile(path(name), "x");
        files()->openPath(path(name));
    }
    QVERIFY(m_window->recentFilesMenu()->entryTexts().isEmpty());
    QVERIFY(!m_window->recentFilesMenu()->restoreAction()->isVisible());
    files()->closeAll();
    QCOMPARE(m_window->recentFiles()->paths(), QStringList({path("b&c.txt"), path("a.txt")}));
    QCOMPARE(m_window->recentFilesMenu()->entryTexts(),
             QStringList({"&1: " + shownPath(path("b&c.txt")).replace("&", "&&"), "&2: " + shownPath(path("a.txt"))}));
    QVERIFY(m_window->recentFilesMenu()->restoreAction()->isVisible());
    files()->openPath(path("a.txt"));
    QCOMPARE(m_window->recentFiles()->paths(), QStringList({path("b&c.txt")}));  // an open file is never in the list
}

void TestDocuments::theRecentListKeepsTenAndSurvivesARestart()
{
    QSettings settings(path("settings.ini"), QSettings::IniFormat);
    {
        RecentFiles recent(&settings);
        for (int number = 1; number <= 11; ++number)
            recent.add(QString("/f%1").arg(number));
        recent.add("/f5");
        QCOMPARE(recent.paths().size(), 10);
        QCOMPARE(recent.paths().first(), QString("/f5"));
        QCOMPARE(recent.paths().count("/f5"), 1);
        QVERIFY(!recent.paths().contains("/f1"));
    }
    RecentFiles again(&settings);
    QCOMPARE(again.paths().size(), 10);
    QCOMPARE(again.paths().first(), QString("/f5"));
}

void TestDocuments::theRecentCommandsOpenAndEmptyTheList()
{
    for (const char *name : {"a.txt", "b.txt"}) {
        writeFile(path(name), "x");
        files()->openPath(path(name));
    }
    files()->closeAll();
    m_window->recentFilesMenu()->restoreAction()->trigger();
    QCOMPARE(current()->path(), path("b.txt"));
    m_window->recentFilesMenu()->openAllAction()->trigger();
    QCOMPARE(tabNames(tabs()), QStringList({"b.txt", "a.txt"}));  // b.txt took the place of the new tab
    files()->close(current());
    QCOMPARE(m_window->recentFiles()->paths(), QStringList({path("a.txt")}));
    m_window->recentFilesMenu()->emptyAction()->trigger();
    QVERIFY(m_window->recentFiles()->paths().isEmpty());
    QVERIFY(!m_window->recentFilesMenu()->restoreAction()->isVisible());
}

void TestDocuments::aFileChangedOnDiskIsReloadedAfterAsking()
{
    writeFile(path("a.txt"), "old");
    Document *document = files()->openPath(path("a.txt"));
    files()->checkCurrentOnDisk();
    QVERIFY(m_answers.asked.empty());
    changeOnDisk(path("a.txt"), "new");
    m_answers.next = {Answer::Yes};
    files()->checkCurrentOnDisk();
    QCOMPARE(m_answers.asked.size(), std::size_t(1));
    QCOMPARE(m_answers.asked[0].title, QString("Reload"));
    QCOMPARE(m_answers.asked[0].text, QString("\"%1\"\n\nThis file has been modified by another program.\nDo you want to reload it?").arg(shownPath(path("a.txt"))));
    QCOMPARE(m_answers.asked[0].defaultAnswer, Answer::Yes);
    QCOMPARE(document->bytes(), QByteArray("new"));
    QVERIFY(!document->isUnsaved());
    files()->checkCurrentOnDisk();
    QCOMPARE(m_answers.asked.size(), std::size_t(1));  // asked once per change
}

void TestDocuments::aChangedFileWithUnsavedChangesDefaultsToNo()
{
    writeFile(path("a.txt"), "old");
    Document *document = files()->openPath(path("a.txt"));
    type(document, "mine ");
    changeOnDisk(path("a.txt"), "theirs");
    m_answers.next = {Answer::No};
    files()->checkCurrentOnDisk();
    QVERIFY(m_answers.asked[0].text.endsWith("Do you want to reload it and lose the changes made in Chrono Text?"));
    QCOMPARE(m_answers.asked[0].defaultAnswer, Answer::No);
    QCOMPARE(document->bytes(), QByteArray("mine old"));
    QVERIFY(document->isUnsaved());
    QVERIFY(files()->save(document));
    QCOMPARE(fileBytes(path("a.txt")), QByteArray("mine old"));
}

void TestDocuments::aDeletedFileCanBeKeptOrClosed()
{
    writeFile(path("a.txt"), "kept");
    Document *document = files()->openPath(path("a.txt"));
    QFile::remove(path("a.txt"));
    m_answers.next = {Answer::Yes};
    files()->checkCurrentOnDisk();
    QCOMPARE(m_answers.asked[0].title, QString("Keep non existing file"));
    QCOMPARE(m_answers.asked[0].text, QString("The file \"%1\" doesn't exist anymore.\nKeep this file in editor?").arg(shownPath(path("a.txt"))));
    QVERIFY(document->isUnsaved());
    files()->checkCurrentOnDisk();
    QCOMPARE(m_answers.asked.size(), std::size_t(1));
    files()->reloadFromDisk(document);  // a kept file that is gone has nothing to read: it says so
    QCOMPARE(m_answers.asked.size(), std::size_t(2));
    QCOMPARE(m_answers.asked[1].title, QString("ERROR"));
    QVERIFY(files()->save(document));
    QCOMPARE(fileBytes(path("a.txt")), QByteArray("kept"));

    QFile::remove(path("a.txt"));
    m_answers.next = {Answer::No};
    files()->checkCurrentOnDisk();
    QCOMPARE(tabNames(tabs()), QStringList({"new 1"}));
    QCOMPARE(m_answers.asked.size(), std::size_t(3));  // No closes without a further question
}

void TestDocuments::aChangedFileThatCannotBeReadIsAskedOnce()
{
#ifdef Q_OS_WIN
    QSKIP("the rights of files are other ones on Windows");
#endif
    writeFile(path("a.txt"), "old");
    Document *document = files()->openPath(path("a.txt"));
    changeOnDisk(path("a.txt"), "new");
    QFile::setPermissions(path("a.txt"), QFileDevice::Permissions());
    m_answers.next = {Answer::Yes};
    files()->checkCurrentOnDisk();
    QCOMPARE(m_answers.asked.size(), std::size_t(2));
    QCOMPARE(m_answers.asked[1].title, QString("ERROR"));
    QCOMPARE(document->bytes(), QByteArray("old"));
    QVERIFY(document->isUnsaved());
    files()->checkCurrentOnDisk();
    QCOMPARE(m_answers.asked.size(), std::size_t(2));
    QFile::setPermissions(path("a.txt"), QFileDevice::ReadOwner | QFileDevice::WriteOwner);
}

void TestDocuments::reloadFromDiskAsksOnlyWithUnsavedChanges()
{
    writeFile(path("a.txt"), "one");
    Document *document = files()->openPath(path("a.txt"));
    writeFile(path("a.txt"), "two");
    files()->reloadFromDisk(document);
    QVERIFY(m_answers.asked.empty());
    QCOMPARE(document->bytes(), QByteArray("two"));
    type(document, "x");
    m_answers.next = {Answer::No};
    files()->reloadFromDisk(document);
    QCOMPARE(m_answers.asked.size(), std::size_t(1));
    QCOMPARE(document->bytes(), QByteArray("xtwo"));
}

void TestDocuments::theFilesGivenAtStartAreFullPathsWithoutOptions()
{
    QCOMPARE(filesAsked({"chrono-text", "--dark", "/tmp/a.txt", "-x", "b.txt"}),
             QStringList({QFileInfo("/tmp/a.txt").absoluteFilePath(), QDir::cleanPath(QDir::current().absoluteFilePath("b.txt"))}));
}

namespace {

std::unique_ptr<MainWindow> windowKeepingTabsIn(const QString &folder, Answers &answers)
{
    auto window = std::make_unique<MainWindow>(nullptr, folder);
    window->fileCommands()->setAsker([&answers](QWidget *, const Question &question) {
        answers.asked.push_back(question);
        if (answers.next.empty())
            return question.answers.front();
        const Answer answer = answers.next.front();
        answers.next.pop_front();
        return answer;
    });
    return window;
}

bool closeWindow(MainWindow *window)
{
    QCloseEvent event;
    QCoreApplication::sendEvent(window, &event);
    return event.isAccepted();
}

} // namespace

void TestDocuments::exitKeepsEveryTabWithoutAsking()
{
    const QString backup = path("backup");
    writeFile(path("a.txt"), "on disk");
    writeFile(path("b.txt"), "saved");
    Answers answers;
    {
        auto first = windowKeepingTabsIn(backup, answers);
        type(first->documentTabs()->current(), "typed in new 1");
        Document *changed = first->fileCommands()->openPath(path("a.txt"));
        type(changed, "mine ");
        Document *saved = first->fileCommands()->openPath(path("b.txt"));
        saved->setPinned(true);
        first->documentTabs()->setCurrent(changed);
        QVERIFY(closeWindow(first.get()));
        QVERIFY(answers.asked.empty());
    }
    auto second = windowKeepingTabsIn(backup, answers);
    DocumentTabs *kept = second->documentTabs();
    QCOMPARE(tabNames(kept), QStringList({"new 1", "a.txt", "b.txt"}));
    const std::vector<Document *> documents = kept->documents();
    QCOMPARE(documents[0]->bytes(), QByteArray("typed in new 1"));
    QVERIFY(documents[0]->isUnsaved());
    QCOMPARE(documents[1]->bytes(), QByteArray("mine on disk"));
    QVERIFY(documents[1]->isUnsaved());
    QCOMPARE(documents[1]->path(), path("a.txt"));
    QCOMPARE(fileBytes(path("a.txt")), QByteArray("on disk"));  // the file itself is untouched
    QCOMPARE(documents[2]->bytes(), QByteArray("saved"));
    QVERIFY(!documents[2]->isUnsaved());
    QVERIFY(documents[2]->isPinned());
    QCOMPARE(kept->current(), documents[1]);
    QCOMPARE(second->windowTitle(), "*" + shownPath(path("a.txt")) + " - Chrono Text");
}

void TestDocuments::aKeptFileThatIsGoneAsksWhetherToKeepIt()
{
    const QString backup = path("backup");
    writeFile(path("a.txt"), "x");
    Answers answers;
    {
        auto first = windowKeepingTabsIn(backup, answers);
        first->fileCommands()->openPath(path("a.txt"));
        QVERIFY(closeWindow(first.get()));
    }
    QFile::remove(path("a.txt"));
    auto second = windowKeepingTabsIn(backup, answers);
    answers.next = {Answer::No};
    second->fileCommands()->checkCurrentOnDisk();
    QCOMPARE(answers.asked.size(), std::size_t(1));
    QCOMPARE(answers.asked[0].title, QString("Keep non existing file"));
    QCOMPARE(tabNames(second->documentTabs()), QStringList({"new 1"}));
}

void TestDocuments::aBackupIsWrittenOnlyAfterAChange()
{
    const QString backup = path("backup");
    Answers answers;
    auto window = windowKeepingTabsIn(backup, answers);
    auto *store = window->findChild<SessionStore *>();
    QVERIFY(store != nullptr);
    store->storeIfChanged();
    QVERIFY(QFile::exists(QDir(backup).filePath("session.json")));  // the first tab was added: a change
    QFile::remove(QDir(backup).filePath("session.json"));
    store->storeIfChanged();
    QVERIFY(!QFile::exists(QDir(backup).filePath("session.json")));
    type(window->documentTabs()->current(), "x");
    store->storeIfChanged();
    QVERIFY(QFile::exists(QDir(backup).filePath("session.json")));
    QCOMPARE(QDir(backup).entryList({"*.txt"}, QDir::Files).size(), 1);
    answers.next = {Answer::No};
    window->fileCommands()->close(window->documentTabs()->current());  // closed without saving
    store->storeIfChanged();
    QCOMPARE(QDir(backup).entryList({"*.txt"}, QDir::Files).size(), 0);  // its backup went with it
}

void TestDocuments::exitAsksWhenTheTabsCannotBeKept()
{
    writeFile(path("not-a-folder"), "a file where the folder should be");
    Answers answers;
    auto window = windowKeepingTabsIn(path("not-a-folder"), answers);
    type(window->documentTabs()->current(), "unsaved");
    answers.next = {Answer::Cancel};
    QVERIFY(!closeWindow(window.get()));
    QCOMPARE(answers.asked.size(), std::size_t(1));
    QCOMPARE(answers.asked[0].title, QString("Save"));
}

void TestDocuments::tabsKeptBeforeDoNotReturnAfterExitAsked()
{
    const QString backup = path("backup");
    Answers answers;
    {
        auto first = windowKeepingTabsIn(backup, answers);
        type(first->documentTabs()->current(), "kept once");
        QVERIFY(closeWindow(first.get()));
    }
    QVERIFY(QFile::exists(QDir(backup).filePath("session.json")));
    {
        auto second = windowKeepingTabsIn(backup, answers);
        // The tab's backup cannot be written now: a folder stands where its file goes.
        const QString backupFile = QDir(backup).filePath(second->documentTabs()->current()->backupName());
        QVERIFY(QFile::remove(backupFile));
        QVERIFY(QDir().mkdir(backupFile));
        type(second->documentTabs()->current(), " more");
        answers.next = {Answer::No};
        QVERIFY(closeWindow(second.get()));
        QCOMPARE(answers.asked.back().title, QString("Save"));
    }
    auto third = windowKeepingTabsIn(backup, answers);
    QCOMPARE(tabNames(third->documentTabs()), QStringList({"new 1"}));
    QVERIFY(!third->documentTabs()->current()->isUnsaved());
}

QTEST_MAIN(TestDocuments)
#include "test_documents.moc"
