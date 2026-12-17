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


#include "settings_pages/scaling_slider.h"

#include "documents/text_scaling.h"
#include "settings/program_scale.h"

#include <QCoreApplication>
#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QStyleOptionSlider>
#include <QStylePainter>

// --- Version ------------------------------------------------------------
// scaling_slider.cpp 0.2.121

// --- Version history ----------------------------------------------------
// v0.2.121: Initial release

namespace chrono_text {

namespace {

constexpr int tickLength = 4;
constexpr int middleTickLength = 8;
constexpr int tickGap = 2;
constexpr int sliderWidth = 300;

} // namespace

TickedSlider::TickedSlider(QWidget *parent)
    : QSlider(Qt::Horizontal, parent)
{
}

QSize TickedSlider::sizeHint() const
{
    const QSize size = QSlider::sizeHint();
    return {scaledSize(sliderWidth), size.height() + tickGap + middleTickLength};
}

QSize TickedSlider::minimumSizeHint() const
{
    const QSize size = QSlider::minimumSizeHint();
    return {size.width(), size.height() + tickGap + middleTickLength};
}

// The groove and the handle at the top, the tick marks under them.
void TickedSlider::paintEvent(QPaintEvent *)
{
    QStylePainter painter(this);
    QStyleOptionSlider option;
    initStyleOption(&option);
    option.rect.setHeight(QSlider::sizeHint().height());
    option.subControls = QStyle::SC_SliderGroove | QStyle::SC_SliderHandle;
    painter.drawComplexControl(QStyle::CC_Slider, option);
    const int length = style()->pixelMetric(QStyle::PM_SliderLength, &option, this);
    const int available = style()->pixelMetric(QStyle::PM_SliderSpaceAvailable, &option, this);
    const int top = option.rect.bottom() + tickGap;
    painter.setPen(palette().color(isEnabled() ? QPalette::Active : QPalette::Disabled, QPalette::WindowText));
    for (int value = minimum(); value <= maximum(); value += tickInterval() > 0 ? tickInterval() : 1) {
        const int x = QStyle::sliderPositionFromValue(minimum(), maximum(), value, available, option.upsideDown) + length / 2;
        painter.drawLine(x, top, x, top + (value == 0 ? middleTickLength : tickLength) - 1);
    }
}

ScalingSlider::ScalingSlider(QWidget *parent)
    : QWidget(parent)
    , m_slider(new TickedSlider)
    , m_value(new QLabel)
{
    m_slider->setRange(text_scaling::least, text_scaling::most);
    m_slider->setSingleStep(1);
    m_slider->setPageStep(1);
    m_slider->setTickInterval(1);
    m_slider->setObjectName(QStringLiteral("scaling"));
    m_value->setObjectName(QStringLiteral("scalingValue"));
    auto *row = new QHBoxLayout(this);
    row->setContentsMargins(0, 0, 0, 0);
    row->addWidget(m_slider, 0, Qt::AlignTop);
    row->addWidget(m_value, 0, Qt::AlignTop);
    row->addStretch();
    showValue();
    connect(m_slider, &QSlider::valueChanged, this, [this](int level) {
        showValue();
        emit valueChanged(level);
    });
}

int ScalingSlider::value() const
{
    return m_slider->value();
}

void ScalingSlider::setLevel(int level)
{
    const QSignalBlocker quiet(m_slider);
    m_slider->setValue(level);
    showValue();
}

QString ScalingSlider::text(int level)
{
    const QString number = level > 0 ? QStringLiteral("+%1").arg(level) : level < 0 ? QStringLiteral("\u2212%1").arg(-level) : QStringLiteral("0");
    return QCoreApplication::translate("Settings", "%1 points").arg(number);
}

void ScalingSlider::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::LanguageChange || event->type() == QEvent::FontChange)
        showValue();
}

void ScalingSlider::showValue()
{
    m_value->setText(text(m_slider->value()));
    // As wide as the widest value, so that the slider never moves.
    int widest = 0;
    for (int level = text_scaling::least; level <= text_scaling::most; ++level)
        widest = std::max(widest, m_value->fontMetrics().horizontalAdvance(text(level)));
    m_value->setMinimumWidth(widest);
}

} // namespace chrono_text
