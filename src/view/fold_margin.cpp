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

#include "view/fold_margin.h"

#include "documents/line_spacing.h"
#include "editor_themes/part_colors.h"
#include "editor_themes/text_theme.h"
#include "view/folding.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <algorithm>
#include <array>

// --- Version ------------------------------------------------------------
// fold_margin.cpp 1.2.160

// --- Version history ----------------------------------------------------
// v1.2.160: Files with clear names and places
// v1.0.148: Uses line_spacing in place of line_height
// v0.2.114: As wide as the letters ask for when the lines are higher
// v0.2.101: Signs without a color inside show the margin, and the block with the caret can have that of the others
// v0.2.98: What a theme gives no color has that of normal text
// v0.2.80: Initial release

namespace chrono_text {

namespace {

using Scintilla::sptr_t;
using Scintilla::uptr_t;

constexpr uptr_t margin = 3;
constexpr int firstMarker = SC_MARKNUM_FOLDEREND;

// From SC_MARKNUM_FOLDEREND to SC_MARKNUM_FOLDEROPEN: a folded part inside another one, an open one there, the corner inside, the corner at the end, the line
// beside the text, a folded part, an open one.
constexpr std::array<std::array<int, 7>, 4> signsOf{{
    {SC_MARK_PLUS, SC_MARK_MINUS, SC_MARK_EMPTY, SC_MARK_EMPTY, SC_MARK_EMPTY, SC_MARK_PLUS, SC_MARK_MINUS},
    {SC_MARK_ARROW, SC_MARK_ARROWDOWN, SC_MARK_EMPTY, SC_MARK_EMPTY, SC_MARK_EMPTY, SC_MARK_ARROW, SC_MARK_ARROWDOWN},
    {SC_MARK_CIRCLEPLUSCONNECTED, SC_MARK_CIRCLEMINUSCONNECTED, SC_MARK_TCORNERCURVE, SC_MARK_LCORNERCURVE, SC_MARK_VLINE, SC_MARK_CIRCLEPLUS, SC_MARK_CIRCLEMINUS},
    {SC_MARK_BOXPLUSCONNECTED, SC_MARK_BOXMINUSCONNECTED, SC_MARK_TCORNER, SC_MARK_LCORNER, SC_MARK_VLINE, SC_MARK_BOXPLUS, SC_MARK_BOXMINUS},
}};

sptr_t scintillaColor(const QColor &color)
{
    return color.red() | (color.green() << 8) | (color.blue() << 16);
}

} // namespace

FoldMargin *FoldMargin::of(ScintillaEditBase *area)
{
    auto *own = area->findChild<FoldMargin *>(Qt::FindDirectChildrenOnly);
    return own != nullptr ? own : new FoldMargin(area);
}

FoldMargin::FoldMargin(ScintillaEditBase *area)
    : QObject(area)
    , m_area(area)
{
    area->send(SCI_SETMARGINTYPEN, margin, SC_MARGIN_SYMBOL);
    area->send(SCI_SETMARGINMASKN, margin, static_cast<sptr_t>(SC_MASK_FOLDERS));
    area->send(SCI_SETMARGINSENSITIVEN, margin, 1);
    area->send(SCI_SETAUTOMATICFOLD, SC_AUTOMATICFOLD_SHOW | SC_AUTOMATICFOLD_CLICK | SC_AUTOMATICFOLD_CHANGE);
    area->send(SCI_SETFOLDFLAGS, SC_FOLDFLAG_LINEAFTER_CONTRACTED);
    connect(area, &ScintillaEditBase::zoom, this, &FoldMargin::fit);
}

void FoldMargin::show(const TextTheme &theme, int signs)
{
    m_isShown = signs != None && folding::canFold(m_area);
    if (signs != None) {
        const std::array<int, 7> &kinds = signsOf[static_cast<std::size_t>(signs)];
        const sptr_t lines = scintillaColor(theme.textOf(QStringLiteral("Fold")));
        const sptr_t inside = scintillaColor(theme.backgroundOf(QStringLiteral("Fold")));
        const QString ofCaret = QStringLiteral("Fold active");
        const sptr_t active = part_colors::isOff(theme, ofCaret, part_colors::Text) ? lines : scintillaColor(theme.textOf(ofCaret));
        const bool isOpen = part_colors::isOff(theme, QStringLiteral("Fold"), part_colors::Background);  // what is behind the sign shows in it
        constexpr sptr_t opaque = sptr_t(0xFF) << 24;
        for (std::size_t index = 0; index < kinds.size(); ++index) {
            const auto marker = static_cast<uptr_t>(firstMarker) + index;
            m_area->send(SCI_MARKERDEFINE, marker, kinds[index]);
            // The signs are drawn in what the text area calls their background; the simple ones are only filled.
            m_area->send(SCI_MARKERSETBACK, marker, lines);
            m_area->send(SCI_MARKERSETFORETRANSLUCENT, marker, isOpen ? inside : inside | opaque);
            m_area->send(SCI_MARKERSETBACKSELECTED, marker, active);
        }
        m_area->send(SCI_MARKERENABLEHIGHLIGHT, signs >= Circle ? 1 : 0);
    }
    fit();
}

void FoldMargin::fit()
{
    constexpr int narrowest = 9;
    constexpr double ofLine = 0.8;
    const int width = m_isShown ? std::max(narrowest, static_cast<int>(static_cast<double>(line_spacing::ofText(m_area)) * ofLine)) : 0;
    if (m_area->send(SCI_GETMARGINWIDTHN, margin) != width)
        m_area->send(SCI_SETMARGINWIDTHN, margin, width);
}

} // namespace chrono_text
