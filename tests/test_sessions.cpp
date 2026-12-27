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
#include "documents/encodings.h"
#include "main_window.h"
#include "sessions/code_pages.h"
#include "sessions/session_commands.h"
#include "sessions/session_file.h"
#include "settings/appearance.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/theme.h"
#include "workspace/folder_tree.h"
#include "workspace/workspace_panel.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QDir>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <memory>
#include <vector>

// --- Version ------------------------------------------------------------
// test_sessions.cpp 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: A session file that names no languages
// v1.2.174: Paths as Windows writes them
// v1.2.172: Also runs on Windows
// v1.0.133: Uses the Chrono C++ library
// v0.2.90: Initial release

using namespace chrono_text;

// Load Session, Save Session and Restore Previous Session.
class TestSessions : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }
    void init();
    void cleanup();

    void everyCharacterSetHasItsNumber();
    void savedAndLoaded();
    void theFormat();
    void aSessionOfTheReferenceProgram();
    void aSessionWithoutLanguages();
    void openTabsStayAsTheyAre();
    void twoAreas();
    void theFoldersToo();
    void tabsWithoutAFile();
    void noSession();
    void itsExtension();

    void restore();
    void restoreAgain();
    void keptTextOfAnOpenFile();
    void filesThatAreGone();
    void leavingWithoutFiles();
    void withReopeningOff();
    void nothingToRestore();

private:
    QString at(const QString &name) const { return QDir(m_folder->path()).filePath(name); }
    QString write(const QString &name, const QByteArray &bytes) const;
    Document *open(const QString &name) const { return m_window->fileCommands()->openPath(at(name)); }
    Document *current() const { return m_window->documentTabs()->current(); }
    QAction *action(Command command) const { return m_window->actionFor(command); }
    QStringList names() const;
    static void type(Document *document, const QByteArray &text);
    void closeTab(Document *document) const;
    void start();

    std::vector<Question> m_questions;
    Answer m_answer = Answer::No;
    SessionSaveChoice m_saveChoice;
    QString m_loadChoice;

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
};

void TestSessions::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    start();
}

void TestSessions::cleanup()
{
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_folder.reset();
    setProgramScale(100);
}

void TestSessions::start()
{
    if (m_window)
        QVERIFY(m_window->close());
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.ini"), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), m_folder->filePath("backup"));
    const auto answer = [this](QWidget *, const Question &question) {
        m_questions.push_back(question);
        return question.answers.size() == 1 ? question.answers.front() : m_answer;
    };
    m_window->fileCommands()->setAsker(answer);
    m_window->sessionCommands()->setDialogs({.chooseToLoad = [this](QWidget *, const QString &, const QString &) { return m_loadChoice; },
                                            .chooseToSave = [this](QWidget *, const QString &, const QString &, bool) { return m_saveChoice; }});
    m_questions.clear();
    m_window->resize(1200, 400);
    m_window->show();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
}

QString TestSessions::write(const QString &name, const QByteArray &bytes) const
{
    QDir().mkpath(QFileInfo(at(name)).absolutePath());
    QFile file(at(name));
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size())
        qFatal("the test can't write its file");
    return at(name);
}

QStringList TestSessions::names() const
{
    QStringList names;
    for (const Document *document : m_window->documentTabs()->documents())
        names << document->displayName();
    return names;
}

void TestSessions::type(Document *document, const QByteArray &text)
{
    document->textArea()->send(SCI_ADDTEXT, static_cast<Scintilla::uptr_t>(text.size()), reinterpret_cast<Scintilla::sptr_t>(text.constData()));
}

void TestSessions::closeTab(Document *document) const
{
    QVERIFY(m_window->fileCommands()->close(document));
}

void TestSessions::everyCharacterSetHasItsNumber()
{
    for (const QString &each : encodings::characterSets()) {
        QVERIFY2(code_pages::numberOf(each) > 0, qPrintable(each));
        QCOMPARE(code_pages::encodingOf(code_pages::numberOf(each)), each);
    }
    QCOMPARE(code_pages::numberOf("ISO 8859-15"), 28605);
    QCOMPARE(code_pages::numberOf("OEM-US : CP437"), 437);
    QCOMPARE(code_pages::numberOf("UTF-8"), -1);
    QCOMPARE(code_pages::numberOf("ANSI"), -1);
}

void TestSessions::savedAndLoaded()
{
    write("one.cpp", "int main()\n{\n    return 0;\n}\n\n\n");
    write("two.txt", "two\nlines\n");
    Document *one = open("one.cpp");
    Document *two = open("two.txt");
    two->textArea()->send(SCI_SETSEL, 1, 6);
    two->setTabColor(3);
    two->setPinned(true);
    two->setReadOnly(true);
    two->setWrapsLines(true);
    two->setLanguage("python", true);
    bookmarks::add(one->textArea(), {1, 3});
    m_window->documentTabs()->setCurrent(one);
    m_saveChoice = {.path = at("work.xml")};
    action(Command::SaveSession)->trigger();
    QVERIFY(m_questions.empty());
    closeTab(one);
    closeTab(two);
    QVERIFY(current()->isEmptyUnchangedNew());

    m_loadChoice = at("work.xml");
    action(Command::LoadSession)->trigger();
    QVERIFY(m_questions.empty());
    QCOMPARE(names(), QStringList({"one.cpp", "two.txt"}));
    QCOMPARE(current()->displayName(), QString("one.cpp"));
    QCOMPARE(bookmarks::lines(current()->textArea()), std::vector<bookmarks::Line>({1, 3}));
    QCOMPARE(current()->language(), QString("cpp"));
    QVERIFY(!current()->isLanguageChosen());
    two = m_window->documentTabs()->documents().back();
    QCOMPARE(two->tabColor(), 3);
    QVERIFY(two->isPinned());
    QVERIFY(two->isReadOnly());
    QCOMPARE(two->wrapsLines(), std::optional<bool>(true));
    QCOMPARE(two->language(), QString("python"));
    QCOMPARE(two->textArea()->send(SCI_GETANCHOR), 1);
    QCOMPARE(two->textArea()->send(SCI_GETCURRENTPOS), 6);
    QVERIFY(!two->isUnsaved());
}

void TestSessions::theFormat()
{
    write("one & two.cpp", "int a;\n");
    open("one & two.cpp");
    m_saveChoice = {.path = at("work.xml")};
    action(Command::SaveSession)->trigger();
    QFile file(at("work.xml"));
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QByteArray bytes = file.readAll();
    for (const char *part : {"<NotepadPlus>", "<Session activeView=\"0\">", "<mainView activeIndex=\"0\">", "lang=\"C++\"", "encoding=\"-1\"", "userReadOnly=\"no\"",
                             "one &amp; two.cpp", "tabColourId=\"-1\"", "RTL=\"no\"", "tabPinned=\"no\"", "<subView activeIndex=\"0\"/>"})
        QVERIFY2(bytes.contains(part), part);
    QVERIFY(!bytes.contains("FileBrowser"));
}

void TestSessions::aSessionOfTheReferenceProgram()
{
    write("one.txt", "\xEE\n\n\n");
    const QByteArray session = "<?xml version=\"1.0\" encoding=\"UTF-8\" ?>\n<NotepadPlus>\n<Session activeView=\"0\"><mainView activeIndex=\"1\">\n"
        "<File firstVisibleLine=\"0\" xOffset=\"0\" startPos=\"0\" endPos=\"0\" lang=\"None (Normal Text)\" encoding=\"-1\" filename=\"C:\\work\\gone.txt\" mapFirstVisibleDisplayLine=\"-1\"/>\n"
        "<File firstVisibleLine=\"-4\" startPos=\"x\" endPos=\"999\" lang=\"Strange\" encoding=\"1251\" tabColourId=\"4\" somethingNew=\"1\" filename=\"" + at("one.txt").toUtf8() + "\">"
        "<Mark line=\"1\"/><Mark line=\"77\"/><New/></File>\n</mainView><subView activeIndex=\"0\"/></Session></NotepadPlus>";
    m_loadChoice = write("theirs.xml", session);
    action(Command::LoadSession)->trigger();
    QCOMPARE(names(), QStringList("one.txt"));
    QCOMPARE(current()->encoding(), QString("Windows-1251"));
    QCOMPARE(current()->bytes(), QByteArray("\xD0\xBE\n\n\n"));
    QCOMPARE(current()->tabColor(), 5);
    QCOMPARE(current()->language(), QString("normal"));
    QCOMPARE(bookmarks::lines(current()->textArea()), std::vector<bookmarks::Line>({1}));
    QCOMPARE(m_questions.size(), std::size_t(1));
    QVERIFY(QDir::toNativeSeparators(m_questions.front().text).contains(QDir::toNativeSeparators("C:\\work\\gone.txt")));
}

// Such as one written by hand: the files keep the language that they have by themselves.
void TestSessions::aSessionWithoutLanguages()
{
    QByteArray files;
    for (const char *name : {"one.py", "two.py"}) {
        write(name, "pass\n");
        files += "<File " + QByteArray(files.isEmpty() ? "" : "lang=\"\" ") + "filename=\"" + at(name).toUtf8() + "\"/>";
    }
    m_loadChoice = write("own.xml", "<NotepadPlus><Session activeView=\"0\"><mainView activeIndex=\"0\">" + files + "</mainView></Session></NotepadPlus>");
    action(Command::LoadSession)->trigger();
    QCOMPARE(names(), QStringList({"one.py", "two.py"}));
    for (const Document *document : m_window->documentTabs()->documents()) {
        QCOMPARE(document->language(), QString("python"));
        QVERIFY(!document->isLanguageChosen());
    }
}

void TestSessions::openTabsStayAsTheyAre()
{
    write("one.txt", "one");
    write("two.txt", "two");
    open("one.txt");
    open("two.txt");
    m_saveChoice = {.path = at("work.xml")};
    action(Command::SaveSession)->trigger();
    closeTab(m_window->documentTabs()->documents().back());
    Document *one = current();
    type(one, "x");
    one->setTabColor(2);
    write("three.txt", "three");
    Document *three = open("three.txt");

    m_loadChoice = at("work.xml");
    action(Command::LoadSession)->trigger();
    QCOMPARE(names(), QStringList({"one.txt", "three.txt", "two.txt"}));
    QCOMPARE(m_window->documentTabs()->documents().front(), one);
    QCOMPARE(one->bytes(), QByteArray("xone"));
    QVERIFY(one->isUnsaved());
    QCOMPARE(one->tabColor(), 2);
    QCOMPARE(m_window->documentTabs()->documents()[1], three);
    action(Command::LoadSession)->trigger();
    QCOMPARE(m_window->documentTabs()->count(), 3);
}

void TestSessions::twoAreas()
{
    for (const char *name : {"one.txt", "two.txt", "three.txt"}) {
        write(name, "line\nline\n");
        open(name);
    }
    DocumentTabs *tabs = m_window->documentTabs();
    tabs->moveToOther();  // three.txt
    tabs->setCurrent(tabs->documentsIn(0).front(), 0);
    tabs->cloneToOther();  // one.txt is in both
    QVERIFY(tabs->isSplit());
    const std::size_t first = tabs->documentsIn(0).size();
    const std::size_t second = tabs->documentsIn(1).size();
    QCOMPARE(second, std::size_t(2));
    m_saveChoice = {.path = at("work.xml")};
    action(Command::SaveSession)->trigger();
    m_answer = Answer::No;
    QVERIFY(m_window->fileCommands()->closeAll());
    QVERIFY(!tabs->isSplit());

    m_loadChoice = at("work.xml");
    action(Command::LoadSession)->trigger();
    QVERIFY(tabs->isSplit());
    QCOMPARE(tabs->documentsIn(0).size(), first);
    QCOMPARE(tabs->documentsIn(1).size(), second);
    QCOMPARE(tabs->count(), 3);
    QVERIFY(m_questions.empty());
}

void TestSessions::theFoldersToo()
{
    write("work/sub/deep/one.txt", "one");
    open("work/sub/deep/one.txt");
    WorkspacePanel *panel = m_window->workspacePanel();
    panel->addFolder(at("work"));
    panel->tree()->locate(at("work/sub/deep/one.txt"));
    QTRY_COMPARE(panel->tree()->unfoldedIn(at("work")), QStringList({at("work/sub"), at("work/sub/deep")}));
    QTRY_VERIFY(panel->tree()->currentItem() != nullptr && FolderTree::pathOf(panel->tree()->currentItem()) == at("work/sub/deep/one.txt"));
    m_saveChoice = {.path = at("work.xml"), .withFolders = true};
    action(Command::SaveSession)->trigger();
    panel->tree()->removeAll();

    m_loadChoice = at("work.xml");
    action(Command::LoadSession)->trigger();
    QCOMPARE(panel->tree()->roots(), QStringList(at("work")));
    QTRY_VERIFY(panel->tree()->currentItem() != nullptr && FolderTree::pathOf(panel->tree()->currentItem()) == at("work/sub/deep/one.txt"));
    QCOMPARE(panel->tree()->unfoldedIn(at("work")), QStringList({at("work/sub"), at("work/sub/deep")}));
    // Loaded again nothing is there twice.
    action(Command::LoadSession)->trigger();
    QCOMPARE(panel->tree()->roots().size(), 1);
    QVERIFY(m_questions.empty());
}

void TestSessions::tabsWithoutAFile()
{
    QVERIFY(!action(Command::SaveSession)->isEnabled());
    type(current(), "notes");
    write("one.txt", "one");
    open("one.txt");
    QVERIFY(action(Command::SaveSession)->isEnabled());
    m_saveChoice = {.path = at("work.xml")};
    action(Command::SaveSession)->trigger();
    QCOMPARE(m_questions.size(), std::size_t(1));
    QVERIFY(m_questions.front().text.contains("new 1"));
}

void TestSessions::noSession()
{
    type(current(), "x");
    for (const char *bytes : {"", "just text", "<other><Session/></other>", "<NotepadPlus></NotepadPlus>", "<NotepadPlus><Session><mainView>"}) {
        m_questions.clear();
        m_loadChoice = write("wrong.xml", bytes);
        action(Command::LoadSession)->trigger();
        QCOMPARE(m_questions.size(), std::size_t(1));
        QCOMPARE(m_questions.front().kind, Question::Kind::Error);
        QCOMPARE(m_window->documentTabs()->count(), 1);
    }
}

void TestSessions::itsExtension()
{
    write("one.txt", "one");
    open("one.txt");
    m_saveChoice = {.path = at("work.ses")};
    action(Command::SaveSession)->trigger();
    closeTab(current());
    m_window->fileCommands()->openPaths({at("work.ses")});
    QCOMPARE(names(), QStringList("work.ses"));
    closeTab(current());
    FileSettings settings = m_window->fileCommands()->settings();
    settings.sessionExtension = ".ses";
    m_window->fileCommands()->setSettings(settings);
    m_window->fileCommands()->openPaths({at("work.ses")});
    QCOMPARE(names(), QStringList("one.txt"));
}

void TestSessions::restore()
{
    write("one.txt", "one");
    write("two.txt", "two");
    open("one.txt");
    open("two.txt");
    start();
    QCOMPARE(names(), QStringList({"one.txt", "two.txt"}));
    QVERIFY(!action(Command::RestorePreviousSession)->isEnabled());
    closeTab(m_window->documentTabs()->documents().front());
    QVERIFY(action(Command::RestorePreviousSession)->isEnabled());
    type(current(), "x");
    action(Command::RestorePreviousSession)->trigger();
    QCOMPARE(names(), QStringList({"two.txt", "one.txt"}));
    QCOMPARE(m_window->documentTabs()->documents().front()->bytes(), QByteArray("xtwo"));
    QVERIFY(!action(Command::RestorePreviousSession)->isEnabled());
    QVERIFY(m_questions.empty());
}

void TestSessions::restoreAgain()
{
    write("one.txt", "one");
    type(open("one.txt"), "unsaved ");
    start();
    for (int time = 0; time < 2; ++time) {
        QCOMPARE(names(), QStringList("one.txt"));
        QCOMPARE(current()->bytes(), QByteArray("unsaved one"));
        QVERIFY(current()->isUnsaved());
        m_answer = Answer::No;  // not saved
        closeTab(current());
        QVERIFY(current()->isEmptyUnchangedNew());
        action(Command::RestorePreviousSession)->trigger();
    }
    QCOMPARE(current()->bytes(), QByteArray("unsaved one"));
    QCOMPARE(current()->path(), at("one.txt"));
}

void TestSessions::keptTextOfAnOpenFile()
{
    write("one.txt", "one");
    type(open("one.txt"), "unsaved ");
    start();
    m_answer = Answer::No;
    closeTab(current());
    Document *one = open("one.txt");
    QCOMPARE(one->bytes(), QByteArray("one"));
    QVERIFY(action(Command::RestorePreviousSession)->isEnabled());
    action(Command::RestorePreviousSession)->trigger();
    QCOMPARE(names(), QStringList({"one.txt", "one (previous).txt"}));
    QCOMPARE(one->bytes(), QByteArray("one"));
    QVERIFY(!one->isUnsaved());
    const Document *kept = m_window->documentTabs()->documents().back();
    QVERIFY(kept->isNew());
    QVERIFY(kept->isUnsaved());
    QCOMPARE(kept->bytes(), QByteArray("unsaved one"));
    QVERIFY(!action(Command::RestorePreviousSession)->isEnabled());
    start();
    QCOMPARE(names(), QStringList({"one.txt", "one (previous).txt"}));
    QCOMPARE(m_window->documentTabs()->documents().back()->bytes(), QByteArray("unsaved one"));
}

void TestSessions::filesThatAreGone()
{
    write("one.txt", "one");
    write("two.txt", "two");
    open("one.txt");
    open("two.txt");
    start();
    QVERIFY(m_window->fileCommands()->closeAll());
    QVERIFY(QFile::remove(at("one.txt")));
    action(Command::RestorePreviousSession)->trigger();
    QCOMPARE(names(), QStringList("two.txt"));
    QCOMPARE(m_questions.size(), std::size_t(1));
    QVERIFY(m_questions.front().text.contains(shownPath(at("one.txt"))));
}

void TestSessions::leavingWithoutFiles()
{
    write("one.txt", "one");
    open("one.txt");
    start();
    closeTab(current());
    start();
    QVERIFY(current()->isEmptyUnchangedNew());
    action(Command::RestorePreviousSession)->trigger();
    QCOMPARE(names(), QStringList("one.txt"));
}

void TestSessions::withReopeningOff()
{
    FileSettings settings = m_window->fileCommands()->settings();
    settings.reopensFiles = false;
    m_window->fileCommands()->setSettings(settings);
    keepFileSettings(*m_settings, settings);
    write("one.txt", "one");
    open("one.txt");
    start();
    QVERIFY(current()->isEmptyUnchangedNew());
    action(Command::RestorePreviousSession)->trigger();
    QCOMPARE(names(), QStringList("one.txt"));
    closeTab(current());
    start();
    action(Command::RestorePreviousSession)->trigger();
    QCOMPARE(names(), QStringList("one.txt"));
}

void TestSessions::nothingToRestore()
{
    QVERIFY(!action(Command::RestorePreviousSession)->isEnabled());
    start();
    QVERIFY(!action(Command::RestorePreviousSession)->isEnabled());
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    setUpApplication();
    TestSessions test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_sessions.moc"
