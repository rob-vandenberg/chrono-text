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
#include "documents/questions.h"
#include "main_window.h"
#include "search/find_window.h"
#include "search/finder.h"
#include "settings/appearance.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/theme.h"
#include "workspace/folder_tree.h"
#include "workspace/workspace_panel.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QClipboard>
#include <QContextMenuEvent>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QMenu>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QToolButton>
#include <QUrl>

#include <algorithm>
#include <memory>
#include <optional>

// --- Version ------------------------------------------------------------
// test_workspace.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Paths are shown as Windows writes them
// v1.2.172: Also runs on Windows
// v1.0.133: Uses the Chrono C++ library
// v0.2.89: Open in Terminal works
// v0.2.85: Initial release

using namespace chrono_text;

// View › Folder as Workspace, and File › Open Folder as Workspace...
class TestWorkspace : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void openFolderAsWorkspace();
    void foldersFirstThenFiles();
    void openingFiles();
    void foldersInsideEachOther();
    void removeTouchesNothing();
    void changesOnDiskShow();
    void whatIsUnfoldedIsKept();
    void aRootThatIsGone();
    void unfoldAllAndFoldAll();
    void locatingTheCurrentFile();
    void linksToFolders();
    void theMenus();
    void aProgramIsAskedFirst();
    void filesThatAreGone();
    void aLargeFolder();

private:
    FolderTree *tree() const { return m_window->workspacePanel()->tree(); }
    DocumentTabs *tabs() const { return m_window->documentTabs(); }
    QString at(const QString &name) const { return m_disk->filePath(name); }
    void start();
    void write(const QString &name, const QByteArray &text = "text") const;
    void addFolder(const QString &name) const;
    // All rows in view: "root>folder>file", a folder that is unfolded with "-", one that isn't with "+".
    QString rows() const;
    QTreeWidgetItem *row(const QString &path) const;
    QMenu *menuOn(const QTreeWidgetItem *row) const;
    static QStringList textsOf(const QMenu *menu);
    void choose(const QTreeWidgetItem *row, const QString &text) const;
    void doubleClick(const QTreeWidgetItem *row) const;

    QStringList m_questions;
    std::optional<Answer> m_answer;
    QStringList m_opened;
    QStringList m_shown;
    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QTemporaryDir> m_disk;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
};

void TestWorkspace::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    m_disk = std::make_unique<QTemporaryDir>();
    start();
}

void TestWorkspace::cleanup()
{
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_folder.reset();
    m_disk.reset();
    setProgramScale(100);
}

void TestWorkspace::start()
{
    if (m_window)
        QVERIFY(m_window->close());
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.ini"), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), m_folder->filePath("backup"));
    m_questions.clear();
    m_answer.reset();
    m_opened.clear();
    m_shown.clear();
    m_window->fileCommands()->setAsker([this](QWidget *, const Question &question) {
        m_questions << question.text;
        return m_answer.value_or(question.defaultAnswer);
    });
    m_window->workspacePanel()->setDesktop({.open = [this](const QUrl &url) { m_opened << url.toLocalFile(); return true; },
                                            .showFile = [this](const QString &path) { m_shown << path; },
                                            .openTerminal = [this](const QString &folder) { m_shown << "terminal " + folder; return true; }});
    m_window->resize(1000, 600);
    m_window->show();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
}

void TestWorkspace::write(const QString &name, const QByteArray &text) const
{
    QDir(m_disk->path()).mkpath(QFileInfo(at(name)).path());
    QFile file(at(name));
    if (!file.open(QIODevice::WriteOnly))
        qFatal("%s", qPrintable(name));
    file.write(text);
}

void TestWorkspace::addFolder(const QString &name) const
{
    m_window->workspacePanel()->setFolderChooser([path = at(name)](QWidget *, const QString &) { return path; });
    m_window->actionFor(Command::OpenWorkspaceFolder)->trigger();
}

QString TestWorkspace::rows() const
{
    QStringList all;
    for (const QTreeWidgetItem *each = tree()->topLevelItemCount() == 0 ? nullptr : tree()->topLevelItem(0); each != nullptr; each = tree()->itemBelow(each)) {
        int depth = 0;
        for (const QTreeWidgetItem *above = each->parent(); above != nullptr; above = above->parent())
            ++depth;
        all += QString(depth, '>') + each->text(0)
            + (FolderTree::kindOf(each) == FolderTree::Kind::File ? "" : each->isExpanded() ? "-" : "+") + (FolderTree::isGone(each) ? "!" : "");
    }
    return all.join(' ');
}

QTreeWidgetItem *TestWorkspace::row(const QString &path) const
{
    for (QTreeWidgetItem *each = tree()->topLevelItem(0); each != nullptr; each = tree()->itemBelow(each)) {
        if (FolderTree::pathOf(each) == at(path))
            return each;
    }
    qFatal("%s", qPrintable(path));
}

QMenu *TestWorkspace::menuOn(const QTreeWidgetItem *row) const
{
    if (auto *open = m_window->findChild<QMenu *>("workspace-menu"))
        open->close();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    const QPoint place = row == nullptr ? QPoint(20, tree()->viewport()->height() - 5) : tree()->visualItemRect(row).center();
    QContextMenuEvent event(QContextMenuEvent::Mouse, place, tree()->viewport()->mapToGlobal(place));
    QCoreApplication::sendEvent(tree()->viewport(), &event);
    return m_window->findChild<QMenu *>("workspace-menu");
}

QStringList TestWorkspace::textsOf(const QMenu *menu)
{
    QStringList all;
    for (const QAction *each : menu->actions())
        all += each->isSeparator() ? "|" : each->text() + (each->isEnabled() ? "" : " (gray)");
    return all;
}

void TestWorkspace::choose(const QTreeWidgetItem *row, const QString &text) const
{
    QMenu *menu = menuOn(row);
    QVERIFY(menu != nullptr);
    for (QAction *each : menu->actions()) {
        if (each->text() == text && each->isEnabled()) {
            menu->close();
            each->trigger();
            return;
        }
    }
    QFAIL(qPrintable(text));
}

void TestWorkspace::doubleClick(const QTreeWidgetItem *row) const
{
    const QPoint place = tree()->visualItemRect(row).center();
    QTest::mouseClick(tree()->viewport(), Qt::LeftButton, {}, place);
    QTest::mouseDClick(tree()->viewport(), Qt::LeftButton, {}, place);
}

void TestWorkspace::openFolderAsWorkspace()
{
    write("work/a.txt");
    QVERIFY(!m_window->workspacePanel()->isVisible());
    addFolder("work");
    QVERIFY(m_window->workspacePanel()->isVisible());
    QVERIFY(m_window->actionFor(Command::FolderAsWorkspace)->isChecked());
    QCOMPARE(m_window->dockWidgetArea(m_window->workspacePanel()), Qt::LeftDockWidgetArea);
    QTRY_COMPARE(rows(), QString("work- >a.txt"));
    // Cancelled: nothing happens.
    m_window->workspacePanel()->setFolderChooser([](QWidget *, const QString &) { return QString(); });
    m_window->actionFor(Command::OpenWorkspaceFolder)->trigger();
    QCOMPARE(tree()->roots(), QStringList(at("work")));
    m_window->actionFor(Command::FolderAsWorkspace)->trigger();
    QVERIFY(!m_window->workspacePanel()->isVisible());
    QVERIFY(m_window->textArea()->hasFocus());
}

void TestWorkspace::foldersFirstThenFiles()
{
    for (const char *name : {"work/part10.txt", "work/part2.txt", "work/Alpha.txt", "work/beta.txt", "work/zoo/inside.txt", "work/Art/x.txt", "work/.hidden"})
        write(name);
    addFolder("work");
    QTRY_COMPARE(rows(), QString("work- >Art+ >zoo+ >.hidden >Alpha.txt >beta.txt >part2.txt >part10.txt"));
    // Read only when it is unfolded.
    QCOMPARE(row("work/zoo")->childCount(), 0);
    tree()->setCurrentItem(row("work/zoo"));
    QTest::keyClick(tree(), Qt::Key_Return);
    QTRY_COMPARE(row("work/zoo")->childCount(), 1);
    QTest::keyClick(tree(), Qt::Key_Return);
    QVERIFY(!row("work/zoo")->isExpanded());
    QCOMPARE(row("work/beta.txt")->toolTip(0), shownPath(at("work/beta.txt")));
    QCOMPARE(row("work")->toolTip(0), shownPath(at("work")));
    QVERIFY(!row("work/zoo")->icon(0).isNull());
    QCOMPARE(tree()->columnWidth(0), tree()->viewport()->width());
}

void TestWorkspace::openingFiles()
{
    write("work/a.txt", "one");
    write("work/b.txt", "two");
    addFolder("work");
    QTRY_COMPARE(tree()->topLevelItem(0)->childCount(), 2);
    doubleClick(row("work/a.txt"));
    QCOMPARE(tabs()->current()->path(), at("work/a.txt"));
    QVERIFY(m_window->textArea()->hasFocus());
    tree()->setFocus();
    tree()->setCurrentItem(row("work/b.txt"));
    QTest::keyClick(tree(), Qt::Key_Enter);
    QCOMPARE(tabs()->current()->path(), at("work/b.txt"));
    QCOMPARE(tabs()->count(), 2);
    tree()->setFocus();
    QTest::keyClick(tree(), Qt::Key_Escape);
    QVERIFY(m_window->textArea()->hasFocus());
}

void TestWorkspace::foldersInsideEachOther()
{
    write("work/deep/down/a.txt");
    write("work-other/b.txt");
    addFolder("work/deep");
    addFolder("work-other");
    QCOMPARE(tree()->roots().size(), 2);
    // Inside a root: the panel goes to it.
    addFolder("work/deep/down");
    QCOMPARE(tree()->roots().size(), 2);
    QTRY_COMPARE(FolderTree::pathOf(tree()->currentItem()), at("work/deep/down"));
    addFolder("work/deep");
    QTRY_COMPARE(FolderTree::pathOf(tree()->currentItem()), at("work/deep"));
    QVERIFY(m_questions.isEmpty());
    addFolder("work");
    QCOMPARE(m_questions.size(), 1);
    QVERIFY(m_questions[0].contains(shownPath(at("work/deep"))));
    QCOMPARE(tree()->roots(), QStringList({at("work/deep"), at("work-other")}));
}

void TestWorkspace::removeTouchesNothing()
{
    write("one/a.txt");
    write("two/b.txt");
    addFolder("one");
    addFolder("two");
    QTRY_COMPARE(rows(), QString("one- >a.txt two- >b.txt"));
    m_window->textArea()->send(SCI_ADDTEXT, 4, reinterpret_cast<Scintilla::sptr_t>("text"));
    m_window->textArea()->send(SCI_SELECTALL);
    const QByteArray text = tabs()->current()->bytes();
    tree()->setFocus();
    tree()->setCurrentItem(row("one/a.txt"));
    QTest::keyClick(tree(), Qt::Key_Delete);
    QCOMPARE(tree()->roots().size(), 2);
    tree()->setCurrentItem(row("one"));
    QTest::keyClick(tree(), Qt::Key_Delete);
    QCOMPARE(rows(), QString("two- >b.txt"));
    choose(row("two"), "Remove");
    QCOMPARE(rows(), QString());
    addFolder("one");
    addFolder("two");
    QTRY_COMPARE(rows(), QString("one- >a.txt two- >b.txt"));
    choose(nullptr, "Remove All");
    QCOMPARE(rows(), QString());
    QVERIFY(QFile::exists(at("one/a.txt")) && QFile::exists(at("two/b.txt")));
    QCOMPARE(tabs()->current()->bytes(), text);
}

void TestWorkspace::changesOnDiskShow()
{
    for (const char *name : {"work/a.txt", "work/c.txt", "work/sub/x.txt", "work/old/y.txt"})
        write(name);
    addFolder("work");
    QTRY_VERIFY(tree()->topLevelItem(0)->childCount() == 4);
    row("work/sub")->setExpanded(true);
    QTRY_COMPARE(rows(), QString("work- >old+ >sub- >>x.txt >a.txt >c.txt"));
    tree()->setCurrentItem(row("work/c.txt"));
    write("work/b.txt");
    write("work/sub/new.txt");
    QVERIFY(QFile::rename(at("work/old"), at("work/young")));
    QVERIFY(QFile::remove(at("work/a.txt")));
    QTRY_COMPARE_WITH_TIMEOUT(rows(), QString("work- >sub- >>new.txt >>x.txt >young+ >b.txt >c.txt"), 8000);
    QCOMPARE(tree()->currentItem(), row("work/c.txt"));
    // A file that became a folder.
    QVERIFY(QFile::remove(at("work/b.txt")));
    write("work/b.txt/inside.txt");
    QTRY_COMPARE_WITH_TIMEOUT(rows(), QString("work- >b.txt+ >sub- >>new.txt >>x.txt >young+ >c.txt"), 8000);
}

void TestWorkspace::whatIsUnfoldedIsKept()
{
    for (const char *name : {"one/sub/deep/a.txt", "one/other/b.txt", "two/c.txt"})
        write(name);
    addFolder("one");
    addFolder("two");
    QTRY_VERIFY(rows().contains(">sub+"));
    row("one/sub")->setExpanded(true);
    QTRY_VERIFY(rows().contains(">deep+"));
    row("one/sub/deep")->setExpanded(true);
    row("two")->setExpanded(false);
    const QString expected("one- >other+ >sub- >>deep- >>>a.txt two+");
    QTRY_COMPARE(rows(), expected);
    start();
    QVERIFY(!m_window->workspacePanel()->isVisible());
    m_window->actionFor(Command::FolderAsWorkspace)->trigger();
    QTRY_COMPARE(rows(), expected);
}

void TestWorkspace::aRootThatIsGone()
{
    write("drive/sub/a.txt");
    write("here/b.txt");
    addFolder("drive");
    addFolder("here");
    QTRY_VERIFY(rows().contains(">sub+"));
    row("drive/sub")->setExpanded(true);
    QTRY_COMPARE(rows(), QString("drive- >sub- >>a.txt here- >b.txt"));
    QVERIFY(QFile::rename(at("drive"), at("away")));
    QTRY_COMPARE_WITH_TIMEOUT(rows(), QString("drive-! here- >b.txt"), 8000);
    QVERIFY(textsOf(menuOn(row("drive"))).contains("Remove"));
    QVERIFY(textsOf(menuOn(row("drive"))).contains("Open in File Manager (gray)"));
    start();
    m_window->actionFor(Command::FolderAsWorkspace)->trigger();
    QTRY_COMPARE(rows(), QString("drive-! here- >b.txt"));
    QVERIFY(QFile::rename(at("away"), at("drive")));
    QTRY_COMPARE_WITH_TIMEOUT(rows(), QString("drive- >sub- >>a.txt here- >b.txt"), 8000);
    QVERIFY(m_questions.isEmpty());
}

void TestWorkspace::unfoldAllAndFoldAll()
{
    for (const char *name : {"one/a/b/c/x.txt", "one/d/y.txt", "two/e/z.txt"})
        write(name);
    const WorkspacePanel *panel = m_window->workspacePanel();
    QVERIFY(!panel->unfoldButton()->isEnabled() && !panel->foldButton()->isEnabled());
    addFolder("one");
    addFolder("two");
    panel->unfoldButton()->click();
    QTRY_COMPARE(rows(), QString("one- >a- >>b- >>>c- >>>>x.txt >d- >>y.txt two- >e- >>z.txt"));
    panel->foldButton()->click();
    QCOMPARE(rows(), QString("one+ two+"));
    // Folded all, the folders in it are folded too.
    tree()->topLevelItem(0)->setExpanded(true);
    QCOMPARE(rows(), QString("one- >a+ >d+ two+"));
    // It stops somewhere.
    for (int folder = 0; folder < FolderTree::mostUnfolded + 50; ++folder)
        QVERIFY(QDir().mkpath(at("many/f" + QString::number(folder))));
    addFolder("many");
    QSignalSpy stopped(tree(), &FolderTree::unfoldingStopped);
    panel->unfoldButton()->click();
    QTRY_COMPARE_WITH_TIMEOUT(stopped.size(), 1, 10000);
}

void TestWorkspace::locatingTheCurrentFile()
{
    write("work/a/b/c.txt");
    write("other/d.txt");
    addFolder("work");
    QToolButton *locate = m_window->workspacePanel()->locateButton();
    QVERIFY(!locate->isEnabled());
    m_window->fileCommands()->openPath(at("other/d.txt"));
    QVERIFY(!locate->isEnabled());
    m_window->fileCommands()->openPath(at("work/a/b/c.txt"));
    QVERIFY(locate->isEnabled());
    locate->click();
    QTRY_COMPARE(FolderTree::pathOf(tree()->currentItem()), at("work/a/b/c.txt"));
    QVERIFY(tree()->viewport()->rect().contains(tree()->visualItemRect(tree()->currentItem()).center()));
    // One that is new on disk since the folder was read.
    write("work/a/b/new.txt");
    m_window->fileCommands()->openPath(at("work/a/b/new.txt"));
    locate->click();
    QTRY_COMPARE(FolderTree::pathOf(tree()->currentItem()), at("work/a/b/new.txt"));
    // One that is gone: its folder.
    QVERIFY(QFile::remove(at("work/a/b/new.txt")));
    QTRY_VERIFY_WITH_TIMEOUT(!rows().contains("new.txt"), 8000);
    locate->click();
    QTRY_COMPARE(FolderTree::pathOf(tree()->currentItem()), at("work/a/b"));
}

void TestWorkspace::linksToFolders()
{
#ifdef Q_OS_WIN
    QSKIP("links need a right of their own on Windows");
#endif
    write("work/sub/a.txt");
    QVERIFY(QFile::link(at("work"), at("work/sub/circle")));
    QVERIFY(QFile::link(at("work/sub"), at("work/link")));
    addFolder("work");
    m_window->workspacePanel()->unfoldButton()->click();
    QTRY_COMPARE(rows(), QString("work- >link+ >sub- >>circle+ >>a.txt"));
    tree()->setFocus();
    tree()->setCurrentItem(row("work/link"));
    QTest::keyClick(tree(), Qt::Key_Return);
    QVERIFY(!row("work/link")->isExpanded());
    // Followed, as Settings can say; a circle ends by itself.
    FileSettings settings = m_window->fileCommands()->settings();
    settings.followsWorkspaceLinks = true;
    m_window->fileCommands()->setSettings(settings);
    QTest::keyClick(tree(), Qt::Key_Return);
    QTRY_COMPARE(row("work/link")->childCount(), 2);
    m_window->workspacePanel()->foldButton()->click();
    m_window->workspacePanel()->unfoldButton()->click();
    const QString all("work- >link- >>circle- >>>link+ >>>sub+ >>a.txt >sub- >>circle- >>>link+ >>>sub+ >>a.txt");
    QTRY_COMPARE(rows(), all);
    QTest::qWait(300);
    QCOMPARE(rows(), all);
    settings.followsWorkspaceLinks = false;
    m_window->fileCommands()->setSettings(settings);
    QCOMPARE(rows(), QString("work- >link+ >sub- >>circle+ >>a.txt"));
}

void TestWorkspace::theMenus()
{
    write("work/sub/a.txt");
    write("work/b.txt");
    addFolder("work");
    QTRY_COMPARE(tree()->topLevelItem(0)->childCount(), 2);
    QCOMPARE(textsOf(menuOn(nullptr)), QStringList({"Add...", "Remove All"}));
    QCOMPARE(textsOf(menuOn(row("work"))), QStringList({"Remove", "|", "Copy Path", "Find in Files...", "|", "Open in File Manager", "Open in Terminal"}));
    QCOMPARE(textsOf(menuOn(row("work/sub"))), QStringList({"Copy Path", "Find in Files...", "|", "Open in File Manager", "Open in Terminal"}));
    QCOMPARE(textsOf(menuOn(row("work/b.txt"))), QStringList({"Open", "|", "Copy Path", "Copy File Name", "Open in Default Program", "|", "Open in File Manager", "Open in Terminal"}));
    choose(row("work/sub"), "Copy Path");
    QCOMPARE(QGuiApplication::clipboard()->text(), shownPath(at("work/sub")));
    choose(row("work/b.txt"), "Copy File Name");
    QCOMPARE(QGuiApplication::clipboard()->text(), QString("b.txt"));
    choose(row("work/b.txt"), "Open in Default Program");
    choose(row("work/sub"), "Open in File Manager");
    QCOMPARE(m_opened, QStringList({at("work/b.txt"), at("work/sub")}));
    choose(row("work/b.txt"), "Open in File Manager");
    QCOMPARE(m_shown, QStringList(at("work/b.txt")));
    choose(row("work/b.txt"), "Open");
    QCOMPARE(tabs()->current()->path(), at("work/b.txt"));
    choose(row("work/sub"), "Find in Files...");
    auto *window = m_window->findChild<FindWindow *>();
    QVERIFY(window != nullptr && window->isVisible());
    QCOMPARE(window->tab(), FindWindow::Tab::Files);
    QCOMPARE(window->options().folder, at("work/sub"));
    window->close();
    m_window->workspacePanel()->setFolderChooser([this](QWidget *, const QString &) { return at("work"); });
    choose(nullptr, "Add...");
    QCOMPARE(tree()->roots().size(), 1);
    QVERIFY(m_questions.isEmpty());
}

void TestWorkspace::aProgramIsAskedFirst()
{
#ifdef Q_OS_WIN
    QSKIP("programs are other files on Windows");
#endif
    write("work/tool.sh", "#!/bin/sh\necho\n");
    write("work/notes.txt", "notes\n");
    write("work/app.desktop", "[Desktop Entry]\nType=Application\nExec=true\n");
    QVERIFY(QFile::copy("/bin/true", at("work/program")));
    for (const char *name : {"work/tool.sh", "work/notes.txt", "work/program"})
        QVERIFY(QFile::setPermissions(at(name), QFile::permissions(at(name)) | QFile::ExeOwner));
    addFolder("work");
    QTRY_COMPARE(tree()->topLevelItem(0)->childCount(), 4);
    for (const char *name : {"work/tool.sh", "work/app.desktop", "work/program"})
        choose(row(name), "Open in Default Program");
    QCOMPARE(m_questions.size(), 3);
    QVERIFY(m_opened.isEmpty());
    // On some disks every file may be run.
    choose(row("work/notes.txt"), "Open in Default Program");
    QCOMPARE(m_questions.size(), 3);
    m_answer = Answer::Yes;
    choose(row("work/tool.sh"), "Open in Default Program");
    QCOMPARE(m_opened, QStringList({at("work/notes.txt"), at("work/tool.sh")}));
    m_shown.clear();
    choose(row("work"), "Open in Terminal");
    choose(row("work/tool.sh"), "Open in Terminal");
    QCOMPARE(m_shown, QStringList({"terminal " + at("work"), "terminal " + at("work")}));
}

void TestWorkspace::filesThatAreGone()
{
    write("work/a.txt");
    write("work/b.txt");
    addFolder("work");
    QTRY_COMPARE(tree()->topLevelItem(0)->childCount(), 2);
    QVERIFY(QFile::remove(at("work/a.txt")));
    m_answer = Answer::Ok;
    doubleClick(row("work/a.txt"));
    QCOMPARE(m_questions.size(), 1);
    QVERIFY(!QFile::exists(at("work/a.txt")));  // it isn't made
    QTRY_COMPARE_WITH_TIMEOUT(rows(), QString("work- >b.txt"), 8000);
}

void TestWorkspace::aLargeFolder()
{
    QVERIFY(QDir().mkpath(at("large")));
    constexpr int files = 50'000;
    for (int number = 0; number < files; ++number) {
        QFile file(at("large/file" + QString::number(number)));
        QVERIFY(file.open(QIODevice::WriteOnly));
    }
    addFolder("large");
    // The window goes on meanwhile.
    QElapsedTimer clock;
    qint64 longest = 0;
    while (tree()->topLevelItem(0)->childCount() == 0) {
        clock.start();
        QCoreApplication::processEvents();
        longest = std::max(longest, clock.elapsed());
        QTest::qWait(1);
    }
    QCOMPARE(tree()->topLevelItem(0)->childCount(), files);
    clock.start();
    QCoreApplication::processEvents();
    longest = std::max(longest, clock.elapsed());
    qDebug() << "longest wait" << longest << "ms";
    QVERIFY2(longest < 1000, qPrintable(QString::number(longest)));
    write("large/another");
    QTRY_COMPARE_WITH_TIMEOUT(tree()->topLevelItem(0)->childCount(), files + 1, 8000);
}

QTEST_MAIN(TestWorkspace)
#include "test_workspace.moc"
