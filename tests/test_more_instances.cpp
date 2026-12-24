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

#include "user_folders.h"
#include "application_setup.h"
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "documents/file_settings.h"
#include "documents/questions.h"
#include "instance_start.h"
#include "main_window.h"
#include "menu_table.h"
#include "preferences.h"
#include "sessions/session_commands.h"
#include "settings/appearance.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "settings/settings_folder.h"
#include "chrono/look/theme.h"
#include "settings_pages/multi_instance_page.h"
#include "chrono/sections_window/c_settings_window.h"
#include "single_instance.h"

#include <ScintillaEditBase.h>

#include <QThread>
#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QButtonGroup>
#include <QDir>
#include <QFile>
#include <QPushButton>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include <deque>
#include <atomic>
#include <memory>

// --- Version ------------------------------------------------------------
// test_more_instances.cpp 1.2.172

// --- Version history ----------------------------------------------------
// v1.2.172: Also runs on Windows
// v1.2.162: Comment: the window is called Preferences
// v1.0.133: Uses the Chrono C++ library
// v0.3.128: The choice is on Window › Multi-instance
// v0.3.126: Initial release

using namespace chrono_text;

// More than one instance (Preferences › Files › Startup), -multiInst, and the window of a session of its own.
class TestMoreInstances : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void theChoiceIsOnTheMultiInstancePage();
    void howAStartGoesOn_data();
    void howAStartGoesOn();
    void multiInstIsAnOptionAndNoFile();
    void aWindowOfItsOwnRunsAlongside();
    void aStartAfterTheFirstEndedIsTheFirst();
    void aLaterWindowLeavesTheKeptTabsAlone();
    void aSessionWindowSavesItsSessionAtClose();
    void cancelledClosingSavesNoSession();
    void aSessionThatCannotBeWrittenIsTold();
    void aDamagedSessionIsNotWrittenOver();
    void twoProgramsWritingTheSettingsKeepBoth();
    void theSettingsAtTheStartAreThoseInUse();

private:
    // A window of the program; `backup`: it keeps the tabs between starts.
    std::unique_ptr<MainWindow> startWindow(bool keepsTabs);
    QString path(const QString &name) const { return m_folder->filePath(name); }
    void write(const QString &name, const QByteArray &bytes) const;
    QStringList names(const MainWindow &window) const;
    QString uniqueName() const;

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::deque<Answer> m_answers;
    std::vector<Question> m_asked;
    int m_names = 0;
};

void TestMoreInstances::initTestCase()
{
    setUpApplication();
    QApplication::setQuitOnLastWindowClosed(false);
}

void TestMoreInstances::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    // A made-up home: nothing of the user's own settings is read or written.
    useHomeIn(m_folder->path());
    m_settings = std::make_unique<QSettings>(path("settings.conf"), QSettings::IniFormat);
    m_answers.clear();
    m_asked.clear();
}

void TestMoreInstances::cleanup()
{
    QVERIFY2(m_answers.empty(), "a question that was expected did not come");
    m_settings.reset();
    settings_folder::end();
    setProgramScale(100);
    m_folder.reset();
}

std::unique_ptr<MainWindow> TestMoreInstances::startWindow(bool keepsTabs)
{
    auto window = std::make_unique<MainWindow>(m_settings.get(), keepsTabs ? path("backup") : QString());
    window->showBackupFolder(path("backup"));
    window->fileCommands()->setAsker([this](QWidget *, const Question &question) {
        m_asked.push_back(question);
        if (m_answers.empty()) {
            qWarning() << "not expected:" << question.title << question.text;
            return question.answers.back();
        }
        const Answer answer = m_answers.front();
        m_answers.pop_front();
        return answer;
    });
    window->resize(900, 600);
    window->show();
    return window;
}

void TestMoreInstances::write(const QString &name, const QByteArray &bytes) const
{
    QFile file(path(name));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(bytes);
}

QStringList TestMoreInstances::names(const MainWindow &window) const
{
    QStringList names;
    for (const Document *document : window.documentTabs()->documents())
        names << document->displayName();
    return names;
}

QString TestMoreInstances::uniqueName() const
{
    return QStringLiteral("chrono-text-test-instances-%1-%2").arg(QCoreApplication::applicationPid()).arg(const_cast<int &>(m_names)++);
}

void TestMoreInstances::theChoiceIsOnTheMultiInstancePage()
{
    {
        const std::unique_ptr<MainWindow> window = startWindow(false);
        Appearance appearance(*m_settings, Theme::Light);
        Preferences preferences(*window, appearance, *m_settings);
        preferences.open();
        auto *page = preferences.window()->findChild<MultiInstancePage *>();
        QVERIFY(page != nullptr);
        QStringList texts;
        for (const QAbstractButton *button : page->instancesChoice()->buttons())
            texts << button->text();
        QCOMPARE(texts, QStringList({"One instance", "Always a new instance", "Open a session in a new instance (and save the session automatically on exit)"}));
        QCOMPARE(page->instancesChoice()->checkedId(), 0);
        page->instancesChoice()->button(2)->setChecked(true);
        preferences.window()->applyButton()->click();
        QCOMPARE(m_settings->value("files/instances").toInt(), 2);
        QCOMPARE(keptFileSettings(m_settings.get()).instances, FileSettings::Instances::SessionInNew);
        preferences.window()->closeWithoutAsking();
    }
    // The next window shows what was kept.
    const std::unique_ptr<MainWindow> window = startWindow(false);
    Appearance appearance(*m_settings, Theme::Light);
    Preferences preferences(*window, appearance, *m_settings);
    preferences.open();
    QCOMPARE(preferences.window()->findChild<MultiInstancePage *>()->instancesChoice()->checkedId(), 2);
    preferences.window()->closeWithoutAsking();
}

void TestMoreInstances::howAStartGoesOn_data()
{
    QTest::addColumn<int>("instances");
    QTest::addColumn<QString>("extension");
    QTest::addColumn<QString>("file");
    QTest::addColumn<bool>("isMultiAsked");
    QTest::addColumn<bool>("hasOwnWindow");
    QTest::addColumn<QString>("session");
    QTest::newRow("one instance") << 0 << "ses" << "a.txt" << false << false << "";
    QTest::newRow("one instance, -multiInst") << 0 << "ses" << "a.txt" << true << true << "";
    QTest::newRow("always a new instance") << 1 << "ses" << "a.txt" << false << true << "";
    QTest::newRow("always, and a session") << 1 << "ses" << "s.ses" << false << true << "";
    QTest::newRow("session, and a plain file") << 2 << "ses" << "a.txt" << false << false << "";
    QTest::newRow("session, and a session") << 2 << ".ses" << "s.ses" << false << true << "s.ses";
    QTest::newRow("session, -multiInst and a session") << 2 << "*.ses" << "s.ses" << true << true << "s.ses";
    QTest::newRow("session, and no extension of sessions") << 2 << "" << "s.ses" << false << false << "";
    QTest::newRow("session, and a session that isn't there") << 2 << "ses" << "gone.ses" << false << false << "";
}

void TestMoreInstances::howAStartGoesOn()
{
    QFETCH(int, instances);
    QFETCH(QString, extension);
    QFETCH(QString, file);
    QFETCH(bool, isMultiAsked);
    QFETCH(bool, hasOwnWindow);
    QFETCH(QString, session);
    write("a.txt", "a\n");
    write("s.ses", "<NotepadPlus><Session/></NotepadPlus>\n");
    FileSettings files;
    files.instances = static_cast<FileSettings::Instances>(instances);
    files.sessionExtension = extension;
    const InstanceStart start = instanceStart(files, {path("a.txt"), path(file)}, isMultiAsked);
    QCOMPARE(start.hasOwnWindow, hasOwnWindow);
    QCOMPARE(start.session, session.isEmpty() ? QString() : path(session));
}

void TestMoreInstances::multiInstIsAnOptionAndNoFile()
{
    QVERIFY(multiInstanceAsked({"chrono-text", "-multiInst", "a.txt"}));
    QVERIFY(!multiInstanceAsked({"chrono-text", "a.txt"}));
    QVERIFY(!multiInstanceAsked({"-multiInst"}));  // the program's own name
    QCOMPARE(filesAsked({"chrono-text", "-multiInst", "/tmp/a.txt"}), QStringList({QFileInfo("/tmp/a.txt").absoluteFilePath()}));
}

void TestMoreInstances::aWindowOfItsOwnRunsAlongside()
{
    const QString name = uniqueName();
    SingleInstance first(name);
    QVERIFY(first.runAlongside());
    QSignalSpy opened(&first, &SingleInstance::openRequested);
    QSignalSpy asked(&first, &SingleInstance::showRequested);
    // A start with a window of its own finds the first, and tells it nothing.
    SingleInstance second(name);
    QVERIFY(!second.runAlongside());
    QTest::qWait(100);
    QCOMPARE(opened.count(), 0);
    QCOMPARE(asked.count(), 0);
    // A start of one instance still hands its files to the first.
    std::atomic<int> isOnlyOne = -1;
    const std::unique_ptr<QThread> third(QThread::create([&] {  // beside the first, as the other program is
        isOnlyOne = SingleInstance(name).becomeTheOnlyOne(QByteArrayLiteral("token"), {QStringLiteral("/tmp/a.txt")}) ? 1 : 0;
    }));
    third->start();
    QTRY_VERIFY(third->isFinished());
    QCOMPARE(isOnlyOne.load(), 0);
    QVERIFY(asked.wait(5000) || asked.count() == 1);
    QCOMPARE(opened.count(), 1);
    QCOMPARE(opened.first().first().toStringList(), QStringList({"/tmp/a.txt"}));
}

void TestMoreInstances::aStartAfterTheFirstEndedIsTheFirst()
{
    const QString name = uniqueName();
    {
        SingleInstance first(name);
        QVERIFY(first.runAlongside());
    }
    SingleInstance next(name);
    QVERIFY(next.runAlongside());
}

void TestMoreInstances::aLaterWindowLeavesTheKeptTabsAlone()
{
    write("a.txt", "a\n");
    write("b.txt", "b\n");
    {
        const std::unique_ptr<MainWindow> first = startWindow(true);
        first->fileCommands()->openPaths({path("a.txt")});
        const std::unique_ptr<MainWindow> later = startWindow(false);
        QVERIFY(!later->actionFor(Command::RestorePreviousSession)->isEnabled());
        later->fileCommands()->openPaths({path("b.txt")});
        QVERIFY(first->exit());
        QVERIFY(later->exit());  // closes after the first: it must not replace what the first kept
    }
    const std::unique_ptr<MainWindow> next = startWindow(true);
    QCOMPARE(names(*next), QStringList({"a.txt"}));
    QVERIFY(next->exit());
}

void TestMoreInstances::aSessionWindowSavesItsSessionAtClose()
{
    m_settings->setValue("files/session-extension", "ses");
    write("a.txt", "a\n");
    write("b.txt", "b\n");
    {
        const std::unique_ptr<MainWindow> window = startWindow(false);
        window->fileCommands()->openPaths({path("a.txt")});
        write("s.ses", window->sessionCommands()->bytesNow());
        QVERIFY(window->exit());
    }
    const std::unique_ptr<MainWindow> window = startWindow(false);
    window->saveSessionAtClose(path("s.ses"));
    window->fileCommands()->openPaths({path("s.ses")});
    QCOMPARE(names(*window), QStringList({"a.txt"}));
    window->fileCommands()->openPaths({path("b.txt")});
    window->fileCommands()->newFile();  // a new tab has no place in a session
    QVERIFY(window->exit());
    QVERIFY(m_asked.empty());
    // The next window of the session gets both.
    const std::unique_ptr<MainWindow> next = startWindow(false);
    next->fileCommands()->openPaths({path("s.ses")});
    QCOMPARE(names(*next), QStringList({"a.txt", "b.txt"}));
    QVERIFY(next->exit());
}

void TestMoreInstances::cancelledClosingSavesNoSession()
{
    m_settings->setValue("files/session-extension", "ses");
    write("a.txt", "a\n");
    const std::unique_ptr<MainWindow> window = startWindow(false);
    window->fileCommands()->openPaths({path("a.txt")});
    const QByteArray kept = window->sessionCommands()->bytesNow();
    write("s.ses", kept);
    window->saveSessionAtClose(path("s.ses"));
    window->fileCommands()->openPaths({path("s.ses")});
    window->documentTabs()->current()->textArea()->setFocus();
    QTest::keyClicks(window->documentTabs()->current()->textArea(), "x");
    m_answers = {Answer::Cancel};
    QVERIFY(!window->exit());
    QFile session(path("s.ses"));
    QVERIFY(session.open(QIODevice::ReadOnly));
    QCOMPARE(session.readAll(), kept);
    m_answers = {Answer::No};
    QVERIFY(window->exit());
}

void TestMoreInstances::aSessionThatCannotBeWrittenIsTold()
{
    m_settings->setValue("files/session-extension", "ses");
    write("a.txt", "a\n");
    QVERIFY(QDir().mkpath(path("locked")));
    const std::unique_ptr<MainWindow> window = startWindow(false);
    window->fileCommands()->openPaths({path("a.txt")});
    write("locked/s.ses", window->sessionCommands()->bytesNow());
    window->saveSessionAtClose(path("locked/s.ses"));
    window->fileCommands()->openPaths({path("locked/s.ses")});
    QVERIFY(QFile::setPermissions(path("locked/s.ses"), QFile::ReadOwner));
    QVERIFY(QFile::setPermissions(path("locked"), QFile::ReadOwner | QFile::ExeOwner));
    m_answers = {Answer::Ok};
    const bool isClosed = window->exit();
    QFile::setPermissions(path("locked"), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    QVERIFY(isClosed);
    QCOMPARE(m_asked.size(), std::size_t(1));
    QCOMPARE(m_asked.front().kind, Question::Kind::Error);
    QVERIFY(m_asked.front().text.contains("the session is not saved"));
}

void TestMoreInstances::aDamagedSessionIsNotWrittenOver()
{
    m_settings->setValue("files/session-extension", "ses");
    write("a.txt", "a\n");
    write("s.ses", "damaged");
    const std::unique_ptr<MainWindow> window = startWindow(false);
    window->saveSessionAtClose(path("s.ses"));
    m_answers = {Answer::Ok};  // "isn't a session file, or it is damaged"
    window->fileCommands()->openPaths({path("s.ses")});
    window->fileCommands()->openPaths({path("a.txt")});
    QVERIFY(window->exit());
    QFile session(path("s.ses"));
    QVERIFY(session.open(QIODevice::ReadOnly));
    QCOMPARE(session.readAll(), QByteArray("damaged"));
}

void TestMoreInstances::twoProgramsWritingTheSettingsKeepBoth()
{
    // Each program has its own QSettings on the one file: what the other wrote in the meantime stays.
    const QString file = path("shared/chrono-text.conf");
    QSettings one(file, SETTINGS_FORMAT);
    QSettings two(file, SETTINGS_FORMAT);
    one.setValue("files/recent-files", 5);
    one.sync();
    two.setValue("window/mute-sounds", true);
    two.sync();
    one.setValue("files/open-new", true);
    one.sync();
    QCOMPARE(one.status(), QSettings::NoError);
    QCOMPARE(two.status(), QSettings::NoError);
    const QSettings read(file, SETTINGS_FORMAT);
    QCOMPARE(read.value("files/recent-files").toInt(), 5);
    QCOMPARE(read.value("window/mute-sounds").toBool(), true);
    QCOMPARE(read.value("files/open-new").toBool(), true);
    // The last one to write a setting wins.
    two.setValue("files/recent-files", 7);
    two.sync();
    QCOMPARE(QSettings(file, SETTINGS_FORMAT).value("files/recent-files").toInt(), 7);
}

void TestMoreInstances::theSettingsAtTheStartAreThoseInUse()
{
    const std::unique_ptr<QSettings> before = settings_folder::settingsAtStart();
#ifdef Q_OS_WIN  // by its name in the folder that is a link (user_folders.h)
    QCOMPARE(before->fileName(), settings_folder::home() + "chrono-text.conf");
#else
    QCOMPARE(before->fileName(), path(HOME_CONFIG "/chrono-text/chrono-text.conf"));
#endif
    static_cast<void>(settings_folder::begin());
    QCOMPARE(settings_folder::settings()->fileName(), before->fileName());
    QVERIFY(!QFile::exists(before->fileName()));  // reading wrote nothing
}

QTEST_MAIN(TestMoreInstances)
#include "test_more_instances.moc"
