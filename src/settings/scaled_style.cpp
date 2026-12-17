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


#include "settings/scaled_style.h"
#include "indented_menu_style.h"
#include "toolbar_icon.h"

#include "settings/exact_font.h"
#include "settings/program_scale.h"
#include "settings/theme_painter.h"
#include "settings/underlined_letters.h"
#include "shared/sections_window/pages/c_key_question.h"

#include <QCoreApplication>
#include <QEvent>
#include <QMenu>
#include <QApplication>
#include <QHash>
#include <QKeySequence>
#include <QPainter>
#include <QStyleHints>
#include <QStyleOption>
#include <QToolBar>
#include <QToolButton>
#include <QTransform>
#include <QWidget>

// --- Version ------------------------------------------------------------
// scaled_style.cpp 0.2.120

// --- Version history ----------------------------------------------------
// v0.2.120: A menu names a key of the number pad as everywhere else
// v0.2.112: The underlined letters show only while Alt is held
// v0.1.56: A menu can scroll instead of breaking into columns
// v0.1.45: The frame of a group box stays whole at every scale
// v0.0.37: setStyleHintAnswer and setTabColour
// v0.0.9: CHANGED FROM THE SHARED COPY: the room around a menu bar item and a menu row is measured at 100% and
//         scaled once, like every other control (CT_MenuBarItem and CT_MenuItem left isMeasuredDirectly); a menu
//         row's icon column and shortcut column, which Qt measures at the real size, are reduced to 100% while the
//         room is measured (AsAtFullSize), and so are its words, because Fusion takes a row's height from its
//         font's line height (scaledSizeFromContents). Before, Fusion's fixed room stayed the same at every scale
// v0.0.6: Copied from Chrono IP Scanner 1.5.160

namespace chrono_text {

namespace {

// True while the style is asked at 100% - its sizes, where it puts the parts
// of a control, or how it draws one - to be scaled as a whole afterwards.
thread_local bool measuringAtFullSize = false;

// While a control is drawn scaled: the scale of the painter, and the
// font the words are really drawn in, which the control measured itself with.
thread_local double scaledFactor = 1.0;
thread_local QFont* scaledWords = nullptr;
thread_local QTransform scaledMapping;

// The least height Qt gives the line of words in a dropdown or a field.
constexpr int leastLineHeight = 14;
constexpr const char* scrollsProperty = "scrollsWhenTooHigh";

// How many parts of a tab are rounded: its ends, its icon and its button.
constexpr int roundedParts = 3;
// A horizontal slider, as in Chrono Thumbnails (changelist DI): 19 pixels high at 100%, from the top of its longest tick
// mark to the bottom of its handle, so the gaps around it are measured from what is drawn; its handle 13 pixels high
// at its bottom.
constexpr int sliderHeight = 19;
constexpr int sliderHandleHeight = 13;

double scaleFactor()
{
    return programScale() / 100.0;
}

QRect scaledRect(const QRect& rect, double factor)
{
    return QRectF(rect.x() * factor, rect.y() * factor, rect.width() * factor, rect.height() * factor)
        .toAlignedRect();
}

QRect atFullSizeRect(const QRect& rect, double factor)
{
    return QRectF(rect.x() / factor, rect.y() / factor, rect.width() / factor, rect.height() / factor)
        .toAlignedRect();
}

QFont atFullSizeFont(const QFont& font, double factor)
{
    return exactFont(font, exactPixelSize(font) / factor);
}

// The style is asked as though the program stood at 100%: the option it
// is given is made the size it would have at 100% - its rectangle, its
// words and its icons - and every size the style looks up is its own,
// unscaled. Everything is put back as it was when this ends. The option is
// the caller's own, made for this one call.
class AsAtFullSize
{
public:
    AsAtFullSize(const QStyleOption* option, double factor, const QWidget* widget)
        : m_option(const_cast<QStyleOption*>(option))
    {
        measuringAtFullSize = true;
        if (m_option == nullptr) {
            return;
        }
        m_rect = m_option->rect;
        m_metrics = m_option->fontMetrics;
        m_option->rect = atFullSizeRect(m_rect, factor);
        m_option->fontMetrics = QFontMetrics(
            atFullSizeFont(widget != nullptr ? widget->font() : QApplication::font(), factor));
        if (auto* button = qstyleoption_cast<QStyleOptionButton*>(m_option)) {
            m_icon = &button->iconSize;
        } else if (auto* box = qstyleoption_cast<QStyleOptionComboBox*>(m_option)) {
            m_icon = &box->iconSize;
        } else if (auto* tool = qstyleoption_cast<QStyleOptionToolButton*>(m_option)) {
            m_icon = &tool->iconSize;
        } else if (auto* frame = qstyleoption_cast<QStyleOptionTabWidgetFrame*>(m_option)) {
            // The sizes of the tab bar and the corner widgets the tab widget passes in are already scaled: asked at
            // 100% they are made 100% too, or the tab bar's place came back scaled a second time.
            m_frame = frame;
            m_tabBarWas = frame->tabBarSize;
            m_leftCornerWas = frame->leftCornerWidgetSize;
            m_rightCornerWas = frame->rightCornerWidgetSize;
            frame->tabBarSize = (QSizeF(m_tabBarWas) / factor).toSize();
            frame->leftCornerWidgetSize = (QSizeF(m_leftCornerWas) / factor).toSize();
            frame->rightCornerWidgetSize = (QSizeF(m_rightCornerWas) / factor).toSize();
        } else if (auto* item = qstyleoption_cast<QStyleOptionMenuItem*>(m_option)) {
            // The icon column and the shortcut column of a menu row come measured at the real size: at 100% too
            // while the room around the row is measured, or they came back scaled a second time.
            m_menuItem = item;
            m_iconColumnWas = item->maxIconWidth;
            m_shortcutColumnWas = item->reservedShortcutWidth;
            item->maxIconWidth = qRound(m_iconColumnWas / factor);
            item->reservedShortcutWidth = qRound(m_shortcutColumnWas / factor);
        } else if (auto* tab = qstyleoption_cast<QStyleOptionTab*>(m_option)) {
            m_icon = &tab->iconSize;
            m_tab = tab;
            m_leftButtonWas = tab->leftButtonSize;
            m_rightButtonWas = tab->rightButtonSize;
            tab->leftButtonSize = (QSizeF(m_leftButtonWas) / factor).toSize();
            tab->rightButtonSize = (QSizeF(m_rightButtonWas) / factor).toSize();
        }
        if (m_icon != nullptr) {
            m_iconWas = *m_icon;
            *m_icon = (QSizeF(m_iconWas) / factor).toSize();
        }
    }

    ~AsAtFullSize()
    {
        measuringAtFullSize = false;
        if (m_option == nullptr) {
            return;
        }
        m_option->rect = m_rect;
        m_option->fontMetrics = m_metrics;
        if (m_icon != nullptr) {
            *m_icon = m_iconWas;
        }
        if (m_menuItem != nullptr) {
            m_menuItem->maxIconWidth = m_iconColumnWas;
            m_menuItem->reservedShortcutWidth = m_shortcutColumnWas;
        }
        if (m_tab != nullptr) {
            m_tab->leftButtonSize = m_leftButtonWas;
            m_tab->rightButtonSize = m_rightButtonWas;
        }
        if (m_frame != nullptr) {
            m_frame->tabBarSize = m_tabBarWas;
            m_frame->leftCornerWidgetSize = m_leftCornerWas;
            m_frame->rightCornerWidgetSize = m_rightCornerWas;
        }
    }

    AsAtFullSize(const AsAtFullSize&) = delete;
    AsAtFullSize& operator=(const AsAtFullSize&) = delete;

    // The rectangle as it really is, and as the style is told it is at 100%.
    QRect real() const { return m_rect; }
    QRect atFullSize() const { return m_option != nullptr ? m_option->rect : QRect(); }

private:
    QStyleOption* m_option;
    QRect m_rect;
    QFontMetrics m_metrics{QFont()};
    QSize* m_icon = nullptr;
    QSize m_iconWas;
    QStyleOptionTab* m_tab = nullptr;
    QStyleOptionMenuItem* m_menuItem = nullptr;
    int m_iconColumnWas = 0;
    int m_shortcutColumnWas = 0;
    QSize m_leftButtonWas;
    QSize m_rightButtonWas;
    QStyleOptionTabWidgetFrame* m_frame = nullptr;
    QSize m_tabBarWas;
    QSize m_leftCornerWas;
    QSize m_rightCornerWas;
};

// The style draws the control at its 100% size
// into a painter enlarged or reduced by the scale, so every line, arrow,
// circle and gap of it is as large as the program draws itself, and keeps
// its shape. The words in it are drawn at their 100% size into that painter,
// so they come out at the size of the words around them.
class DrawnScaled
{
public:
    DrawnScaled(const QStyleOption* option, QPainter* painter, double factor, const QWidget* widget)
        : m_atFullSize(option, factor, widget)
        , m_painter(painter)
    {
        if (m_painter == nullptr) {
            return;
        }
        m_words = m_painter->font();
        m_wordsWere = scaledWords;
        m_factorWas = scaledFactor;
        m_mappingWas = scaledMapping;

        // The 100% rectangle is laid onto the real one, across and down
        // each by its own measure: by the bare percentage, the rounding of
        // the 100% rectangle drew a control a pixel or more larger than its
        // place, and its right and bottom edge were cut off. The middle of
        // its first and last pixel lands on the middle of the real first and
        // last pixel, so a frame line on its edge is drawn on a whole pixel
        // inside the control: stretched edge to edge, it fell between two
        // pixels at a screen ratio of 1, blended or cut off.
        QTransform mapping = QTransform::fromScale(factor, factor);
        const QRect real = m_atFullSize.real();
        const QRect atFullSize = m_atFullSize.atFullSize();
        if (atFullSize.width() > 1 && atFullSize.height() > 1 && real.width() > 1 && real.height() > 1) {
            const double across = (real.width() - 1.0) / (atFullSize.width() - 1.0);
            const double down = (real.height() - 1.0) / (atFullSize.height() - 1.0);
            mapping = QTransform(across, 0, 0, down, real.x() + 0.5 - (atFullSize.x() + 0.5) * across,
                                 real.y() + 0.5 - (atFullSize.y() + 0.5) * down);
        }
        scaledWords = &m_words;
        scaledFactor = factor;
        scaledMapping = mapping;
        m_painter->save();
        m_painter->setTransform(mapping, true);
        m_painter->setRenderHint(QPainter::SmoothPixmapTransform);
        m_painter->setFont(atFullSizeFont(m_words, factor));
    }

    ~DrawnScaled()
    {
        if (m_painter == nullptr) {
            return;
        }
        m_painter->restore();
        scaledWords = m_wordsWere;
        scaledFactor = m_factorWas;
        scaledMapping = m_mappingWas;
    }

    DrawnScaled(const DrawnScaled&) = delete;
    DrawnScaled& operator=(const DrawnScaled&) = delete;

private:
    AsAtFullSize m_atFullSize;
    QPainter* m_painter;
    QFont m_words;
    QFont* m_wordsWere = nullptr;
    double m_factorWas = 1.0;
    QTransform m_mappingWas;
};

// Rows of lists and menus are the exception: Qt works out and draws them
// from the words and the sizes of this style, which are already as large as
// the program draws them, and they carry a font of their own that would
// be reduced a second time.
bool isDrawnDirectly(QStyle::PrimitiveElement element)
{
    switch (element) {
    // Tick boxes and round buttons are drawn at their scaled size
    // directly: drawn at 100% into a reduced painter their one-pixel
    // outlines became half a pixel and faded out.
    case QStyle::PE_IndicatorCheckBox:
    case QStyle::PE_IndicatorRadioButton:
    case QStyle::PE_IndicatorItemViewItemCheck:
    case QStyle::PE_FrameFocusRect:
    // The frames of lists and text boxes too: drawn at 100% into an enlarged painter, their right and bottom lines
    // fell outside the box at most scales and were cut off (the owner's screenshot of 1.0.58).
    case QStyle::PE_Frame:
    // The tab pane's frame likewise: its one-pixel pen, reduced or enlarged with the painter, was drawn lighter
    // below 100% and two pixels wide above it, at a screen ratio of 1 (the owner's screenshots on Windows).
    case QStyle::PE_FrameTabWidget:
    case QStyle::PE_PanelLineEdit:
    case QStyle::PE_FrameLineEdit:
    case QStyle::PE_PanelItemViewItem:
    case QStyle::PE_PanelItemViewRow:
    case QStyle::PE_PanelMenu:
    case QStyle::PE_FrameMenu:
    case QStyle::PE_PanelMenuBar:
        return true;
    default:
        return false;
    }
}

bool isDrawnDirectly(QStyle::ControlElement element)
{
    switch (element) {
    case QStyle::CE_ShapedFrame:
    case QStyle::CE_CheckBox:
    case QStyle::CE_CheckBoxLabel:
    case QStyle::CE_RadioButton:
    case QStyle::CE_RadioButtonLabel:
    case QStyle::CE_ItemViewItem:
    case QStyle::CE_MenuItem:
    case QStyle::CE_MenuBarItem:
    case QStyle::CE_MenuBarEmptyArea:
    case QStyle::CE_MenuEmptyArea:
    case QStyle::CE_MenuScroller:
    case QStyle::CE_MenuTearoff:
        return true;
    default:
        return false;
    }
}

bool isMeasuredDirectly(QStyle::ContentsType type)
{
    switch (type) {
    case QStyle::CT_ItemViewItem:
    case QStyle::CT_Menu:
    case QStyle::CT_MenuBar:
        return true;
    default:
        return false;
    }
}

bool isPlacedDirectly(QStyle::SubElement element)
{
    switch (element) {
    // Where a frame's contents go: asked at 100% and enlarged, the rounding gave a frame of -1 pixel on the right
    // and below at scales like 105% and 150%, so every list and page stood a pixel outside its parent and its
    // last column and row were cut off (the owner's screenshot of 1.0.58).
    case QStyle::SE_ShapedFrameContents:
    case QStyle::SE_FrameContents:
    // The tab pane and its page likewise: rounded outward, the pane stood a pixel past the tab widget on the right at
    // scales like 85%, and its right line was cut off.
    case QStyle::SE_TabWidgetTabPane:
    case QStyle::SE_TabWidgetTabContents:
    case QStyle::SE_ItemViewItemCheckIndicator:
    case QStyle::SE_ItemViewItemDecoration:
    case QStyle::SE_ItemViewItemText:
    case QStyle::SE_ItemViewItemFocusRect:
        return true;
    default:
        return false;
    }
}

} // namespace


namespace {

// A menu names the key of an item as every other place does: Qt names one of the number pad "Ctrl+Num++".
const QStyleOption* withKeyName(const QStyleOption* option, QStyleOptionMenuItem* named)
{
    const auto* item = qstyleoption_cast<const QStyleOptionMenuItem*>(option);
    const qsizetype tab = item == nullptr ? -1 : item->text.indexOf(QLatin1Char('\t'));
    if (tab < 0 || !item->text.mid(tab + 1).contains(QLatin1String("Num"))) {
        return option;
    }
    const QKeySequence key(item->text.mid(tab + 1), QKeySequence::NativeText);
    if (key.isEmpty()) {
        return option;
    }
    *named = *item;
    named->text = item->text.left(tab + 1) + CKeyQuestion::text(key);
    return named;
}

// A button of a toolbar's own, not the one that shows what does not fit.
bool isToolbarButton(const QWidget* widget)
{
    return qobject_cast<const QToolButton*>(widget) != nullptr
           && qobject_cast<const QToolBar*>(widget->parentWidget()) != nullptr
           && widget->objectName() != QLatin1String("qt_toolbar_ext_button");
}

// A tool button with its word beside its icon (Scan) has both together in its middle, not on its left (the owner's
// mockup, 30 November 2026). The style draws them from the left edge of the place it is given, so that edge moves
// right by half the room left over, measured with the real icon, gap and font: the right edge stays, so the word
// keeps all the room it had and is never shortened.
void centreBesideIcon(QStyleOptionToolButton& tool)
{
    if (tool.toolButtonStyle != Qt::ToolButtonTextBesideIcon || tool.icon.isNull() || tool.text.isEmpty()) {
        return;
    }
    constexpr int iconGap = 4; // Qt's own gap between the icon and the word, in real pixels at every scale
    const int content = tool.iconSize.width() + iconGap + tool.fontMetrics.horizontalAdvance(tool.text);
    if (content < tool.rect.width()) {
        tool.rect.setLeft(tool.rect.left() + (tool.rect.width() - content) / 2);
    }
}

} // namespace

bool isMeasuringAtFullSize()
{
    return measuringAtFullSize;
}

double drawnScale()
{
    return scaledWords == nullptr ? 1.0 : scaledFactor;
}

ScaledStyle::ScaledStyle(QStyle* underneath)
    : QProxyStyle(underneath)
{
}

int ScaledStyle::pixelMetric(PixelMetric metric, const QStyleOption* option, const QWidget* widget) const
{
    // Every metric of a style is a size in pixels, and every one of them is
    // drawn larger or smaller with the program.
    // It is asked unscaled, because the style works out some from others, which would be scaled twice.
    if (measuringAtFullSize) {
        return QProxyStyle::pixelMetric(metric, option, widget);
    }
    measuringAtFullSize = true;
    const int atFullSize = QProxyStyle::pixelMetric(metric, option, widget);
    measuringAtFullSize = false;
    return scaledSize(atFullSize);
}

int ScaledStyle::layoutSpacing(QSizePolicy::ControlType first, QSizePolicy::ControlType second,
                               Qt::Orientation orientation, const QStyleOption* option,
                               const QWidget* widget) const
{
    return scaledSize(QProxyStyle::layoutSpacing(first, second, orientation, option, widget));
}

QSize ScaledStyle::sizeFromContents(ContentsType type, const QStyleOption* option, const QSize& contents,
                                    const QWidget* widget) const
{
    QStyleOptionMenuItem named;
    if (type == CT_MenuItem) {
        option = withKeyName(option, &named);
    }
    const QSize size = scaledSizeFromContents(type, option, contents, widget);
    if (const auto* slider = qstyleoption_cast<const QStyleOptionSlider*>(option); type == CT_Slider && slider != nullptr) {
        return roomForTheHandle(*slider, size, widget);
    }
    const auto* button = qstyleoption_cast<const QStyleOptionToolButton*>(option);
    if (type != CT_ToolButton || button == nullptr || !isToolbarButton(widget)) {
        return size;
    }
    // At least a square; the arrow of a button with a menu of its own comes on top of it.
    const bool hasArrow = (button->features & QStyleOptionToolButton::MenuButtonPopup) != 0;
    const int arrow = hasArrow ? pixelMetric(PM_MenuButtonIndicator, option, widget) : 0;
    return {qMax(size.width(), size.height() + arrow), size.height()};
}

QSize ScaledStyle::roomForTheHandle(const QStyleOptionSlider& slider, QSize size, const QWidget* widget) const
{
    // A horizontal slider has its own height, scaled once (as in Chrono Thumbnails, changelist DI).
    if (slider.orientation == Qt::Horizontal) {
        return {size.width(), scaledSize(sliderHeight)};
    }
    // A slider at least as thick as its handle reaches: with tick marks Qt asks for less room than the style puts the
    // handle in, which cut off the handle's last row of pixels (the owner, changelist CR, as in Chrono Thumbnails
    // 3.1.152). The handle stays where the style puts it, on the groove; a few turns are enough to settle.
    constexpr int mostSteps = 4;
    const bool horizontal = slider.orientation == Qt::Horizontal;
    QStyleOptionSlider placed(slider);
    for (int step = 0; step < mostSteps; ++step) {
        placed.rect = QRect(QPoint(0, 0), size);
        const QRect handle = subControlRect(CC_Slider, &placed, SC_SliderHandle, widget);
        const int reach = horizontal ? handle.bottom() + 1 : handle.right() + 1;
        const int have = horizontal ? size.height() : size.width();
        if (reach <= have) {
            break;
        }
        size = horizontal ? QSize(size.width(), reach) : QSize(reach, size.height());
    }
    return size;
}

QSize ScaledStyle::scaledSizeFromContents(ContentsType type, const QStyleOption* option, const QSize& contents,
                                          const QWidget* widget) const
{
    // A control is its words - already as large as the program draws them
    // - plus the room the style puts around them, part of it fixed in the
    // style itself. That room is measured at 100% and scaled as a whole, in
    // both directions.
    if (programScale() == 100 || measuringAtFullSize || isMeasuredDirectly(type)) {
        return QProxyStyle::sizeFromContents(type, option, contents, widget);
    }

    // Qt holds the line of words in a dropdown or a field at least 14
    // pixels high, a height made for 100%, so that least height is scaled
    // with the words. A number box is a field inside, and its field has
    // already been measured this way.
    QSize inside = contents;
    if (widget != nullptr && (type == CT_ComboBox || type == CT_LineEdit)) {
        const int words = widget->fontMetrics().height();
        if (words < leastLineHeight) {
            inside.rheight() -= leastLineHeight - qMax(words, scaledSize(leastLineHeight));
        }
    }

    // A menu row's height is the line height of its font, not its words: its words are asked at 100% as well.
    const QSize given = type == CT_MenuItem ? (QSizeF(inside) / scaleFactor()).toSize() : inside;
    QSize atFullSize;
    {
        const AsAtFullSize asked(option, scaleFactor(), widget);
        atFullSize = QProxyStyle::sizeFromContents(type, option, given, widget);
    }
    if (!atFullSize.isValid()) {
        return atFullSize;
    }

    // A side the style makes smaller than its contents is the style's own
    // business and is left as it says.
    QSize around = atFullSize - given;
    if (type == CT_TabBarTab) {
        // Its text, icon and buttons are placed one after the other at 100%, each rounded there.
        around.rwidth() += scaledSize(roundedParts);
    }
    return QSize(around.width() > 0 ? inside.width() + scaledSize(around.width()) : atFullSize.width(),
                 around.height() > 0 ? inside.height() + scaledSize(around.height()) : atFullSize.height());
}

QRect ScaledStyle::subControlRect(ComplexControl control, const QStyleOptionComplex* option, SubControl part,
                                  const QWidget* widget) const
{
    // A scroll bar of section 2.6: no arrows, the groove over the whole bar, the handle running its whole length.
    if (const auto* bar = qstyleoption_cast<const QStyleOptionSlider*>(option); control == CC_ScrollBar && bar != nullptr) {
        return scrollBarPart(*bar, part, widget);
    }
    const QRect place = styledPart(control, option, part, widget);
    // The handle of a horizontal slider at the slider's bottom, the tick marks above it (as in Chrono Thumbnails,
    // changelist DI).
    const auto* slider = qstyleoption_cast<const QStyleOptionSlider*>(option);
    if (control == CC_Slider && part == SC_SliderHandle && slider != nullptr && slider->orientation == Qt::Horizontal) {
        const int bottom = slider->rect.top() + scaledSize(sliderHeight);
        return {place.left(), bottom - scaledSize(sliderHandleHeight), place.width(), scaledSize(sliderHandleHeight)};
    }
    return place;
}

QRect ScaledStyle::scrollBarPart(const QStyleOptionSlider& bar, SubControl part, const QWidget* widget) const
{
    const QRect all = bar.rect;
    const bool vertical = bar.orientation == Qt::Vertical;
    const int length = vertical ? all.height() : all.width();
    const qint64 range = static_cast<qint64>(bar.maximum) - bar.minimum;
    int handle = length;
    if (range > 0) {
        handle = static_cast<int>(static_cast<qint64>(bar.pageStep) * length / (range + bar.pageStep));
        handle = qBound(qMin(pixelMetric(PM_ScrollBarSliderMin, &bar, widget), length), handle, length);
    }
    const int start = sliderPositionFromValue(bar.minimum, bar.maximum, bar.sliderPosition, length - handle,
                                              bar.upsideDown);
    const auto along = [&](int from, int size) {
        return vertical ? QRect(all.x(), all.y() + from, all.width(), size)
                        : QRect(all.x() + from, all.y(), size, all.height());
    };
    switch (part) {
    case SC_ScrollBarSubPage:
        return along(0, start);
    case SC_ScrollBarAddPage:
        return along(start + handle, length - start - handle);
    case SC_ScrollBarSlider:
        return along(start, handle);
    case SC_ScrollBarGroove:
        return all;
    default:
        return {}; // no arrows (SC_ScrollBarSubLine, SC_ScrollBarAddLine) and no first or last buttons
    }
}

QRect ScaledStyle::styledPart(ComplexControl control, const QStyleOptionComplex* option, SubControl part,
                              const QWidget* widget) const
{
    // Where the style puts the parts of a control - the arrow of a
    // dropdown, the buttons of a number box, the handle of a slider - is
    // asked at 100% and scaled, so it matches what is drawn.
    const double factor = scaleFactor();
    if (factor == 1.0 || measuringAtFullSize) {
        return QProxyStyle::subControlRect(control, option, part, widget);
    }
    QRect atFullSize;
    {
        const AsAtFullSize asked(option, factor, widget);
        atFullSize = QProxyStyle::subControlRect(control, option, part, widget);
    }
    const QRect scaled = scaledRect(atFullSize, factor);
    // Rounded up, a frame would be a pixel larger than its box, and lose its right or bottom line.
    return control == CC_GroupBox && part == SC_GroupBoxFrame ? scaled.intersected(option->rect) : scaled;
}

QRect ScaledStyle::subElementRect(SubElement element, const QStyleOption* option, const QWidget* widget) const
{
    const double factor = scaleFactor();
    if (factor == 1.0 || measuringAtFullSize || isPlacedDirectly(element)) {
        return QProxyStyle::subElementRect(element, option, widget);
    }
    QRect atFullSize;
    {
        const AsAtFullSize asked(option, factor, widget);
        atFullSize = QProxyStyle::subElementRect(element, option, widget);
    }
    return scaledRect(atFullSize, factor);
}

QStyle::SubControl ScaledStyle::hitTestComplexControl(ComplexControl control, const QStyleOptionComplex* option,
                                                      const QPoint& position, const QWidget* widget) const
{
    // A scroll bar's parts are placed at their real size (scrollBarPart): asked there, at the real position.
    if (const auto* bar = qstyleoption_cast<const QStyleOptionSlider*>(option); control == CC_ScrollBar && bar != nullptr) {
        for (const SubControl part : {SC_ScrollBarSlider, SC_ScrollBarSubPage, SC_ScrollBarAddPage}) {
            if (scrollBarPart(*bar, part, widget).contains(position)) {
                return part;
            }
        }
        return bar->rect.contains(position) ? SC_ScrollBarGroove : SC_None;
    }
    const double factor = scaleFactor();
    if (factor == 1.0 || measuringAtFullSize) {
        return QProxyStyle::hitTestComplexControl(control, option, position, widget);
    }
    const AsAtFullSize asked(option, factor, widget);
    return QProxyStyle::hitTestComplexControl(control, option, (QPointF(position) / factor).toPoint(), widget);
}

namespace {

StyleHintAnswer& hintAnswer()
{
    static StyleHintAnswer answer;
    return answer;
}

QHash<const QObject*, TabColour>& tabColours()
{
    static QHash<const QObject*, TabColour> colours;
    return colours;
}

} // namespace

void letScroll(QMenu* menu)
{
    menu->setProperty(scrollsProperty, true);
    // A menu asks its style for this when it is made, and then only when the style changes.
    QEvent styleChange(QEvent::StyleChange);
    QCoreApplication::sendEvent(menu, &styleChange);
}

void setStyleHintAnswer(StyleHintAnswer answer)
{
    hintAnswer() = std::move(answer);
}

void setTabColour(const QWidget* tabBar, TabColour colour)
{
    tabColours().insert(tabBar, std::move(colour));
    QObject::connect(tabBar, &QObject::destroyed, tabBar, [tabBar] { tabColours().remove(tabBar); });
}

int ScaledStyle::styleHint(StyleHint hint, const QStyleOption* option, const QWidget* widget,
                           QStyleHintReturn* returnData) const
{
    if (hint == SH_ComboBox_Popup) {
        return 0;
    }
    if (hint == SH_Menu_Scrollable && widget != nullptr && widget->property(scrollsProperty).toBool()) {
        return 1;
    }
    if (hintAnswer()) {
        if (const std::optional<int> answer = hintAnswer()(hint, widget)) {
            return *answer;
        }
    }
    if (hint == SH_UnderlineShortcut) {
        return UnderlinedLetters::showIn(widget) ? 1 : 0;
    }
    return QProxyStyle::styleHint(hint, option, widget, returnData);
}

void ScaledStyle::drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter,
                                const QWidget* widget) const
{
    // The parts Fusion would shade itself are drawn from the theme's named colours (application-requirements.md,
    // section 9.3 item 3), at their real size.
    if (paintThemedPrimitive(element, option, painter, widget)) {
        return;
    }
    const double factor = scaleFactor();
    if (factor == 1.0 || measuringAtFullSize || isDrawnDirectly(element)) {
        QProxyStyle::drawPrimitive(element, option, painter, widget);
        return;
    }
    const DrawnScaled scaled(option, painter, factor, widget);
    QProxyStyle::drawPrimitive(element, option, painter, widget);
}

void ScaledStyle::drawControl(ControlElement element, const QStyleOption* option, QPainter* painter,
                              const QWidget* widget) const
{
    // The name chosen with the keyboard looks as that of an open menu: the style itself shows only the open one. In a
    // program that decides the hints of its menus itself.
    QStyleOptionMenuItem named;
    if (element == CE_MenuItem) {
        option = withKeyName(option, &named);
    }
    QStyleOptionMenuItem chosen;
    if (const auto* name = qstyleoption_cast<const QStyleOptionMenuItem*>(option);
        element == CE_MenuBarItem && name != nullptr && hintAnswer() && widget != nullptr && widget->hasFocus()
        && (name->state & State_Selected) != 0) {
        chosen = *name;
        chosen.state |= State_Sunken;
        option = &chosen;
    }
    drawStyledControl(element, option, painter, widget);
    if (element != CE_TabBarTabShape || !tabColours().contains(widget)) {
        return;
    }
    const QColor colour = tabColours().value(widget)((option->state & State_Selected) != 0);
    if (colour.isValid()) {
        const int outline = std::max(1, qRound(scaleFactor()));
        painter->fillRect(option->rect.adjusted(outline, outline, -outline, 0), colour);
    }
}

void ScaledStyle::drawStyledControl(ControlElement element, const QStyleOption* option, QPainter* painter,
                                    const QWidget* widget) const
{
    // The View menu's Only ticks one or two steps in, drawn by this style so they keep the outlined tick boxes.
    QStyleOptionMenuItem indented;
    if (element == CE_MenuItem && indentedMenuItem(*this, option, widget, &indented)) {
        option = &indented;
    }
    if (paintThemedControl(element, option, painter, widget)) {
        return;
    }
    if (element == CE_ToolButtonLabel && scaledWords != nullptr && scaledFactor != 1.0 && painter != nullptr) {
        if (const auto* tool = qstyleoption_cast<const QStyleOptionToolButton*>(option)) {
            QStyleOptionToolButton real(*tool);
            const QTransform mapping = scaledMapping;
            real.rect = mapping.mapRect(tool->rect);
            const auto* button = qobject_cast<const QToolButton*>(widget);
            real.iconSize = button != nullptr ? button->iconSize()
                                              : QSize(qRound(tool->iconSize.width() * scaledFactor),
                                                      qRound(tool->iconSize.height() * scaledFactor));
            QFont* words = scaledWords;
            real.fontMetrics = QFontMetrics(*words);
            centreBesideIcon(real);
            const bool measuringWas = measuringAtFullSize;
            scaledWords = nullptr;
            measuringAtFullSize = false;
            painter->save();
            painter->setTransform(mapping.inverted() * painter->transform());
            painter->setFont(*words);
            QProxyStyle::drawControl(element, &real, painter, widget);
            painter->restore();
            measuringAtFullSize = measuringWas;
            scaledWords = words;
            return;
        }
    }
    const double factor = scaleFactor();
    if (factor == 1.0 || measuringAtFullSize || isDrawnDirectly(element)) {
        if (const auto* tool = qstyleoption_cast<const QStyleOptionToolButton*>(option);
            element == CE_ToolButtonLabel && tool != nullptr && !measuringAtFullSize) {
            QStyleOptionToolButton centred(*tool);
            centreBesideIcon(centred);
            QProxyStyle::drawControl(element, &centred, painter, widget);
            return;
        }
        QProxyStyle::drawControl(element, option, painter, widget);
        return;
    }
    const DrawnScaled scaled(option, painter, factor, widget);
    QProxyStyle::drawControl(element, option, painter, widget);
}

void ScaledStyle::drawComplexControl(ComplexControl control, const QStyleOptionComplex* option, QPainter* painter,
                                     const QWidget* widget) const
{
    // A group box is drawn at its scaled parts directly: the tick box in
    // its title would otherwise fade out like any one-pixel outline in a
    // reduced painter. Its frame is a line, its title words, and both are
    // as large as the program draws them already.
    // The scroll bar, the slider and the number boxes from the theme's named colours.
    if (paintThemedComplex(this, control, option, painter, widget)) {
        return;
    }
    const double factor = scaleFactor();
    if (factor == 1.0 || measuringAtFullSize || control == CC_GroupBox) {
        QProxyStyle::drawComplexControl(control, option, painter, widget);
        return;
    }
    const DrawnScaled scaled(option, painter, factor, widget);
    QProxyStyle::drawComplexControl(control, option, painter, widget);
}

QIcon ScaledStyle::standardIcon(StandardPixmap icon, const QStyleOption* option, const QWidget* widget) const
{
    // Qt's own is black in both themes.
    if (icon == SP_ToolBarHorizontalExtensionButton) {
        return toolbarIcon(QStringLiteral("toolbar-more"));
    }
    // The OK, Cancel, Yes, No and Close buttons of every window and dialog box carry our own icons in the program's
    // theme: the desktop's are coloured for the desktop's theme and could not be seen on a light window (the owner).
    if (icon == SP_DialogOkButton || icon == SP_DialogApplyButton || icon == SP_DialogYesButton) {
        return toolbarIcon(QStringLiteral("ok"));
    }
    if (icon == SP_DialogCancelButton || icon == SP_DialogNoButton) {
        return toolbarIcon(QStringLiteral("cancel"));
    }
    if (icon == SP_DialogCloseButton) {
        return toolbarIcon(QStringLiteral("close"));
    }
    // The message boxes and the file dialogs carry the program's own icons too, never the desktop's
    // (application-requirements.md, section 9.4).
    switch (icon) {
    case SP_MessageBoxInformation:
        return toolbarIcon(QStringLiteral("message-information"));
    case SP_MessageBoxWarning:
        return toolbarIcon(QStringLiteral("message-warning"));
    case SP_MessageBoxCritical:
        return toolbarIcon(QStringLiteral("message-critical"));
    case SP_MessageBoxQuestion:
        return toolbarIcon(QStringLiteral("message-question"));
    case SP_DirIcon:
    case SP_DirOpenIcon:
    case SP_DirClosedIcon:
    case SP_DirHomeIcon:
    case SP_DesktopIcon:
    case SP_DirLinkIcon:
    case SP_DirLinkOpenIcon:
        return toolbarIcon(QStringLiteral("folder"));
    case SP_FileIcon:
    case SP_FileLinkIcon:
        return toolbarIcon(QStringLiteral("file"));
    case SP_DriveHDIcon:
    case SP_DriveFDIcon:
    case SP_DriveCDIcon:
    case SP_DriveDVDIcon:
    case SP_DriveNetIcon:
    case SP_ComputerIcon:
        return toolbarIcon(QStringLiteral("drive"));
    case SP_FileDialogToParent:
        return toolbarIcon(QStringLiteral("folder-up"));
    case SP_FileDialogNewFolder:
        return toolbarIcon(QStringLiteral("folder-new"));
    case SP_FileDialogListView:
        return toolbarIcon(QStringLiteral("view-list"));
    case SP_FileDialogDetailedView:
        return toolbarIcon(QStringLiteral("view-detail"));
    case SP_ArrowBack:
    case SP_FileDialogBack:
        return toolbarIcon(QStringLiteral("go-back"));
    case SP_ArrowForward:
        return toolbarIcon(QStringLiteral("go-forward"));
    default:
        break;
    }
    return QProxyStyle::standardIcon(icon, option, widget);
}

void ScaledStyle::drawItemText(QPainter* painter, const QRect& rect, int alignment, const QPalette& palette,
                               bool enabled, const QString& text, QPalette::ColorRole textRole) const
{
    // The words in a control drawn scaled are drawn in the font the
    // control measured itself with, at their real size and not reduced:
    // words drawn at 100% and reduced came out a little wider than the same
    // words in the smaller font, and the end of them was cut off.
    if (scaledWords == nullptr || painter == nullptr || scaledFactor == 1.0) {
        QProxyStyle::drawItemText(painter, rect, alignment, palette, enabled, text, textRole);
        return;
    }
    QFont* words = scaledWords;
    const QTransform mapping = scaledMapping;
    scaledWords = nullptr;
    // The copier laid the painter over the control on top of what it was;
    // that alone is taken off again, and the place of the words is laid
    // over the control instead.
    painter->save();
    painter->setTransform(mapping.inverted() * painter->transform());
    painter->setFont(*words);
    QProxyStyle::drawItemText(painter, mapping.mapRect(rect), alignment, palette, enabled, text, textRole);
    painter->restore();
    scaledWords = words;
}

} // namespace chrono_text
