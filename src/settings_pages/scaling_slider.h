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

#include <QSlider>
#include <QWidget>

class QLabel;

// --- Version ------------------------------------------------------------
// scaling_slider.h 0.2.121

// --- Version history ----------------------------------------------------
// v0.2.121: Initial release

namespace chrono_text {

// A slider of whole steps with a tick mark at every stop and a larger one at 0.
class TickedSlider : public QSlider
{
    Q_OBJECT

public:
    explicit TickedSlider(QWidget *parent = nullptr);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
};

// The level of text area scaling: a slider from text_scaling::least to most, with the level and its unit at its right, as "+2 points".
class ScalingSlider : public QWidget
{
    Q_OBJECT

public:
    explicit ScalingSlider(QWidget *parent = nullptr);

    int value() const;
    // Shows it, without valueChanged().
    void setLevel(int level);
    QSlider *slider() const { return m_slider; }
    QLabel *valueLabel() const { return m_value; }
    // "+2 points", "0 points", "−3 points".
    static QString text(int level);

signals:
    // The user moved the slider.
    void valueChanged(int level);

protected:
    void changeEvent(QEvent *event) override;

private:
    void showValue();

    TickedSlider *m_slider;
    QLabel *m_value;
};

} // namespace chrono_text
