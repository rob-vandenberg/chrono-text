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
#include "main_window.h"
#include "settings/appearance.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/theme.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <functional>
#include <memory>
#include <vector>

// --- Version ------------------------------------------------------------
// test_backup.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Paths are shown as Windows writes them
// v1.0.133: Uses the Chrono C++ library
// v0.2.92: Initial release

using namespace chrono_text;

// The old version of a file, kept when it is saved.
class TestBackup : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }
    void init();
    void cleanup();

    void offMakesNothing();
    void simple();
    void withDate();
    void inOneFolder();
    void whatCannotBeKept();
    void whichFiles();

private:
    void change(const QByteArray &text) const;
    void saveAs(const QString &name) const;

    QString at(const QString &name) const { return QDir(m_folder->path()).filePath(name); }
    void write(const QString &name, const QByteArray &bytes) const;
    QByteArray read(const QString &name) const;
    DocumentTabs *tabs() const { return m_window->documentTabs(); }
    FileCommands *files() const { return m_window->fileCommands(); }
    QStringList names() const;
    void start();
    void use(const std::function<void(FileSettings &)> &change) const;

    std::vector<Question> m_questions;
    Answer m_answer = Answer::No;

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
};

void TestBackup::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    start();
}

void TestBackup::cleanup()
{
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_folder.reset();
    setProgramScale(100);
}

void TestBackup::start()
{
    if (m_window)
        QVERIFY(m_window->close());
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.ini"), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), m_folder->filePath("backup"));
    files()->setAsker([this](QWidget *, const Question &question) {
        m_questions.push_back(question);
        return question.answers.size() == 1 ? question.answers.front() : m_answer;
    });
    m_questions.clear();
    m_window->resize(1200, 400);
    m_window->show();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
}

void TestBackup::use(const std::function<void(FileSettings &)> &change) const
{
    FileSettings settings = files()->settings();
    change(settings);
    files()->setSettings(settings);
}

void TestBackup::write(const QString &name, const QByteArray &bytes) const
{
    QVERIFY(QDir().mkpath(QFileInfo(at(name)).absolutePath()));
    QFile file(at(name));
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(bytes), bytes.size());
}

QByteArray TestBackup::read(const QString &name) const
{
    QFile file(at(name));
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray("not readable");
}

QStringList TestBackup::names() const
{
    QStringList names;
    for (const Document *document : tabs()->documents())
        names << document->displayName();
    return names;
}

void TestBackup::change(const QByteArray &text) const
{
    tabs()->current()->textArea()->send(SCI_SETTEXT, 0, reinterpret_cast<Scintilla::sptr_t>(text.constData()));
}

void TestBackup::saveAs(const QString &name) const
{
    files()->setFileDialogs({.chooseFilesToOpen = {}, .chooseSavePath = [path = at(name)](QWidget *, const QString &, const QString &, bool, const SaveTypes &) { return SaveChoice{.path = path}; }});
    files()->saveAs(tabs()->current());
}

void TestBackup::offMakesNothing()
{
    write("files/a.txt", "one");
    files()->openPath(at("files/a.txt"));
    change("two");
    QVERIFY(files()->save(tabs()->current()));
    QCOMPARE(QDir(at("files")).entryList(QDir::AllEntries | QDir::NoDotAndDotDot), QStringList({"a.txt"}));
}

void TestBackup::simple()
{
    use([](FileSettings &each) { each.oldVersion = OldVersionRules::Kind::Simple; });
    write("files/a.txt", "one");
    QFile file(at("files/a.txt"));
    QVERIFY(file.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
    const QDateTime then = QDateTime::currentDateTime().addDays(-3);
    QVERIFY(file.open(QIODevice::ReadWrite) && file.setFileTime(then, QFileDevice::FileModificationTime));
    file.close();
    const QFile::Permissions permissions = file.permissions();
    files()->openPath(at("files/a.txt"));
    change("two");
    QVERIFY(files()->save(tabs()->current()));
    QCOMPARE(read("files/a.txt"), QByteArray("two"));
    QCOMPARE(read("files/a.txt.bak"), QByteArray("one"));
    QCOMPARE(QFile::permissions(at("files/a.txt.bak")), permissions);
    QVERIFY(qAbs(QFileInfo(at("files/a.txt.bak")).lastModified().secsTo(then)) <= 1);
    // The next one takes its place.
    change("three");
    QVERIFY(files()->save(tabs()->current()));
    QCOMPARE(read("files/a.txt.bak"), QByteArray("two"));
    QCOMPARE(QDir(at("files")).entryList(QDir::Files | QDir::Hidden).size(), 2);
}

void TestBackup::withDate()
{
    use([](FileSettings &each) { each.oldVersion = OldVersionRules::Kind::WithDate; });
    write("files/a.txt", "one");
    files()->openPath(at("files/a.txt"));
    change("two");
    QVERIFY(files()->save(tabs()->current()));
    const QStringList kept = QDir(at("files/chrono-text-backup")).entryList(QDir::Files);
    QCOMPARE(kept.size(), 1);
    QVERIFY2(QRegularExpression("^a\\.txt\\.\\d{4}-\\d\\d-\\d\\d_\\d{6}\\.bak$").match(kept.front()).hasMatch(), qPrintable(kept.front()));
    QCOMPARE(read("files/chrono-text-backup/" + kept.front()), QByteArray("one"));
}

void TestBackup::inOneFolder()
{
    use([this](FileSettings &each) {
        each.oldVersion = OldVersionRules::Kind::Simple;
        each.hasOldVersionFolder = true;
        each.oldVersionFolder = at("kept/here");  // it is made
    });
    write("files/a.txt", "one");
    files()->openPath(at("files/a.txt"));
    change("two");
    QVERIFY(files()->save(tabs()->current()));
    QCOMPARE(read("kept/here/a.txt.bak"), QByteArray("one"));
    QVERIFY(!QFileInfo::exists(at("files/a.txt.bak")));
    // Without a name for the folder it is beside the file.
    use([](FileSettings &each) { each.oldVersionFolder = " "; });
    change("three");
    QVERIFY(files()->save(tabs()->current()));
    QCOMPARE(read("files/a.txt.bak"), QByteArray("two"));
    // A name alone is a folder beside the file.
    use([](FileSettings &each) { each.oldVersionFolder = "older"; });
    change("four");
    QVERIFY(files()->save(tabs()->current()));
    QCOMPARE(read("files/older/a.txt.bak"), QByteArray("three"));
}

void TestBackup::whatCannotBeKept()
{
    write("no folder", "a file");
    use([this](FileSettings &each) {
        each.oldVersion = OldVersionRules::Kind::Simple;
        each.hasOldVersionFolder = true;
        each.oldVersionFolder = at("no folder");
    });
    write("files/a.txt", "one");
    files()->openPath(at("files/a.txt"));
    const QDateTime before = QFileInfo(at("files/a.txt")).lastModified();
    change("two");
    QVERIFY(!files()->save(tabs()->current()));
    QCOMPARE(m_questions.size(), std::size_t(1));
    QCOMPARE(m_questions.front().text, "The old version of the file could not be kept in \"" + shownPath(at("no folder")) + "\". Save anyway?");
    QCOMPARE(m_questions.front().defaultAnswer, Answer::No);
    QCOMPARE(read("files/a.txt"), QByteArray("one"));
    QCOMPARE(QFileInfo(at("files/a.txt")).lastModified(), before);
    QVERIFY(tabs()->current()->isUnsaved());
    m_answer = Answer::Yes;
    QVERIFY(files()->save(tabs()->current()));
    QCOMPARE(read("files/a.txt"), QByteArray("two"));
}

void TestBackup::whichFiles()
{
    use([](FileSettings &each) {
        each.oldVersion = OldVersionRules::Kind::Simple;
        each.largeFrom = 1;
    });
    // A new file has no old version; one that Save As replaces has.
    files()->newFile();
    change("one");
    saveAs("new.txt");
    QVERIFY(QFileInfo::exists(at("new.txt")) && !QFileInfo::exists(at("new.txt.bak")));
    write("other.txt", "other");
    saveAs("other.txt");
    QCOMPARE(read("other.txt"), QByteArray("one"));
    QCOMPARE(read("other.txt.bak"), QByteArray("other"));
    // Not a large one.
    write("large.txt", QByteArray(2'000'000, 'x'));
    files()->openPath(at("large.txt"));
    change("small");
    QVERIFY(files()->save(tabs()->current()));
    QVERIFY(!QFileInfo::exists(at("large.txt.bak")));
    QVERIFY(m_questions.empty());
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    setUpApplication();
    TestBackup test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_backup.moc"
