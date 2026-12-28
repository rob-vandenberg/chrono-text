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

#include "document_map/document_map.h"

#include "document_map/map_preview.h"
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/text_styler.h"
#include "language_switch.h"
#include "search/match_background.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "tabs/tab_look.h"

#include <Scintilla.h>

#include <QApplication>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QWheelEvent>

#include <algorithm>
#include <map>

// --- Version ------------------------------------------------------------
// document_map.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v1.3.186: Every part of the text area can differ per language
// v1.0.133: Uses the Chrono C++ library
// v0.2.98: What a theme gives no color has that of normal text
// v0.2.94: Mark
// v0.2.84: Initial release

namespace chrono_text {

namespace {

constexpr int afterTyping = 100;  // milliseconds: the map follows, and typing never waits for it
constexpr int afterScrolling = 10;

} // namespace

DocumentMap::DocumentMap(DocumentTabs *tabs, TextStyler *styler)
    : m_tabs(tabs)
    , m_styler(styler)
    , m_preview(new MapPreview(tabs, styler, this))
{
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    setAttribute(Qt::WA_OpaquePaintEvent);
    m_soon.setSingleShot(true);
    connect(&m_soon, &QTimer::timeout, this, &DocumentMap::draw);
    connect(m_tabs, &DocumentTabs::currentChanged, this, &DocumentMap::follow);
    connect(m_tabs, &DocumentTabs::documentChanged, this, [this] { soon(afterTyping); });  // another language
    connect(m_styler, &TextStyler::themeChanged, this, [this] { soon(afterScrolling); });
    connect(m_styler, &TextStyler::lookChanged, this, [this] { soon(afterScrolling); });
    whenScaled(this, [this] { soon(afterScrolling); });
    showTranslated(this, [this] { soon(afterScrolling); });
}

void DocumentMap::follow()
{
    m_preview->leave();
    m_isDragged = false;
    if (m_area != nullptr)
        disconnect(m_area, nullptr, this, nullptr);
    disconnect(m_marks);
    m_area = isVisible() && m_tabs->current() != nullptr ? m_tabs->current()->textArea() : nullptr;
    if (m_area == nullptr)
        return;
    connect(m_area, &ScintillaEditBase::modified, this, [this](Scintilla::ModificationFlags type) {
        using Scintilla::ModificationFlags;
        if (!m_isDrawing && Scintilla::FlagSet(type, ModificationFlags::InsertText | ModificationFlags::DeleteText | ModificationFlags::ChangeStyle))
            soon(afterTyping);
    });
    m_marks = connect(m_tabs->current(), &Document::marksChanged, this, [this] { soon(afterTyping); });
    // Scrolling, folding, wrapping, the zoom and another size: all are another place.
    connect(m_area, &ScintillaEditBase::painted, this, [this] {
        if (!(MapPlace::of(m_area, m_picture.height(), m_place.rowHeight) == m_place))
            soon(afterScrolling);
    });
    connect(m_area, &ScintillaEditBase::updateUi, this, [this](Scintilla::Update updated) {
        if (Scintilla::FlagSet(updated, Scintilla::Update::VScroll | Scintilla::Update::HScroll))
            soon(afterScrolling);
    });
    draw();
}

void DocumentMap::soon(int milliseconds)
{
    if (!isVisible() || (m_soon.isActive() && m_soon.remainingTime() <= milliseconds))
        return;
    m_soon.start(milliseconds);
}

int DocumentMap::columnWidth() const
{
    return std::max(1, qRound(scaledSize(MapPicture::columnWidth) * devicePixelRatioF()));
}

int DocumentMap::rowHeight() const
{
    return 2 * columnWidth();
}

void DocumentMap::draw()
{
    m_soon.stop();
    if (m_area == nullptr || !isVisible())
        return;
    m_isDrawing = true;
    const QSize size = (QSizeF(this->size()) * devicePixelRatioF()).toSize();
    m_place = MapPlace::of(m_area, size.height(), rowHeight());
    if (std::optional<QImage> picture = m_drawer.draw(m_area, size, m_place, columnWidth())) {
        m_picture = std::move(*picture);
        m_problem.clear();
    } else {
        m_picture = QImage(size, QImage::Format_RGB32);
        m_picture.fill(palette().color(QPalette::Window));
        m_problem = tr("The map is empty: the lines of this file are so long that drawing it would slow down typing.");
        m_preview->leave();
    }
    m_picture.setDevicePixelRatio(devicePixelRatioF());
    m_isDrawing = false;
    update();
}

QRectF DocumentMap::box() const
{
    const double ratio = devicePixelRatioF();
    return {0, m_place.boxTop() / ratio, static_cast<double>(width()), m_place.boxHeight() / ratio};
}

void DocumentMap::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.fillRect(rect(), palette().color(QPalette::Window));
    painter.drawImage(0, 0, m_picture);
    if (!m_problem.isEmpty()) {
        constexpr int margin = 8;
        painter.setPen(palette().color(QPalette::WindowText));
        painter.drawText(rect().adjusted(scaledSize(margin), scaledSize(margin), -scaledSize(margin), -scaledSize(margin)), Qt::TextWordWrap | Qt::AlignTop, m_problem);
        return;
    }
    const Document *document = m_tabs->current();
    const TextTheme &theme = document == nullptr ? m_styler->theme() : m_styler->theme(document->shownLanguage());
    QColor color = MatchBackground::textColourIn(theme, QStringLiteral("Document map"));
    constexpr int filled = 45;  // of 255
    constexpr int line = 160;
    // A box that hardly shows, such as black on dark, has a line in the color of the text.
    constexpr double clear = 2.2;  // contrast; black on the dark theme has 2.0, orange on white 2.4
    QColor edge = tab_look::contrast(color, theme.normalBackground()) < clear ? MatchBackground::textColourIn(theme, QStringLiteral("Default Style")) : color;
    edge.setAlpha(line);
    painter.setPen(QPen(edge, 1));
    color.setAlpha(filled);
    painter.setBrush(color);
    painter.drawRect(box().adjusted(0.5, 0.5, -0.5, -0.5));
}

void DocumentMap::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    follow();
}

void DocumentMap::hideEvent(QHideEvent *event)
{
    QWidget::hideEvent(event);
    m_soon.stop();
    follow();  // nothing any more
}

void DocumentMap::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    soon(0);
}

void DocumentMap::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange)
        soon(afterScrolling);
}

void DocumentMap::scrollTo(std::int64_t row) const
{
    m_area->send(SCI_SETFIRSTVISIBLELINE, static_cast<Scintilla::uptr_t>(MapPlace::shownRow(m_area, std::clamp<std::int64_t>(row, 0, m_place.lastFirst))));
}

void DocumentMap::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton || m_area == nullptr || !m_problem.isEmpty())
        return;
    m_preview->leave();
    const double y = event->position().y();
    if (!box().contains(QPointF(1, y))) {
        // The place comes in the middle.
        scrollTo(std::min(m_place.rowAt(y * devicePixelRatioF()), m_place.rows - 1) - m_place.rowsInView / 2);
        draw();
    }
    m_isDragged = true;
    m_dragStart = y;
    m_dragFirst = m_place.firstRow;
}

void DocumentMap::mouseMoveEvent(QMouseEvent *event)
{
    if (m_area == nullptr || !m_problem.isEmpty())
        return;
    if (!m_isDragged) {
        point(event->position());
        return;
    }
    scrollTo(m_place.dragged(m_dragFirst, (event->position().y() - m_dragStart) * devicePixelRatioF(), m_picture.height()));
}

void DocumentMap::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
        m_isDragged = false;
}

void DocumentMap::leaveEvent(QEvent *event)
{
    QWidget::leaveEvent(event);
    m_preview->leave();
}

void DocumentMap::point(const QPointF &place)
{
    const std::int64_t row = m_place.rowAt(place.y() * devicePixelRatioF());
    if (!m_tabs->settings().hasMapPreviews || row < 0 || row >= m_place.rows) {
        m_preview->leave();
        return;
    }
    m_preview->point(m_area, m_area->send(SCI_DOCLINEFROMVISIBLE, static_cast<Scintilla::uptr_t>(MapPlace::shownRow(m_area, row))), mapToGlobal(place.toPoint()).y());
}

// As in the text itself: the settings of the wheel, sideways, and with Ctrl the zoom.
void DocumentMap::wheelEvent(QWheelEvent *event)
{
    m_preview->leave();
    if (m_area != nullptr)
        QApplication::sendEvent(m_area->viewport(), event);
    event->accept();
}

void DocumentMap::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape) {
        emit left();
        return;
    }
    const std::map<int, std::int64_t> steps{{Qt::Key_Up, -1}, {Qt::Key_Down, 1}, {Qt::Key_PageUp, -m_place.rowsInView}, {Qt::Key_PageDown, m_place.rowsInView}};
    const auto step = steps.find(event->key());
    if (step == steps.end() || m_area == nullptr) {
        QWidget::keyPressEvent(event);
        return;
    }
    m_preview->leave();
    scrollTo(MapPlace::textRow(m_area, m_area->send(SCI_GETFIRSTVISIBLELINE)) + step->second);
}

} // namespace chrono_text
