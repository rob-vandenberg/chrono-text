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

#include "toolbar/toolbar_row.h"

#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/window_colours.h"
#include "toolbar/toolbar_button.h"

#include <QMenu>
#include <QPainter>

#include <algorithm>

// --- Version ------------------------------------------------------------
// toolbar_row.cpp 1.1.153

// --- Version history ----------------------------------------------------
// v1.1.153: The lines in the colour of separators in a window
// v1.0.133: Uses the Chrono C++ library
// v0.2.87: Initial release

namespace chrono_text {

namespace {

constexpr int aroundIcon = 4;   // at 100%
constexpr int aroundLine = 7;   // from one group to the next
constexpr int lineInset = 4;

} // namespace

ToolbarRow::ToolbarRow(QWidget *parent)
    : QWidget(parent)
    , m_more(new QToolButton(this))
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_more->setObjectName(QStringLiteral("toolbar-more"));
    m_more->setAutoRaise(true);
    m_more->setFocusPolicy(Qt::NoFocus);
    m_more->hide();
    connect(m_more, &QToolButton::clicked, this, &ToolbarRow::showMore);
}

void ToolbarRow::add(ToolbarButton *button)
{
    button->setParent(this);
    m_buttons.push_back(button);
}

void ToolbarRow::setIconSide(int side)
{
    m_side = side;
    for (ToolbarButton *button : m_buttons)
        button->setIconSize(QSize(side, side));
    m_more->setIconSize(QSize(scaledSize(16), scaledSize(16)));
    updateGeometry();
    place();
}

int ToolbarRow::buttonSide() const
{
    return m_side + 2 * scaledSize(aroundIcon);
}

int ToolbarRow::between() const
{
    return scaledSize(aroundLine);
}

QSize ToolbarRow::sizeHint() const
{
    const auto groups = std::count_if(m_buttons.begin(), m_buttons.end(), [](const ToolbarButton *button) { return button->startsGroup(); });
    return {static_cast<int>(m_buttons.size()) * buttonSide() + static_cast<int>(groups) * between(), buttonSide()};
}

QSize ToolbarRow::minimumSizeHint() const
{
    return {buttonSide(), buttonSide()};
}

void ToolbarRow::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    place();
}

void ToolbarRow::place()
{
    const int side = buttonSide();
    const bool fitsAll = sizeHint().width() <= width();
    const int room = fitsAll ? width() : width() - side;
    m_lines.clear();
    int x = 0;
    bool fits = true;
    for (ToolbarButton *button : m_buttons) {
        const int line = button->startsGroup() ? between() : 0;
        // From the first one without room on they are all in the menu, so that the order stays.
        fits = fits && x + line + side <= room;
        button->setVisible(fits);
        if (!fits)
            continue;
        if (line > 0)
            m_lines.push_back(x + line / 2);
        button->setGeometry(x + line, 0, side, side);
        x += line + side;
    }
    m_more->setVisible(!fitsAll);
    m_more->setGeometry(width() - side, 0, side, side);
    update();
}

void ToolbarRow::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    const QColor color = coloursOf(this).colour(ColourRole::WindowSeparator);
    const int inset = scaledSize(lineInset);
    for (const int x : m_lines)
        painter.fillRect(x, inset, 1, height() - 2 * inset, color);
}

void ToolbarRow::showMore()
{
    auto *menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    for (ToolbarButton *button : m_buttons) {
        if (button->isVisibleTo(this))
            continue;
        if (button->startsGroup())
            menu->addSeparator();
        QAction *item = menu->addAction(button->icon(), button->name().replace(QLatin1Char('&'), QStringLiteral("&&")), button, &QToolButton::click);
        item->setCheckable(button->isCheckable());
        item->setChecked(button->isChecked());
        item->setEnabled(button->isEnabled());
    }
    // Below the button, with its right side where the window ends.
    menu->popup(mapToGlobal(QPoint(std::max(0, width() - menu->sizeHint().width()), height())));
}

} // namespace chrono_text
