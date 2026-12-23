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
#include <QPushButton>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

#include <memory>
#include <vector>

// --- Version ------------------------------------------------------------
// test_file_types.cpp 1.2.156

// --- Version history ----------------------------------------------------
// v1.2.156: Our own modal in place of Qt's
// v1.0.133: Uses the Chrono C++ library
// v0.2.93: Initial release

using namespace chrono_text;

class TestFileTypes : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void startingChangesNothing();
    void withAndWithoutATick();
    void whoHadNoneBefore();
    void cancelChangesNothing();
    void whatIsNotPossible();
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
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
    std::unique_ptr<Preferences> m_preferences;

    QString list() const { return at("home/.config/mimeapps.list"); }
    void install() const;
    void tick(const QString &language, Qt::CheckState state) const;
};

// The whole home folder is made up: the real settings and file types are never read or written.
void TestFileTypes::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    qputenv("HOME", at("home").toLocal8Bit());
    qputenv("XDG_CONFIG_HOME", at("home/.config").toLocal8Bit());
    qputenv("XDG_DATA_HOME", at("home/.local/share").toLocal8Bit());
    qputenv("XDG_CONFIG_DIRS", at("system/config").toLocal8Bit());
    qputenv("XDG_DATA_DIRS", (at("system/share") + ":/usr/share").toLocal8Bit());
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

void TestFileTypes::whatIsNotPossible()
{
    install();
    start();
    FileTypesPage *page = this->page<FileTypesPage>();
    // In the desktop .ts is a video and a kind of text: only the text opens here.
    QVERIFY(!file_associations::kindsOf("ts", false).contains("video/mp2t"));
    page->list()->setCurrentItem(page->rowOf("cpp"));
    if (file_associations::kindsOf("ino", false).isEmpty())
        QVERIFY(page->details()->text().section("Not possible: ", 1).contains(".ino"));
    page->list()->setCurrentItem(page->rowOf("zig"));
    if (file_associations::kindsOf("zig", false).isEmpty())
        QVERIFY(!page->rowOf("zig")->data(Qt::CheckStateRole).isValid());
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
    QVERIFY(!page->rowOf("cpp")->data(Qt::CheckStateRole).isValid());
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    setUpApplication();
    TestFileTypes test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_file_types.moc"
