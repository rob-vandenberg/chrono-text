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
#include "application_setup.h"
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "documents/text_file.h"
#include "main_window.h"
#include "menu_table.h"
#include "preferences.h"
#include "search/file_filters.h"
#include "search/file_walk.h"
#include "search/find_window.h"
#include "search/finder.h"
#include "search/result_line.h"
#include "search/search_progress_window.h"
#include "search/text_search.h"
#include "search_results/result_list.h"
#include "search_results/results_panel.h"
#include "settings/appearance.h"
#include "settings_pages/search_page.h"
#include "chrono/dialog/c_dialog_box.h"
#include "chrono/dialog/c_window_blocker.h"
#include "chrono/sections_window/c_settings_window.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QLineEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QSettings>
#include <QSpinBox>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtTest>
#include <QToolButton>

#include <sys/stat.h>

#include <filesystem>
#include <memory>

// --- Version ------------------------------------------------------------
// test_find_in_files.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Paths are shown as Windows writes them
// v1.2.172: Also runs on Windows
// v1.2.156: Find closes while a dialog is open
// v1.0.133: Uses the Chrono C++ library
// v0.2.74: Replace in Files
// v0.2.73: Initial release

using namespace chrono_text;

using text_search::Range;

// Find in Files: the filters, the walk through the folders, the tab of the Find window and what it finds.
class TestFindInFiles : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void theFiltersTakeNames_data();
    void theFiltersTakeNames();
    void theFiltersLeaveOutFolders();
    void theFoldersAreWalked();
    void aFolderIsSearchedOnce();
    void everyEncodingIsRead();
    void theTabHasItsFields();
    void theFilesOfAFolderAreSearched();
    void theFiltersAndTicksCount();
    void whatIsNoTextIsSkipped();
    void anUnsavedTabIsSearchedAsItIs();
    void resultsOpenTheirFile();
    void aFolderThatDoesNotExist();
    void theFieldsAreRemembered();
    void itStartsInTheFolderOfTheFile();
    void theFolderOfTheFileHasAButton();
    void aLongSearchShowsItsPlace();
    void cancelKeepsWhatWasFound();
    void itClosesWhileADialogIsOpen();
    void cancelDuringAnExpressionIsNotTooLong();
    void anExpressionThatTakesTooLongIsTold();
    void whoWorksOnKeepsTheKeyboard();
    void theProgramEndsDuringASearch();

private:
    void startProgram();
    void endProgram();
    ScintillaEditBase *area() const { return m_window->textArea(); }
    Document *document() const { return m_window->documentTabs()->current(); }
    QString path(const QString &name) const { return QDir(m_folder->path()).canonicalPath() + "/files/" + name; }
    void write(const QString &name, const QByteArray &bytes) const;
    void writeMany() const;
    Document *open(const QString &name) const { return m_window->fileCommands()->openPath(path(name)); }
    ResultList *list() const { return m_window->resultsPanel()->list(); }
    QStringList rows() const;
    FindWindow *window() const { return m_window->finder()->window(); }
    QPushButton *button(const QString &text) const;
    template <typename T> T *field(const char *name) const { return window()->findChild<T *>(name); }
    void setUp(const QString &text, const QString &filters = {}) const;
    void search(const QString &text, const QString &filters = {}) const;
    void change(const std::function<void(SearchPage *)> &change) const;
    void run(Command command) const { m_window->actionFor(command)->trigger(); }
    QString result() const { return window()->result()->message(); }
    SearchProgressWindow *progress() const { return m_window->findChild<SearchProgressWindow *>(); }

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
    std::unique_ptr<Preferences> m_preferences;
};

void TestFindInFiles::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    setUpApplication();
}

void TestFindInFiles::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    QVERIFY(QDir(m_folder->path()).mkdir("files"));
    startProgram();
}

void TestFindInFiles::cleanup()
{
    endProgram();
    m_folder.reset();
}

void TestFindInFiles::startProgram()
{
    endProgram();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.conf"), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), m_folder->filePath("backup"));
    m_preferences = std::make_unique<Preferences>(*m_window, *m_appearance, *m_settings);
    m_window->resize(800, 600);
    m_window->show();
    m_window->activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
}

void TestFindInFiles::endProgram()
{
    m_preferences.reset();
    if (m_window != nullptr)
        m_window->close();
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
}

void TestFindInFiles::write(const QString &name, const QByteArray &bytes) const
{
    QVERIFY(QDir().mkpath(QFileInfo(path(name)).absolutePath()));
    QFile file(path(name));
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(bytes), bytes.size());
}

// Enough to be still searching half a second later.
void TestFindInFiles::writeMany() const
{
    const QByteArray text = QByteArray("A line of the garden with some words in it, sixty characters.\n").repeated(100'000);
    for (int number = 0; number < 3; ++number)
        write(QString("many%1.txt").arg(number), text);
    for (int number = 0; number < 600; ++number)
        {
#ifdef Q_OS_WIN
        std::filesystem::create_hard_link(path("many0.txt").toStdWString(), path(QString("other%1.txt").arg(number)).toStdWString());
#else
        QVERIFY(QFile::link(path("many0.txt"), path(QString("other%1.txt").arg(number))));
#endif
    }
}

QStringList TestFindInFiles::rows() const
{
    QByteArray text(static_cast<qsizetype>(list()->textArea()->send(SCI_GETLENGTH)) + 1, '\0');
    list()->textArea()->send(SCI_GETTEXT, static_cast<Scintilla::uptr_t>(text.size()), reinterpret_cast<Scintilla::sptr_t>(text.data()));
    text.chop(1);
    return QString::fromUtf8(text).split('\n', Qt::SkipEmptyParts);
}

QPushButton *TestFindInFiles::button(const QString &text) const
{
    for (QPushButton *each : window()->findChildren<QPushButton *>()) {
        if (each->text().remove('&') == text)
            return each;
    }
    return nullptr;
}

void TestFindInFiles::setUp(const QString &text, const QString &filters) const
{
    run(Command::FindInFiles);
    window()->setText(text);
    field<QComboBox>("filters")->lineEdit()->setText(filters);
    window()->setFolder(path(""));
}

void TestFindInFiles::search(const QString &text, const QString &filters) const
{
    setUp(text, filters);
    button("Find All")->click();
    QTRY_VERIFY(button("Find All")->isEnabled());
}

void TestFindInFiles::change(const std::function<void(SearchPage *)> &change) const
{
    m_preferences->open();
    auto *page = m_preferences->window()->findChild<SearchPage *>();
    change(page);
    page->save();
    m_preferences->window()->close();
}

void TestFindInFiles::theFiltersTakeNames_data()
{
    QTest::addColumn<QString>("filters");
    QTest::addColumn<QStringList>("taken");
    QTest::addRow("none") << "" << QStringList({"a.cpp", "test1.cpp", "b.H", "makefile"});
    QTest::addRow("every file") << "*.*" << QStringList({"a.cpp", "test1.cpp", "b.H", "makefile"});
    QTest::addRow("two, capitals") << "*.CPP *.h" << QStringList({"a.cpp", "test1.cpp", "b.H"});
    QTest::addRow("semicolon") << " *.h;make???? " << QStringList({"b.H", "makefile"});
    QTest::addRow("left out") << "*.cpp *.h !test*.cpp" << QStringList({"a.cpp", "b.H"});
    QTest::addRow("only left out") << "!*.cpp !/build" << QStringList({"b.H", "makefile"});
    QTest::addRow("signs of an expression") << "a.c+ [ab].cpp" << QStringList();
}

void TestFindInFiles::theFiltersTakeNames()
{
    QFETCH(const QString, filters);
    QFETCH(const QStringList, taken);
    QStringList found;
    for (const char *name : {"a.cpp", "test1.cpp", "b.H", "makefile"}) {
        if (FileFilters(filters).takesFile(name))
            found << name;
    }
    QCOMPARE(found, taken);
}

void TestFindInFiles::theFiltersLeaveOutFolders()
{
    const FileFilters atTheTop("*.h !/build !/src/old/");
    QVERIFY(atTheTop.leavesOutFolder("build") && atTheTop.leavesOutFolder("Build") && atTheTop.leavesOutFolder("src/old"));
    QVERIFY(!atTheTop.leavesOutFolder("src/build") && !atTheTop.leavesOutFolder("old") && !atTheTop.leavesOutFolder("build2"));
    const FileFilters anywhere("!+/build !+\\cache*");
    QVERIFY(anywhere.leavesOutFolder("build") && anywhere.leavesOutFolder("a/b/build") && anywhere.leavesOutFolder("a/cache2"));
    QVERIFY(!anywhere.leavesOutFolder("a/rebuild"));
}

void TestFindInFiles::theFoldersAreWalked()
{
    for (const char *name : {"b.txt", "A.txt", ".hidden.txt", "sub/c.txt", "sub/deep/d.txt", ".git/e.txt", "build/f.txt"})
        write(name, "x");
#ifndef Q_OS_WIN
    QCOMPARE(mkfifo(qPrintable(path("pipe.txt")), 0600), 0);  // no file: reading it would wait forever
#endif
    const auto walk = [this](const QString &filters, bool isInSubFolders, bool isInHiddenFolders) {
        const std::atomic_bool isUnwanted = false;
        QStringList names;
        for (const QString &file : walkFiles({path(""), FileFilters(filters), isInSubFolders, isInHiddenFolders}, isUnwanted, [](const QString &) {}).files)
            names << file.mid(path("").size());
        return names;
    };
    QCOMPARE(walk("", false, false), QStringList({".hidden.txt", "A.txt", "b.txt"}));
    QCOMPARE(walk("", true, false), QStringList({".hidden.txt", "A.txt", "b.txt", "build/f.txt", "sub/c.txt", "sub/deep/d.txt"}));
    QCOMPARE(walk("!/build", true, true), QStringList({".hidden.txt", "A.txt", "b.txt", ".git/e.txt", "sub/c.txt", "sub/deep/d.txt"}));
}

void TestFindInFiles::aFolderIsSearchedOnce()
{
#ifdef Q_OS_WIN
    QSKIP("QFile::link makes a shortcut on Windows, which is a file of its own");
#endif
    write("z/a.txt", "garden");
    QVERIFY(QFile::link(path("z"), path("link")));        // comes first by its name
    QVERIFY(QFile::link(path(""), path("z/round")));      // round and round
    QVERIFY(QFile::link(path("gone"), path("nowhere")));
    search("garden");
    QCOMPARE(rows(), QStringList({"Search \"garden\" (1 hit in 1 file of 1 searched) [Normal]", " " + shownPath(path("z/a.txt")) + " (1 hit)", "\tLine 1: garden"}));
}

void TestFindInFiles::everyEncodingIsRead()
{
    const std::atomic_bool isUnwanted = false;
    const auto read = [&](const QByteArray &bytes, const DecodeRules &rules = {}) {
        write("a.txt", bytes);
        return readTextFile(path("a.txt"), rules, isUnwanted);
    };
    QCOMPARE(read("").state, TextFile::State::Text);
    QCOMPARE(read("\xEF\xBB\xBFgarden").content.text, QByteArray("garden"));
    QCOMPARE(read(QByteArray("\xFF\xFEg\0\xE9\0", 6)).content.text, QByteArray("g\xC3\xA9"));
    QCOMPARE(read(QByteArray("g\0a\0r\0\n\0", 8)).content.text, QByteArray("gar\n"));
    QCOMPARE(read(QByteArray("garden\0garden", 13)).state, TextFile::State::Skipped);
    QCOMPARE(read(QByteArray("g\0a\0r\0\n\0", 8), {false, true}).state, TextFile::State::Skipped);
    const QByteArray large = QByteArray("garden\n").repeated(1'000'000);
    QCOMPARE(read(large).content.text, large);
    QCOMPARE(readTextFile(path("gone.txt"), {}, isUnwanted).state, TextFile::State::Gone);
}

void TestFindInFiles::theTabHasItsFields()
{
    QVERIFY(m_window->actionFor(Command::FindInFiles)->isEnabled());
    run(Command::Find);
    QTRY_VERIFY(window()->isActiveWindow());
    const int height = window()->height();
    const QRect text = field<QWidget>("findWhat")->geometry();
    QVERIFY(!field<QWidget>("filters")->isVisible() && !button("Replace in Files")->isVisible());
    run(Command::FindInFiles);
    QCOMPARE(window()->windowTitle(), QString("Find in Files"));
    for (const char *name : {"findWhat", "replaceWith", "filters", "folder"})
        QVERIFY2(field<QWidget>(name)->isVisible(), name);
    QVERIFY(button("Find All")->isVisible() && button("Find All")->isDefault());
    QVERIFY(button("Replace in Files")->isVisible() && button("Replace in Files")->isEnabled());
    QVERIFY(!button("Find Next")->isVisible() && !button("Count")->isVisible() && button("Close")->isVisible());
    QStringList ticks;
    for (const QCheckBox *box : window()->findChildren<QCheckBox *>()) {
        if (box->isVisible())
            ticks << box->text().remove('&');
    }
    ticks.sort();
    QCOMPARE(ticks, QStringList({". matches newline", "In all sub-folders", "In hidden folders", "Match case", "Match whole word only"}));
    QTRY_COMPARE(field<QWidget>("findWhat")->geometry(), text);
    QTRY_VERIFY(window()->height() > height);
    window()->showTab(FindWindow::Tab::Find);
    QTRY_COMPARE(window()->height(), height);
    QVERIFY(button("Find Next")->isDefault());
}

void TestFindInFiles::theFilesOfAFolderAreSearched()
{
    write("a.txt", "one garden\r\nand a Garden\r\n");
    write("sub/b.txt", "nothing\n");
    write("sub/c.txt", "\xE9garden\n");  // not UTF-8
    write("area.txt", "garden in the text");
    open("area.txt");
    area()->send(SCI_SETSEL, 0, 6);
    run(Command::FindInFiles);
    QCOMPARE(m_window->finder()->options().text, QString("garden"));
    search("garden");
    QCOMPARE(rows(), QStringList({"Search \"garden\" (4 hits in 3 files of 4 searched) [Normal]", " " + shownPath(path("a.txt")) + " (2 hits)", "\tLine 1: one garden",
                                  "\tLine 2: and a Garden", " " + shownPath(path("area.txt")) + " (1 hit)", "\tLine 1: garden in the text", " " + shownPath(path("sub/c.txt")) + " (1 hit)",
                                  QString::fromUtf8("\tLine 1: \xC3\xA9garden")}));
    QVERIFY(!window()->isVisible() && m_window->resultsPanel()->isVisible());
    QTRY_VERIFY(list()->textArea()->hasFocus());
    QVERIFY(progress() == nullptr);  // so short that its window wasn't shown
}

void TestFindInFiles::theFiltersAndTicksCount()
{
    write("a.txt", "garden\n");
    write("a.cpp", "Garden\n");
    write("sub/b.txt", "gardens\n");
    write(".git/c.txt", "garden\n");
    search("garden", "*.TXT");
    QCOMPARE(rows().first(), QString("Search \"garden\" (2 hits in 2 files of 2 searched) [Normal]"));
    const auto tick = [this](const QString &text, bool isChosen) {
        run(Command::FindInFiles);
        for (QCheckBox *box : window()->findChildren<QCheckBox *>()) {
            if (box->text().remove('&') == text)
                box->setChecked(isChosen);
        }
    };
    tick("In hidden folders", true);
    search("garden", "*.txt");
    QCOMPARE(rows().first(), QString("Search \"garden\" (3 hits in 3 files of 3 searched) [Normal]"));
    tick("In all sub-folders", false);
    tick("Match case", true);
    search("garden");
    QCOMPARE(rows().first(), QString("Search \"garden\" (1 hit in 1 file of 2 searched) [Normal: Case]"));
    startProgram();
    QVERIFY(!m_window->finder()->options().isInSubFolders && m_window->finder()->options().isInHiddenFolders);
}

void TestFindInFiles::whatIsNoTextIsSkipped()
{
    write("a.txt", "garden\n");
    write("picture.bin", QByteArray("garden\0\0\1", 9));
    write("closed.txt", "garden\n");
    write("shut/d.txt", "garden\n");
#ifdef Q_OS_WIN
    QSKIP("the rights of files are other ones on Windows");
#endif
    QVERIFY(QFile::setPermissions(path("closed.txt"), {}));
    QVERIFY(QFile::setPermissions(path("shut"), {}));
    const bool isRoot = QFileInfo(path("closed.txt")).isReadable();
    search("garden");
    QVERIFY(QFile::setPermissions(path("shut"), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
    if (isRoot)
        QSKIP("root may read everything");
    QCOMPARE(rows().first(), QString("Search \"garden\" (1 hit in 1 file of 1 searched, 3 skipped) [Normal]"));
    search("tulip");
    QVERIFY(window()->isVisible());
    QCOMPARE(result(), QString("Find in Files: 0 hits in 0 files of 2 searched, 2 skipped"));
}

void TestFindInFiles::anUnsavedTabIsSearchedAsItIs()
{
    write("a.txt", "tulip\n");
    open("a.txt");
    area()->send(SCI_INSERTTEXT, 0, reinterpret_cast<Scintilla::sptr_t>("rose and "));
    search("rose");
    QCOMPARE(rows().mid(0, 3), QStringList({"Search \"rose\" (1 hit in 1 file of 1 searched) [Normal]", " " + shownPath(path("a.txt")) + " (1 hit)", "\tLine 1: rose and tulip"}));
    area()->send(SCI_INSERTTEXT, 0, reinterpret_cast<Scintilla::sptr_t>("red "));
    run(Command::NextResult);
    QCOMPARE(text_search::selection(area()), Range({4, 8}));
    change([](SearchPage *page) { page->savedFilesBox()->click(); });
    search("rose");
    QCOMPARE(rows().first(), QString("Search \"rose\" (0 hits in 0 files of 1 searched) [Normal]"));
    search("tulip");
    run(Command::NextResult);
    QCOMPARE(text_search::textOf(area(), text_search::selection(area())), QString("tulip"));  // in the changed text too
}

void TestFindInFiles::resultsOpenTheirFile()
{
    write("a.txt", "x\na garden\n");
    write("b.txt", "garden\n");
    open("b.txt");
    search("garden");
    run(Command::NextResult);
    QCOMPARE(document()->path(), path("a.txt"));
    QCOMPARE(text_search::selection(area()), Range({4, 10}));
    run(Command::NextResult);
    QCOMPARE(document()->path(), path("b.txt"));
    QCOMPARE(m_window->documentTabs()->count(), 2);
}

void TestFindInFiles::aFolderThatDoesNotExist()
{
    setUp("garden");
    window()->setFolder(path("gone"));
    button("Find All")->click();
    QCOMPARE(result(), QString("Find in Files: The folder \"%1\" doesn't exist.").arg(shownPath(path("gone"))));
    QVERIFY(list()->isEmpty() && button("Find All")->isEnabled());
    window()->setFolder("");
    button("Find All")->click();
    QCOMPARE(result(), QString("Find in Files: Choose the folder to search."));
    setUp("");
    button("Find All")->click();
    QVERIFY(list()->isEmpty() && window()->isVisible());
}

void TestFindInFiles::theFieldsAreRemembered()
{
    write("a.txt", "garden\n");
    search("garden", "*.txt");
    search("garden", "*.cpp");
    search("garden", "*.h");
    startProgram();
    run(Command::FindInFiles);
    QCOMPARE(field<QComboBox>("folder")->lineEdit()->text(), shownPath(path("")));
    QCOMPARE(window()->filterHistory(), QStringList({"*.h", "*.cpp", "*.txt"}));
    QCOMPARE(window()->folderHistory(), QStringList({shownPath(path(""))}));
    window()->close();
    change([](SearchPage *page) {
        page->filtersBox()->setValue(2);
        page->foldersBox()->setValue(0);
    });
    QCOMPARE(window()->filterHistory(), QStringList({"*.h", "*.cpp"}));
    QVERIFY(window()->folderHistory().isEmpty());
    search("garden", "*.md");
    QCOMPARE(window()->filterHistory(), QStringList({"*.md", "*.h"}));
    QVERIFY(window()->folderHistory().isEmpty());
}

void TestFindInFiles::itStartsInTheFolderOfTheFile()
{
    write("sub/a.txt", "garden\n");
    open("sub/a.txt");
    const auto folder = [this] { return field<QComboBox>("folder")->lineEdit()->text(); };
    run(Command::FindInFiles);
    QCOMPARE(QDir::fromNativeSeparators(folder()), path("sub"));  // there was none yet
    window()->setFolder(path("other"));
    window()->close();
    run(Command::FindInFiles);
    QCOMPARE(QDir::fromNativeSeparators(folder()), path("other"));
    window()->close();
    change([](SearchPage *page) { page->currentFolderBox()->click(); });
    run(Command::FindInFiles);
    QCOMPARE(QDir::fromNativeSeparators(folder()), path("sub"));
}

void TestFindInFiles::theFolderOfTheFileHasAButton()
{
    run(Command::FindInFiles);
    QToolButton *ofFile = nullptr;
    for (QToolButton *each : window()->findChildren<QToolButton *>()) {
        if (each->text() == "<<")
            ofFile = each;
    }
    QVERIFY(ofFile != nullptr && !ofFile->isEnabled());  // the tab has no file
    write("sub/a.txt", "garden\n");
    window()->setFolder("/");
    open("sub/a.txt");
    QVERIFY(ofFile->isEnabled());
    ofFile->click();
    QCOMPARE(field<QComboBox>("folder")->lineEdit()->text(), shownPath(path("sub")));
}

void TestFindInFiles::aLongSearchShowsItsPlace()
{
    writeMany();
    setUp("needle");
    button("Find All")->click();
    QCOMPARE(result(), QString("Find in Files: searching..."));
    QVERIFY(!button("Find All")->isEnabled());
    QTRY_VERIFY(progress() != nullptr && progress()->isVisible());
    QTRY_VERIFY(progress()->findChild<QProgressBar *>()->value() > 0);
    QCOMPARE(progress()->findChild<QProgressBar *>()->maximum(), 603);
    area()->send(SCI_INSERTTEXT, 0, reinterpret_cast<Scintilla::sptr_t>("typed"));  // the program stays usable
    progress()->close();
    QTRY_VERIFY(button("Find All")->isEnabled());
    QTRY_VERIFY(progress() == nullptr);
    QVERIFY(result().endsWith("(stopped)"));
}

void TestFindInFiles::cancelKeepsWhatWasFound()
{
    writeMany();
    write("a.txt", "needle\n");
    setUp("needle");
    button("Find All")->click();
    QTRY_VERIFY(progress() != nullptr);
    QTRY_VERIFY(progress()->findChild<QProgressBar *>()->value() > 1);
    progress()->findChild<QPushButton *>()->click();
    QTRY_VERIFY(!list()->isEmpty());
    QVERIFY(rows().first().startsWith("Search \"needle\" (1 hit in 1 file of ") && rows().first().endsWith("[Normal] (stopped)"));
    QVERIFY(!window()->isVisible());
}

void TestFindInFiles::itClosesWhileADialogIsOpen()
{
    write("a.txt", "needle\n");
    setUp("needle");
    CDialogBox box("A question", "Yes?", CDialogBox::Type::Confirmation, {CDialogBox::Ok, CDialogBox::Cancel}, m_window.get());
    button("Find All")->click();
    box.open();
    QVERIFY(CWindowBlocker::isBlocked(window()));
    QTRY_VERIFY(!list()->isEmpty());
    QVERIFY(!window()->isVisible());
    QVERIFY(box.isVisible());
}

void TestFindInFiles::cancelDuringAnExpressionIsNotTooLong()
{
    write("a.txt", QByteArray(30'000'000, 'a') + "\n");
    setUp("(a+)+b");
    SearchOptions options = m_window->finder()->options();
    options.mode = SearchMode::RegularExpression;
    window()->showChoices(options, window()->transparency());
    button("Find All")->click();
    QTRY_VERIFY(progress() != nullptr);
    progress()->close();
    QTRY_VERIFY(button("Find All")->isEnabled());
    QVERIFY2(rows().first().endsWith("searched) [Regular expression] (stopped)"), qPrintable(rows().first()));
    QVERIFY(!window()->result()->toolTip().contains("too long"));
}

void TestFindInFiles::anExpressionThatTakesTooLongIsTold()
{
    write("a.txt", QByteArray(3000, 'a') + "\n");
    write("b.txt", "aab\n");
    setUp("(a+)+b");
    SearchOptions options = m_window->finder()->options();
    options.mode = SearchMode::RegularExpression;
    window()->showChoices(options, window()->transparency());
    button("Find All")->click();
    QTRY_VERIFY_WITH_TIMEOUT(button("Find All")->isEnabled(), 12000);
    QCOMPARE(rows().first(), QString("Search \"(a+)+b\" (1 hit in 1 file of 1 searched, 1 skipped) [Regular expression]"));
    QVERIFY(window()->isVisible());
    QCOMPARE(result(), QString("Find in Files: This regular expression takes too long in some files. They count as skipped."));
}

void TestFindInFiles::whoWorksOnKeepsTheKeyboard()
{
    writeMany();
    write("a.txt", "needle\n");
    setUp("needle");
    button("Find All")->click();
    QTRY_VERIFY(progress() != nullptr);
    m_window->activateWindow();
    area()->setFocus();
    QTRY_VERIFY(m_window->isActiveWindow());
    m_window->findChild<SearchProgressWindow *>()->findChild<QPushButton *>()->click();
    m_window->activateWindow();
    QTRY_VERIFY(m_window->resultsPanel()->isVisible());
    QTest::qWait(50);
    QVERIFY(area()->hasFocus());
}

void TestFindInFiles::theProgramEndsDuringASearch()
{
    writeMany();
    setUp("needle");
    button("Find All")->click();
    QTRY_VERIFY(progress() != nullptr);
    QElapsedTimer clock;
    clock.start();
    endProgram();
    QVERIFY(clock.elapsed() < 2000);
}

QTEST_MAIN(TestFindInFiles)
#include "test_find_in_files.moc"
