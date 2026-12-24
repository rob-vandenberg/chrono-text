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

#include "settings_pages/color_choice.h"
#include "view/kept_window_places.h"
#include "chrono/dialog/c_window_blocker.h"

#include "chrono/look/scaled_sizes.h"
#include "chrono_library.h"

#include <QCheckBox>
#include <QColorDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QSignalBlocker>

// --- Version ------------------------------------------------------------
// color_choice.cpp 1.3.180

// --- Version history ----------------------------------------------------
// v1.3.180: This kind of window opens at the size and place where it was left
// v1.2.164: No color of the text stands in the code: it comes from the root editor themes
// v1.2.162: A note to the right of the button
// v1.2.156: Our own modal in place of Qt's
// v1.0.149: Switched on, a color starts from the color it showed grey
// v1.0.133: Uses the Chrono C++ library
// v0.2.101: A color that is off shows what is there without it; the button has a circle
// v0.2.99: A color that is in use while it is off isn't grey
// v0.1.61: No tick box for a color that is always on
// v0.1.58: Initial release

namespace chrono_text {

namespace {

constexpr int betweenParts = 6;
constexpr double smaller = 0.9;  // as the notes of the Import window

} // namespace

ColorChoice::ColorChoice(QWidget *parent)
    : QWidget(parent)
    , m_box(new QCheckBox)
    , m_button(new ColorButton)
    , m_note(new QLabel)
{
    auto *row = new QHBoxLayout(this);
    row->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(row, betweenParts);
    row->addWidget(m_box);
    row->addWidget(m_button);
    row->addWidget(m_note, 1);
    row->addStretch(0);  // the room of the note, while there is none
    m_note->setWordWrap(true);
    m_note->setTextFormat(Qt::PlainText);
    m_note->setForegroundRole(QPalette::PlaceholderText);
    QFont small = m_note->font();
    if (small.pointSizeF() > 0)
        small.setPointSizeF(small.pointSizeF() * smaller);
    else
        small.setPixelSize(qRound(small.pixelSize() * smaller));
    m_note->setFont(small);
    m_note->hide();
    connect(m_button, &QPushButton::clicked, this, &ColorChoice::choose);
    connect(m_box, &QCheckBox::toggled, this, [this](bool isOn) {
        // Switched on, it starts from the color it showed grey, so the tick alone changes nothing on screen.
        if (isOn && m_without)
            m_color = m_without;
        showColor();
        emit changed();
    });
}

void ColorChoice::show(const std::optional<QColor> &color, bool isOn, bool canBeOff, const std::optional<QColor> &without, const QColor &start)
{
    const QSignalBlocker quiet(m_box);
    m_color = color;
    m_without = without;
    m_start = start;
    m_box->setChecked(isOn || !canBeOff);
    m_box->setVisible(canBeOff);
    showColor();
}

bool ColorChoice::isOn() const
{
    return m_box->isChecked();
}

void ColorChoice::setName(const QString &name)
{
    m_name = name;
    m_box->setAccessibleName(name);
    m_button->setAccessibleName(name);
}

void ColorChoice::setNote(const QString &text)
{
    m_note->setText(text);
    m_note->setVisible(!text.isEmpty());
}

void ColorChoice::choose()
{
    QColorDialog dialog(m_color.value_or(m_start), window());
    dialog.setOption(QColorDialog::DontUseNativeDialog);
    dialog.setWindowTitle(m_name);
    kept_window_places::keep(&dialog, QStringLiteral("color"));
    if (CWindowBlocker::ask(&dialog) != QDialog::Accepted || dialog.currentColor().rgb() == m_color.value_or(QColor()).rgb())
        return;
    m_color = QColor(dialog.currentColor().rgb());
    showColor();
    emit changed();
}

void ColorChoice::showColor()
{
    if (isOn() && !m_color)
        m_color = m_without.value_or(m_start);
    m_button->setEnabled(isOn());
    m_button->show(isOn() ? m_color : m_without);
}

} // namespace chrono_text
