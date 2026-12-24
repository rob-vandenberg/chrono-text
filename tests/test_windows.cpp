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
#include "chrono/dialog/file_name.h"
#include "completion/path_finder.h"
#include "documents/document_file.h"
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "documents/file_identity.h"
#include "documents/file_settings.h"
#include "edit_commands/selected_path.h"
#include "editor_themes/theme_folder.h"
#include "files_on_disk/desktop_programs.h"
#include "files_on_disk/file_rename.h"
#include "files_on_disk/shown_path.h"
#include "files_on_disk/terminal.h"
#include "files_on_disk/windows_path.h"
#include "highlights/text_links.h"
#include "main_window.h"
#include "toolbar/accent_color.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>

#include <windows.h>
#include <aclapi.h>

#include <array>
#include <memory>

// --- Version ------------------------------------------------------------
// test_windows.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Initial release

using namespace chrono_text;

// What only Windows has: what a file keeps when it is saved, long paths, the names of its programs.
class TestWindows : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpApplication(); }
    void init() { m_folder = std::make_unique<QTemporaryDir>(); }
    void cleanup() { m_folder.reset(); }

    void aSavedFileKeepsWhatItHad();
    void aSavedFileKeepsItsRights();
    void aFileThatIsOpenElsewhereIsSaved();
    void aReadOnlyFileIsNotSaved();
    void aFailedSaveLeavesNothing();
    void longPathsWork();
    void linksStay();
    void aDiskInTheNetwork();
    void manyFilesKeepTheirIdentity();
    void pathsAreShownWithBackslashes();
    void backslashesCompleteAPath();
    void programsAreKnown();
    void namesThatNoFileCanHave();
    void aSuggestedNameIsPossible_data();
    void aSuggestedNameIsPossible();
    void theHomeFolderAndVariables();
    void aNewFileHasTheLineEndingsOfWindows();
    void windowsHasItsOwnWords();
    void theAccentColorIsThatOfWindows();
    void theTerminalStartsInTheFolder();

private:
    QString at(const QString &name) const { return m_folder->filePath(name); }
    static void write(const QString &path, const QByteArray &bytes)
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        QCOMPARE(file.write(bytes), bytes.size());
    }
    static QByteArray read(const QString &path)
    {
        QFile file(path);
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray("not readable");
    }

    std::unique_ptr<QTemporaryDir> m_folder;
};

void TestWindows::aSavedFileKeepsWhatItHad()
{
    const QString path = at("one.txt");
    write(path, "old");
    write(path + ":note", "beside the text");
    const std::wstring name = windowsPath(path);
    const QDateTime made(QDate(2001, 2, 3), QTime(4, 5, 6));
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadWrite));
        QVERIFY(file.setFileTime(made, QFileDevice::FileBirthTime));
    }
    QVERIFY(SetFileAttributesW(name.c_str(), FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_ARCHIVE));
    QCOMPARE(writeWholeFile(path, "the new text"), WriteResult::Written);
    QCOMPARE(read(path), QByteArray("the new text"));
    QVERIFY((GetFileAttributesW(name.c_str()) & FILE_ATTRIBUTE_HIDDEN) != 0);
    QCOMPARE(QFileInfo(path).birthTime(), made);
    QCOMPARE(read(path + ":note"), QByteArray("beside the text"));
    QCOMPARE(QDir(m_folder->path()).entryList(QDir::Files | QDir::Hidden), QStringList{"one.txt"});
}

void TestWindows::aSavedFileKeepsItsRights()
{
    const QString path = at("one.txt");
    write(path, "old");
    std::wstring name = windowsPath(path);
    // Everyone may read it, by a rule of its own.
    std::array<BYTE, SECURITY_MAX_SID_SIZE> who{};
    auto size = static_cast<DWORD>(who.size());
    QVERIFY(CreateWellKnownSid(WinWorldSid, nullptr, who.data(), &size));
    PACL before = nullptr;
    PSECURITY_DESCRIPTOR all = nullptr;
    QCOMPARE(GetNamedSecurityInfoW(name.c_str(), SE_FILE_OBJECT, DACL_SECURITY_INFORMATION, nullptr, nullptr, &before, nullptr, &all), DWORD(ERROR_SUCCESS));
    EXPLICIT_ACCESSW rule{};
    rule.grfAccessPermissions = GENERIC_READ;
    rule.grfAccessMode = GRANT_ACCESS;
    rule.grfInheritance = NO_INHERITANCE;
    rule.Trustee.TrusteeForm = TRUSTEE_IS_SID;
    rule.Trustee.ptstrName = reinterpret_cast<LPWSTR>(who.data());
    PACL wanted = nullptr;
    QCOMPARE(SetEntriesInAclW(1, &rule, before, &wanted), DWORD(ERROR_SUCCESS));
    QCOMPARE(SetNamedSecurityInfoW(name.data(), SE_FILE_OBJECT, DACL_SECURITY_INFORMATION, nullptr, nullptr, wanted, nullptr), DWORD(ERROR_SUCCESS));
    LocalFree(wanted);
    LocalFree(all);
    // Every rule, those of the folder too.
    const auto rightsNow = [&name] {
        DWORD needed = 0;
        GetFileSecurityW(name.c_str(), DACL_SECURITY_INFORMATION, nullptr, 0, &needed);
        QByteArray descriptor(static_cast<qsizetype>(needed), '\0');
        BOOL isThere = FALSE;
        BOOL isDefault = FALSE;
        PACL rules = nullptr;
        if (GetFileSecurityW(name.c_str(), DACL_SECURITY_INFORMATION, descriptor.data(), needed, &needed) == 0
            || GetSecurityDescriptorDacl(descriptor.data(), &isThere, &rules, &isDefault) == 0 || rules == nullptr)
            return QByteArray();
        return QByteArray(reinterpret_cast<const char *>(rules), rules->AclSize);
    };
    const QByteArray rights = rightsNow();
    QVERIFY(!rights.isEmpty());
    for (int time = 0; time < 3; ++time) {
        QCOMPARE(writeWholeFile(path, "new"), WriteResult::Written);
        QCOMPARE(read(path), QByteArray("new"));
        QCOMPARE(rightsNow(), rights);
    }
}

// Many programs let others write a file they have open, but not take its place.
void TestWindows::aFileThatIsOpenElsewhereIsSaved()
{
    const QString path = at("one.txt");
    write(path, "a longer old text");
    const HANDLE other = CreateFileW(windowsPath(path).c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    QVERIFY(other != INVALID_HANDLE_VALUE);
    const WriteResult result = writeWholeFile(path, "short");
    CloseHandle(other);
    QCOMPARE(result, WriteResult::Written);
    QCOMPARE(read(path), QByteArray("short"));
    QCOMPARE(QDir(m_folder->path()).entryList(QDir::Files | QDir::Hidden), QStringList{"one.txt"});
}

void TestWindows::aReadOnlyFileIsNotSaved()
{
    const QString path = at("one.txt");
    write(path, "old");
    const std::wstring name = windowsPath(path);
    QVERIFY(SetFileAttributesW(name.c_str(), FILE_ATTRIBUTE_READONLY));
    QCOMPARE(writeWholeFile(path, "new"), WriteResult::Failed);
    QCOMPARE(read(path), QByteArray("old"));
    QVERIFY(SetFileAttributesW(name.c_str(), FILE_ATTRIBUTE_NORMAL));
}

void TestWindows::aFailedSaveLeavesNothing()
{
    // Nobody else may touch it: another program has it for itself.
    const QString path = at("one.txt");
    write(path, "old");
    const HANDLE other = CreateFileW(windowsPath(path).c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    QVERIFY(other != INVALID_HANDLE_VALUE);
    const WriteResult result = writeWholeFile(path, "new");
    CloseHandle(other);
    QCOMPARE(result, WriteResult::Failed);
    QCOMPARE(read(path), QByteArray("old"));
    QCOMPARE(QDir(m_folder->path()).entryList(QDir::Files | QDir::Hidden), QStringList{"one.txt"});
}

void TestWindows::longPathsWork()
{
    QString folder = m_folder->path();
    while (folder.size() < 400)
        folder += "/" + QString(40, 'd');
    QVERIFY(QDir().mkpath(folder));
    const QString path = folder + "/one.txt";
    QCOMPARE(writeWholeFile(path, "text"), WriteResult::Written);
    QCOMPARE(writeWholeFile(path, "more text"), WriteResult::Written);
    QCOMPARE(read(path), QByteArray("more text"));
    QVERIFY(FileIdentity::of(path).has_value());
    QCOMPARE(renameFile(path, folder + "/two.txt"), RenameResult::Done);
    QVERIFY(isNameTaken(path, folder + "/two.txt"));
    QCOMPARE(QString::fromStdWString(windowsPath("//server/share/" + QString(300, 'd'))).left(20), QString("\\\\?\\UNC\\server\\share"));
}

// The system has room for 8192 numbers of open files: looking at a file may not use one up.
void TestWindows::linksStay()
{
    const QString path = at("real.txt");
    write(path, "old");
    const std::wstring link = windowsPath(at("link.txt"));
    if (CreateSymbolicLinkW(link.c_str(), windowsPath(path).c_str(), SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE) == 0)
        QSKIP("this user may not make a link");
    QCOMPARE(writeWholeFile(at("link.txt"), "new"), WriteResult::Written);
    QCOMPARE(read(path), QByteArray("new"));
    QVERIFY((GetFileAttributesW(link.c_str()) & FILE_ATTRIBUTE_REPARSE_POINT) != 0);
    // It is the same file, so it opens in one tab.
    QVERIFY(FileIdentity::of(at("link.txt")) == FileIdentity::of(path));
    // Another name moves the link, not the file.
    QCOMPARE(renameFile(at("link.txt"), at("other.txt")), RenameResult::Done);
    QVERIFY(QFile::exists(path) && QFileInfo(at("other.txt")).isSymLink());
}

void TestWindows::aDiskInTheNetwork()
{
    // This computer itself, as one in the network.
    QString folder = m_folder->path();
    folder = QString("//localhost/%1$%2").arg(folder.at(0)).arg(folder.mid(2));
    if (!QDir(folder).exists())
        QSKIP("the disks of this computer can't be reached over the network");
    const QString path = folder + "/a.txt";
    QCOMPARE(writeWholeFile(path, "one"), WriteResult::Written);
    QCOMPARE(writeWholeFile(path, "two"), WriteResult::Written);
    QCOMPARE(read(path), QByteArray("two"));
    QCOMPARE(shownPath(path).left(12), QString(R"(\\localhost\)"));
    QVERIFY(FileIdentity::of(path).has_value());
    QCOMPARE(renameFile(path, folder + "/b.txt"), RenameResult::Done);
    QCOMPARE(read(at("b.txt")), QByteArray("two"));
    QCOMPARE(QDir(folder).entryList(QDir::Files | QDir::Hidden), QStringList({"b.txt"}));
}

void TestWindows::manyFilesKeepTheirIdentity()
{
    const QString path = at("one.txt");
    write(path, "text");
    for (int time = 0; time < 9000; ++time) {
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QVERIFY(FileIdentity::of(file).has_value());
    }
}

void TestWindows::pathsAreShownWithBackslashes()
{
    QCOMPARE(shownPath("C:/work/a.txt"), QString("C:\\work\\a.txt"));
}

void TestWindows::backslashesCompleteAPath()
{
    QVERIFY(QDir(m_folder->path()).mkpath("folder/inside"));
    const QString native = shownPath(m_folder->path());
    QCOMPARE(pathsFor("see " + native + "\\fol", QString()).names, QStringList{"folder\\"});
    QCOMPARE(pathsFor(native + "\\folder/in", QString()).names, QStringList{"inside/"});
    QCOMPARE(pathsFor("folder\\in", m_folder->path()).names, QStringList{"inside\\"});
    QCOMPARE(pathsFor("FOLDER\\IN", m_folder->path()).names, QStringList{"inside\\"});
}

void TestWindows::programsAreKnown()
{
    for (const char *name : {"a.exe", "a.CMD", "a.bat", "a.ps1", "a.lnk", "a.vbs", "a.msi", "a.reg", "a.py"})
        QVERIFY2(isProgram(at(name)), name);
    for (const char *name : {"a.txt", "a.cpp", "a.html", "a.png", "a"})
        QVERIFY2(!isProgram(at(name)), name);
    // A link in a text opens the folder of a program, and never starts it.
    write(at("a.bat"), "echo a");
    QCOMPARE(TextLinks::toOpen(QUrl::fromLocalFile(at("a.bat")).toString()), QUrl::fromLocalFile(m_folder->path()));
}

void TestWindows::namesThatNoFileCanHave()
{
    for (const char *name : {"a: b", "what?", "a|b", "con", "NUL.txt", "a.", "a "})
        QVERIFY2(!chrono::canBeFileName(name), name);
    QVERIFY(chrono::canBeFileName("Console"));
    QSettings settings(at("settings.ini"), QSettings::IniFormat);
    MainWindow window(&settings);
    QStringList said;
    window.fileCommands()->setAsker([&said](QWidget *, const Question &question) {
        said += question.text;
        return question.answers.front();
    });
    QCOMPARE(window.fileCommands()->openPath(m_folder->path() + "/a:b"), nullptr);
    QVERIFY2(said.size() == 1, qPrintable(said.join("; ")));
    QVERIFY(said.first().endsWith("A file can't have this name."));
    QVERIFY(!QFileInfo::exists(at("a")));
    QCOMPARE(theme_folder::problemOf("Mine: dark"), theme_folder::NameProblem::NoFileName);
}

void TestWindows::aSuggestedNameIsPossible_data()
{
    QTest::addColumn<QString>("name");
    QTest::addColumn<QString>("suggested");
    QTest::newRow("colon") << "TODO: buy milk" << "TODO_ buy milk";
    QTest::newRow("question") << "What now?" << "What now_";
    QTest::newRow("backslash") << "a\\b" << "a_b";
    QTest::newRow("dot") << "The end." << "The end_";
    QTest::newRow("device") << "con" << "_con";
    QTest::newRow("as it is") << "new 1" << "new 1";
}

void TestWindows::aSuggestedNameIsPossible()
{
    QFETCH(QString, name);
    QSettings settings(at("settings.ini"), QSettings::IniFormat);
    MainWindow window(&settings);
    window.documentTabs()->current()->setGivenName(name);
    QTEST(window.documentTabs()->current()->suggestedFileName(), "suggested");
}

void TestWindows::theHomeFolderAndVariables()
{
    QCOMPARE(fullPathOf("~\\notes.txt", QString()), QDir::homePath() + "/notes.txt");
    QCOMPARE(fullPathOf("%SystemRoot%\\notes.txt", QString()), QDir::fromNativeSeparators(qEnvironmentVariable("SystemRoot")) + "/notes.txt");
    QCOMPARE(fullPathOf("%ProgramFiles(x86)%", QString()), QDir::fromNativeSeparators(qEnvironmentVariable("ProgramFiles(x86)")));
}

void TestWindows::aNewFileHasTheLineEndingsOfWindows()
{
    QCOMPARE(FileSettings().lineEnding, FileSettings::LineEnding::Windows);
    // Also a file that was empty, or has one line without an ending.
    QSettings settings(at("settings.ini"), QSettings::IniFormat);
    MainWindow window(&settings);
    write(at("empty.txt"), "");
    write(at("unix.txt"), "a\nb");
    QCOMPARE(window.fileCommands()->openPath(at("empty.txt"))->textArea()->send(SCI_GETEOLMODE), SC_EOL_CRLF);
    QCOMPARE(window.fileCommands()->openPath(at("unix.txt"))->textArea()->send(SCI_GETEOLMODE), SC_EOL_LF);
}

void TestWindows::windowsHasItsOwnWords()
{
    QCOMPARE(QCoreApplication::translate("Menu", "Move to &Trash"), QString("Move &to Recycle Bin"));
    QCOMPARE(QCoreApplication::translate("Menu", "File Manager"), QString("File Explorer"));
    QCOMPARE(QCoreApplication::translate("Menu", "&Close"), QString("&Close"));
}

void TestWindows::theAccentColorIsThatOfWindows()
{
    const QSettings look("HKEY_CURRENT_USER\\SOFTWARE\\Microsoft\\Windows\\DWM", QSettings::NativeFormat);
    if (!look.contains("AccentColor"))
        QSKIP("This Windows has no accent color");
    const auto value = static_cast<COLORREF>(look.value("AccentColor").toLongLong());
    QCOMPARE(AccentColor().color(), QColor(GetRValue(value), GetGValue(value), GetBValue(value)));
}

void TestWindows::theTerminalStartsInTheFolder()
{
    const std::vector<TerminalCommand> all = terminalCommands("C:/one;two");
    QCOMPARE(all.front().program, QString("wt.exe"));
    QCOMPARE(all.front().arguments, (QStringList{"-d", "C:\\one\\;two"}));
    QCOMPARE(all.back().program, QString("cmd.exe"));
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    TestWindows test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_windows.moc"
