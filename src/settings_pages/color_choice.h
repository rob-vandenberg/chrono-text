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
#include <QWidget>

#include <optional>

class QCheckBox;
class QPushButton;

// --- Version ------------------------------------------------------------
// color_choice.h 0.2.99

// --- Version history ----------------------------------------------------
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

    // Without a color everything is grey; a color that can't be off has no tick box.
    // `isInUse`: switched off, it is still the color that shows in the program, so it isn't grey.
    void show(const std::optional<QColor> &color, bool isOn, bool canBeOff, bool isInUse = false);
    const std::optional<QColor> &color() const { return m_color; }
    bool isOn() const;
    QCheckBox *box() const { return m_box; }
    QPushButton *button() const { return m_button; }
    // The title of the color window, and what a screen reader says.
    void setName(const QString &name);

signals:
    // The user chose another color, or switched it on or off.
    void changed();

private:
    void choose();
    void showColor();

    std::optional<QColor> m_color;
    bool m_isInUse = false;
    QString m_name;
    QCheckBox *m_box;
    QPushButton *m_button;
};

} // namespace chrono_text
