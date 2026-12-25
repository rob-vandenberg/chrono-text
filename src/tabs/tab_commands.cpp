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

#include "tabs/tab_commands.h"

#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "documents/text_styler.h"
#include "settings/color_square.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/window_colours.h"
#include "tabs/tab_look.h"
#include "tabs/tab_menu.h"
#include "tabs/tab_preview.h"
#include "tabs/tab_switcher.h"

#include <QAction>
#include <QEvent>
#include <QSettings>

#include <algorithm>

// --- Version ------------------------------------------------------------
// tab_commands.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: High contrast, and Custom with the UI colors of an imported VS Code theme
// v1.1.153: Light or dark from the colour table of the library
// v1.0.133: Uses the Chrono C++ library
// v0.2.94: The color squares are shared
// v0.2.84: Tells that the colors changed
// v0.2.83: The area of tabs in use
// v0.2.82: Initial release

namespace chrono_text {

namespace {

const QString columnWidthKey = QStringLiteral("tabs/column-width");

int numberIn(Command command, Command first)
{
    return static_cast<int>(command) - static_cast<int>(first);
}

} // namespace

TabCommands::TabCommands(const Parts &parts, const std::map<Command, QAction *> &actions, QObject *parent)
    : QObject(parent)
    , m_parts(parts)
    , m_actions(actions)
    , m_switcher(new TabSwitcher(parts.tabs, parts.window, this))
    , m_preview(new TabPreview(parts.tabs, parts.window))
{
    DocumentTabs *tabs = m_parts.tabs;
    if (m_parts.settings != nullptr) {
        constexpr int widest = 2000;
        constexpr int narrowest = 80;
        tabs->setColumnWidth(std::clamp(m_parts.settings->value(columnWidthKey, tabs->columnWidth()).toInt(), narrowest, widest));
        connect(tabs, &DocumentTabs::columnWidthChanged, this, [this, tabs] { m_parts.settings->setValue(columnWidthKey, tabs->columnWidth()); });
    }
    connect(m_switcher, &TabSwitcher::started, m_preview, &TabPreview::leave);
    connect(tabs, &DocumentTabs::newRequested, this, [this] { m_parts.files->newFile(); });
    connect(tabs, &DocumentTabs::menuAsked, this, [this](const QPoint &place) { openMenu(place); });
    connect(m_parts.styler, &TextStyler::themeChanged, this, &TabCommands::takeColors);
    tabs->installEventFilter(this);
    whenScaled(tabs, [this] { takeColors(); });
    takeColors();
}

void TabCommands::openMenu(const QPoint &place, std::optional<SeveralTabs> several)
{
    openTabMenu({.window = m_parts.window, .document = m_parts.tabs->current(), .actions = m_actions, .place = place, .several = std::move(several)});
}

bool TabCommands::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::PaletteChange)
        QMetaObject::invokeMethod(this, &TabCommands::takeColors, Qt::QueuedConnection);  // after the tabs have the new palette
    return QObject::eventFilter(watched, event);
}

void TabCommands::takeColors()
{
    const QPalette palette = m_parts.tabs->palette();
    const ColourTable &table = coloursOf(m_parts.tabs);
    constexpr double highContrast = 7;
    m_colors = tab_look::colorsOf(m_parts.styler->theme(), table.isDark(), palette.color(QPalette::WindowText), palette.color(QPalette::Window),
                                  table.isHighContrast() ? highContrast : tab_look::readableContrast);
    m_parts.tabs->setColors(m_colors);
    for (int number = 0; number < Document::tabColors; ++number)
        m_actions.at(static_cast<Command>(static_cast<int>(Command::TabColor1) + number))->setIcon(colorSquare(m_colors[static_cast<std::size_t>(number)]));
    emit colorsChanged();
}

bool TabCommands::run(Command command)
{
    if (command < Command::Tab1 || command > Command::RemoveTabColor)
        return false;
    DocumentTabs *tabs = m_parts.tabs;
    Document *current = tabs->current();
    const std::vector<Document *> all = tabs->documentsHere();
    const int count = static_cast<int>(all.size());
    const int index = static_cast<int>(std::find(all.begin(), all.end(), current) - all.begin());
    const auto show = [&](int which) {
        if (which >= 0 && which < count)
            tabs->setCurrent(all[static_cast<std::size_t>(which)]);
    };
    if (command <= Command::Tab9) {
        show(numberIn(command, Command::Tab1));
    } else if (command >= Command::TabColor1) {
        current->setTabColor(command == Command::RemoveTabColor ? 0 : numberIn(command, Command::TabColor1) + 1);
    } else {
        switch (command) {
        case Command::FirstTab:
            show(0);
            break;
        case Command::LastTab:
            show(count - 1);
            break;
        case Command::NextTab:
            show((index + 1) % count);
            break;
        case Command::PreviousTab:
            show((index + count - 1) % count);
            break;
        case Command::MoveTabToStart:
            tabs->move(current, 0);
            break;
        case Command::MoveTabToEnd:
            tabs->move(current, count - 1);
            break;
        case Command::MoveTabForward:
            tabs->move(current, index + 1);
            break;
        default:
            tabs->move(current, index - 1);
            break;
        }
    }
    return true;
}

} // namespace chrono_text
