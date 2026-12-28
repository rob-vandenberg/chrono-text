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

#include "document_map/map_preview.h"

#include "compare/compare_look.h"
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/text_look.h"
#include "documents/text_styler.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"

#include <Scintilla.h>

#include <QScreen>
#include <QVBoxLayout>

#include <algorithm>

// --- Version ------------------------------------------------------------
// map_preview.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v1.3.186: Every part of the text area can differ per language
// v1.0.133: Uses the Chrono C++ library
// v0.2.84: Initial release

namespace chrono_text {

namespace {

constexpr int moment = 400;  // milliseconds
constexpr int widest = 620;  // pixels at 100%
constexpr int lines = 13;

} // namespace

MapPreview::MapPreview(DocumentTabs *tabs, TextStyler *styler, QWidget *map)
    : QFrame(map, Qt::ToolTip)
    , m_tabs(tabs)
    , m_styler(styler)
    , m_map(map)
    , m_text(new ScintillaEditBase(this))
{
    setFrameShape(QFrame::Box);
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setAttribute(Qt::WA_ShowWithoutActivating);
    auto *column = new QVBoxLayout(this);
    column->setContentsMargins(1, 1, 1, 1);
    column->addWidget(m_text);
    m_text->setFocusPolicy(Qt::NoFocus);
    m_text->send(SCI_SETVSCROLLBAR, 0);
    m_text->send(SCI_SETHSCROLLBAR, 0);
    for (Scintilla::uptr_t indicator = 0; indicator < INDICATOR_IME; ++indicator)
        m_text->send(SCI_INDICSETSTYLE, indicator, INDIC_HIDDEN);
    compare_look::hide(m_text);
    m_moment.setSingleShot(true);
    m_moment.setInterval(moment);
    connect(&m_moment, &QTimer::timeout, this, &MapPreview::showText);
}

void MapPreview::point(ScintillaEditBase *area, std::ptrdiff_t line, int y)
{
    m_area = area;
    m_line = line;
    m_y = y;
    if (isVisible())
        showText();
    else if (!m_moment.isActive())
        m_moment.start();
}

void MapPreview::leave()
{
    m_moment.stop();
    if (isHidden())
        return;
    hide();
    m_text->send(SCI_SETDOCPOINTER);  // typing has nothing to do for it
}

void MapPreview::showText()
{
    const Document *document = m_tabs->current();
    if (m_area == nullptr || document == nullptr || document->textArea() != m_area || !m_map->window()->isActiveWindow())
        return;
    const auto number = [](std::ptrdiff_t value) { return static_cast<Scintilla::uptr_t>(value); };
    if (isHidden()) {
        m_text->send(SCI_SETDOCPOINTER, 0, m_area->send(SCI_GETDOCPOINTER));
        applyThemeStyles(m_text, m_styler->theme(document->language()), document->language());
        applyTextLook(m_text, m_styler->theme(document->language()), m_styler->look());
        m_text->send(SCI_SETCARETLINEVISIBLE, 0);
        m_text->send(SCI_SETCARETLINEFRAME, 0);
        m_text->send(SCI_SETZOOM, number(m_area->send(SCI_GETZOOM)));
        setFixedSize(std::min(scaledSize(widest), m_area->width()), static_cast<int>(m_text->send(SCI_TEXTHEIGHT)) * lines + 2 * frameWidth() + 2);
    }
    // Beside the map, at the side of the text.
    const QRect screen = m_map->screen()->availableGeometry();
    const QPoint corner = m_map->mapToGlobal(QPoint(0, 0));
    const bool isLeft = corner.x() - screen.left() >= width();
    move(isLeft ? corner.x() - width() : corner.x() + m_map->width(),
         std::clamp(m_y - height() / 2, screen.top(), std::max(screen.top(), screen.bottom() - height())));
    show();
    m_text->send(SCI_SETXOFFSET, number(m_area->send(SCI_GETXOFFSET)));
    m_text->send(SCI_SETFIRSTVISIBLELINE, number(std::max<std::ptrdiff_t>(0, m_line - lines / 2)));
}

} // namespace chrono_text
