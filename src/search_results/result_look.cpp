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

#include "search_results/result_look.h"

#include "documents/line_spacing.h"
#include "editor_themes/part_colors.h"
#include "documents/text_styler.h"
#include "editor_themes/text_theme.h"
#include "search_results/found_text.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QByteArrayList>

#include <algorithm>
#include <array>

// --- Version ------------------------------------------------------------
// result_look.cpp 1.2.160

// --- Version history ----------------------------------------------------
// v1.2.160: Files with clear names and places
// v1.0.148: Uses line_spacing in place of line_height
// v0.2.114: The margin is as wide as the letters ask for when the lines are higher
// v0.2.101: A current line whose background is switched off is not marked
// v0.2.72: Initial release

namespace chrono_text {

namespace result_look {

namespace {

using Scintilla::sptr_t;
using Scintilla::uptr_t;

constexpr uptr_t foldMargin = 1;

constexpr std::array<std::pair<int, int>, 7> foldSigns{{{SC_MARKNUM_FOLDEROPEN, SC_MARK_BOXMINUS},
                                                       {SC_MARKNUM_FOLDER, SC_MARK_BOXPLUS},
                                                       {SC_MARKNUM_FOLDERSUB, SC_MARK_VLINE},
                                                       {SC_MARKNUM_FOLDERTAIL, SC_MARK_LCORNER},
                                                       {SC_MARKNUM_FOLDEREND, SC_MARK_BOXPLUSCONNECTED},
                                                       {SC_MARKNUM_FOLDEROPENMID, SC_MARK_BOXMINUSCONNECTED},
                                                       {SC_MARKNUM_FOLDERMIDTAIL, SC_MARK_TCORNER}}};

} // namespace

void showCurrentLine(ScintillaEditBase *area, const TextTheme &theme)
{
    const LexerTheme *part = theme.lexer(language);
    if (part == nullptr)
        return;
    const auto line = std::find_if(part->styles.begin(), part->styles.end(), [](const ThemeStyle &style) { return style.id == result_style::currentLine; });
    if (line != part->styles.end() && part_colors::isOff(*line, part_colors::Background))
        area->send(SCI_RESETELEMENTCOLOUR, SC_ELEMENT_CARET_LINE_BACK);
    if (line == part->styles.end() || !line->background)
        return;
    constexpr sptr_t opaque = sptr_t(0xFF) << 24;
    area->send(SCI_SETELEMENTCOLOUR, SC_ELEMENT_CARET_LINE_BACK,
               opaque | line->background->red() | (line->background->green() << 8) | (line->background->blue() << 16));
}

void show(ScintillaEditBase *area, const TextTheme &theme)
{
    applyThemeStyles(area, theme, language);
    showCurrentLine(area, theme);
    area->send(SCI_SETCARETLINEVISIBLEALWAYS, 1);
    const sptr_t text = area->send(SCI_STYLEGETFORE, STYLE_DEFAULT);
    const sptr_t background = area->send(SCI_STYLEGETBACK, STYLE_DEFAULT);
    for (const auto &[marker, sign] : foldSigns) {
        area->send(SCI_MARKERDEFINE, static_cast<uptr_t>(marker), sign);
        area->send(SCI_MARKERSETFORE, static_cast<uptr_t>(marker), background);
        area->send(SCI_MARKERSETBACK, static_cast<uptr_t>(marker), text);
    }
    area->send(SCI_SETFOLDMARGINCOLOUR, 1, background);
    area->send(SCI_SETFOLDMARGINHICOLOUR, 1, background);
    area->send(SCI_SETMARGINWIDTHN, foldMargin, line_spacing::ofText(area));
}

QByteArray takeMatches(const QByteArray &sample, QByteArray &styles)
{
    QByteArray text;
    styles.clear();
    const QByteArray open = "\u00AB";
    const QByteArray close = "\u00BB";
    for (const QByteArray &line : sample.split('\n')) {
        char style = line.startsWith('\t') ? result_style::line : line.startsWith(' ') ? result_style::file : result_style::search;
        for (qsizetype place = 0; place < line.size();) {
            if (line.mid(place, open.size()) == open || line.mid(place, close.size()) == close) {
                style = line.mid(place, open.size()) == open ? result_style::match : result_style::text;
                place += open.size();
                continue;
            }
            text += line[place];
            styles += line[place] == '\t' ? result_style::text : style;
            if (style == result_style::line && line[place] == ':')
                style = result_style::text;
            ++place;
        }
        text += '\n';
        styles += style;
    }
    text.chop(1);
    styles.chop(1);
    return text;
}

} // namespace result_look

} // namespace chrono_text
