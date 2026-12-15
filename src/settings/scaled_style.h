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

#include <QColor>
#include <QProxyStyle>

#include <functional>
#include <optional>

// --- Version ------------------------------------------------------------
// scaled_style.h 0.1.56

// --- Version history ----------------------------------------------------
// v0.1.56: A menu can scroll instead of breaking into columns
// v0.0.37: setStyleHintAnswer and setTabColour
// v0.0.6: Copied from Chrono IP Scanner 1.5.160

class QMenu;
class QStyleOptionSlider;

namespace chrono_text {

// UI scaling scales everything, not only the words: the circles and boxes, the padding of
// buttons and dropdowns, the slider, the scroll bars, the spacing and the
// margins are all as large as the scale in use says. A layer over the style
// the program draws with, so whatever fits at 100% fits at every scale. It
// asks the scale in use each time, so a change takes effect at once.
class ScaledStyle : public QProxyStyle
{
    Q_OBJECT

public:
    explicit ScaledStyle(QStyle* underneath);

    // A dropdown's list opens below it, not over it around the chosen item (the owner, 2 December 2026).
    int styleHint(StyleHint hint, const QStyleOption* option = nullptr, const QWidget* widget = nullptr,
                  QStyleHintReturn* returnData = nullptr) const override;
    int pixelMetric(PixelMetric metric, const QStyleOption* option = nullptr,
                    const QWidget* widget = nullptr) const override;
    int layoutSpacing(QSizePolicy::ControlType first, QSizePolicy::ControlType second,
                      Qt::Orientation orientation, const QStyleOption* option = nullptr,
                      const QWidget* widget = nullptr) const override;
    QSize sizeFromContents(ContentsType type, const QStyleOption* option, const QSize& contents,
                           const QWidget* widget) const override;
    QRect subControlRect(ComplexControl control, const QStyleOptionComplex* option, SubControl part,
                         const QWidget* widget = nullptr) const override;
    QRect subElementRect(SubElement element, const QStyleOption* option,
                         const QWidget* widget = nullptr) const override;
    SubControl hitTestComplexControl(ComplexControl control, const QStyleOptionComplex* option,
                                     const QPoint& position, const QWidget* widget = nullptr) const override;
    void drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter,
                       const QWidget* widget = nullptr) const override;
    void drawControl(ControlElement element, const QStyleOption* option, QPainter* painter,
                     const QWidget* widget = nullptr) const override;
    void drawComplexControl(ComplexControl control, const QStyleOptionComplex* option, QPainter* painter,
                            const QWidget* widget = nullptr) const override;
    void drawItemText(QPainter* painter, const QRect& rect, int alignment, const QPalette& palette, bool enabled,
                      const QString& text, QPalette::ColorRole textRole = QPalette::NoRole) const override;
    QIcon standardIcon(StandardPixmap icon, const QStyleOption* option = nullptr,
                       const QWidget* widget = nullptr) const override;

private:
    void drawStyledControl(ControlElement element, const QStyleOption* option, QPainter* painter,
                           const QWidget* widget) const;
    // A slider grows until its handle fits inside it.
    QSize roomForTheHandle(const QStyleOptionSlider& slider, QSize size, const QWidget* widget) const;
    // A part of a scroll bar of section 2.6, at its real size: no arrows, the handle along the whole bar.
    QRect scrollBarPart(const QStyleOptionSlider& bar, SubControl part, const QWidget* widget) const;
    // Where the style puts a part of a complex control, asked at 100% and scaled.
    QRect styledPart(ComplexControl control, const QStyleOptionComplex* option, SubControl part,
                     const QWidget* widget) const;
    QSize scaledSizeFromContents(ContentsType type, const QStyleOption* option, const QSize& contents,
                                 const QWidget* widget) const;
};

// A program that decides some hints itself answers them here, before the style does: nothing when it leaves the hint to
// the style. An empty function takes the answers away.
using StyleHintAnswer = std::function<std::optional<int>(QStyle::StyleHint hint, const QWidget* widget)>;
void setStyleHintAnswer(StyleHintAnswer answer);

// A menu higher than the screen scrolls; without this it breaks into columns.
void letScroll(QMenu* menu);

// The background of a tab of this bar, chosen or not; an invalid colour leaves the style's own. The outline stays.
using TabColour = std::function<QColor(bool isChosen)>;
void setTabColour(const QWidget* tabBar, TabColour colour);

// While the style is asked at 100%, to be scaled as a whole afterwards.
bool isMeasuringAtFullSize();
// How much larger than it says a control is drawn at this moment; 1 when it is drawn as it is.
double drawnScale();

} // namespace chrono_text
