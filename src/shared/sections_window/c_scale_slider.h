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

#pragma once

#include <QSlider>
#include <QWidget>

#include <functional>
#include <optional>

class QLabel;

// --- Version ------------------------------------------------------------
// c_scale_slider.h 0.2.122

// --- Version history ----------------------------------------------------
// v0.2.122: Initial release, from the slider of User-interface scaling, also for Text area scaling

// Only the arrow keys move it; PgUp and PgDn are left to the window, for its sections. The tick marks stand above it,
// with a larger one at one value when that is asked.
class CArrowSlider : public QSlider
{
    Q_OBJECT

public:
    explicit CArrowSlider(QWidget *parent = nullptr);

    void setLargerTick(int value);

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    std::optional<int> m_largerTick;
};

// A scale: the slider as long as its row, and at its right edge its value as `text` writes it, always as wide as the widest value, so the
// slider keeps its length.
class CScaleSlider : public QWidget
{
    Q_OBJECT

public:
    CScaleSlider(int least, int most, int tickInterval, std::function<QString(int)> text, QWidget *parent = nullptr);

    CArrowSlider *slider() const { return m_slider; }
    QLabel *valueLabel() const { return m_value; }
    // Shows the value of the slider in the label; also after a change of language.
    void showValue();

protected:
    void changeEvent(QEvent *event) override;

private:
    void showValue(int value);

    CArrowSlider *m_slider;
    QLabel *m_value;
    std::function<QString(int)> m_text;
};
