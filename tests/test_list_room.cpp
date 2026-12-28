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
#include "main_window.h"
#include "preferences.h"
#include "settings/appearance.h"
#include "settings/settings_folder.h"
#include "chrono_library.h"
#include "chrono/look/program_scale.h"
#include "chrono/look/scaled_style.h"
#include "chrono/look/theme.h"
#include "chrono/sections_window/c_settings_window.h"
#include "chrono/sections_window/pages/c_shortcuts_window.h"
#include "theme_editor/theme_editor_window.h"

#include <QDir>
#include <QListWidget>
#include <QScrollBar>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <cmath>
#include <memory>

// --- Version ------------------------------------------------------------
// test_list_room.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: The section Compare; whether the list scrolls follows its room
// v1.2.172: Also runs on Windows
// v1.2.159: The Theme Editor is ThemeEditorWindow
// v1.0.151: Initial release: the lists of the Settings window, the Theme Editor and Keyboard Shortcuts divide their room at all 31
//           scales, also dragged taller (decision 270)

using namespace chrono_text;

class TestListRoom : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanupTestCase();
    void theRowsDivideTheListsRoom();

private:
    QString at(const QString &name) const { return QDir(m_folder->path()).filePath(name); }

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
    std::unique_ptr<Preferences> m_preferences;
};

namespace {

int rowsHeight(const QListWidget &list)
{
    int height = 0;
    for (int row = 0; row < list.count(); ++row)
        height += list.visualItemRect(list.item(row)).height();
    return height;
}

double roomAtFullSize(const QListWidget &list)
{
    return list.property(chrono::listRoomAtFullSizeProperty).toDouble();
}

// What the list of a window is at 100%: the height of one row, and the rest of the window beside the room.
struct AtFullSize {
    CSectionsWindow *window;
    int row;
    double rest;
};

// At `percent`: the window states the list's room at 100% as its height at 100% less the rest of it at 100%; the rows
// divide the real room in that proportion, each ending at its exact place rounded down, with a scroll bar only when the
// list has one at 100%.
void checkRows(const AtFullSize &list, int percent, const QString &name)
{
    const QListWidget &rows = *list.window->sectionList();
    const double factor = percent / 100.0;
    const QString where = QStringLiteral("%1 at %2%, window %3 high").arg(name).arg(percent).arg(list.window->height());
    QTRY_VERIFY2(std::abs(roomAtFullSize(rows) - (list.window->height() / factor - list.rest)) < 0.001,
                 qPrintable(where + QStringLiteral(": room at 100%% %1, expected %2").arg(roomAtFullSize(rows)).arg(list.window->height() / factor - list.rest)));
    const int room = rows.viewport()->height();
    const auto exact = static_cast<int>(std::floor(rows.count() * list.row * room / roomAtFullSize(rows) + 1e-9));
    QTRY_COMPARE(rowsHeight(rows), exact);
    const bool scrolls = rows.count() * list.row > roomAtFullSize(rows) + 0.001;  // the rows are higher than the room at 100%: then at every scale
    QVERIFY2(scrolls || rowsHeight(rows) <= room, qPrintable(where));
    QVERIFY2(rows.verticalScrollBar()->isVisible() == scrolls, qPrintable(where + QStringLiteral(": rows %1, room %2, bar maximum %3, room at 100%% %4").arg(rowsHeight(rows)).arg(room).arg(rows.verticalScrollBar()->maximum()).arg(roomAtFullSize(rows), 0, 'f', 4)));
}

} // namespace

// The whole home folder is made up: the real settings and file types are never read or written.
void TestListRoom::initTestCase()
{
    m_folder = std::make_unique<QTemporaryDir>();
    useHomeIn(m_folder->path());
    qputenv("XDG_CONFIG_DIRS", at("system/config").toLocal8Bit());
    qputenv("XDG_DATA_DIRS", (at("system/share") + ":/usr/share").toLocal8Bit());
    qputenv("XDG_CURRENT_DESKTOP", "");
    QVERIFY(isMadeUp(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation), m_folder->path()));
    setProgramScale(100);
    m_settings = settings_folder::settings();
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), at(HOME_DATA "/chrono-text/backup"));
    m_preferences = std::make_unique<Preferences>(*m_window, *m_appearance, *m_settings);
    m_window->show();
    m_preferences->open();
    m_preferences->openThemeEditor();
    m_preferences->openShortcuts();
}

void TestListRoom::cleanupTestCase()
{
    setProgramScale(100);
    if (m_window)
        m_window->close();
    m_preferences.reset();
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    settings_folder::end();
    m_folder.reset();
}

void TestListRoom::theRowsDivideTheListsRoom()
{
    const std::pair<CSectionsWindow *, QString> windows[] = {{m_preferences->window(), QStringLiteral("Settings")},
                                                            {m_preferences->themeEditor(), QStringLiteral("Theme Editor")},
                                                            {m_preferences->shortcutsWindow(), QStringLiteral("Keyboard Shortcuts")}};
    std::vector<AtFullSize> lists;
    for (const auto &[window, name] : windows) {
        QTRY_VERIFY(window->isVisible());
        const QListWidget &rows = *window->sectionList();
        QTRY_VERIFY(rows.count() > 0);
        // At 100% the room the window states is the room the list has, and every row is as high as the next.
        QTRY_COMPARE(roomAtFullSize(rows), double(rows.viewport()->height()));
        QCOMPARE(rowsHeight(rows) % rows.count(), 0);
        const bool scrolls = rowsHeight(rows) > rows.viewport()->height();
        QCOMPARE(rows.verticalScrollBar()->isVisible(), scrolls);
        qInfo("%s at 100%%: %d rows of %d in a room of %d", qPrintable(name), rows.count(), rowsHeight(rows) / rows.count(), rows.viewport()->height());
        lists.push_back({window, rowsHeight(rows) / rows.count(), window->height() - roomAtFullSize(rows)});
    }
    constexpr int taller = 40;  // at 100%
    for (int percent = 50; percent <= 200; percent += 5) {
        setProgramScale(percent);
        for (std::size_t each = 0; each < lists.size(); ++each) {
            const AtFullSize &list = lists[each];
            const QString &name = windows[each].second;
            QCoreApplication::processEvents();
            checkRows(list, percent, name);
            // Dragged taller: both rooms grow alike.
            const QSize given = list.window->size();
            list.window->resize(given.width(), given.height() + scaledSize(taller));
            QTRY_COMPARE(list.window->height(), given.height() + scaledSize(taller));
            checkRows(list, percent, name + QStringLiteral(" dragged taller"));
            list.window->resize(given);
            QTRY_COMPARE(list.window->size(), given);
        }
    }
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    setUpApplication();
    TestListRoom test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_list_room.moc"
