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

#include "documents/document_file.h"
#include "documents/text_file.h"

#include <QDir>
#include <QFile>
#include <QProcess>
#include <QTemporaryDir>
#include <QTest>

#include <sys/stat.h>
#include <sys/xattr.h>

#include <atomic>

// --- Version ------------------------------------------------------------
// test_file_attributes.cpp 0.2.75

// --- Version history ----------------------------------------------------
// v0.2.75: Initial release

using namespace chrono_text;

// What a file has beside its text stays at every save: its permissions, its access rules and its other attributes.
class TestFileAttributes : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void everythingStays_data();
    void everythingStays();
    void theRulesOfTheFolderAreNotAdded();
    void aNewFileGetsTheRulesOfItsFolder();
    void aDriveWithoutAttributesSavesToo();

private:
    QString path() const { return m_folder.filePath("a.txt"); }
    // What the system's own commands say; empty when they can't.
    static QByteArray ask(const QString &program, const QStringList &arguments);
    QByteArray rules(const QString &path) const { return ask("getfacl", {"-cpn", path}); }
    static bool write(const QString &path, const QByteArray &bytes);
    static void save(const QString &path, bool isReplace);

    QTemporaryDir m_folder;
};

QByteArray TestFileAttributes::ask(const QString &program, const QStringList &arguments)
{
    QProcess process;
    process.start(program, arguments);
    process.waitForFinished(5000);
    return process.exitStatus() == QProcess::NormalExit && process.exitCode() == 0 ? process.readAllStandardOutput() : QByteArray();
}

bool TestFileAttributes::write(const QString &path, const QByteArray &bytes)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size();
}

void TestFileAttributes::save(const QString &path, bool isReplace)
{
    if (isReplace) {
        const std::atomic_bool isUnwanted = false;
        const TextFile before = readTextFile(path, {}, isUnwanted);
        QVERIFY(replaceWholeFile(path, "new\n", before, isUnwanted) == ReplaceResult::Written);
    } else {
        QVERIFY(writeWholeFile(path, "new\n") == WriteResult::Written);
    }
    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly));
    QCOMPARE(file.readAll(), QByteArray("new\n"));
}

void TestFileAttributes::init()
{
    ask("setfacl", {"-k", m_folder.path()});
    QFile::remove(path());
    QVERIFY(write(path(), "old\n"));
}

void TestFileAttributes::everythingStays_data()
{
    QTest::addColumn<bool>("isReplace");
    QTest::newRow("Save") << false;
    QTest::newRow("Replace in Files") << true;
}

void TestFileAttributes::everythingStays()
{
    QFETCH(const bool, isReplace);
    const QByteArray name = QFile::encodeName(path());
    QCOMPARE(chmod(name.constData(), 0640), 0);
    const bool hasAttributes = setxattr(name.constData(), "user.chrono", "a\0b", 3, 0) == 0;
    const bool hasRules = QProcess::execute("setfacl", {"-m", "u:12345:rw,g::---,m::rw", path()}) == 0;
    const QByteArray before = rules(path());
    save(path(), isReplace);
    struct stat now{};
    QCOMPARE(stat(name.constData(), &now), 0);
    QCOMPARE(now.st_mode & 07777, hasRules ? 0660U : 0640U);
    if (!hasRules || !hasAttributes)
        QSKIP("no access rules or attributes on this drive");
    QVERIFY(before.contains("user:12345:rw-") && before.contains("group::---"));
    QCOMPARE(rules(path()), before);
    char value[8] = {};
    QCOMPARE(getxattr(name.constData(), "user.chrono", value, sizeof value), 3);
    QCOMPARE(QByteArray(value, 3), QByteArray("a\0b", 3));
}

void TestFileAttributes::theRulesOfTheFolderAreNotAdded()
{
    const QByteArray before = rules(path());
    if (QProcess::execute("setfacl", {"-d", "-m", "u:12345:rwx", m_folder.path()}) != 0)
        QSKIP("no access rules on this drive");
    for (const bool isReplace : {false, true}) {
        save(path(), isReplace);
        QCOMPARE(rules(path()), before);
    }
}

void TestFileAttributes::aNewFileGetsTheRulesOfItsFolder()
{
    if (QProcess::execute("setfacl", {"-d", "-m", "u:12345:rw", m_folder.path()}) != 0)
        QSKIP("no access rules on this drive");
    QVERIFY(QFile::remove(path()));
    QVERIFY(writeWholeFile(path(), "new\n") == WriteResult::Written);
    QVERIFY(rules(path()).contains("user:12345:rw-"));
}

void TestFileAttributes::aDriveWithoutAttributesSavesToo()
{
    const QString folder = qEnvironmentVariable("CHRONO_TEXT_PLAIN_DISK");
    if (folder.isEmpty()) {
        // This test once more, on a drive of its own that knows no attributes.
        const QString disk = m_folder.filePath("disk");
        QVERIFY(QDir().mkpath(disk));
        QProcess again;
        again.start("unshare", {"-rm", "sh", "-c", "mount -t ramfs none \"$1\" || exit 99; CHRONO_TEXT_PLAIN_DISK=\"$1\" exec \"$2\" aDriveWithoutAttributesSavesToo", "sh",
                                disk, QCoreApplication::applicationFilePath()});
        if (!again.waitForFinished(15000) || again.exitCode() == 99 || again.exitStatus() != QProcess::NormalExit)
            QSKIP("no drive of its own here");
        QVERIFY2(again.exitCode() == 0, again.readAllStandardOutput().constData());
        return;
    }
    const QString file = folder + "/a.txt";
    QVERIFY(write(file, "old\n"));
    const QByteArray name = QFile::encodeName(file);
    QVERIFY(setxattr(name.constData(), "user.chrono", "a", 1, 0) != 0);  // it knows none
    QCOMPARE(chmod(name.constData(), 0604), 0);
    for (const bool isReplace : {false, true}) {
        save(file, isReplace);
        struct stat now{};
        QCOMPARE(stat(name.constData(), &now), 0);
        QCOMPARE(now.st_mode & 07777, 0604U);
    }
}

QTEST_MAIN(TestFileAttributes)
#include "test_file_attributes.moc"
