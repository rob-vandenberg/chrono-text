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
#include "documents/document_file.h"
#include "documents/encodings.h"
#include "documents/text_file.h"
#include "main_window.h"
#include "menu_table.h"
#include "preferences.h"
#include "search/find_window.h"
#include "search/finder.h"
#include "search/result_line.h"
#include "search/search_progress_window.h"
#include "search/text_search.h"
#include "search_results/replace_in_text.h"
#include "search_results/result_list.h"
#include "search_results/results_panel.h"
#include "settings/appearance.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QLineEdit>
#include <QProcess>
#include <QProgressBar>
#include <QPushButton>
#include <QSettings>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtTest>

#ifdef Q_OS_WIN
#include <io.h>
#include <sys/stat.h>
#define chmod _chmod  // which knows only the right to write
#else
#include <sys/stat.h>
#endif

#include <memory>


// --- Version ------------------------------------------------------------
// test_replace_in_files.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Paths are shown as Windows writes them
// v1.2.172: Also runs on Windows
// v0.2.92: The old version of a file
// v0.2.74: Initial release

using namespace chrono_text;

namespace {

const std::atomic_bool isUnwanted = false;

} // namespace

// Replace in Files: what stays as it was, what isn't written, and what the user is told.
class TestReplaceInFiles : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void everyOtherByteStays_data();
    void everyOtherByteStays();
    void whatCannotBeKeptIsNotWritten();
    void theQuestionIsAskedOnce();
    void theFilesAreReplaced();
    void expressionsReplaceToo();
    void aFileWithoutAMatchIsNotTouched();
    void thePermissionsStay();
    void aLinkStaysALink();
    void whatMayNotBeWrittenIsNamed();
    void aFileThatChangedMeanwhileIsKept();
    void anOpenTabIsReplacedAndNotItsFile();
    void aTabThatClosedMeanwhileIsNamed();
    void cancelStopsBetweenTwoFiles();
    void aFullDiskKeepsTheOldFile();
    void theOldVersionIsKept();
    void manyProblemsAreShortened();
    void findAllAndReplaceAllAgree();

private:
    void startProgram();
    void endProgram();
    ScintillaEditBase *area() const { return m_window->textArea(); }
    Document *document() const { return m_window->documentTabs()->current(); }
    QString path(const QString &name) const { return QDir(m_folder->path()).canonicalPath() + "/files/" + name; }
    void write(const QString &name, const QByteArray &bytes) const;
    QByteArray read(const QString &name) const;
    // Nothing is left beside the files.
    QStringList names() const { return QDir(path("")).entryList(QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot); }
    Document *open(const QString &name) const { return m_window->fileCommands()->openPath(path(name)); }
    FindWindow *window() const { return m_window->finder()->window(); }
    QPushButton *button(const QString &text) const;
    void setUp(const QString &text, const QString &replacement, SearchMode mode = SearchMode::Normal, const QString &folder = {}) const;
    void replace(const QString &text, const QString &replacement, SearchMode mode = SearchMode::Normal, const QString &folder = {}) const;
    void run(Command command) const { m_window->actionFor(command)->trigger(); }
    QString result() const { return window()->result()->message(); }
    SearchProgressWindow *progress() const { return m_window->findChild<SearchProgressWindow *>(); }

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
    std::unique_ptr<Preferences> m_preferences;
    std::vector<Question> m_asked;
    Answer m_answer = Answer::Replace;
};

void TestReplaceInFiles::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    setUpApplication();
}

void TestReplaceInFiles::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    QVERIFY(QDir(m_folder->path()).mkdir("files"));
    startProgram();
}

void TestReplaceInFiles::cleanup()
{
    endProgram();
    m_folder.reset();
}

void TestReplaceInFiles::startProgram()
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
    m_asked.clear();
    m_window->finder()->setAsker([this](QWidget *, const Question &question) {
        m_asked.push_back(question);
        return question.answers.front() == Answer::Replace ? m_answer : question.answers.front();
    });
    m_answer = Answer::Replace;
}

void TestReplaceInFiles::endProgram()
{
    m_preferences.reset();
    if (m_window != nullptr)
        m_window->close();
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
}

void TestReplaceInFiles::write(const QString &name, const QByteArray &bytes) const
{
    QVERIFY(QDir().mkpath(QFileInfo(path(name)).absolutePath()));
    QFile file(path(name));
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(bytes), bytes.size());
}

QByteArray TestReplaceInFiles::read(const QString &name) const
{
    QFile file(path(name));
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray("not readable");
}

QPushButton *TestReplaceInFiles::button(const QString &text) const
{
    for (QPushButton *each : window()->findChildren<QPushButton *>()) {
        if (each->text().remove('&') == text)
            return each;
    }
    return nullptr;
}

void TestReplaceInFiles::setUp(const QString &text, const QString &replacement, SearchMode mode, const QString &folder) const
{
    run(Command::FindInFiles);
    SearchOptions options;
    options.mode = mode;
    window()->showChoices(options, window()->transparency());
    window()->setText(text);
    window()->findChild<QComboBox *>("replaceWith")->lineEdit()->setText(replacement);
    window()->setFolder(folder.isEmpty() ? path("") : folder);
}

void TestReplaceInFiles::replace(const QString &text, const QString &replacement, SearchMode mode, const QString &folder) const
{
    setUp(text, replacement, mode, folder);
    button("Replace in Files")->click();
    QTRY_VERIFY(button("Replace in Files")->isEnabled());
}

void TestReplaceInFiles::everyOtherByteStays_data()
{
    QTest::addColumn<QByteArray>("before");
    QTest::addColumn<QString>("replacement");
    QTest::addColumn<QByteArray>("after");
    const QString green = QString::fromUtf8("gr\xC3\xBCn");
    QTest::addRow("UTF-8") << QByteArray("\xC3\xA9 red\n") << green << QByteArray("\xC3\xA9 gr\xC3\xBCn\n");
    QTest::addRow("UTF-8 with BOM") << QByteArray("\xEF\xBB\xBFred\xC3\xA9") << green << QByteArray("\xEF\xBB\xBFgr\xC3\xBCn\xC3\xA9");
    QTest::addRow("UTF-16 LE with BOM") << QByteArray("\xFF\xFEr\0e\0d\0\xE9\0\r\0\n\0", 14) << green << QByteArray("\xFF\xFEg\0r\0\xFC\0n\0\xE9\0\r\0\n\0", 16);
    QTest::addRow("UTF-16 BE with BOM") << QByteArray("\xFE\xFF\0r\0e\0d\0\xE9", 10) << "x" << QByteArray("\xFE\xFF\0x\0\xE9", 6);
    QTest::addRow("UTF-16 LE without BOM") << QByteArray("a\0r\0e\0d\0\n\0", 10) << "x" << QByteArray("a\0x\0\n\0", 6);
    QTest::addRow("mixed line endings") << QByteArray("red\r\nred\nred\rred") << "x" << QByteArray("x\r\nx\nx\rx");
    QTest::addRow("no line ending, nothing left") << QByteArray("redred") << "" << QByteArray("");
    QTest::addRow("declared, with a wrong byte") << QByteArray("<?xml encoding=\"UTF-8\"?>\xFF\xC3 red \x80") << "x" << QByteArray("<?xml encoding=\"UTF-8\"?>\xFF\xC3 x \x80");
    // 0x81 is no character of Windows-1252.
    QTest::addRow("ANSI, with a wrong byte") << QByteArray("<?xml encoding=\"windows-1252\"?>\x81\xE9 red \x9D") << green
                                             << QByteArray("<?xml encoding=\"windows-1252\"?>\x81\xE9 gr\xFCn \x9D");
    QTest::addRow("Shift-JIS") << QByteArray("<?xml encoding=\"shift_jis\"?>\x93\xFA\x96\x7B red \x83\x65") << "x"
                               << QByteArray("<?xml encoding=\"shift_jis\"?>\x93\xFA\x96\x7B x \x83\x65");
    // What the encoding is taken for is a guess: the bytes stay, whatever it is.
    QTest::addRow("guessed") << QByteArray("caf\xE9 \xA4 red na\xEFve \x93quoted\x94\n") << "blue" << QByteArray("caf\xE9 \xA4 blue na\xEFve \x93quoted\x94\n");
}

void TestReplaceInFiles::everyOtherByteStays()
{
    QFETCH(const QByteArray, before);
    QFETCH(const QString, replacement);
    QFETCH(const QByteArray, after);
    write("a.txt", before);
    replace("red", replacement);
    QCOMPARE(read("a.txt").toHex(' '), after.toHex(' '));
    QCOMPARE(m_asked.size(), std::size_t(1));  // and no problems
    QCOMPARE(names(), QStringList({"a.txt"}));
}

void TestReplaceInFiles::whatCannotBeKeptIsNotWritten()
{
    const QByteArray half("\xFF\xFEr\0e\0d\0\0\xD8 \0", 12);  // half a character
    write("half.txt", half);
    const QByteArray odd("\xFF\xFEr\0e\0d\0x", 9);
    write("odd.txt", odd);
    const QByteArray ansi("<?xml encoding=\"windows-1252\"?>red");
    write("small.xml", ansi);
    replace("red", QString::fromUtf8("\xE2\x82\xAC\xD0\x96"));
    QCOMPARE(read("half.txt"), half);
    QCOMPARE(read("odd.txt"), odd);
    QCOMPARE(read("small.xml"), ansi);
    QCOMPARE(m_asked.size(), std::size_t(2));
    const QString told = m_asked.back().text;
    QVERIFY2(told.contains("half.txt: it holds bytes that don't belong to its encoding, UTF-16 LE BOM."), qPrintable(told));
    QVERIFY2(told.contains("odd.txt: it holds bytes that don't belong to its encoding, UTF-16 LE BOM."), qPrintable(told));
    QVERIFY2(told.contains("small.xml: its encoding, ANSI, can't hold the new text."), qPrintable(told));
    QCOMPARE(result(), QString("Replaced 0 occurrences in 0 files."));
}

void TestReplaceInFiles::theQuestionIsAskedOnce()
{
    write("a.txt", "red\n");
    write("b.txt", "red\n");
    m_answer = Answer::Cancel;
    replace("red", "blue");
    QCOMPARE(m_asked.size(), std::size_t(1));
    QCOMPARE(m_asked[0].text, QString("Replace all occurrences in: %1, for every file?\n\nFiles on disk are changed at once, and Undo doesn't bring them back.").arg(shownPath(QDir::cleanPath(path("")))));
    QVERIFY(m_asked[0].answers == std::vector<Answer>({Answer::Replace, Answer::Cancel}) && m_asked[0].defaultAnswer == Answer::Cancel);
    QCOMPARE(read("a.txt") + read("b.txt"), QByteArray("red\nred\n"));
    QVERIFY(button("Replace in Files")->isEnabled() && window()->isVisible());
    m_asked.clear();
    setUp("", "blue");  // nothing to search, and no folder: no question
    button("Replace in Files")->click();
    setUp("red", "blue", SearchMode::Normal, path("gone"));
    button("Replace in Files")->click();
    QVERIFY(m_asked.empty());
    QCOMPARE(result(), QString("Replace in Files: The folder \"%1\" doesn't exist.").arg(shownPath(path("gone"))));
}

void TestReplaceInFiles::theFilesAreReplaced()
{
    write("a.txt", "red Red\n");
    write("sub/b.txt", "a red\n");
    write("c.cpp", "red\n");
    write("picture.txt", QByteArray("red\0\0\1", 6));
    setUp("red", "blue red");
    window()->findChild<QComboBox *>("filters")->lineEdit()->setText("*.txt");
    button("Replace in Files")->click();
    QVERIFY(!button("Find All")->isEnabled());
    QTRY_VERIFY(button("Replace in Files")->isEnabled());
    QCOMPARE(read("a.txt"), QByteArray("blue red blue red\n"));  // what was put in isn't searched
    QCOMPARE(read("sub/b.txt"), QByteArray("a blue red\n"));
    QCOMPARE(read("c.cpp"), QByteArray("red\n"));
    QCOMPARE(read("picture.txt").size(), 6);
    QVERIFY(m_asked[0].text.contains(shownPath("/files") + ", for files: *.txt?"));
    QCOMPARE(result(), QString("Replaced 3 occurrences in 2 files."));
    QVERIFY2(window()->result()->toolTip().contains("may not be read: 1"), qPrintable(window()->result()->toolTip()));
    QVERIFY(window()->isVisible());
    QCOMPARE(window()->replacementHistory().first(), QString("blue red"));
}

void TestReplaceInFiles::expressionsReplaceToo()
{
    write("a.txt", "one=1\r\ntwo=22\r\n");
    replace("^(\\w+)=(\\d+)", "\\2 is \\1", SearchMode::RegularExpression);
    QCOMPARE(read("a.txt"), QByteArray("1 is one\r\n22 is two\r\n"));
    QCOMPARE(result(), QString("Replaced 2 occurrences in 1 file."));
    replace("\\r\\n", "\\n", SearchMode::Extended);
    QCOMPARE(read("a.txt"), QByteArray("1 is one\n22 is two\n"));
}

void TestReplaceInFiles::aFileWithoutAMatchIsNotTouched()
{
    write("a.txt", "green\n");
    write("same.txt", "red\n");
    const std::optional<FileIdentity> before = FileIdentity::of(path("a.txt"));
    const std::optional<FileIdentity> same = FileIdentity::of(path("same.txt"));
    replace("red", "red");
    QVERIFY(FileIdentity::of(path("a.txt")) == before);
    QVERIFY(FileIdentity::of(path("same.txt")) == same);
}

void TestReplaceInFiles::thePermissionsStay()
{
#ifdef Q_OS_WIN
    QSKIP("Windows has no such permissions");
#endif
    write("run.sh", "red\n");
    write("own.txt", "red\n");
    QCOMPARE(chmod(qPrintable(path("run.sh")), 0751), 0);
    QCOMPARE(chmod(qPrintable(path("own.txt")), 0600), 0);
    replace("red", "blue");
    QCOMPARE(read("run.sh"), QByteArray("blue\n"));
    QCOMPARE(FileIdentity::of(path("run.sh"))->mode & 07777, 0751U);
    QCOMPARE(FileIdentity::of(path("own.txt"))->mode & 07777, 0600U);
}

void TestReplaceInFiles::aLinkStaysALink()
{
#ifdef Q_OS_WIN
    QSKIP("QFile::link makes a shortcut on Windows, which is a file of its own");
#endif
    write("real/a.txt", "red\n");
    QVERIFY(QDir().mkpath(m_folder->filePath("outside")));
    QFile outside(m_folder->filePath("outside/b.txt"));
    QVERIFY(outside.open(QIODevice::WriteOnly) && outside.write("red\n") == 4);
    outside.close();
    QVERIFY(QFile::link(path("real/a.txt"), path("first.txt")));
    QVERIFY(QFile::link("real/a.txt", path("second.txt")));
    QVERIFY(QFile::link(outside.fileName(), path("far.txt")));
    replace("red", "redder");
    QCOMPARE(read("real/a.txt"), QByteArray("redder\n"));  // once
    QVERIFY(QFileInfo(path("first.txt")).isSymLink() && QFileInfo(path("second.txt")).isSymLink() && QFileInfo(path("far.txt")).isSymLink());
    QCOMPARE(read("far.txt"), QByteArray("redder\n"));
    QVERIFY(!QFileInfo(outside.fileName()).isSymLink());
    QCOMPARE(result(), QString("Replaced 2 occurrences in 2 files."));
}

void TestReplaceInFiles::whatMayNotBeWrittenIsNamed()
{
    write("a.txt", "red\n");
    write("only.txt", "red\n");
    write("shut/b.txt", "red\n");
#ifdef Q_OS_WIN
    QSKIP("a folder can't be shut this way on Windows");
#endif
    QCOMPARE(chmod(qPrintable(path("only.txt")), 0444), 0);
    QCOMPARE(chmod(qPrintable(path("shut")), 0555), 0);
    const bool isRoot = QFileInfo(path("only.txt")).isWritable();
    replace("red", "blue");
    QCOMPARE(chmod(qPrintable(path("shut")), 0755), 0);
    if (isRoot)
        QSKIP("root may write everything");
    QCOMPARE(read("a.txt") + read("only.txt") + read("shut/b.txt"), QByteArray("blue\nred\nred\n"));
    QCOMPARE(m_asked.size(), std::size_t(2));
    QCOMPARE(m_asked.back().text, QString("Replaced 1 occurrence in 1 file.\n\nNot replaced in:\n%1: it is read-only.\n%2: it can't be written. Its folder may not take new files.")
                                      .arg(shownPath(path("only.txt")), shownPath(path("shut/b.txt"))));
    QVERIFY(QDir(path("shut")).entryList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot) == QStringList({"b.txt"}));
}

void TestReplaceInFiles::aFileThatChangedMeanwhileIsKept()
{
    write("a.txt", "red\n");
    const TextFile before = readTextFile(path("a.txt"), {}, isUnwanted);
    write("a.txt", "RED\n");  // as large as it was
    QVERIFY(replaceWholeFile(path("a.txt"), "blue\n", before, isUnwanted) == ReplaceResult::Changed);
    QCOMPARE(read("a.txt"), QByteArray("RED\n"));
    QCOMPARE(names(), QStringList({"a.txt"}));
    QVERIFY(QFile::remove(path("a.txt")));
    QVERIFY(replaceWholeFile(path("a.txt"), "blue\n", before, isUnwanted) == ReplaceResult::Changed);
    QVERIFY(names().isEmpty());  // a deleted file doesn't come back
    write("a.txt", "red\n");
    const TextFile now = readTextFile(path("a.txt"), {}, isUnwanted);
    const std::atomic_bool isCancelled = true;
    QVERIFY(replaceWholeFile(path("a.txt"), "blue\n", now, isCancelled) == ReplaceResult::Unwanted);
    QCOMPARE(read("a.txt"), QByteArray("red\n"));
    QCOMPARE(names(), QStringList({"a.txt"}));
    QVERIFY(replaceWholeFile(path("a.txt"), "blue\n", now, isUnwanted) == ReplaceResult::Written);
    QCOMPARE(read("a.txt"), QByteArray("blue\n"));
}

void TestReplaceInFiles::anOpenTabIsReplacedAndNotItsFile()
{
    write("a.txt", "red\n");
    write("b.txt", "red\n");
    write("c.txt", "red\n");
    Document *unsaved = open("a.txt");
    area()->send(SCI_INSERTTEXT, 0, reinterpret_cast<Scintilla::sptr_t>("red and "));
    Document *saved = open("b.txt");
    replace("red", "blue");
    QCOMPARE(unsaved->bytes(), QByteArray("blue and blue\n"));
    QCOMPARE(saved->bytes(), QByteArray("blue\n"));
    QVERIFY(unsaved->isUnsaved() && saved->isUnsaved());
    QCOMPARE(read("a.txt") + read("b.txt") + read("c.txt"), QByteArray("red\nred\nblue\n"));
    QCOMPARE(result(), QString("Replaced 4 occurrences in 3 files. 2 files are open and wait to be saved."));
    saved->textArea()->send(SCI_UNDO);
    QCOMPARE(saved->bytes(), QByteArray("red\n"));
    QVERIFY(!saved->isUnsaved());
    unsaved->textArea()->send(SCI_UNDO);
    QCOMPARE(unsaved->bytes(), QByteArray("red and red\n"));
}

void TestReplaceInFiles::aTabThatClosedMeanwhileIsNamed()
{
    write("a.txt", "red\n");
    Document *tab = open("a.txt");
    setUp("red", "blue");
    button("Replace in Files")->click();
    m_window->documentTabs()->remove(tab);
    QTRY_VERIFY(button("Replace in Files")->isEnabled());
    QCOMPARE(read("a.txt"), QByteArray("red\n"));
    QVERIFY(m_asked.back().text.endsWith(shownPath(path("a.txt")) + ": its tab was closed meanwhile."));
}

void TestReplaceInFiles::cancelStopsBetweenTwoFiles()
{
    const QByteArray before = QByteArray("A line of the garden with some words in it, sixty characters.\n").repeated(10'000);
    const QByteArray after = QByteArray(before).replace("garden", "wood");
    constexpr int files = 400;
    for (int number = 0; number < files; ++number)
        write(QString("%1.txt").arg(number, 3, 10, QChar('0')), before);
    write("zz.txt", "garden");
    Document *tab = open("zz.txt");
    setUp("garden", "wood");
    button("Replace in Files")->click();
    QTRY_VERIFY(progress() != nullptr);
    QCOMPARE(progress()->windowTitle(), QString("Replace in Files"));
    progress()->findChild<QPushButton *>()->click();
    QTRY_VERIFY(button("Replace in Files")->isEnabled());
    int replaced = 0;
    for (int number = 0; number < files; ++number) {
        const QByteArray now = read(QString("%1.txt").arg(number, 3, 10, QChar('0')));
        QVERIFY(now == before || now == after);  // never a part
        replaced += now == after ? 1 : 0;
    }
    QVERIFY(replaced > 0 && replaced < files);
    QVERIFY2(result().startsWith(QString("Replaced ")) && result().endsWith(QString(" in %1 files. (stopped)").arg(replaced)), qPrintable(result()));
    QCOMPARE(tab->bytes(), QByteArray("garden"));
    QCOMPARE(names().size(), files + 1);
}

void TestReplaceInFiles::aFullDiskKeepsTheOldFile()
{
    const QString disk = qEnvironmentVariable("CHRONO_TEXT_SMALL_DISK");
    if (disk.isEmpty()) {
        // This test once more, with a disk of 64 KB of its own.
        const QString folder = m_folder->filePath("disk");
        QVERIFY(QDir().mkpath(folder));
        QProcess again;
        again.start("unshare", {"-rm", "sh", "-c", "mount -t tmpfs -o size=64k none \"$1\" || exit 99; CHRONO_TEXT_SMALL_DISK=\"$1\" exec \"$2\" aFullDiskKeepsTheOldFile",
                                "sh", folder, QCoreApplication::applicationFilePath()});
        if (!again.waitForFinished(15000) || again.exitCode() == 99 || again.exitStatus() != QProcess::NormalExit)
            QSKIP("no disk of its own here");
        QVERIFY2(again.exitCode() == 0, again.readAllStandardOutput().constData());
        return;
    }
    const auto put = [&disk](const QString &name, const QByteArray &bytes) {
        QFile file(disk + '/' + name);
        return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size();
    };
    const auto get = [&disk](const QString &name) {
        QFile file(disk + '/' + name);
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    };
    const QByteArray large = QByteArray("red\n").repeated(10'000);
    QVERIFY(put("large.txt", large) && put("small.txt", "red\n"));
    replace("red", "blue", SearchMode::Normal, disk);
    QVERIFY(get("large.txt") == large);
    QCOMPARE(get("small.txt"), QByteArray("blue\n"));
    QCOMPARE(m_asked.back().text, QString("Replaced 1 occurrence in 1 file.\n\nNot replaced in:\n%1/large.txt: the disk is full.").arg(disk));
    QCOMPARE(QDir(disk).entryList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot), QStringList({"large.txt", "small.txt"}));
}

void TestReplaceInFiles::theOldVersionIsKept()
{
    write("a.txt", "red");
    write("b.txt", "blue");
    FileSettings settings = m_window->fileCommands()->settings();
    settings.oldVersion = OldVersionRules::Kind::Simple;
    m_window->fileCommands()->setSettings(settings);
    replace("red", "green");
    QCOMPARE(names(), QStringList({"a.txt", "a.txt.bak", "b.txt"}));
    QCOMPARE(read("a.txt"), QByteArray("green"));
    QCOMPARE(read("a.txt.bak"), QByteArray("red"));
    // It can't be kept: the file stays as it was, and is named.
    settings.hasOldVersionFolder = true;
    settings.oldVersionFolder = path("b.txt");
    m_window->fileCommands()->setSettings(settings);
    m_asked.clear();
    replace("green", "red");
    QCOMPARE(read("a.txt"), QByteArray("green"));
    QVERIFY2(m_asked.back().text.contains(shownPath(path("a.txt")) + ": its old version could not be kept in \"" + shownPath(path("b.txt")) + "\"."), qPrintable(m_asked.back().text));
}

void TestReplaceInFiles::manyProblemsAreShortened()
{
    for (int number = 0; number < 20; ++number) {
        write(QString("%1.txt").arg(number), "red\n");
        QCOMPARE(chmod(qPrintable(path(QString("%1.txt").arg(number))), 0444), 0);
    }
    if (QFileInfo(path("0.txt")).isWritable())
        QSKIP("root may write everything");
    replace("red", "blue");
    QCOMPARE(m_asked.back().text.count("it is read-only."), 15);
    QVERIFY(m_asked.back().text.endsWith("\nand 5 more"));
}

void TestReplaceInFiles::findAllAndReplaceAllAgree()
{
    const QByteArray text = QByteArray("red Red reds aaa\nred\n\n\xC3\xA9red red\r\n").repeated(3);
    struct Case {
        const char *text;
        SearchMode mode;
        bool isWholeWord;
        bool matchesCase;
    };
    for (const Case &each : {Case{"red", SearchMode::Normal, false, false}, Case{"red", SearchMode::Normal, true, true}, Case{"aa", SearchMode::Normal, false, false},
                             Case{"\\n", SearchMode::Extended, false, false}, Case{"^|r", SearchMode::RegularExpression, false, false}, Case{"re?d*", SearchMode::RegularExpression, false, true}}) {
        document()->setTextFromFile(text);
        write("a.txt", text);
        SearchOptions options;
        options.mode = each.mode;
        options.isWholeWord = each.isWholeWord;
        options.matchesCase = each.matchesCase;
        run(Command::Find);
        window()->showChoices(options, window()->transparency());
        window()->setText(each.text);
        window()->findChild<QComboBox *>("replaceWith")->lineEdit()->setText("x");
        m_window->resultsPanel()->list()->clear();
        button("Find All in All Opened Documents")->click();
        const int found = static_cast<int>(m_window->resultsPanel()->list()->textArea()->send(SCI_GETLINECOUNT)) - 3;
        run(Command::FindInFiles);
        window()->setText(each.text);  // it took the word at the caret
        window()->setFolder(path(""));
        button("Replace in Files")->click();
        QTRY_VERIFY(button("Replace in Files")->isEnabled());
        QCOMPARE(result(), QString("Replaced %1 occurrences in 1 file.").arg(found));
        window()->showTab(FindWindow::Tab::Replace);
        button("Replace All in All Opened Documents")->click();
        QCOMPARE(result(), QString("Replace in Opened Files: %1 occurrences were replaced").arg(found));
        QCOMPARE(read("a.txt"), document()->bytes());
    }
}

QTEST_MAIN(TestReplaceInFiles)
#include "test_replace_in_files.moc"
