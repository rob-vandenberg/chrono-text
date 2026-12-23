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

#include "search/result_line.h"

#include "chrono/look/window_colours.h"
#include "chrono_library.h"

#include <QEvent>

// --- Version ------------------------------------------------------------
// result_line.cpp 1.2.156

// --- Version history ----------------------------------------------------
// v1.2.156: A message can wrap, in a window with fields
// v1.1.153: Light or dark from the colour table of the library
// v1.0.133: Uses the Chrono C++ library
// v0.1.45: Initial release

namespace chrono_text {

namespace {

QColor colourOf(ResultLine::Kind kind)
{
    // Each can be read on the window of its own theme.
    const bool isDark = coloursOf(nullptr).isDark();
    switch (kind) {
    case ResultLine::Kind::Wrapped:
        return isDark ? QColor(0x6f, 0xcf, 0x7f) : QColor(0x1a, 0x6b, 0x2a);
    case ResultLine::Kind::Problem:
        return isDark ? QColor(0xff, 0x8a, 0x80) : QColor(0xb7, 0x1c, 0x1c);
    case ResultLine::Kind::Information:
        break;
    }
    return isDark ? QColor(0x7a, 0xb8, 0xff) : QColor(0x0b, 0x50, 0xa8);
}

} // namespace

ResultLine::ResultLine(QWidget *parent)
    : CWrappedLabel(parent)
{
    setWordWrap(false);
    setTextFormat(Qt::PlainText);  // the message can hold any text the user searches
    showColour();
}

void ResultLine::show(Kind kind, const QString &message, const QString &reason)
{
    m_kind = kind;
    m_message = message;
    m_message.replace(QStringLiteral("\r\n"), QStringLiteral(" "));
    for (const QChar sign : {u'\r', u'\n', u'\t', u'\0'})
        m_message.replace(sign, u' ');
    m_reason = reason;
    showColour();
    fit();
}

void ResultLine::clearMessage()
{
    show(Kind::Information, QString());
}

void ResultLine::setWrapping()
{
    setWordWrap(true);
    fit();
}

QSize ResultLine::minimumSizeHint() const
{
    if (wordWrap())
        return {CWrappedLabel::minimumSizeHint().width(), fontMetrics().height()};
    // As high with a message as without, and as narrow as the window.
    return {0, fontMetrics().height()};
}

void ResultLine::resizeEvent(QResizeEvent *event)
{
    CWrappedLabel::resizeEvent(event);
    fit();
}

void ResultLine::changeEvent(QEvent *event)
{
    CWrappedLabel::changeEvent(event);
    if (event->type() == QEvent::FontChange)
        fit();
    if ((event->type() == QEvent::PaletteChange || event->type() == QEvent::StyleChange) && !m_isColouring)
        showColour();
}

void ResultLine::fit()
{
    const QString shown = wordWrap() ? m_message : fontMetrics().elidedText(m_message, Qt::ElideRight, width());
    setText(shown);
    // Plain text in the tooltip too, whatever the user searches.
    const QString tip = !m_reason.isEmpty() ? m_reason : shown != m_message ? m_message : QString();
    setToolTip(tip.isEmpty() ? tip : QStringLiteral("<span>%1</span>").arg(tip.toHtmlEscaped().replace(u'\n', QStringLiteral("<br>"))));
}

void ResultLine::showColour()
{
    m_isColouring = true;
    QPalette colours = palette();
    colours.setColor(QPalette::WindowText, colourOf(m_kind));
    setPalette(colours);
    m_isColouring = false;
}

} // namespace chrono_text
