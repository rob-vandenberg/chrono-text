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

#include "chrono/dialog/c_window_blocker.h"
#include "application_setup.h"
#include "documents/file_commands.h"
#include "documents/questions.h"
#include "files_on_disk/file_associations.h"
#include "main_window.h"
#include "preferences.h"
#include "settings/appearance.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "settings/settings_folder.h"
#include "chrono/look/theme.h"
#include "settings_pages/file_types_page.h"
#include "chrono/sections_window/c_settings_window.h"

#include <QCheckBox>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QLineEdit>
#include <QMimeDatabase>
#include <QPushButton>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

#include <memory>
#include <vector>

// --- Version ------------------------------------------------------------
// test_file_types.cpp 1.3.183

// --- Version history ----------------------------------------------------
// v1.3.183: The kinds of file of our own package
// v1.2.156: Our own modal in place of Qt's
// v1.0.133: Uses the Chrono C++ library
// v0.2.93: Initial release

using namespace chrono_text;

class TestFileTypes : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void startingChangesNothing();
    void withAndWithoutATick();
    void whoHadNoneBefore();
    void cancelChangesNothing();
    void everyLanguageHasATickBox();
    void installingChangesNothing();
    void typeScriptAndVideos_data();
    void typeScriptAndVideos();
    void withoutOurKinds();
    void whenItCannotBeWritten();
    void aListForOneDesktop();
    void notInstalled();

private:
    QString at(const QString &name) const { return QDir(m_folder->path()).filePath(name); }
    void write(const QString &name, const QByteArray &bytes) const;
    QByteArray read(const QString &name) const;
    void start();
    void end();
    template<typename Page> Page *page() const { return m_preferences->window()->findChild<Page *>(); }

    std::vector<Question> m_questions;
    Answer m_answer = Answer::Cancel;

    std::unique_ptr<QTemporaryDir> m_folder;
    QTemporaryDir m_kinds;  // the kinds of file as our package adds them
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
    std::unique_ptr<Preferences> m_preferences;

    QString list() const { return at("home/.config/mimeapps.list"); }
    void install() const;
    void tick(const QString &language, Qt::CheckState state) const;
};

void TestFileTypes::initTestCase()
{
    QVERIFY(QDir(m_kinds.path()).mkpath("mime/packages"));
    QVERIFY(QFile::copy(OUR_KINDS, m_kinds.filePath("mime/packages/chrono-text.xml")));
}

// The whole home folder is made up: the real settings and file types are never read or written.
void TestFileTypes::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    qputenv("HOME", at("home").toLocal8Bit());
    qputenv("XDG_CONFIG_HOME", at("home/.config").toLocal8Bit());
    qputenv("XDG_DATA_HOME", at("home/.local/share").toLocal8Bit());
    qputenv("XDG_CONFIG_DIRS", at("system/config").toLocal8Bit());
    qputenv("XDG_DATA_DIRS", (at("system/share") + ":" + m_kinds.path() + ":/usr/share").toLocal8Bit());
    qputenv("XDG_CURRENT_DESKTOP", "");
    QVERIFY(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation).startsWith(m_folder->path()));
    QVERIFY(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation).startsWith(m_folder->path()));
    m_answer = Answer::Cancel;
}

void TestFileTypes::cleanup()
{
    end();
    m_folder.reset();
    setProgramScale(100);
}

void TestFileTypes::end()
{
    if (m_window)
        m_window->close();
    m_preferences.reset();
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    settings_folder::end();
}

void TestFileTypes::write(const QString &name, const QByteArray &bytes) const
{
    QVERIFY(QDir().mkpath(QFileInfo(at(name)).absolutePath()));
    QFile file(at(name));
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(bytes), bytes.size());
}

QByteArray TestFileTypes::read(const QString &name) const
{
    QFile file(at(name));
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray("not readable");
}

void TestFileTypes::start()
{
    end();
    m_settings = settings_folder::settings();
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), at("home/.local/share/chrono-text/backup"));
    m_preferences = std::make_unique<Preferences>(*m_window, *m_appearance, *m_settings);
    m_window->fileCommands()->setAsker([this](QWidget *, const Question &question) {
        m_questions.push_back(question);
        return question.answers.size() == 1 ? question.answers.front() : m_answer;
    });
    m_questions.clear();
    m_window->show();
    m_preferences->open();
}

void TestFileTypes::install() const
{
    write("system/share/applications/chrono-text.desktop", "[Desktop Entry]\nType=Application\nName=Chrono Text\nExec=chrono-text %F\n");
    write("system/share/applications/other.desktop", "[Desktop Entry]\nType=Application\nName=Other Editor\nExec=other %F\n[Desktop Action New]\nName=New Window\n");
}

void TestFileTypes::tick(const QString &language, Qt::CheckState state) const
{
    page<FileTypesPage>()->rowOf(language)->setCheckState(state);
}

void TestFileTypes::startingChangesNothing()
{
    install();
    start();
    QVERIFY(!QFileInfo::exists(list()));
    m_preferences->window()->apply();
    QVERIFY(!QFileInfo::exists(list()));
    QVERIFY(!page<FileTypesPage>()->canRestoreDefaults());
}

void TestFileTypes::withAndWithoutATick()
{
    install();
    const QByteArray before = "# my own line\n[Default Applications]\ntext/x-c++src=other.desktop;\nimage/png=pictures.desktop\n\n[Added Associations]\ntext/x-c++src=other.desktop;\n";
    write("home/.config/mimeapps.list", before);
    start();
    FileTypesPage *page = this->page<FileTypesPage>();
    page->list()->setCurrentItem(page->rowOf("cpp"));
    QCOMPARE(page->rowOf("cpp")->checkState(), Qt::Unchecked);
    QVERIFY(page->details()->text().contains("Other Editor"));
    tick("cpp", Qt::Checked);
    QVERIFY(m_preferences->window()->hasChanges());
    QCOMPARE(read("home/.config/mimeapps.list"), before);
    m_preferences->window()->apply();
    QVERIFY(m_questions.empty());
    QVERIFY(!m_preferences->window()->hasChanges());
    QCOMPARE(file_associations::programFor("text/x-c++src"), QString("chrono-text.desktop"));
    const QByteArray after = read("home/.config/mimeapps.list");
    QVERIFY(after.contains("# my own line\n"));
    QVERIFY(after.contains("image/png=pictures.desktop\n"));
    QVERIFY(after.contains("text/x-c++src=chrono-text.desktop;other.desktop;\n"));
    QVERIFY(!after.contains("text/x-python"));
    QVERIFY(page->details()->text().contains("Chrono Text"));

    start();
    QCOMPARE(this->page<FileTypesPage>()->rowOf("cpp")->checkState(), Qt::Checked);
    QCOMPARE(this->page<FileTypesPage>()->rowOf("python")->checkState(), Qt::Unchecked);
    tick("cpp", Qt::Unchecked);
    m_preferences->window()->apply();
    QCOMPARE(file_associations::programFor("text/x-c++src"), QString("other.desktop"));
    QVERIFY(!read("home/.config/mimeapps.list").contains("chrono-text"));
}

void TestFileTypes::whoHadNoneBefore()
{
    install();
    start();
    tick("python", Qt::Checked);
    m_preferences->window()->apply();
    QCOMPARE(file_associations::programFor("text/x-python"), QString("chrono-text.desktop"));
    tick("python", Qt::Unchecked);
    m_preferences->window()->apply();
    QCOMPARE(file_associations::programFor("text/x-python"), QString());
    QVERIFY(!read("home/.config/mimeapps.list").contains("text/x-python"));
}

void TestFileTypes::cancelChangesNothing()
{
    install();
    start();
    tick("python", Qt::Checked);
    QTimer::singleShot(0, this, [] {
        for (QPushButton *button : CWindowBlocker::current()->findChildren<QPushButton *>()) {
            if (button->text() == "Discard")
                button->click();
        }
    });
    m_preferences->window()->cancelButton()->click();
    QVERIFY(!QFileInfo::exists(list()));
}

void TestFileTypes::everyLanguageHasATickBox()
{
    install();
    start();
    FileTypesPage *page = this->page<FileTypesPage>();
    for (int row = 0; row < page->list()->count(); ++row) {
        QVERIFY2(!page->list()->item(row)->isHidden(), qPrintable(page->list()->item(row)->text()));
        QVERIFY(!LanguageList::isGray(page->list()->item(row)));
    }
    page->list()->setCurrentItem(page->rowOf("cpp"));
    QVERIFY(page->details()->text().contains(".ino"));
    page->list()->setCurrentItem(page->rowOf("actionscript"));
    QVERIFY(page->details()->text().startsWith("Files: .mx\n"));  // .as is a spreadsheet on the desktop
    // A picture isn't opened by ticking XML.
    page->list()->setCurrentItem(page->rowOf("xml"));
    QVERIFY(!page->details()->text().contains(".svg"));

    tick("swift", Qt::Checked);
    m_preferences->window()->apply();
    QCOMPARE(file_associations::programFor("text/x-swift"), QString("chrono-text.desktop"));
    QCOMPARE(page->rowOf("swift")->checkState(), Qt::Checked);
}

void TestFileTypes::installingChangesNothing()
{
    // What the desktop recognizes by its contents stays what it was.
    const auto kindOf = [this](const QString &name, const QByteArray &bytes) {
        write(name, bytes);
        return QMimeDatabase().mimeTypeForFile(at(name));
    };
    QCOMPARE(kindOf("run.bash", "#!/bin/bash\necho\n").name(), QString("application/x-shellscript"));
    QCOMPARE(kindOf("page.shtml", "<!DOCTYPE html>\n<html></html>\n").name(), QString("text/html"));
    QVERIFY(kindOf("page.jsp", "<%@ page language=\"java\" %>\n<html></html>\n").inherits("text/html"));
    QCOMPARE(kindOf("app.vcxproj", "<?xml version=\"1.0\"?>\n<Project/>\n").name(), QString("application/xml"));
    QCOMPARE(kindOf("a.out", QByteArray("\x7f") + "ELF\2\1\1" + QByteArray(9, 0) + QByteArray("\2\0\x3e\0", 4) + QByteArray(60, 0)).name(), QString("application/x-executable"));
    QCOMPARE(kindOf("photo.png.copy", "\x89PNG\r\n\x1a\n").name(), QString("image/png"));
    // Text is in, whatever its language.
    QCOMPARE(kindOf("part.inc", "<?php\necho 1;\n").name(), QString("text/x-include-file"));
    QCOMPARE(kindOf("unit.inc", "const a = 1;\n").name(), QString("text/x-include-file"));
    // In common use for something else than our language: a name that fits all.
    QCOMPARE(QMimeDatabase().mimeTypeForFile("main.s", QMimeDatabase::MatchExtension).comment(), QString("Source code"));
    QCOMPARE(QMimeDatabase().mimeTypeForFile("app.pro", QMimeDatabase::MatchExtension).comment(), QString("Source code"));
    // A file whose whole name is an extension.
    QCOMPARE(kindOf(".bashrc", "alias a=b\n").name(), QString("text/x-shell-source"));
}

void TestFileTypes::typeScriptAndVideos_data()
{
    QTest::addColumn<bool>("hasRuleForVideos");
    QTest::newRow("an ordinary desktop") << false;
    QTest::newRow("a rule of the computer's own: .ts is a video") << true;
}

void TestFileTypes::typeScriptAndVideos()
{
    QFETCH(bool, hasRuleForVideos);
    if (hasRuleForVideos) {
        write("rule/mime/packages/videos.xml", "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<mime-info xmlns=\"http://www.freedesktop.org/standards/shared-mime-info\">"
                                               "<mime-type type=\"video/mp2t\"><glob pattern=\"*.ts\" weight=\"80\"/></mime-type></mime-info>\n");
        qputenv("XDG_DATA_DIRS", (at("rule") + ":" + m_kinds.path() + ":/usr/share").toLocal8Bit());
        // Qt looks again after some seconds
        QTRY_VERIFY_WITH_TIMEOUT(QMimeDatabase().mimeTypeForName("video/mp2t").globPatterns().count("*.ts") > 1, 8000);
    }
    QCOMPARE(file_associations::kindsOf("ts", false), QStringList("text/x-typescript"));
    const auto kindOf = [this](const QByteArray &bytes) {
        write("file.ts", bytes);
        return QMimeDatabase().mimeTypeForFile(at("file.ts")).name();
    };
    for (const char *code : {"// a comment\nimport a;\n", "/* a comment */\n", "import a from 'b';\n", "class A {}\n", "function a() {}\n", "'use strict';\n", "x = 1;\n"})
        QCOMPARE(kindOf(code), QString("text/x-typescript"));
    QCOMPARE(kindOf(QByteArray("G" + QByteArray(187, 'a')).repeated(8)), QString("video/mp2t"));
    QCOMPARE(kindOf(QByteArray("abcdG" + QByteArray(187, 'a')).repeated(8)), QString("video/mp2t"));  // with a time code before each packet
    QCOMPARE(kindOf("<?xml version=\"1.0\" encoding=\"utf-8\"?>\n<!DOCTYPE TS>\n<TS version=\"2.1\" language=\"nl\">\n</TS>\n"), QString("text/vnd.trolltech.linguist"));
}

void TestFileTypes::withoutOurKinds()
{
    // As on a desktop that has none of them: a kind of that language is missing altogether.
    qputenv("XDG_DATA_DIRS", (at("system/share") + ":/usr/share").toLocal8Bit());
    if (QFileInfo::exists("/usr/share/mime/packages/chrono-text.xml"))
        QSKIP("Chrono Text's own package is installed here");
    // Qt looks again after some seconds
    QTRY_VERIFY_WITH_TIMEOUT(!QMimeDatabase().mimeTypeForName("text/x-zig").isValid(), 8000);
    install();
    start();
    FileTypesPage *page = this->page<FileTypesPage>();
    QVERIFY(page->rowOf("zig")->isHidden());
    QVERIFY(!page->rowOf("cpp")->isHidden());
    QVERIFY(!page->rowOf("normal")->isHidden());
}

void TestFileTypes::whenItCannotBeWritten()
{
    install();
    start();
    write("home/.config/mimeapps.list", "[Default Applications]\n");
    QVERIFY(QFile::setPermissions(at("home/.config"), QFile::ReadOwner | QFile::ExeOwner));
    tick("python", Qt::Checked);
    m_preferences->window()->apply();
    QVERIFY(QFile::setPermissions(at("home/.config"), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
    QCOMPARE(m_questions.size(), 1U);
    QCOMPARE(m_questions.front().kind, Question::Kind::Error);
    QCOMPARE(read("home/.config/mimeapps.list"), QByteArray("[Default Applications]\n"));
    QCOMPARE(page<FileTypesPage>()->rowOf("python")->checkState(), Qt::Unchecked);
}

void TestFileTypes::aListForOneDesktop()
{
    install();
    qputenv("XDG_CURRENT_DESKTOP", "Made:Up");
    write("home/.config/made-mimeapps.list", "[Default Applications]\ntext/x-python=other.desktop\n");
    start();
    tick("python", Qt::Checked);
    m_preferences->window()->apply();
    QCOMPARE(file_associations::programFor("text/x-python"), QString("chrono-text.desktop"));
}

void TestFileTypes::notInstalled()
{
    if (QFileInfo::exists("/usr/share/applications/chrono-text.desktop"))
        qputenv("XDG_DATA_DIRS", at("system/share").toLocal8Bit());
    start();
    FileTypesPage *page = this->page<FileTypesPage>();
    QVERIFY(page->details()->text().contains("isn't installed"));
    for (int row = 0; row < page->list()->count(); ++row) {
        QListWidgetItem *item = page->list()->item(row);
        QVERIFY(!item->isHidden());
        QVERIFY(LanguageList::isGray(item));
        QCOMPARE(item->checkState(), Qt::Unchecked);
    }
    // A click on the gray tick box, or the space bar, changes nothing; the row can be chosen.
    QListWidgetItem *cpp = page->rowOf("cpp");
    page->list()->scrollToItem(cpp);
    QTest::mouseClick(page->list()->viewport(), Qt::LeftButton, {}, static_cast<LanguageList *>(page->list())->tickBox(cpp).center());
    QTest::keyClick(page->list(), Qt::Key_Space);
    QCOMPARE(page->list()->currentItem(), cpp);
    QCOMPARE(cpp->checkState(), Qt::Unchecked);
    QVERIFY(!page->hasChanges());
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    setUpApplication();
    TestFileTypes test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_file_types.moc"
