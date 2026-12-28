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

#include "compare/committed_text.h"
#include "compare/local_place.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QVariant>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_compare_repositories.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

using namespace chrono_text;

// The last committed text of a file, read from the files of a repository. The repositories are made here: those of Git by Git itself, in a folder of the
// test and with settings of its own.
class TestCompareRepositories : public QObject
{
    Q_OBJECT

private slots:
    void init();

    void looseAndPacked_data();
    void looseAndPacked();
    void aFileInAFolder();
    void aBranch();
    void aWorktree();
    void borrowedObjects();
    void whatGitDoesntHave();
    void nothingOfTheRepositoryRuns();
    void damagedFiles_data();
    void damagedFiles();
    void svn();
    void keywordsOfSvn();
    void whatSvnDoesntHave();
    void placesInTheNetwork_data();
    void placesInTheNetwork();

private:
    QString path(const QString &name) const { return m_folder->filePath(name); }
    void write(const QString &name, const QByteArray &bytes) const;
    void git(const QStringList &arguments, const QString &folder = {}) const;
    void makeRepository() const;
    void commit(const QString &name, const QByteArray &bytes) const;
    void makeWorkingCopy(const QList<QPair<QString, QByteArray>> &files) const;

    std::unique_ptr<QTemporaryDir> m_folder;
};

void TestCompareRepositories::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
}

void TestCompareRepositories::write(const QString &name, const QByteArray &bytes) const
{
    QVERIFY(QDir().mkpath(QFileInfo(path(name)).path()));
    QFile file(path(name));
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(bytes), bytes.size());
}

void TestCompareRepositories::git(const QStringList &arguments, const QString &folder) const
{
    QProcess process;
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    // Nothing of the settings of whoever runs the test.
    environment.insert("GIT_CONFIG_NOSYSTEM", "1");
    environment.insert("GIT_CONFIG_GLOBAL", path("no-settings"));
    environment.insert("HOME", m_folder->path());
    process.setProcessEnvironment(environment);
    process.setWorkingDirectory(folder.isEmpty() ? path("work") : folder);
    process.start("git", QStringList{"-c", "user.name=Test", "-c", "user.email=test@example.org", "-c", "core.autocrlf=false", "-c", "init.defaultBranch=main", "-c", "gc.auto=0"} + arguments);
    QVERIFY(process.waitForFinished(15000));
    QVERIFY2(process.exitCode() == 0, process.readAllStandardError());
}

void TestCompareRepositories::makeRepository() const
{
    write("no-settings", {});
    QVERIFY(QDir().mkpath(path("work")));
    git({"init", "-q"});
}

void TestCompareRepositories::commit(const QString &name, const QByteArray &bytes) const
{
    write("work/" + name, bytes);
    git({"add", "-A"});
    git({"commit", "-q", "-m", "a change"});
}

#define NEEDS_GIT() \
    if (QStandardPaths::findExecutable("git").isEmpty()) \
    QSKIP("Git isn't on this computer")

void TestCompareRepositories::looseAndPacked_data()
{
    QTest::addColumn<bool>("isPacked");
    QTest::newRow("loose") << false;
    QTest::newRow("packed, with differences between versions") << true;
}

void TestCompareRepositories::looseAndPacked()
{
    NEEDS_GIT();
    QFETCH(bool, isPacked);
    makeRepository();
    QByteArray text;
    for (int line = 0; line < 3000; ++line)
        text += "line " + QByteArray::number(line * 7919) + '\n';
    for (int version = 0; version < 4; ++version)
        commit("a file.txt", text + "version " + QByteArray::number(version) + '\n');
    if (isPacked) {
        git({"gc", "-q", "--aggressive", "--prune=now"});
        QVERIFY(QDir(path("work/.git/objects/pack")).entryList({"*.pack"}).size() == 1);
    }
    write("work/a file.txt", "changed since\n");
    QCOMPARE(committed_text::ofGit(path("work/a file.txt")).value_or("nothing"), text + "version 3\n");
}

void TestCompareRepositories::aFileInAFolder()
{
    NEEDS_GIT();
    makeRepository();
    commit(QString::fromUtf8("map één/dieper/b.txt"), "one\r\ntwo\r\n");
    QCOMPARE(committed_text::ofGit(path(QString::fromUtf8("work/map één/dieper/b.txt"))).value_or("nothing"), QByteArray("one\r\ntwo\r\n"));
}

void TestCompareRepositories::aBranch()
{
    NEEDS_GIT();
    makeRepository();
    commit("a.txt", "first\n");
    git({"checkout", "-q", "-b", "feature/one"});
    commit("a.txt", "on the branch\n");
    QCOMPARE(committed_text::ofGit(path("work/a.txt")).value_or("nothing"), QByteArray("on the branch\n"));
    git({"pack-refs", "--all"});
    QCOMPARE(committed_text::ofGit(path("work/a.txt")).value_or("nothing"), QByteArray("on the branch\n"));
    git({"checkout", "-q", "--detach", "main"});
    QCOMPARE(committed_text::ofGit(path("work/a.txt")).value_or("nothing"), QByteArray("first\n"));
}

void TestCompareRepositories::aWorktree()
{
    NEEDS_GIT();
    makeRepository();
    commit("a.txt", "in the main one\n");
    git({"worktree", "add", "-q", "-b", "other", path("beside")});
    write("beside/a.txt", "in the other one\n");
    git({"commit", "-q", "-a", "-m", "there"}, path("beside"));
    QCOMPARE(committed_text::ofGit(path("beside/a.txt")).value_or("nothing"), QByteArray("in the other one\n"));
    QCOMPARE(committed_text::ofGit(path("work/a.txt")).value_or("nothing"), QByteArray("in the main one\n"));
}

void TestCompareRepositories::borrowedObjects()
{
    NEEDS_GIT();
    makeRepository();
    commit("a.txt", "borrowed\n");
    git({"clone", "-q", "--shared", path("work"), path("copy")});
    QCOMPARE(committed_text::ofGit(path("copy/a.txt")).value_or("nothing"), QByteArray("borrowed\n"));
}

void TestCompareRepositories::whatGitDoesntHave()
{
    write("alone.txt", "x");
    QVERIFY(!committed_text::ofGit(path("alone.txt")));
    NEEDS_GIT();
    makeRepository();
    write("work/new.txt", "new\n");
    QVERIFY(!committed_text::ofGit(path("work/new.txt")));  // no commit at all
    git({"add", "-A"});
    QVERIFY(!committed_text::ofGit(path("work/new.txt")));  // only added
    commit("other.txt", "x\n");
    write("work/not-added.txt", "x\n");
    QVERIFY(!committed_text::ofGit(path("work/not-added.txt")));
}

void TestCompareRepositories::nothingOfTheRepositoryRuns()
{
    NEEDS_GIT();
    makeRepository();
    commit("a.txt", "as committed\n");
    // What a stranger's repository could have Git run.
    const QString trace = path("it-ran");
    write("work/.gitattributes", "*.txt filter=bad diff=bad\n");
    write("work/.git/config", "[core]\n\trepositoryformatversion = 0\n\tfsmonitor = touch '" + trace.toUtf8() + "'\n\tpager = touch '" + trace.toUtf8() + "'\n[filter \"bad\"]\n\tsmudge = touch '" + trace.toUtf8()
                                  + "'\n[diff \"bad\"]\n\ttextconv = touch '" + trace.toUtf8() + "'\n");
    QCOMPARE(committed_text::ofGit(path("work/a.txt")).value_or("nothing"), QByteArray("as committed\n"));
    QVERIFY(!QFile::exists(trace));
}

void TestCompareRepositories::damagedFiles_data()
{
    QTest::addColumn<QString>("file");
    QTest::addColumn<QByteArray>("bytes");
    QTest::newRow("HEAD") << "work/.git/HEAD" << QByteArray("ref: refs/heads/../../../elsewhere\n");
    QTest::newRow("an empty HEAD") << "work/.git/HEAD" << QByteArray();
    QTest::newRow("a branch that isn't one") << "work/.git/refs/heads/main" << QByteArray("not a hash\n");
    QTest::newRow("a branch without its commit") << "work/.git/refs/heads/main" << QByteArray("0123456789012345678901234567890123456789\n");
}

void TestCompareRepositories::damagedFiles()
{
    NEEDS_GIT();
    QFETCH(QString, file);
    QFETCH(QByteArray, bytes);
    makeRepository();
    commit("a.txt", "x\n");
    write(file, bytes);
    QVERIFY(!committed_text::ofGit(path("work/a.txt")));
}

// As SVN keeps a working copy: a list in SQLite, and the texts by their SHA-1.
void TestCompareRepositories::makeWorkingCopy(const QList<QPair<QString, QByteArray>> &files) const
{
    write("copy/.svn/entries", "12\n");
    {
        QSqlDatabase list = QSqlDatabase::addDatabase("QSQLITE", "test");
        list.setDatabaseName(path("copy/.svn/wc.db"));
        QVERIFY(list.open());
        QSqlQuery query(list);
        QVERIFY(query.exec("CREATE TABLE nodes (wc_id INTEGER, local_relpath TEXT, op_depth INTEGER, presence TEXT, kind TEXT, checksum TEXT, properties BLOB)"));
        for (const auto &[name, bytes] : files) {
            const QString hash = QString::fromLatin1(QCryptographicHash::hash(bytes, QCryptographicHash::Sha1).toHex());
            write("copy/.svn/pristine/" + hash.left(2) + "/" + hash + ".svn-base", bytes);
            query.prepare("INSERT INTO nodes VALUES (1, ?, 0, 'normal', 'file', ?, ?)");
            query.addBindValue(name);
            query.addBindValue("$sha1$" + hash);
            query.addBindValue(bytes.contains("$Id$") ? QVariant(QByteArray("(svn:eol-style native svn:keywords 11 Id Revision)")) : QVariant());
            QVERIFY(query.exec());
        }
    }
    QSqlDatabase::removeDatabase("test");
}

void TestCompareRepositories::svn()
{
    QVERIFY(committed_text::canReadSvn());
    makeWorkingCopy({{"a.txt", "of SVN\n"}, {"folder/b.txt", "deeper\n"}});
    write("copy/a.txt", "changed\n");
    write("copy/folder/b.txt", "changed\n");
    QCOMPARE(committed_text::ofSvn(path("copy/a.txt")).value_or("nothing"), QByteArray("of SVN\n"));
    QCOMPARE(committed_text::ofSvn(path("copy/folder/b.txt")).value_or("nothing"), QByteArray("deeper\n"));
}

// SVN writes them into the file by itself: that is no change.
void TestCompareRepositories::keywordsOfSvn()
{
    makeWorkingCopy({{"a.txt", "$Id$ $Rev$ $Author$\nold\n"}, {"b.txt", "$Revision$\n"}});
    write("copy/a.txt", "$Id: a.txt 12 2026-12-28 10:00:00Z somebody $ $Rev: 12 $ $Author: x $\nnew\n");
    write("copy/b.txt", "$Revision: 12 $\n");
    // Author isn't one that was asked for, and the other file has none.
    QCOMPARE(committed_text::ofSvn(path("copy/a.txt")).value_or("nothing"), QByteArray("$Id: a.txt 12 2026-12-28 10:00:00Z somebody $ $Rev: 12 $ $Author$\nold\n"));
    QCOMPARE(committed_text::ofSvn(path("copy/b.txt")).value_or("nothing"), QByteArray("$Revision$\n"));
}

void TestCompareRepositories::whatSvnDoesntHave()
{
    write("alone.txt", "x");
    QVERIFY(!committed_text::ofSvn(path("alone.txt")));
    makeWorkingCopy({{"a.txt", "of SVN\n"}});
    write("copy/new.txt", "x\n");
    QVERIFY(!committed_text::ofSvn(path("copy/new.txt")));
    write("copy/.svn/wc.db", "no database");
    write("copy/a.txt", "x\n");
    QVERIFY(!committed_text::ofSvn(path("copy/a.txt")));
}

void TestCompareRepositories::placesInTheNetwork_data()
{
    QTest::addColumn<QString>("folder");
    QTest::addColumn<QString>("other");
    QTest::addColumn<bool>("may");
    QTest::newRow("beside it") << "/home/a/.git" << "/home/b/.git" << true;
    QTest::newRow("a computer in the network") << "/home/a/.git" << "//computer/share/.git" << false;
#ifdef Q_OS_WIN
    QTest::newRow("with backslashes") << "C:/a/.git" << "\\\\computer\\share\\.git" << false;
#endif
    QTest::newRow("from the same computer") << "//computer/share/a/.git" << "//computer/share/b/.git" << true;
}

void TestCompareRepositories::placesInTheNetwork()
{
    QFETCH(QString, folder);
    QFETCH(QString, other);
    QTEST(local_place::mayFollow(folder, other), "may");
}

QTEST_GUILESS_MAIN(TestCompareRepositories)
#include "test_compare_repositories.moc"
