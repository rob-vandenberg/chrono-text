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

#include "theme_editor_fixture.h"

#include "chrono/sections_window/pages/c_shortcuts_window.h"
#include "chrono/import_export/c_import_export.h"
#include "printing/print_commands.h"
#include "search/find_window.h"
#include "search/finder.h"
#include "settings_pages/backup_page.h"
#include "tabs/tab_commands.h"
#include "theme_editor/theme_target_dialog.h"
#include "chrono/dialog/c_window_blocker.h"
#include "workspace/workspace_panel.h"

#include <QAction>
#include <QApplication>
#include <QButtonGroup>
#include <QColorDialog>
#include <QDialog>
#include <QFileDialog>
#include <QPushButton>
#include <QScreen>
#include <QTabWidget>
#include <QTimer>
#include <QToolButton>
#include <QWindow>
#include <QtTest>
#ifndef Q_OS_WIN
#include <QPrintDialog>
#endif

#include <functional>
#include <map>

// --- Version ------------------------------------------------------------
// test_kept_window_places.cpp 2.0.199

// --- Version history ----------------------------------------------------
// v2.0.199: Asks the window itself for its frame, which comes late on a busy computer
// v2.0.196: The Theme Editor asks first for which program a theme is exported
// v2.0.187: One import and one export for every Chrono program
// v1.3.180: Initial release

using namespace chrono_text;

// Every window for files, folders, colors and printing, opened as the user opens it.
class TestKeptWindowPlaces : public ThemeEditorFixture
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpProgram(); }
    void init();
    void cleanup() { finish(); }
    void everyWindowComesBackAfterARestart_data();
    void everyWindowComesBackAfterARestart();
    void theWindowsDoNotMoveEachOther();
    void theOptionsOfThePrintWindowStayOpen();
    void theFileWindowOfThePrintWindowComesBack();
    void aPlaceBesideTheScreenComesBackOnIt();
    void withoutSettingsNothingIsKept();

private:
    enum class Way { Ok, Cancel, Escape, CloseButton };
    void restart();
    // Opens a kind of window, does `use` while it is open, and closes it.
    void visit(const QString &kind, const std::function<void(QDialog &)> &use, Way way = Way::Cancel);
    void open(const QString &kind);
};

namespace {

// Whether it is one of the windows this is about.
bool isKeptWindow(const QWidget *window)
{
#ifndef Q_OS_WIN
    if (qobject_cast<const QPrintDialog *>(window) != nullptr)
        return true;
#endif
    return qobject_cast<const QFileDialog *>(window) != nullptr || qobject_cast<const QColorDialog *>(window) != nullptr;
}

QDialog *shownWindow()
{
    for (QWidget *each : QApplication::topLevelWidgets()) {
        if (each->isVisible() && isKeptWindow(each))
            return qobject_cast<QDialog *>(each);
    }
    return nullptr;
}

// On Wayland the desktop places every window, and a program can't know where.
bool hasPlaces()
{
    return QGuiApplication::platformName() != QLatin1String("wayland");
}

bool hasWindowManager()
{
    return QGuiApplication::platformName() == QLatin1String("wayland") || QGuiApplication::platformName() == QLatin1String("xcb");
}

// With its title bar. The window is asked, not the widget: that one keeps the first answer it got, also one of before the title bar was there.
QRect frameOf(const QWidget &window)
{
    return window.windowHandle()->frameGeometry();
}

QRect shownPlace(const QDialog &dialog)
{
    return {hasPlaces() ? frameOf(dialog).topLeft() : QPoint(), dialog.size()};
}

// It is on the screen, has the keyboard, and on X11 its title bar, which the window manager makes in its own time.
void settle(QWidget &window)
{
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QVERIFY(QTest::qWaitForWindowActive(&window));
    if (QGuiApplication::platformName() == QLatin1String("xcb"))
        QTRY_VERIFY(window.windowHandle()->frameMargins().top() > 0);
    QCoreApplication::processEvents();
}
// Gives it another size and place, as the user does, and tells them.
QRect change(QDialog &dialog, QSize size, QPoint place)
{
    dialog.resize(size);
    dialog.move(place);
    const QSize given = dialog.size();  // some have a size of their own
    [&] { QTRY_VERIFY(dialog.size() == given && dialog.pos() == place); }();
    return shownPlace(dialog);
}

} // namespace

void TestKeptWindowPlaces::init()
{
    start();
    settle(*m_window);
    m_window->setGeometry(500, 250, 900, 600);
    QCoreApplication::processEvents();
}

// The program ends and starts again with the same settings.
void TestKeptWindowPlaces::restart()
{
    window()->closeWithoutAsking();
    if (m_preferences->window() != nullptr)
        m_preferences->window()->closeWithoutAsking();
    m_preferences.reset();
    m_window.reset();
    m_appearance.reset();
    const QString file = m_settings->fileName();
    m_settings.reset();
    m_settings = std::make_unique<QSettings>(file, QSettings::IniFormat);
    ThemeEditorFixture::open();
    settle(*m_window);
    m_window->setGeometry(500, 250, 900, 600);
    QCoreApplication::processEvents();
}

void TestKeptWindowPlaces::open(const QString &kind)
{
    const std::map<QString, Command> commands{{"open", Command::Open},          {"save-as", Command::SaveAs},           {"save-copy", Command::SaveCopyAs},
                                              {"load-session", Command::LoadSession}, {"save-session", Command::SaveSession}, {"print", Command::Print}};
    if (const auto command = commands.find(kind); command != commands.end()) {
        if (kind == "save-session")
            m_window->fileCommands()->openPaths({m_settings->fileName()});  // without a file there is nothing to save
        m_window->actionFor(command->second)->trigger();
    } else if (kind == "export-theme") {
        // First it asks for which program.
        QTimer::singleShot(0, this, [] { qobject_cast<ThemeTargetDialog *>(CWindowBlocker::current())->exportButton()->click(); });
        window()->exportButton()->click();
    } else if (kind == "import") {
        m_preferences->importExport().importFiles(m_window.get());
    } else if (kind == "preferences-folder") {
        m_preferences->open();
        auto *backup = m_preferences->window()->findChild<BackupPage *>();
        backup->kindChoice()->button(2)->setChecked(true);
        backup->ownFolderBox()->setChecked(true);
        backup->browseButton()->click();
    } else if (kind == "preferences-import") {
        m_preferences->open();
        m_preferences->window()->importButton()->click();
    } else if (kind == "shortcuts-import") {
        m_preferences->openShortcuts();
        m_preferences->shortcutsWindow()->importButton()->click();
    } else if (kind == "find-folder") {
        m_window->actionFor(Command::FindInFiles)->trigger();
        const QList<QToolButton *> buttons = m_window->finder()->window()->findChildren<QToolButton *>();
        const auto button = std::find_if(buttons.begin(), buttons.end(), [](const QToolButton *each) { return each->toolTip() == "Choose a folder"; });
        QVERIFY(button != buttons.end());
        (*button)->click();
    } else if (kind == "workspace-folder") {
        m_window->workspacePanel()->chooseFolder();
    } else if (kind == "color") {
        ColorChoice choice(m_window.get());
        choice.show(QColor(Qt::red), true, false, std::nullopt, QColor(Qt::red));
        choice.button()->click();
    }
}

void TestKeptWindowPlaces::visit(const QString &kind, const std::function<void(QDialog &)> &use, Way way)
{
    bool isSeen = false;
    QTimer look;
    connect(&look, &QTimer::timeout, this, [&] {
        QDialog *dialog = shownWindow();
        if (dialog == nullptr || isSeen)
            return;
        isSeen = true;
        look.stop();
        settle(*dialog);
        use(*dialog);
        QCoreApplication::processEvents();
        switch (way) {
        case Way::Ok:
            dialog->done(QDialog::Accepted);
            break;
        case Way::Cancel:
            dialog->reject();
            break;
        case Way::Escape:
            QTest::keyClick(dialog, Qt::Key_Escape);
            break;
        case Way::CloseButton:
            dialog->close();
            break;
        }
    });
    look.start(10);
    open(kind);
    QVERIFY2(isSeen, qPrintable(kind));
}

void TestKeptWindowPlaces::everyWindowComesBackAfterARestart_data()
{
    QTest::addColumn<int>("way");
    const QStringList kinds{"open",   "save-as",       "save-copy",          "load-session", "save-session",     "export-theme",
                            "import", "preferences-folder", "find-folder",  "workspace-folder", "color",
#ifndef Q_OS_WIN
                            "print",  // on Windows it is a window of the system
#endif
    };
    for (int index = 0; index < kinds.size(); ++index)
        QTest::newRow(qPrintable(kinds[index])) << 1 + index % 3;
}

void TestKeptWindowPlaces::everyWindowComesBackAfterARestart()
{
    QFETCH(int, way);
    const QString kind = QString::fromLatin1(QTest::currentDataTag());
    QRect left;
    visit(kind, [&](QDialog &dialog) {
        // The first time in the middle of the main window, also from another window. Give or take a title bar.
        constexpr int near = 20;
        const auto distance = [&] { return (frameOf(dialog).center() - frameOf(*m_window).center()).manhattanLength(); };
        if (hasPlaces())
            QTRY_VERIFY2(distance() <= near, qPrintable(QString::number(distance())));
        left = QRect(hasPlaces() ? QPoint(70, 50) : QPoint(), dialog.minimumSize() == dialog.maximumSize() ? dialog.size() : dialog.size() + QSize(60, 40));
        if (!hasWindowManager())
            QCOMPARE(change(dialog, left.size(), left.topLeft()), left);
    }, static_cast<Way>(way));
    if (hasWindowManager()) {
        // It answers a change from within in its own time, so there the kept values are written here: what counts is how the window opens.
        const QString place = kind == "import" ? QString("settings-window/import-place") : "window-places/" + kind;
        QVERIFY(m_settings->contains(place + "-size"));
        m_settings->setValue(place + "-size", QSizeF(left.size()));
        m_settings->setValue(place + "-position", left.topLeft());
    }
    restart();
    QRect again;
    visit(kind, [&](QDialog &dialog) {
        QTRY_COMPARE(shownPlace(dialog), left);
        again = shownPlace(dialog);
    });
    qInfo().noquote() << kind << "left at" << left << "after the restart at" << again;
    QCOMPARE(again, left);
}

void TestKeptWindowPlaces::theWindowsDoNotMoveEachOther()
{
    if (hasWindowManager())
        QSKIP("A change from within is only certain without a window manager.");
    QRect saveAs;
    visit("save-as", [&](QDialog &dialog) { saveAs = shownPlace(dialog); });
    QRect opened;
    visit("open", [&](QDialog &dialog) { opened = change(dialog, dialog.size() + QSize(80, 70), {20, 30}); });
    visit("save-as", [&](QDialog &dialog) { QCOMPARE(shownPlace(dialog), saveAs); });
    visit("open", [&](QDialog &dialog) { QCOMPARE(shownPlace(dialog), opened); });
    // The window of Import is one, whatever asks for it.
    QRect shortcuts;
    visit("shortcuts-import", [&](QDialog &dialog) { shortcuts = change(dialog, dialog.size() + QSize(30, 20), {40, 60}); });
    m_preferences->shortcutsWindow()->closeWithoutAsking();
    visit("preferences-import", [&](QDialog &dialog) { QCOMPARE(shownPlace(dialog), shortcuts); });
    m_preferences->window()->closeWithoutAsking();
    visit("shortcuts-import", [&](QDialog &dialog) { QCOMPARE(shownPlace(dialog), shortcuts); });
    m_preferences->shortcutsWindow()->closeWithoutAsking();
}

void TestKeptWindowPlaces::theOptionsOfThePrintWindowStayOpen()
{
#ifdef Q_OS_WIN
    QSKIP("The Print window is a window of the system.");
#else
    const auto isOpen = [](const QDialog &print) { return print.findChild<QTabWidget *>()->isVisible(); };
    const auto press = [](const QDialog &print) {
        for (QPushButton *each : print.findChildren<QPushButton *>()) {
            if (each->text().contains("Options"))
                each->click();
        }
        QCoreApplication::processEvents();
    };
    QSize opened;
    visit("print", [&](QDialog &print) {
        QVERIFY(!isOpen(print));
        press(print);
        QVERIFY(isOpen(print));
        if (!hasWindowManager())
            QTRY_COMPARE(print.size(), print.minimumSizeHint());
        opened = print.size();
    });
    restart();
    visit("print", [&](QDialog &print) {
        QVERIFY(isOpen(print));
        if (!hasWindowManager())
            QCOMPARE(print.size(), opened);
        press(print);
        QVERIFY(!isOpen(print));
    });
    visit("print", [&](QDialog &print) { QVERIFY(!isOpen(print)); });
#endif
}

// Qt opens it, for the name of a PDF file.
void TestKeptWindowPlaces::theFileWindowOfThePrintWindowComesBack()
{
#ifdef Q_OS_WIN
    QSKIP("The Print window is a window of the system.");
#else
    if (hasWindowManager())
        QSKIP("The desktop has a file window of its own for this.");
    const auto visitFiles = [this](const std::function<void(QFileDialog &)> &use) {
        bool isSeen = false;
        visit("print", [&](QDialog &print) {
            auto *button = print.findChild<QToolButton *>("fileBrowser");
            QVERIFY(button != nullptr && button->isEnabled());
            QTimer look;
            connect(&look, &QTimer::timeout, &print, [&] {
                auto *files = print.findChild<QFileDialog *>();
                if (files == nullptr || !files->isVisible())
                    return;
                look.stop();
                isSeen = true;
                settle(*files);
                use(*files);
                QCoreApplication::processEvents();
                files->reject();
            });
            look.start(10);
            button->click();
        });
        QVERIFY(isSeen);
    };
    QRect left;
    visitFiles([&](QFileDialog &files) {
        left = change(files, files.size() + QSize(50, 30), {90, 60});
    });
    restart();
    visitFiles([&](QFileDialog &files) { QCOMPARE(shownPlace(files), left); });
#endif
}

void TestKeptWindowPlaces::aPlaceBesideTheScreenComesBackOnIt()
{
    if (!hasPlaces())
        QSKIP("The desktop places every window.");
    visit("open", [](QDialog &) {});
    const QString key = QStringLiteral("window-places/open-position");
    QVERIFY(m_settings->contains(key));
    m_settings->setValue(key, QPoint(5000, 3000));
    const QRect screen = QGuiApplication::primaryScreen()->availableGeometry();
    visit("open", [&](QDialog &dialog) { QVERIFY(screen.contains(dialog.frameGeometry())); });
    m_settings->setValue(key, screen.bottomRight() - QPoint(100, 60));
    visit("open", [&](QDialog &dialog) { QVERIFY(screen.contains(dialog.frameGeometry())); });
}

void TestKeptWindowPlaces::withoutSettingsNothingIsKept()
{
    MainWindow alone;
    alone.show();
    visit("open", [](QDialog &) {});
    QVERIFY(!m_settings->contains(QStringLiteral("window-places/open-position")));
}

QTEST_MAIN(TestKeptWindowPlaces)
#include "test_kept_window_places.moc"
