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
#include "user_folders.h"
#include "main_window.h"
#include "preferences.h"
#include "settings/appearance.h"
#include "settings/settings_folder.h"
#include "chrono_library.h"
#include "chrono/look/theme.h"
#include "chrono/sections_window/c_settings_window.h"
#include "chrono/sections_window/pages/c_shortcuts_window.h"

#include <QLayout>
#include <QListWidget>
#include <QPair>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_smallest_window.cpp 2.0.192

// --- Version history ----------------------------------------------------
// v2.0.192: Initial release

using namespace chrono_text;

// Preferences and Keyboard Shortcuts are as small as 760 x 600 in every language.
class TestSmallestWindow : public QObject
{
    Q_OBJECT

private slots:
    void theButtonsFitInEveryLanguage();

private:
    static void openEveryPage(CSettingsWindow *window, QStringList &scrolling);
    static QStringList problemsOfTheButtons(const CSettingsWindow *window);
};

constexpr QSize smallest(760, 600);

// Names the pages that scroll sideways: they may.
void TestSmallestWindow::openEveryPage(CSettingsWindow *window, QStringList &scrolling)
{
    for (int section = 0; section < window->sectionCount(); ++section) {
        window->setCurrentSection(section);
        QCoreApplication::sendPostedEvents();
        QCoreApplication::processEvents();
        if (window->currentSection() != section)
            continue;  // the header of a group
        const auto *scroll = qobject_cast<const QScrollArea *>(window->page(section)->parentWidget()->parentWidget());
        QVERIFY(scroll != nullptr);
        if (const int more = scroll->horizontalScrollBar()->maximum(); more > 0)
            scrolling << QStringLiteral("%1 (%2 pixels)").arg(window->sectionList()->currentItem()->text()).arg(more);
    }
}

// The buttons under the pages are whole, inside the window and beside each other.
QStringList TestSmallestWindow::problemsOfTheButtons(const CSettingsWindow *window)
{
    QStringList problems;
    const QWidget *list = window->sectionList();
    const int listEnd = list->mapTo(window, QPoint(0, list->height())).y();
    QList<QPair<QString, QRect>> places;
    for (const QPushButton *button : window->findChildren<QPushButton *>()) {
        const QRect place(button->mapTo(window, QPoint()), button->size());
        if (!button->isVisible() || place.top() < listEnd || window->page(window->currentSection())->isAncestorOf(button))
            continue;
        if (const int missing = button->sizeHint().width() - place.width(); missing > 0)
            problems << QStringLiteral("%1 misses %2 pixels").arg(button->text()).arg(missing);
        if (!window->rect().contains(place))
            problems << QStringLiteral("%1 is not whole in the window").arg(button->text());
        for (const auto &[other, there] : places) {
            if (there.intersects(place))
                problems << QStringLiteral("%1 lies over %2").arg(button->text(), other);
        }
        places.append({button->text(), place});
    }
    if (places.size() != 6)  // Import, Export, Restore Defaults, OK, Apply and Cancel
        problems << QStringLiteral("%1 buttons").arg(places.size());
    if (const int missing = window->layout()->totalMinimumSize().width() - smallest.width(); missing > 0)
        problems << QStringLiteral("the window needs %1 pixels more").arg(missing);
    return problems;
}

void TestSmallestWindow::theButtonsFitInEveryLanguage()
{
    const QTemporaryDir folder;
    useHomeIn(folder.path());
    const std::unique_ptr<QSettings> settings = settings_folder::settings();
    Appearance appearance(*settings, Theme::Light);
    MainWindow mainWindow(settings.get(), folder.filePath(QStringLiteral("backup")));
    Preferences preferences(mainWindow, appearance, *settings);
    mainWindow.show();
    preferences.open();
    preferences.openShortcuts();
    const QList<CSettingsWindow *> windows{preferences.window(), preferences.shortcutsWindow()};
    for (CSettingsWindow *window : windows) {
        QTRY_VERIFY(window->isVisible());
        window->resize(smallest);
    }
    QStringList problems;
    for (const Appearance::Language &language : Appearance::languages()) {
        appearance.setLanguage(language.code);
        for (CSettingsWindow *window : windows) {
            QStringList scrolling;
            openEveryPage(window, scrolling);
            // It doesn't grow by itself.
            QCOMPARE(window->size(), smallest);
            QCOMPARE(window->minimumSize(), smallest);
            const QString where = language.code + QStringLiteral(", ") + window->windowTitle() + QStringLiteral(": ");
            if (!scrolling.isEmpty())
                qInfo().noquote() << where + QStringLiteral("scrolls sideways: ") + scrolling.join(QStringLiteral(", "));
            for (const QString &problem : problemsOfTheButtons(window))
                problems << where + problem;
        }
    }
    for (CSettingsWindow *window : windows)
        window->closeWithoutAsking();  // the language is a change
    mainWindow.close();
    QVERIFY2(problems.isEmpty(), qPrintable(problems.join(QLatin1Char('\n'))));
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    setUpApplication();
    TestSmallestWindow test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_smallest_window.moc"
