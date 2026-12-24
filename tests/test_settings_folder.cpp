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
#include "user_folders.h"
#include "application_setup.h"
#include "documents/file_commands.h"
#include "documents/questions.h"
#include "main_window.h"
#include "preferences.h"
#include "settings/appearance.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "settings/settings_folder.h"
#include "chrono/look/theme.h"
#include "settings_pages/startup_page.h"
#include "chrono/sections_window/c_settings_window.h"

#include <QCheckBox>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QLineEdit>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <memory>
#include <vector>

// --- Version ------------------------------------------------------------
// test_settings_folder.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Paths are shown as Windows writes them
// v1.2.172: Also runs on Windows
// v1.0.133: Uses the Chrono C++ library
// v0.2.93: Initial release

using namespace chrono_text;

class TestSettingsFolder : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void everythingMoves();
    void aFolderThatHoldsSettings_data();
    void aFolderThatHoldsSettings();
    void aFolderThatIsGone();
    void whereNothingCanBeWritten();
    void backToThisComputer();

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
    settings_folder::Problem m_problem;

    void choose(const QString &folder);
};

// The whole home folder is made up: the real settings and file types are never read or written.
void TestSettingsFolder::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    useHomeIn(m_folder->path());
    qputenv("XDG_CONFIG_DIRS", at("system/config").toLocal8Bit());
    qputenv("XDG_DATA_DIRS", (at("system/share") + ":/usr/share").toLocal8Bit());
    qputenv("XDG_CURRENT_DESKTOP", "");
    QVERIFY(isMadeUp(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation), m_folder->path()));
    QVERIFY(isMadeUp(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation), m_folder->path()));
    m_answer = Answer::Cancel;
}

void TestSettingsFolder::cleanup()
{
    end();
    m_folder.reset();
    setProgramScale(100);
}

void TestSettingsFolder::end()
{
    if (m_window)
        m_window->close();
    m_preferences.reset();
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    settings_folder::end();
}

void TestSettingsFolder::write(const QString &name, const QByteArray &bytes) const
{
    QVERIFY(QDir().mkpath(QFileInfo(at(name)).absolutePath()));
    QFile file(at(name));
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(bytes), bytes.size());
}

QByteArray TestSettingsFolder::read(const QString &name) const
{
    QFile file(at(name));
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray("not readable");
}

void TestSettingsFolder::start()
{
    end();
    m_problem = settings_folder::begin();
    m_settings = settings_folder::settings();
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), at(HOME_DATA "/chrono-text/backup"));
    m_preferences = std::make_unique<Preferences>(*m_window, *m_appearance, *m_settings);
    m_window->fileCommands()->setAsker([this](QWidget *, const Question &question) {
        m_questions.push_back(question);
        return question.answers.size() == 1 ? question.answers.front() : m_answer;
    });
    m_questions.clear();
    m_window->show();
    m_preferences->open();
}

void TestSettingsFolder::choose(const QString &folder)
{
    page<StartupPage>()->otherFolderBox()->setChecked(!folder.isEmpty());
    page<StartupPage>()->settingsFolderField()->setText(folder);
    m_preferences->window()->apply();
}

void TestSettingsFolder::everythingMoves()
{
    write(HOME_CONFIG "/chrono-text/themes/Mine.xml", "my theme");
    write(HOME_CONFIG "/chrono-text/autoCompletion/cpp.xml", "my words");
    write(HOME_CONFIG "/chrono-text/functionList/cpp.xml", "my functions");
    write(HOME_CONFIG "/chrono-text/langs.xml", "my languages");
    start();
    m_settings->setValue("test/value", 7);
    QVERIFY(!page<StartupPage>()->otherFolderBox()->isChecked());
    QVERIFY(!page<StartupPage>()->settingsFolderField()->isEnabled());
    choose(at("cloud/settings"));
    QCOMPARE(m_questions.size(), 1U);  // only that it works after a new start
    QVERIFY(m_questions.front().text.contains("next start"));
    QVERIFY(!m_preferences->window()->hasChanges());
    QCOMPARE(settings_folder::folder(), settings_folder::home());
    // What changes before the program ends goes along.
    m_settings->setValue("test/value", 8);

    start();
    QCOMPARE(m_problem.kind, settings_folder::Problem::Kind::None);
    QCOMPARE(m_settings->fileName(), at("cloud/settings/chrono-text.conf"));
    QCOMPARE(m_settings->value("test/value").toInt(), 8);
    QCOMPARE(page<StartupPage>()->settingsFolderField()->text(), shownPath(at("cloud/settings")));
    QCOMPARE(read("cloud/settings/themes/Mine.xml"), QByteArray("my theme"));
    QCOMPARE(read("cloud/settings/autoCompletion/cpp.xml"), QByteArray("my words"));
    QCOMPARE(read("cloud/settings/functionList/cpp.xml"), QByteArray("my functions"));
    QCOMPARE(read("cloud/settings/langs.xml"), QByteArray("my languages"));
    QVERIFY(!QFileInfo::exists(at("cloud/settings/backup")));
    m_settings->setValue("test/value", 9);
    end();
    // The old folder stays as it was.
    QCOMPARE(QSettings(at(HOME_CONFIG "/chrono-text/chrono-text.conf"), SETTINGS_FORMAT).value("test/value").toInt(), 8);
    QCOMPARE(read(HOME_CONFIG "/chrono-text/themes/Mine.xml"), QByteArray("my theme"));
}

void TestSettingsFolder::aFolderThatHoldsSettings_data()
{
    QTest::addColumn<int>("answer");
    QTest::addColumn<int>("value");
    QTest::newRow("those of now") << static_cast<int>(Answer::ThoseOfNow) << 1;
    QTest::newRow("those in the folder") << static_cast<int>(Answer::ThoseInFolder) << 2;
    QTest::newRow("cancel") << static_cast<int>(Answer::Cancel) << 1;
}

void TestSettingsFolder::aFolderThatHoldsSettings()
{
    QFETCH(int, answer);
    QFETCH(int, value);
    write("cloud/chrono-text.conf", "[test]\nvalue=2\n");
    start();
    m_settings->setValue("test/value", 1);
    m_answer = static_cast<Answer>(answer);
    choose(at("cloud"));
    const bool isCancelled = m_answer == Answer::Cancel;
    QCOMPARE(m_questions.size(), isCancelled ? 1U : 2U);
    QCOMPARE(page<StartupPage>()->otherFolderBox()->isChecked(), !isCancelled);
    QCOMPARE(read("cloud/chrono-text.conf"), QByteArray("[test]\nvalue=2\n"));
    start();
    QCOMPARE(m_settings->value("test/value").toInt(), value);
    QCOMPARE(settings_folder::folder(), isCancelled ? settings_folder::home() : at("cloud/"));
}

void TestSettingsFolder::aFolderThatIsGone()
{
    start();
    m_settings->setValue("test/value", 1);
    choose(at("cloud"));
    start();
    m_settings->setValue("test/value", 2);
    end();
    const QByteArray here = read(HOME_CONFIG "/chrono-text/chrono-text.conf");
    QVERIFY(QDir().rename(at("cloud"), at("away")));
    QVERIFY(QDir().mkpath(at("cloud")));  // the place of a disk that isn't there

    start();
    QCOMPARE(m_problem.kind, settings_folder::Problem::Kind::Unreachable);
    QVERIFY(settingsProblemText(m_problem).contains(shownPath(at("cloud"))));
    QCOMPARE(m_settings->value("test/value").toInt(), 1);
    m_settings->setValue("test/value", 3);
    end();
    QCOMPARE(read(HOME_CONFIG "/chrono-text/chrono-text.conf"), here);
    QCOMPARE(QDir(at("cloud")).entryList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot), QStringList());

    QVERIFY(QDir().rmdir(at("cloud")));
    QVERIFY(QDir().rename(at("away"), at("cloud")));
    start();
    QCOMPARE(m_problem.kind, settings_folder::Problem::Kind::None);
    QCOMPARE(m_settings->value("test/value").toInt(), 2);
}

void TestSettingsFolder::whereNothingCanBeWritten()
{
#ifdef Q_OS_WIN
    QSKIP("the rights of files are other ones on Windows");
#endif
    write("locked/a.txt", "");
    QVERIFY(QFile::setPermissions(at("locked"), QFile::ReadOwner | QFile::ExeOwner));
    start();
    m_settings->setValue("test/value", 1);
    choose(at("locked"));
    QCOMPARE(m_questions.size(), 1U);
    QCOMPARE(m_questions.front().kind, Question::Kind::Error);
    QVERIFY(!page<StartupPage>()->otherFolderBox()->isChecked());
    choose("not a path");
    QCOMPARE(m_questions.size(), 2U);
    QVERIFY(!page<StartupPage>()->otherFolderBox()->isChecked());

    // It can't be written any more at the next start.
    choose(at("cloud"));
    QCOMPARE(m_questions.size(), 3U);
    QVERIFY(QFile::setPermissions(at("cloud"), QFile::ReadOwner | QFile::ExeOwner));
    start();
    QCOMPARE(m_problem.kind, settings_folder::Problem::Kind::NotMoved);
    QCOMPARE(m_settings->value("test/value").toInt(), 1);
    QCOMPARE(settings_folder::folder(), settings_folder::home());
    QVERIFY(!page<StartupPage>()->otherFolderBox()->isChecked());
    for (const char *name : {"locked", "cloud"})
        QVERIFY(QFile::setPermissions(at(name), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
}

void TestSettingsFolder::backToThisComputer()
{
    start();
    m_settings->setValue("test/value", 1);
    choose(at("cloud"));
    start();
    m_settings->setValue("test/value", 2);
    m_answer = Answer::ThoseOfNow;
    choose({});
    QCOMPARE(m_questions.size(), 2U);
    start();
    QCOMPARE(settings_folder::folder(), settings_folder::home());
    QCOMPARE(m_settings->value("test/value").toInt(), 2);
    // Chosen and taken back before a new start: nothing to ask.
    choose(at("other"));
    choose({});
    QCOMPARE(m_questions.size(), 2U);
    start();
    QCOMPARE(settings_folder::folder(), settings_folder::home());
    QVERIFY(!QFileInfo::exists(at("other/chrono-text.conf")));
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    setUpApplication();
    TestSettingsFolder test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_settings_folder.moc"
