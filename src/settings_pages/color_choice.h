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

#include "settings_pages/color_button.h"

#include <QColor>
#include <QWidget>

#include <optional>

class QCheckBox;
class QLabel;

// --- Version ------------------------------------------------------------
// color_choice.h 1.2.164

// --- Version history ----------------------------------------------------
// v1.2.164: No color of the text stands in the code: it comes from the root editor themes
// v1.2.162: A note to the right of the button
// v1.0.149: Switched on, a color starts from the color it showed grey
// v0.2.101: A color that is off shows what is there without it; the button has a circle
// v0.2.99: A color that is in use while it is off isn't grey
// v0.1.61: No tick box for a color that is always on
// v0.1.58: Initial release

namespace chrono_text {

// A color to choose: a tick box that says whether it is used, and a button that shows it and opens the color window.
class ColorChoice : public QWidget
{
    Q_OBJECT

public:
    explicit ColorChoice(QWidget *parent = nullptr);

    // A color that can't be off has no tick box. Switched off, the button is grey and shows `without`: the color that is there then, or nothing
    // when that isn't one color. Switched on, it starts with `without`; when that isn't one color, with its own, else with `start`.
    void show(const std::optional<QColor> &color, bool isOn, bool canBeOff, const std::optional<QColor> &without, const QColor &start);
    // The color of its own, also while it is off.
    const std::optional<QColor> &color() const { return m_color; }
    bool isOn() const;
    QCheckBox *box() const { return m_box; }
    ColorButton *button() const { return m_button; }
    // The title of the color window, and what a screen reader says.
    void setName(const QString &name);
    // Small and grey, to the right of the button; nothing when it is empty.
    void setNote(const QString &text);
    QLabel *note() const { return m_note; }

signals:
    // The user chose another color, or switched it on or off.
    void changed();

private:
    void choose();
    void showColor();

    std::optional<QColor> m_color;
    std::optional<QColor> m_without;
    QColor m_start;
    QString m_name;
    QCheckBox *m_box;
    ColorButton *m_button;
    QLabel *m_note;
};

} // namespace chrono_text
