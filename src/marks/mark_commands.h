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

#pragma once

#include "highlights/highlight_rules.h"
#include "marks/text_marks.h"
#include "menu_table.h"

#include <QObject>

#include <functional>
#include <map>

class QAction;

// --- Version ------------------------------------------------------------
// mark_commands.h 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: Every part of the text area can differ per language; borders
// v0.2.94: Initial release

namespace chrono_text {

class Document;
class DocumentTabs;
struct TextTheme;
class Marker;
class TextStyler;

// The commands of the menu Search that mark, jump to marks, copy and clear them.
class MarkCommands : public QObject
{
    Q_OBJECT

public:
    struct Parts {
        DocumentTabs *tabs;
        TextStyler *styler;
        std::function<HighlightRules()> rules;
        std::function<void(const QString &)> showResult;
    };
    MarkCommands(const Parts &parts, const std::map<Command, QAction *> &actions, QObject *parent);

    // False: the command isn't one of these.
    bool run(Command command);

    // The colors of the theme.
    // Of the current tab.
    const text_marks::Palette &palette() const { return m_palette; }

private:
    void takeColors();
    void markAll(int color);
    void markOne(int color);
    void clear(const std::vector<int> &kinds);
    void jump(int kind, bool isBackward);

    Parts m_parts;
    std::map<Command, QAction *> m_actions;
    Marker *m_marker;
    static text_marks::Palette paletteOf(const TextTheme &theme);

    text_marks::Palette m_palette{};  // of the current tab
};

} // namespace chrono_text
