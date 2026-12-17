// SPDX-License-Identifier: AGPL-3.0-only
//
// CScaleSlider, the slider of a scale with its value at its right, as in the Settings window of every Chrono program.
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

#include "shared/sections_window/c_scale_slider.h"

#include "shared/sections_window/c_page_search.h"
#include "shared/sections_window/c_window_look.h"

#include <QEvent>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPainter>
#include <QStyleOptionSlider>

#include <algorithm>

// --- Version ------------------------------------------------------------
// c_scale_slider.cpp 0.2.122

// --- Version history ----------------------------------------------------
// v0.2.122: Initial release, from the slider of User-interface scaling, also for Text area scaling

namespace {

constexpr int sliderToValue = 12;
constexpr int largerTickExtra = 3;  // how much longer the larger tick mark is, at 100%

} // namespace

CArrowSlider::CArrowSlider(QWidget *parent)
    : QSlider(Qt::Horizontal, parent)
{
    setTickPosition(QSlider::TicksAbove);
}

void CArrowSlider::setLargerTick(int value)
{
    m_largerTick = value;
    update();
}

void CArrowSlider::keyPressEvent(QKeyEvent *event)
{
    switch (event->key()) {
    case Qt::Key_Left:
    case Qt::Key_Right:
    case Qt::Key_Up:
    case Qt::Key_Down:
        QSlider::keyPressEvent(event);
        return;
    default:
        event->ignore();
    }
}

// The style draws the slider and its tick marks; the larger one goes on from its tick mark down towards the groove.
void CArrowSlider::paintEvent(QPaintEvent *event)
{
    QSlider::paintEvent(event);
    if (!m_largerTick)
        return;
    QStyleOptionSlider option;
    initStyleOption(&option);
    const QRect groove = style()->subControlRect(QStyle::CC_Slider, &option, QStyle::SC_SliderGroove, this);
    const int length = style()->pixelMetric(QStyle::PM_SliderLength, &option, this);
    const int available = style()->pixelMetric(QStyle::PM_SliderSpaceAvailable, &option, this);
    const int x = QStyle::sliderPositionFromValue(minimum(), maximum(), *m_largerTick, available) + length / 2;
    QPainter painter(this);
    painter.setPen(palette().color(QPalette::WindowText));
    const int extra = CWindowLook::scaledSize(largerTickExtra);
    painter.drawLine(x, 0, x, std::min(groove.top(), extra + style()->pixelMetric(QStyle::PM_SliderTickmarkOffset, &option, this)));
}

CScaleSlider::CScaleSlider(int least, int most, int tickInterval, std::function<QString(int)> text, QWidget *parent)
    : QWidget(parent)
    , m_slider(new CArrowSlider)
    , m_value(new QLabel)
    , m_text(std::move(text))
{
    m_slider->setRange(least, most);
    m_slider->setSingleStep(1);
    m_slider->setPageStep(tickInterval);
    m_slider->setTickInterval(tickInterval);
    auto *row = new QHBoxLayout(this);
    row->setContentsMargins(0, 0, 0, 0);
    row->addWidget(m_slider, 1);
    row->addWidget(m_value);
    CPageSearch::leaveOut(m_value);
    CWindowLook::whenScaled(this, [row] { row->setSpacing(CWindowLook::scaledSize(sliderToValue)); });
    connect(m_slider, &QSlider::sliderMoved, this, qOverload<int>(&CScaleSlider::showValue));
    connect(m_slider, &QSlider::valueChanged, this, qOverload<int>(&CScaleSlider::showValue));
    showValue();
}

void CScaleSlider::showValue()
{
    showValue(m_slider->value());
}

void CScaleSlider::showValue(int value)
{
    m_value->setText(m_text(value));
    int widest = 0;
    for (int each = m_slider->minimum(); each <= m_slider->maximum(); ++each)
        widest = std::max(widest, m_value->fontMetrics().horizontalAdvance(m_text(each)));
    m_value->setMinimumWidth(widest);
}

void CScaleSlider::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::LanguageChange || event->type() == QEvent::FontChange)
        showValue();
}
