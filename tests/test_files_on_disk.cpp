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
#include "files_on_disk/disk_commands.h"
#include "files_on_disk/file_rename.h"
#include "files_on_disk/rename_window.h"
#include "files_on_disk/terminal.h"
#include "main_window.h"
#include "settings/appearance.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/theme.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QDirIterator>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>

#include <algorithm>
#include <memory>
#include <vector>

// --- Version ------------------------------------------------------------
// test_files_on_disk.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Paths are shown as Windows writes them
// v1.2.172: Also runs on Windows
// v1.0.133: Uses the Chrono C++ library
// v0.2.89: Initial release

using namespace chrono_text;

// The commands of the File menu for the file of a tab. Every file here is made by the test, and so is the trash.
class TestFilesOnDisk : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void aFileNeverReplacesAnother();
    void aLinkToNothingIsNotReplaced();
    void theTerminals();
    void whereAFileIs();
    void aProgramAsksFirst();
    void rename();
    void namesThatCanNotBe();
    void aFileThatAppearsMeanwhileStays();
    void aTabWithoutAFile();
    void theGivenNameComesBack();
    void trash();
    void trashThatFails();
    void theTrashOfTheDesktop();
    void withoutAFileTheyAreGray();

private:
    QString write(const QString &name, const QByteArray &bytes) const;
    static QByteArray read(const QString &path);
    Document *open(const QString &path) const { return m_window->fileCommands()->openPath(path); }
    Document *current() const { return m_window->documentTabs()->current(); }
    void run(Command command) const { m_window->actionFor(command)->trigger(); }
    RenameWindow *renameWindow() const;
    void renameTo(const QString &name) const;
    void start();

    std::vector<Question> m_questions;
    Answer m_answer = Answer::Yes;
    QStringList m_opened;
    QString m_default;
    bool m_hasTerminal = true;
    bool m_hasTrash = true;

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
};

void TestFilesOnDisk::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
}

void TestFilesOnDisk::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    qputenv("HOME", QFile::encodeName(m_folder->path()));  // the trash of the test
    qputenv("XDG_DATA_HOME", QFile::encodeName(m_folder->filePath("share")));
    m_answer = Answer::Yes;
    m_default = "other.desktop";
    m_hasTerminal = true;
    m_hasTrash = true;
    start();
}

void TestFilesOnDisk::cleanup()
{
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_folder.reset();
    setProgramScale(100);
}

void TestFilesOnDisk::start()
{
    if (m_window)
        QVERIFY(m_window->close());
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.ini"), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), m_folder->filePath("backup"));
    m_window->fileCommands()->setAsker([this](QWidget *, const Question &question) {
        m_questions.push_back(question);
        return question.answers.size() == 1 ? question.answers.front() : m_answer;
    });
    m_window->diskCommands()->opener().setDesktop({.open = [this](const QUrl &url) { m_opened << "open " + url.toLocalFile(); return true; },
                                                  .showFile = [this](const QString &path) { m_opened << "show " + path; },
                                                  .openTerminal = [this](const QString &folder) { m_opened << "terminal " + folder; return m_hasTerminal; },
#ifdef Q_OS_WIN  // the trash there is that of whoever runs the test
                                                  .moveToTrash = [this](const QString &path) { return m_hasTrash && QFile::remove(path); },
#else
                                                  .moveToTrash = [this](const QString &path) { return m_hasTrash && standardDesktop().moveToTrash(path); },
#endif
                                                  .programFor = [this](const QString &) { return m_default; }});
    m_questions.clear();
    m_opened.clear();
    m_window->resize(1200, 400);
    m_window->show();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
}

QString TestFilesOnDisk::write(const QString &name, const QByteArray &bytes) const
{
    const QString path = QDir(m_folder->path()).filePath(name);
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size())
        qFatal("the test can't write its file");
    return path;
}

QByteArray TestFilesOnDisk::read(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray("not there");
}

RenameWindow *TestFilesOnDisk::renameWindow() const
{
    run(Command::Rename);
    const QList<RenameWindow *> all = m_window->findChildren<RenameWindow *>();
    return all.isEmpty() ? nullptr : all.last();
}

void TestFilesOnDisk::renameTo(const QString &name) const
{
    RenameWindow *window = renameWindow();
    QVERIFY(window != nullptr);
    window->field()->setText(name);
    QVERIFY2(window->okButton()->isEnabled(), qPrintable(window->problem()->text()));
    window->okButton()->click();
    QVERIFY(!window->isVisible());
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
}

void TestFilesOnDisk::aFileNeverReplacesAnother()
{
    const QString one = write("one.txt", "one");
    const QString two = write("two.txt", "two");
    QCOMPARE(renameFile(one, two), RenameResult::Exists);
    QCOMPARE(read(one), QByteArray("one"));
    QCOMPARE(read(two), QByteArray("two"));
    QCOMPARE(renameFile(one, m_folder->filePath("three.txt")), RenameResult::Done);
    QCOMPARE(read(m_folder->filePath("three.txt")), QByteArray("one"));
    QCOMPARE(renameFile(one, m_folder->filePath("four.txt")), RenameResult::Gone);
}

void TestFilesOnDisk::aLinkToNothingIsNotReplaced()
{
#ifdef Q_OS_WIN
    QSKIP("links need a right of their own on Windows");
#endif
    const QString one = write("one.txt", "one");
    const QString link = m_folder->filePath("link.txt");
    QVERIFY(QFile::link(m_folder->filePath("nothing"), link));
    QVERIFY(isNameTaken(one, link));
    QCOMPARE(renameFile(one, link), RenameResult::Exists);
    QVERIFY(QFileInfo(link).isSymLink());
}

void TestFilesOnDisk::theTerminals()
{
#ifdef Q_OS_WIN
    QSKIP("the ones of Windows are in test_windows");
#endif
    const QByteArray desktop = qgetenv("XDG_CURRENT_DESKTOP");
    const QByteArray chosen = qgetenv("TERMINAL");
    const auto programs = [] {
        QStringList names;
        for (const TerminalCommand &each : terminalCommands("/a b"))
            names << each.program;
        return names;
    };
    qunsetenv("TERMINAL");
    qputenv("XDG_CURRENT_DESKTOP", "X-Cinnamon:GNOME");
    QVERIFY(programs().indexOf("gnome-terminal") < programs().indexOf("konsole"));
    qputenv("XDG_CURRENT_DESKTOP", "KDE");
    QVERIFY(programs().indexOf("konsole") < programs().indexOf("x-terminal-emulator"));
    qputenv("TERMINAL", "konsole --profile mine");
    const std::vector<TerminalCommand> all = terminalCommands("/a b");
    QCOMPARE(all[1].program, QString("konsole"));
    QCOMPARE(all[1].arguments, QStringList({"--workdir=/a b", "--profile", "mine"}));
    desktop.isNull() ? qunsetenv("XDG_CURRENT_DESKTOP") : qputenv("XDG_CURRENT_DESKTOP", desktop);
    chosen.isNull() ? qunsetenv("TERMINAL") : qputenv("TERMINAL", chosen);
}

void TestFilesOnDisk::whereAFileIs()
{
    const QString path = write("one.txt", "one");
    open(path);
    run(Command::ShowInFileManager);
    run(Command::OpenTerminal);
    run(Command::OpenInDefaultViewer);
    QCOMPARE(m_opened, QStringList({"show " + path, "terminal " + m_folder->path(), "open " + path}));
    QVERIFY(m_questions.empty());

    m_hasTerminal = false;
    run(Command::OpenTerminal);
    QCOMPARE(m_questions.size(), std::size_t(1));
    QCOMPARE(m_questions.back().text, QString("No terminal was found on this computer."));

    m_opened.clear();
    m_default = QGuiApplication::desktopFileName() + ".desktop";
    run(Command::OpenInDefaultViewer);
    QVERIFY(m_opened.isEmpty());
    QCOMPARE(m_questions.size(), std::size_t(2));
    QCOMPARE(m_questions.back().answers, std::vector<Answer>{Answer::Ok});
}

void TestFilesOnDisk::aProgramAsksFirst()
{
#ifdef Q_OS_WIN
    const QString path = write("one.cmd", "echo one\n");
#else
    const QString path = write("one.sh", "#!/bin/sh\n");
#endif
    QVERIFY(QFile::setPermissions(path, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
    open(path);
    m_answer = Answer::No;
    run(Command::OpenInDefaultViewer);
    QCOMPARE(m_questions.size(), std::size_t(1));
    QVERIFY(m_opened.isEmpty());
    m_answer = Answer::Yes;
    run(Command::OpenInDefaultViewer);
    QCOMPARE(m_opened, QStringList("open " + path));
}

void TestFilesOnDisk::rename()
{
    const QString path = write("one.two.txt", "one\n");
    Document *document = open(path);
    document->textArea()->send(SCI_ADDTEXT, 1, reinterpret_cast<Scintilla::sptr_t>("x"));
    document->setPinned(true);
    document->setTabColor(2);
    RenameWindow *window = renameWindow();
    QVERIFY(window != nullptr);
    QCOMPARE(window->field()->selectedText(), QString("one.two"));
    window->close();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

    renameTo("three.cpp");
    const QString renamed = m_folder->filePath("three.cpp");
    QCOMPARE(document->path(), renamed);
    QCOMPARE(read(renamed), QByteArray("one\n"));
    QVERIFY(!QFileInfo::exists(path));
    QVERIFY(document->isUnsaved());
    QCOMPARE(document->bytes(), QByteArray("xone\n"));
    QVERIFY(document->isPinned());
    QCOMPARE(document->tabColor(), 2);
    QCOMPARE(document->language(), QString("cpp"));
    QCOMPARE(document->diskState(), Document::DiskState::Same);
    QVERIFY(m_questions.empty());
    m_window->fileCommands()->checkCurrentOnDisk();
    QVERIFY(m_questions.empty());

    document->setLanguage("python", true);
    renameTo("four.txt");
    QCOMPARE(document->language(), QString("python"));
}

void TestFilesOnDisk::namesThatCanNotBe()
{
    write("two.txt", "two");
    open(write("one.txt", "one"));
    RenameWindow *window = renameWindow();
    QVERIFY(window != nullptr);
    for (const QString &name : {QString(), QString("  "), QString("a/b"), QString("two.txt"), QString(".."), QString(300, 'a')}) {
        window->field()->setText(name);
        QVERIFY2(!window->okButton()->isEnabled(), qPrintable(name));
        QVERIFY(!window->problem()->text().isEmpty());
    }
    window->field()->setText("One.txt");
    QVERIFY(window->okButton()->isEnabled());
    window->close();
}

void TestFilesOnDisk::aFileThatAppearsMeanwhileStays()
{
    const QString path = write("one.txt", "one");
    open(path);
    RenameWindow *window = renameWindow();
    QVERIFY(window != nullptr);
    window->field()->setText("two.txt");
    QVERIFY(window->okButton()->isEnabled());
    const QString two = write("two.txt", "two");
    window->okButton()->click();
    QVERIFY(window->isVisible());
    QVERIFY(!window->problem()->text().isEmpty());
    QCOMPARE(read(two), QByteArray("two"));
    QCOMPARE(read(path), QByteArray("one"));
    QCOMPARE(current()->path(), path);
    window->close();
}

void TestFilesOnDisk::aTabWithoutAFile()
{
    m_window->fileCommands()->newFile();
    RenameWindow *window = renameWindow();
    QVERIFY(window != nullptr);
    const QString other = m_window->documentTabs()->documents().front()->displayName();
    QVERIFY(other != current()->displayName());
    window->field()->setText(other);
    QVERIFY(!window->okButton()->isEnabled());
    window->field()->clear();
    QVERIFY(!window->okButton()->isEnabled());
    window->close();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    renameTo("shopping");
    QCOMPARE(current()->displayName(), QString("shopping"));
    QCOMPARE(current()->suggestedFileName(), QString("shopping"));
    QVERIFY(!QFileInfo::exists(m_folder->filePath("shopping")));
}

void TestFilesOnDisk::theGivenNameComesBack()
{
    renameTo("shopping");
    current()->textArea()->send(SCI_ADDTEXT, 1, reinterpret_cast<Scintilla::sptr_t>("x"));
    start();
    QCOMPARE(current()->displayName(), QString("shopping"));
    QCOMPARE(current()->bytes(), QByteArray("x"));
}

void TestFilesOnDisk::trash()
{
    const QString path = write("one.txt", "one");
    const QString other = write("two.txt", "two");
    open(other);
    Document *document = open(path);
    m_answer = Answer::Cancel;
    run(Command::MoveToTrash);
    QCOMPARE(m_questions.size(), std::size_t(1));
    QCOMPARE(m_questions.back().defaultAnswer, Answer::Cancel);
    QCOMPARE(m_questions.back().text, DiskCommands::tr("Move \"%1\" to the trash?").arg("one.txt"));
    QCOMPARE(current(), document);
    QCOMPARE(read(path), QByteArray("one"));

    document->textArea()->send(SCI_ADDTEXT, 1, reinterpret_cast<Scintilla::sptr_t>("x"));
    m_answer = Answer::Yes;
    run(Command::MoveToTrash);
    QCOMPARE(m_questions.size(), std::size_t(2));
    QVERIFY(m_questions.back().text.contains("lost"));
    QVERIFY(!QFileInfo::exists(path));
    QCOMPARE(m_window->documentTabs()->count(), 1);
    QCOMPARE(current()->path(), other);
    run(Command::MoveToTrash);
    QCOMPARE(m_window->documentTabs()->count(), 1);
    QVERIFY(current()->isNew());
}

void TestFilesOnDisk::trashThatFails()
{
    const QString path = write("one.txt", "one");
    Document *document = open(path);
    m_hasTrash = false;
    run(Command::MoveToTrash);
    QCOMPARE(m_questions.size(), std::size_t(2));
    QCOMPARE(m_questions.back().kind, Question::Kind::Error);
    QCOMPARE(current(), document);
    QCOMPARE(read(path), QByteArray("one"));

    QVERIFY(QFile::remove(path));
    run(Command::MoveToTrash);
    QCOMPARE(m_questions.size(), std::size_t(3));
    QCOMPARE(current(), document);
}

void TestFilesOnDisk::theTrashOfTheDesktop()
{
#ifdef Q_OS_WIN
    QSKIP("the Recycle Bin of the user is not for a test");
#endif
    const QString path = write("unique-name.txt", "still here");
    open(path);
    run(Command::MoveToTrash);
    QVERIFY(!QFileInfo::exists(path));
    QString found;
    QDirIterator all(m_folder->path(), QDir::Files | QDir::Hidden, QDirIterator::Subdirectories);
    while (all.hasNext()) {
        if (const QString each = all.next(); each.contains("/Trash/files/unique-name"))
            found = each;
    }
    QVERIFY(!found.isEmpty());
    QCOMPARE(read(found), QByteArray("still here"));
}

void TestFilesOnDisk::withoutAFileTheyAreGray()
{
    const auto areEnabled = [this] {
        int enabled = 0;
        for (const Command command : {Command::ShowInFileManager, Command::OpenTerminal, Command::OpenInDefaultViewer, Command::MoveToTrash})
            enabled += m_window->actionFor(command)->isEnabled() ? 1 : 0;
        return enabled;
    };
    QCOMPARE(areEnabled(), 0);
    QVERIFY(m_window->actionFor(Command::Rename)->isEnabled());
    open(write("one.txt", "one"));
    QCOMPARE(areEnabled(), 4);
    m_window->fileCommands()->newFile();
    QCOMPARE(areEnabled(), 0);
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    setUpApplication();
    TestFilesOnDisk test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_files_on_disk.moc"
