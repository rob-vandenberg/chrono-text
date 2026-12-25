// SPDX-License-Identifier: AGPL-3.0-only
//
// Tests of the title bars of the windows on top, under a real window manager.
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

#include "chrono/dialog/c_dialog_box.h"
#include "chrono/dialog/c_window_blocker.h"
#include "chrono/updates/c_update_steps.h"
#include "chrono/updates/c_updater.h"
#include "files_on_disk/rename_window.h"
#include "chrono/import_export/c_parts_dialog.h"
#include "keyboard_commands.h"
#include "printing/print_commands.h"
#include "macros/edit_macros_window.h"
#include "search/go_to_window.h"
#include "theme_editor_fixture.h"
#include "view/summary_window.h"
#include "window_manager.h"

#include <QDir>
#include <QFontDatabase>
#include <QFontMetrics>
#include <QPrinter>
#include <QProgressDialog>

// --- Version ------------------------------------------------------------
// test_title_bars.cpp 2.0.187

// --- Version history ----------------------------------------------------
// v2.0.187: One import and one export for every Chrono program
// v1.2.162: The window is called Preferences
// v1.2.159: Initial release

// The windows on top as the real window manager shows them: under_kwin.sh of the library runs this with a KWin of its own. With the
// variable PICTURES, a folder, each is saved there with its title bar.
class TestTitleBars : public ThemeEditorFixture
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpProgram(); }
    void init();
    void cleanup() { finish(); }

    void aWindowOnTopHasNoMinimizeButton_data();
    void aWindowOnTopHasNoMinimizeButton();
    void theUserCanSelectInTheMainWindowBesideFind();
    void theProgressOfPrintingHasTheKeyboard();
    void theBoxesOfAnUpdate();

private:
    // The window of a menu item, or the one with fields that `name` names.
    QPointer<QWidget> opened(const QString &name) const;
    // Has the keyboard, no minimize button, and its whole title on the screen.
    void check(QWidget *window, const QString &name) const;
};

void TestTitleBars::init()
{
    start();
    window()->closeWithoutAsking();
    m_window->setGeometry(300, 120, 1000, 760);
    QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
}

QPointer<QWidget> TestTitleBars::opened(const QString &name) const
{
    static const QHash<QString, Command> commands{{"Preferences", Command::Preferences}, {"Keyboard Shortcuts", Command::KeyboardShortcuts},
                                                  {"Theme Editor", Command::ThemeEditor}, {"Find", Command::Find}, {"About", Command::About}};
    MainWindow *main = m_window.get();
    const auto none = [](const QString &) { return QString(); };
    QWidget *made = nullptr;
    if (commands.contains(name)) {
        main->actionFor(commands.value(name))->trigger();
        const QWidgetList all = QApplication::topLevelWidgets();
        const auto one = std::find_if(all.begin(), all.end(), [](QWidget *each) { return each->isVisible() && qobject_cast<CDialog *>(each) != nullptr; });
        return one == all.end() ? nullptr : *one;
    }
    if (name == "Rename")
        made = new RenameWindow("a.txt", 1, none, none, main);
    else if (name == "Edit Macros")
        made = new EditMacrosWindow(main->keyboardCommands(), m_settings.get(), main);
    else if (name == "Go to")
        made = new GoToWindow(area(), CRegionalFormats(QLocale::c()), main);
    else if (name == "Export")
        made = new CPartsDialog({"Export", "Choose what you want to export:", {}, "Export..."}, {{chrono::FilePart::Settings, "Settings", true}}, main);
    else if (name == "Summary")
        made = new SummaryWindow("Lines: 1", main);
    else if (name == "Short message")
        made = new CDialogBox("Save", "The file was saved.", CDialogBox::Type::Information, {CDialogBox::Ok}, main);
    else if (name == "Installation cancelled")  // as CUpdateSteps shows it after the system's installer took a Cancel
        made = new CDialogBox(name, "The installation has been cancelled.\nThe update has not been installed.", CDialogBox::Type::Information, {CDialogBox::Close}, main);
    else
        made = new CDialogBox("Reload", QString("Another program changed this file, and it has changes here that were not saved yet. ").repeated(3),
                              CDialogBox::Type::Warning, {CDialogBox::Yes, CDialogBox::No}, main);
    made->show();
    return made;
}

void TestTitleBars::check(QWidget *window, const QString &name) const
{
    const std::optional<TitleBar> bar = window_manager::titleBarOf(window);
    QVERIFY2(bar.has_value(), qPrintable(name));
    qInfo("%s: \"%s\", %d x %d without the title bar, minimize %d, maximize %d, close %d", qPrintable(name), qPrintable(bar->caption), window->width(),
          window->height(), bar->canMinimize, bar->canMaximize, bar->canClose);
    QTRY_VERIFY2(window->isActiveWindow(), qPrintable(name));
    if (const QString folder = qEnvironmentVariable("PICTURES"); !folder.isEmpty() && QGuiApplication::platformName() == "xcb")
        window_manager::pictureOf(window).save(QDir(folder).filePath(QString(name).replace(' ', '-') + ".png"));
    // The program's name stands only before the names of these three.
    if (const QStringList withProgram{"Preferences", "Keyboard Shortcuts", "Theme Editor"}; withProgram.contains(name))
        QCOMPARE(bar->caption, "Chrono Text - " + name);
    else if (name == "Edit Macros" || name == "Rename" || name == "Export")
        QCOMPARE(bar->caption, name);
    // OK and Cancel have their icons in every window, also with words of its own.
    for (const QPushButton *button : window->findChildren<QPushButton *>()) {
        const QString words = QString(button->text()).remove('&');
        if (words == "OK" || words == "Cancel" || (name == "Export" && words == "Export..."))
            QVERIFY2(!button->icon().isNull(), qPrintable(name + ": " + words));
    }
    QVERIFY(bar->canClose);
    if (qobject_cast<CDialogBox *>(window) != nullptr) {
        const QFontMetrics titles(QFontDatabase::systemFont(QFontDatabase::TitleFont));
        QVERIFY(!bar->canMaximize);
        QVERIFY2(window->width() >= 420 && window->width() >= titles.horizontalAdvance(window->windowTitle()) + 4 * 36, qPrintable(name));
    }
    // KWin on Wayland gives the button to every window, whatever it asks for.
    if (QGuiApplication::platformName() == "wayland")
        QEXPECT_FAIL("", "KWin gives it whatever the window asks", Continue);
    QVERIFY2(!bar->canMinimize, qPrintable(name));
}

void TestTitleBars::aWindowOnTopHasNoMinimizeButton_data()
{
    QTest::addColumn<QString>("name");
    for (const char *each : {"Preferences", "Keyboard Shortcuts", "Theme Editor", "Edit Macros", "Find", "About", "Rename", "Go to", "Export", "Summary",
                             "Short message", "Long message", "Installation cancelled"})
        QTest::newRow(each) << QString(each);
}

void TestTitleBars::aWindowOnTopHasNoMinimizeButton()
{
    QFETCH(const QString, name);
    const QPointer<QWidget> shown = opened(name);
    QVERIFY(shown != nullptr);
    check(shown, name);
    // Closed, the keyboard is back in the main window.
    shown->close();
    QTRY_VERIFY(m_window->isActiveWindow());
    delete shown;
}

void TestTitleBars::theUserCanSelectInTheMainWindowBesideFind()
{
    const QPointer<QWidget> find = opened("Find");
    QVERIFY(find != nullptr);
    QTRY_VERIFY(find->isActiveWindow());
    window_manager::bringToFront(m_window.get());
    QTRY_VERIFY(m_window->isActiveWindow());
    area()->setFocus();
    QTest::keyClick(area(), Qt::Key_End, Qt::ControlModifier);
    QTest::keyClick(area(), Qt::Key_Home, Qt::ControlModifier | Qt::ShiftModifier);
    QVERIFY(styled(SCI_GETSELECTIONEND, 0) > styled(SCI_GETSELECTIONSTART, 0));
    // Find is still there, in front of its main window.
    QVERIFY(find->isVisible());
    const QStringList stack = window_manager::stack();
    QCOMPARE(stack.size(), 2);
    QVERIFY(stack.constLast().startsWith("Find"));
    find->close();
}

void TestTitleBars::theProgressOfPrintingHasTheKeyboard()
{
    // To a PDF file, long enough for the progress to show itself.
    const QString file = folder() + "long.pdf";
    m_window->printCommands()->setPrinters({.ask = {}, .usual = [file] {
                                                auto printer = std::make_unique<QPrinter>();
                                                printer->setOutputFileName(file);
                                                return printer;
                                            }});
    m_window->documentTabs()->current()->setTextFromFile(QByteArray("A line of this long document.\n").repeated(200000));
    bool isSeen = false;
    QTimer look;
    connect(&look, &QTimer::timeout, this, [&] {
        auto *progress = m_window->findChild<QProgressDialog *>();
        if (progress == nullptr || !progress->isVisible() || !progress->isActiveWindow())
            return;
        isSeen = true;
        look.stop();
        QTest::keyClick(progress, Qt::Key_Escape);
    });
    look.start(20);
    m_window->actionFor(Command::PrintNow)->trigger();
    QVERIFY(isSeen);
    QTRY_VERIFY(m_window->isActiveWindow());
}

void TestTitleBars::theBoxesOfAnUpdate()
{
    CUpdater updater({"Chrono Text", "rob-vandenberg/chrono-text", "1.0.0"}, *m_settings);
    updater.setInstallKindForTests(CUpdateCheck::InstallKind::Deb);
    CUpdateSteps steps(updater, m_window.get());
    steps.offerWhenFound();
    const QString print = QString("0123456789abcdef").repeated(4);
    QStringList files;
    for (const char *ending : {"amd64.deb", "x86_64.rpm"})
        files += QString(R"({"name":"chrono-text-99.0.0-%1","browser_download_url":"https://github.com/x/chrono-text-99.0.0-%1","digest":"sha256:%2","size":5})").arg(ending, print);
    const auto offer = [&] {
        updater.answerForTests(QString(R"([{"tag_name":"99.0.0","html_url":"https://github.com/rob-vandenberg/chrono-text/releases/tag/99.0.0","assets":[%1]}])").arg(files.join(',')).toUtf8(), true);
    };
    const QString file = folder() + "chrono-text.deb";
    // The message after Stop and after Cancel waits for its OK.
    const auto told = [&](const char *button, const QString &name) {
        QTimer::singleShot(0, this, [&, name] {
            auto *box = qobject_cast<CDialogBox *>(CWindowBlocker::current());
            QVERIFY(box != nullptr);
            check(box, name);
            box->close();
        });
        for (QPushButton *each : steps.box()->findChildren<QPushButton *>()) {
            if (each->text() == QLatin1String(button))
                return each->click();
        }
        QFAIL(button);
    };
    offer();
    check(steps.box(), "Update 1 available");
    updater.downloadingForTests(0.4);
    check(steps.box(), "Update 2 downloading");
    told("Stop", "Update 3 download stopped");
    offer();
    updater.downloadedForTests(file);
    check(steps.box(), "Update 4 downloaded");
    updater.installingForTests();
    check(steps.box(), "Update 5 installing");
    updater.installAnsweredForTests(true, {});
    check(steps.box(), "Update 6 complete");
}

QTEST_MAIN(TestTitleBars)
#include "test_title_bars.moc"
