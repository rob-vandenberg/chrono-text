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
#include "character_panel/character_panel.h"
#include "documents/document.h"
#include "documents/document_tab_bar.h"
#include "documents/document_tabs.h"
#include "documents/encodings.h"
#include "documents/file_commands.h"
#include "documents/text_styler.h"
#include "main_window.h"
#include "search/incremental_search.h"
#include "search/incremental_bar.h"
#include "settings/appearance.h"
#include "view/browsers.h"
#include "view/file_view_commands.h"
#include "view/summary_window.h"
#include "view/window_modes.h"
#include "chrono/look/window_place.h"
#include "chrono_library.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QDockWidget>
#include <QElapsedTimer>
#include <QFile>
#include <QMenu>
#include <QMenuBar>
#include <QPlainTextEdit>
#include <QSettings>
#include <QStatusBar>
#include <QTabBar>
#include <QTemporaryDir>
#include <QTest>
#include <QToolButton>
#include <QWindow>

#include <memory>

// --- Version ------------------------------------------------------------
// test_view_window.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Paths are shown as Windows writes them
// v1.2.172: Also runs on Windows
// v1.0.139: Localization is called Regional Formats
// v1.0.133: Uses the Chrono C++ library
// v0.2.83: The tab bar in use
// v0.2.81: Initial release

using namespace chrono_text;
using Scintilla::sptr_t;
using Scintilla::uptr_t;

class TestViewWindow : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void everyModeLeadsBack_data();
    void everyModeLeadsBack();
    void oneModeAtATime();
    void distractionFreeHasRoomAtBothSides();
    void escapeClosesWhatIsOpenFirst();
    void altOpensTheMenuInAMode();
    void aStartIsAnOrdinaryWindow();
    void theDesktopCanEndTheFullScreen();
    void alwaysOnTop();
    void browsers();
    void theCommandOfABrowser();
    void summary();
    void monitoringShowsWhatIsAdded();
    void monitoringNeedsASavedFile();
    void monitoringTellsWhenTheFileMayNotBeRead();
    void monitoringFollowsANewLog();
    void monitoringStopsWhenTheFileIsGone();
    void monitoringKeepsEncodings_data();
    void monitoringKeepsEncodings();
    void aFastFileLeavesTheWindowUsable();

private:
    ScintillaEditBase *area() const { return m_window->textArea(); }
    Document *document() const { return m_window->documentTabs()->current(); }
    QTabBar *tabBar() const { return m_window->documentTabs()->tabBar(); }
    void start();
    void run(Command command) const;
    QString write(const QString &name, const QByteArray &bytes, QIODevice::OpenMode mode = QIODevice::WriteOnly) const;
    QByteArray read(const QString &path) const;
    bool isOrdinary() const;

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;  // its style knows the keys of the menu bar
    std::unique_ptr<MainWindow> m_window;
    QStringList m_questions;
};

void TestViewWindow::start()
{
    m_window.reset();
    m_window = std::make_unique<MainWindow>(m_settings.get(), m_folder->filePath("backup"));
    new WindowPlace(m_window.get(), *m_settings, "main-window/place", QSize(700, 500));
    m_window->show();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
    QCoreApplication::processEvents();
    area()->setFocus();
    m_window->fileCommands()->setAsker([this](QWidget *, const Question &question) {
        m_questions << question.text;
        return question.answers.front();
    });
}

void TestViewWindow::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.ini"), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_questions.clear();
    start();
}

void TestViewWindow::cleanup()
{
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    m_folder.reset();
}

void TestViewWindow::run(Command command) const
{
    QVERIFY(m_window->actionFor(command)->isEnabled());
    m_window->actionFor(command)->trigger();
    QCoreApplication::processEvents();
}

QString TestViewWindow::write(const QString &name, const QByteArray &bytes, QIODevice::OpenMode mode) const
{
    QFile file(m_folder->filePath(name));
    if (!file.open(mode) || file.write(bytes) != bytes.size())
        qFatal("can't write");
    return file.fileName();
}

QByteArray TestViewWindow::read(const QString &path) const
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

bool TestViewWindow::isOrdinary() const
{
    return !m_window->isFullScreen() && !(m_window->windowFlags() & (Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint)) && m_window->menuBar()->height() > 10
        && m_window->statusBar()->isVisible() && tabBar()->isVisible() && !m_window->windowModes()->backButton()->isVisible();
}

void TestViewWindow::everyModeLeadsBack_data()
{
    QTest::addColumn<Command>("command");
    QTest::addColumn<int>("way");
    QTest::addColumn<bool>("isMaximized");
    for (const auto &[name, command] : {std::pair("full screen", Command::FullScreen), std::pair("post-it", Command::PostIt), std::pair("distraction free", Command::DistractionFree)}) {
        for (int way = 0; way < 3; ++way)
            QTest::addRow("%s %d", name, way) << command << way << false;
        QTest::addRow("%s maximized", name) << command << 1 << true;
    }
}

void TestViewWindow::everyModeLeadsBack()
{
    QFETCH(Command, command);
    QFETCH(int, way);
    QFETCH(bool, isMaximized);
    if (isMaximized)
        m_window->showMaximized();
    run(Command::CharacterPanel);
    auto *panel = static_cast<QDockWidget *>(m_window->characterPanel());
    QVERIFY(panel->isVisible());
    QVERIFY(isOrdinary());
    area()->setFocus();
    const QRect before = m_window->geometry();
    const int panelSize = panel->width();
    run(command);
    QVERIFY(!isOrdinary());
    QCOMPARE(m_window->menuBar()->height(), 0);
    QVERIFY(!m_window->statusBar()->isVisible() && !panel->isVisible());
    QCOMPARE(tabBar()->isVisible(), command == Command::FullScreen);
    QCOMPARE(m_window->isFullScreen(), command != Command::PostIt);
    QCOMPARE(m_window->windowFlags().testFlag(Qt::WindowStaysOnTopHint), command == Command::PostIt);
    if (command == Command::PostIt)
        QCOMPARE(m_window->geometry(), before);
    QVERIFY(area()->hasFocus());
    QTest::keyClicks(area(), "text");
    // The keys of the menu work without the menu.
    QTest::keyClick(area(), Qt::Key_N, Qt::ControlModifier);
    QCOMPARE(m_window->documentTabs()->count(), 2);
    auto *button = m_window->windowModes()->backButton();
    QVERIFY(button->isVisible() && m_window->rect().contains(QRect(button->mapTo(m_window.get(), QPoint()), button->size())));
    if (way == 0) {
        if (const QKeySequence key = m_window->actionFor(command)->shortcut(); !key.isEmpty())
            QTest::keyClick(area(), key[0].key(), key[0].keyboardModifiers());
        else
            run(command);
    } else if (way == 1) {
        QTest::keyClick(area(), Qt::Key_Escape);
    } else {
        QTest::mouseClick(button, Qt::LeftButton);
    }
    QCoreApplication::processEvents();
    QVERIFY(isOrdinary());
    QCOMPARE(m_window->isMaximized(), isMaximized);
    QCOMPARE(m_window->geometry(), before);
    QVERIFY(panel->isVisible());
    QTRY_COMPARE(panel->width(), panelSize);
}

void TestViewWindow::oneModeAtATime()
{
    const QRect before = m_window->geometry();
    run(Command::FullScreen);
    run(Command::PostIt);
    QVERIFY(!m_window->isFullScreen() && m_window->windowFlags().testFlag(Qt::FramelessWindowHint));
    QCOMPARE(m_window->geometry(), before);
    run(Command::FullScreen);
    run(Command::DistractionFree);
    QVERIFY(m_window->isFullScreen() && !m_window->windowFlags().testFlag(Qt::FramelessWindowHint) && !tabBar()->isVisible());
    run(Command::FullScreen);
    QVERIFY(m_window->isFullScreen() && tabBar()->isVisible());
    run(Command::DistractionFree);
    run(Command::DistractionFree);
    QVERIFY(isOrdinary());
    QCOMPARE(m_window->geometry(), before);
    // An open panel comes back as it was after more than one mode.
    run(Command::CharacterPanel);
    const int panel = m_window->characterPanel()->width();
    for (const Command command : {Command::DistractionFree, Command::PostIt, Command::FullScreen}) {
        run(command);
        QVERIFY(!m_window->characterPanel()->isVisible());
    }
    run(Command::FullScreen);
    QVERIFY(isOrdinary() && m_window->characterPanel()->isVisible());
    QTRY_COMPARE(m_window->characterPanel()->width(), panel);
}

void TestViewWindow::distractionFreeHasRoomAtBothSides()
{
    run(Command::DistractionFree);
    const int width = m_window->width();
    constexpr int border = 2;
    QTRY_COMPARE(area()->mapTo(m_window.get(), QPoint()).x(), width / 4 + border);
    QCOMPARE(area()->width(), width - 2 * (width / 4 + border));
    TextLook look = m_window->textStyler()->look();
    look.margins.distractionFreePart = 3;
    m_window->textStyler()->setLook(look);
    QTRY_COMPARE(area()->mapTo(m_window.get(), QPoint()).x(), width / 3 + border);
    run(Command::DistractionFree);
    QTRY_COMPARE(area()->mapTo(m_window.get(), QPoint()).x(), border);
}

void TestViewWindow::escapeClosesWhatIsOpenFirst()
{
    run(Command::FullScreen);
    run(Command::IncrementalSearch);
    QWidget *bar = m_window->incrementalSearch()->bar();
    QTRY_VERIFY(bar->isVisible());
    QTRY_VERIFY(m_window->focusWidget() != area());
    QTest::keyClick(m_window->focusWidget(), Qt::Key_Escape);
    QVERIFY(!bar->isVisible() && m_window->isFullScreen());
    QTest::keyClicks(area(), "one two");
    area()->send(SCI_SETSELECTION, 0, 0);
    area()->send(SCI_ADDSELECTION, 4, 4);
    QTest::keyClick(area(), Qt::Key_Escape);
    QVERIFY(m_window->isFullScreen());
    QCOMPARE(area()->send(SCI_GETSELECTIONS), 1);
    QTest::keyClick(area(), Qt::Key_Escape);
    QVERIFY(isOrdinary());
    // The modes with only the text close the bar.
    run(Command::IncrementalSearch);
    run(Command::PostIt);
    QVERIFY(!bar->isVisible());
}

void TestViewWindow::altOpensTheMenuInAMode()
{
    run(Command::DistractionFree);
    QTest::keyPress(m_window->windowHandle(), Qt::Key_Alt, Qt::AltModifier);
    QTest::keyRelease(m_window->windowHandle(), Qt::Key_Alt);
    QTRY_VERIFY(m_window->menuBar()->hasFocus());
    QTRY_VERIFY(m_window->menuBar()->height() > 10);
    QTest::keyClick(m_window->windowHandle(), Qt::Key_Escape);
    QTRY_VERIFY(area()->hasFocus());
    QTRY_COMPARE(m_window->menuBar()->height(), 0);
    QVERIFY(m_window->isFullScreen());
    // With a letter.
    QTest::keyClick(m_window->windowHandle(), Qt::Key_V, Qt::AltModifier);
    auto *menu = qobject_cast<QMenu *>(m_window->actionFor(Command::FullScreen)->parent());
    QTRY_VERIFY(menu->isVisible());
    QTRY_VERIFY(m_window->menuBar()->height() > 10);
    menu->close();
    m_window->menuBar()->setActiveAction(nullptr);
    area()->setFocus();
    QTRY_COMPARE(m_window->menuBar()->height(), 0);
}

void TestViewWindow::aStartIsAnOrdinaryWindow()
{
    m_window->resize(640, 420);
    m_window->move(60, 70);
    const QRect before = m_window->geometry();
    for (const Command command : {Command::FullScreen, Command::PostIt, Command::DistractionFree}) {
        run(command);
        // What a crash would leave behind.
        m_settings->sync();
        QCOMPARE(m_settings->value("main-window/place-size").toSizeF().toSize(), before.size());
        QCOMPARE(m_settings->value("main-window/place-maximized").toBool(), false);
        m_window->close();
        start();
        QVERIFY(isOrdinary());
        QCOMPARE(m_window->geometry(), before);
    }
    // From one mode to another, the place is still that of before the first.
    run(Command::FullScreen);
    run(Command::PostIt);
    QCOMPARE(m_settings->value("main-window/place-size").toSizeF().toSize(), before.size());
    m_window->close();
    start();
    QCOMPARE(m_window->geometry(), before);
}

void TestViewWindow::theDesktopCanEndTheFullScreen()
{
    run(Command::DistractionFree);
    m_window->setWindowState(Qt::WindowNoState);
    QTRY_VERIFY(isOrdinary());
    QCOMPARE(m_window->windowModes()->mode(), WindowModes::Mode::None);
}

void TestViewWindow::alwaysOnTop()
{
    const QRect before = m_window->geometry();
    run(Command::AlwaysOnTop);
    QVERIFY(m_window->actionFor(Command::AlwaysOnTop)->isChecked() && m_window->windowFlags().testFlag(Qt::WindowStaysOnTopHint) && m_window->isVisible());
    QCOMPARE(m_window->geometry(), before);
    run(Command::PostIt);
    run(Command::PostIt);
    QVERIFY(m_window->windowFlags().testFlag(Qt::WindowStaysOnTopHint));
    run(Command::PostIt);
    run(Command::AlwaysOnTop);
    QVERIFY(m_window->windowFlags().testFlag(Qt::WindowStaysOnTopHint));  // the Post-It itself is
    run(Command::PostIt);
    QVERIFY(isOrdinary());
    run(Command::AlwaysOnTop);
    start();
    QVERIFY(isOrdinary() && !m_window->actionFor(Command::AlwaysOnTop)->isChecked());
}

void TestViewWindow::browsers()
{
    QList<QPair<Browser, QUrl>> opened;
    bool works = true;
    m_window->fileViewCommands()->setBrowsers({.isInstalled = [](Browser browser) { return browser != Browser::Chrome; },
                                               .open = [&](Browser browser, const QUrl &url) { opened.append({browser, url}); return works; }});
    QVERIFY(m_window->actionFor(Command::ViewInFirefox)->isVisible() && !m_window->actionFor(Command::ViewInChrome)->isVisible());
    QVERIFY(!m_window->actionFor(Command::ViewInDefaultBrowser)->isEnabled());
    const QString path = write("a page #1.html", "<b>x</b>\n");
    QVERIFY(m_window->fileCommands()->openPath(path) != nullptr);
    run(Command::ViewInDefaultBrowser);
    works = false;
    run(Command::ViewInFirefox);
    QCOMPARE(opened, (QList<QPair<Browser, QUrl>>{{Browser::Default, QUrl::fromLocalFile(path)}, {Browser::Firefox, QUrl::fromLocalFile(path)}}));
    QCOMPARE(m_window->statusBar()->currentMessage(), QString("The browser can't be started."));
}

void TestViewWindow::theCommandOfABrowser()
{
    const QUrl url = QUrl::fromLocalFile("/a b/c#d.html");
    const QString address = "file:///a%20b/c%23d.html";
    QCOMPARE(browserCommand("firefox %u", url), QStringList({"firefox", address}));
    QCOMPARE(browserCommand("\"/opt/my browser/run\" --new %i --name %c", url), QStringList({"/opt/my browser/run", "--new", "--name", address}));
    QCOMPARE(browserCommand("/usr/bin/flatpak run --file-forwarding org.mozilla.firefox @@u %u @@", url),
             QStringList({"/usr/bin/flatpak", "run", "--file-forwarding", "org.mozilla.firefox", "@@u", address, "@@"}));
    QCOMPARE(browserCommand("", url), QStringList());
}

void TestViewWindow::summary()
{
    CRegionalFormats::Values values;
    values.thousands = ".";
    CRegionalFormats regionalFormats;
    for (const auto group : {CRegionalFormats::Group::Numbers, CRegionalFormats::Group::Date, CRegionalFormats::Group::Time})
        regionalFormats.setFollowsSystem(group, false);
    regionalFormats.setValues(values);
    m_window->setRegionalFormats(regionalFormats);
    const QString path = write("text.txt", "één two\r\nthree\r\n" + QByteArray(2000, 'x'));
    QVERIFY(m_window->fileCommands()->openPath(path) != nullptr);
    area()->send(SCI_SETSELECTION, 5, 0);
    area()->send(SCI_ADDSELECTION, 13, 11);
    run(Command::Summary);
    auto *window = m_window->findChild<SummaryWindow *>();
    QVERIFY(window != nullptr && window->isVisible());
    const QString text = window->field()->toPlainText();
    QVERIFY2(text.contains("Path: " + shownPath(path)) && text.contains("Characters (without line endings): 2.012\n") && text.contains("Words: 4\n") && text.contains("Lines: 3\n")
                 && text.contains("Length in bytes: 2.018\n") && text.contains("Selected characters: 5\n") && text.contains("Selected bytes: 7\n") && text.endsWith("Selected ranges: 2"),
             qPrintable(text));
    QVERIFY(text.contains("Modified: " + regionalFormats.date(QDate::currentDate())));
    window->field()->selectAll();
    window->field()->copy();
    QTest::keyClick(window, Qt::Key_Escape);
    QTRY_VERIFY(m_window->findChild<SummaryWindow *>() == nullptr);
    run(Command::New);
    run(Command::Summary);
    window = m_window->findChild<SummaryWindow *>();
    QVERIFY(window->field()->toPlainText().startsWith("Characters (without line endings): 0\nWords: 0\nLines: 1"));
    window->close();
}

void TestViewWindow::monitoringShowsWhatIsAdded()
{
    const QString path = write("a.log", "one\n");
    QVERIFY(m_window->fileCommands()->openPath(path) != nullptr);
    QTest::keyClicks(area(), "x");
    run(Command::Undo);
    run(Command::Monitoring);
    QVERIFY(m_window->actionFor(Command::Monitoring)->isChecked());
    QVERIFY(!tabBar()->tabIcon(tabBar()->currentIndex()).isNull());
    QTest::keyClicks(area(), "typed");
    write("a.log", "two\nthr", QIODevice::Append);
    QTRY_COMPARE(document()->bytes(), QByteArray("one\ntwo\nthr"));
    write("a.log", "ee\n", QIODevice::Append);
    QTRY_COMPARE(document()->bytes(), QByteArray("one\ntwo\nthree\n"));
    QCOMPARE(area()->send(SCI_GETCURRENTPOS), area()->send(SCI_GETLENGTH));
    QVERIFY(!document()->isUnsaved());
    m_window->fileCommands()->checkCurrentOnDisk();
    QVERIFY(m_questions.isEmpty());
    run(Command::Monitoring);
    QVERIFY(!m_window->actionFor(Command::Monitoring)->isChecked() && document()->mayChange());
    QCOMPARE(area()->send(SCI_CANUNDO), 0);
    m_window->fileCommands()->checkCurrentOnDisk();
    QVERIFY(m_questions.isEmpty());
    write("a.log", "four\n", QIODevice::Append);
    QTest::qWait(400);
    QCOMPARE(document()->bytes(), QByteArray("one\ntwo\nthree\n"));
    // Started again, it goes on from there.
    run(Command::Monitoring);
    QCOMPARE(document()->bytes(), QByteArray("one\ntwo\nthree\nfour\n"));
    QCOMPARE(read(path), QByteArray("one\ntwo\nthree\nfour\n"));
    // The tab closes while it follows.
    m_window->actionFor(Command::Close)->trigger();
    QTest::qWait(300);
}

void TestViewWindow::monitoringNeedsASavedFile()
{
    QVERIFY(!m_window->actionFor(Command::Monitoring)->isEnabled());
    QVERIFY(m_window->fileCommands()->openPath(write("a.log", "one\n")) != nullptr);
    QTest::keyClicks(area(), "x");
    run(Command::Monitoring);
    QCOMPARE(m_questions, QStringList("Save the changes first, then start monitoring."));
    QVERIFY(!m_window->actionFor(Command::Monitoring)->isChecked() && document()->mayChange());
    QCOMPARE(document()->bytes(), QByteArray("xone\n"));
}

void TestViewWindow::monitoringTellsWhenTheFileMayNotBeRead()
{
#ifdef Q_OS_WIN
    QSKIP("the rights of files are other ones on Windows");
#endif
    const QString path = write("a.log", "one\n");
    QVERIFY(m_window->fileCommands()->openPath(path) != nullptr);
    QVERIFY(QFile::setPermissions(path, QFile::Permissions()));
    if (QFile(path).open(QIODevice::ReadOnly))
        QSKIP("This user may read everything.");
    run(Command::Monitoring);
    QCOMPARE(m_window->statusBar()->currentMessage(), QString("Cannot open file \"%1\".").arg(path));
    QVERIFY(!document()->isFollowing() && document()->mayChange());
}

void TestViewWindow::monitoringFollowsANewLog()
{
    const QString path = write("a.log", "a long first log\n");
    QVERIFY(m_window->fileCommands()->openPath(path) != nullptr);
    run(Command::Monitoring);
    write("a.log", "new\n");  // emptied and written again
    QTRY_COMPARE(document()->bytes(), QByteArray("new\n"));
    QVERIFY(QFile::rename(path, path + ".1"));
    write("a.log", "another, longer than the one before\n");
    QTRY_COMPARE(document()->bytes(), QByteArray("another, longer than the one before\n"));
    QVERIFY(document()->isFollowing() && !document()->isUnsaved());
}

void TestViewWindow::monitoringStopsWhenTheFileIsGone()
{
    const QString path = write("a.log", "one\n");
    QVERIFY(m_window->fileCommands()->openPath(path) != nullptr);
    run(Command::Monitoring);
    QVERIFY(QFile::remove(path));
    QTRY_VERIFY(!document()->isFollowing());
    QVERIFY(m_window->statusBar()->currentMessage().startsWith("Monitoring stopped: the file "));
    QVERIFY(!m_window->actionFor(Command::Monitoring)->isChecked());
    QCOMPARE(document()->bytes(), QByteArray("one\n"));
}

void TestViewWindow::monitoringKeepsEncodings_data()
{
    QTest::addColumn<QByteArray>("first");
    QTest::addColumn<QByteArray>("second");
    QTest::newRow("UTF-16 LE BOM") << QByteArray("\xFF\xFE" "a\0\n\0\x0A", 7) << QByteArray("\x01\n\0", 3);
    QTest::newRow("UTF-8") << QByteArray("\xC3\xA9\n\xC3") << QByteArray("\xA8\n");
    QTest::newRow("ANSI") << QByteArray("\xE9\n") << QByteArray("\xE8");
}

void TestViewWindow::monitoringKeepsEncodings()
{
    QFETCH(QByteArray, first);
    QFETCH(QByteArray, second);
    const qsizetype lineEnd = first.indexOf('\n') + (first.startsWith('\xFF') ? 2 : 1);
    const QString path = write("a.log", first.first(lineEnd));
    QVERIFY(m_window->fileCommands()->openPath(path) != nullptr);
    run(Command::Monitoring);
    write("a.log", first.sliced(lineEnd), QIODevice::Append);
    QTest::qWait(300);
    write("a.log", second, QIODevice::Append);
    QTRY_COMPARE(encodings::fromUtf8(document()->bytes(), document()->encoding()), first + second);
    run(Command::Monitoring);
    run(Command::Monitoring);  // goes on, without reading again
    QVERIFY(document()->isFollowing());
    QCOMPARE(encodings::fromUtf8(document()->bytes(), document()->encoding()), first + second);
}

void TestViewWindow::aFastFileLeavesTheWindowUsable()
{
    const QByteArray line = "2026-12-16 10:00:00 a line of a log that is written quickly\n";
    const QByteArray part = line.repeated(1'000'000 / line.size());
    const QString path = write("a.log", part);
    QVERIFY(m_window->fileCommands()->openPath(path) != nullptr);
    run(Command::Monitoring);
    write("a.log", part.repeated(50), QIODevice::Append);
    qint64 longest = 0;
    QElapsedTimer all;
    all.start();
    while (document()->textArea()->send(SCI_GETLENGTH) < 51 * part.size() && all.elapsed() < 15000) {
        QElapsedTimer one;
        one.start();
        QCoreApplication::processEvents(QEventLoop::AllEvents, 1);
        longest = std::max(longest, one.elapsed());
    }
    qInfo("all: %lld ms, longest: %lld ms", all.elapsed(), longest);
    QCOMPARE(qint64(document()->textArea()->send(SCI_GETLENGTH)), 51 * part.size());
    QVERIFY(longest < 1000);
}

QTEST_MAIN(TestViewWindow)

#include "test_view_window.moc"
