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

#include "settings_pages/color_button.h"

#include "chrono/look/exact_font.h"
#include "chrono_library.h"
#include "chrono/look/program_scale.h"
#include "chrono/look/scaled_sizes.h"
#include "chrono/look/window_colours.h"

#include <QFontDatabase>
#include <QStyleOptionButton>
#include <QStylePainter>

#include <utility>

// --- Version ------------------------------------------------------------
// color_button.cpp 1.2.161

// --- Version history ----------------------------------------------------
// v1.2.161: No color of the interface in the code: from src/ui-themes and the base colours
// v1.0.133: Uses the Chrono C++ library
// v0.2.108: The code of the color in Noto Sans Mono
// v0.2.105: The circle is 20 pixels
// v0.2.101: Initial release

namespace chrono_text {

namespace {

constexpr int circleSize = 20;  // pixels at 100%
constexpr int beforeCircle = 8;
constexpr int buttonWidth = 110;

} // namespace

ColorButton::ColorButton(QWidget *parent)
    : QPushButton(parent)
{
    setAutoDefault(false);
    setScaledFixedWidth(this, buttonWidth);
    whenScaled(this, [this] { update(); });
}

void ColorButton::show(const std::optional<QColor> &color)
{
    m_color = color;
    setText(color ? color->name().toUpper() : QString());
    update();
}

void ColorButton::paintEvent(QPaintEvent *)
{
    QStylePainter painter(this);
    QStyleOptionButton option;
    initStyleOption(&option);
    const QString code = std::exchange(option.text, QString());
    painter.drawControl(QStyle::CE_PushButton, option);
    if (!m_color)
        return;
    const int size = scaledSize(circleSize);
    const int between = scaledSize(beforeCircle);
    // Only the letters: the size of the button follows the font of the program.
    QFont font = this->font();
    font.setFamilies({QStringLiteral("Noto Sans Mono"), QFontDatabase::systemFont(QFontDatabase::FixedFont).family()});
    painter.setFont(exactFont(font, exactPixelSize(this->font())));
    const int letters = painter.fontMetrics().horizontalAdvance(code);
    const int left = (width() - letters - between - size) / 2;
    painter.drawItemText(QRect(left, 0, letters, height()), Qt::AlignLeft | Qt::AlignVCenter | Qt::TextSingleLine, option.palette, isEnabled(), code, QPalette::ButtonText);
    painter.setRenderHint(QPainter::Antialiasing);
    constexpr double half = 0.5;  // the edge lies inside the circle
    painter.setPen(QPen(coloursOf(this).colour(ColourRole::GroupBorder), 1));
    painter.setBrush(*m_color);
    painter.drawEllipse(QRectF(left + letters + between, (height() - size) / 2, size, size).adjusted(half, half, -half, -half));
}

} // namespace chrono_text
