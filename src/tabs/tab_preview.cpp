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

#include "tabs/tab_preview.h"

#include "documents/document.h"
#include "documents/document_tabs.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "files_on_disk/shown_path.h"

#include <ScintillaEditBase.h>

#include <QLabel>
#include <QPixmap>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>

// --- Version ------------------------------------------------------------
// tab_preview.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Paths are shown as Windows writes them
// v1.0.133: Uses the Chrono C++ library
// v0.2.83: Two areas of tabs
// v0.2.82: Initial release

namespace chrono_text {

namespace {

constexpr int moment = 500;  // milliseconds
constexpr int widest = 360;  // pixels at 100%
constexpr int highest = 260;
constexpr int margin = 4;

} // namespace

TabPreview::TabPreview(DocumentTabs *tabs, QWidget *window)
    : QFrame(window)
    , m_tabs(tabs)
    , m_picture(new QLabel(this))
    , m_path(new QLabel(this))
    , m_moment(new QTimer(this))
{
    hide();
    setFrameShape(QFrame::Box);
    setAutoFillBackground(true);
    setAttribute(Qt::WA_TransparentForMouseEvents);
    m_path->setTextFormat(Qt::PlainText);
    auto *column = new QVBoxLayout(this);
    column->addWidget(m_picture);
    column->addWidget(m_path);
    m_moment->setSingleShot(true);
    m_moment->setInterval(moment);
    connect(m_moment, &QTimer::timeout, this, &TabPreview::showPicture);
    connect(m_tabs, &DocumentTabs::pointedAt, this, [this](Document *document, ScintillaEditBase *textArea, const QRect &place) { point(document, place, textArea); });
    connect(m_tabs, &DocumentTabs::otherChanged, this, &TabPreview::leave);
    connect(m_tabs, &DocumentTabs::currentChanged, this, [this] { point(nullptr, {}); });
    connect(m_tabs, &DocumentTabs::arrangementChanged, this, [this] { point(nullptr, {}); });
}

void TabPreview::point(Document *document, const QRect &place, ScintillaEditBase *textArea)
{
    hide();
    m_document = document;
    m_textArea = textArea;
    m_place = place;
    if (document != nullptr && m_tabs->settings().hasPreviews)
        m_moment->start();
    else
        m_moment->stop();
}

void TabPreview::showPicture()
{
    if (m_document.isNull() || m_textArea.isNull() || !window()->isActiveWindow())
        return;
    // As it looks when the tab comes in front: the text area of a hidden tab can still have another size.
    m_textArea->resize(m_textArea->parentWidget()->contentsRect().size());
    const QPixmap whole = m_textArea->grab();
    const QSize room = QSize(scaledSize(widest), scaledSize(highest)) * whole.devicePixelRatio();
    QPixmap small = whole.scaled(room.boundedTo(whole.size()), Qt::KeepAspectRatio, Qt::SmoothTransformation);
    small.setDevicePixelRatio(whole.devicePixelRatio());
    const int width = qRound(small.deviceIndependentSize().width());
    m_picture->setPixmap(small);
    m_path->setFixedWidth(width);
    m_path->setText(m_path->fontMetrics().elidedText(m_document->isNew() ? m_document->displayName() : shownPath(m_document->path()), Qt::ElideMiddle, width));
    const int space = scaledSize(margin);
    layout()->setContentsMargins(space, space, space, space);
    layout()->setSpacing(space);
    adjustSize();
    // Below the tab; beside it where the tabs stand in a column.
    const QWidget *in = parentWidget();
    const QRect tab(in->mapFromGlobal(m_place.topLeft()), m_place.size());
    const QPoint place = m_tabs->settings().isVertical ? tab.topRight() + QPoint(space, 0) : tab.bottomLeft() + QPoint(0, space);
    move(std::clamp(place.x(), 0, std::max(0, in->width() - this->width())), std::clamp(place.y(), 0, std::max(0, in->height() - height())));
    show();
    raise();
}

} // namespace chrono_text
