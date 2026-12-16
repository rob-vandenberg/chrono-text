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

#include "settings/program_scale.h"
#include "settings/scaled_sizes.h"

#include <QCheckBox>
#include <QColorDialog>
#include <QHBoxLayout>
#include <QPainter>
#include <QPushButton>
#include <QSignalBlocker>

// --- Version ------------------------------------------------------------
// color_choice.cpp 0.2.99

// --- Version history ----------------------------------------------------
// v0.2.99: A color that is in use while it is off isn't grey
// v0.1.61: No tick box for a color that is always on
// v0.1.58: Initial release

namespace chrono_text {

namespace {

constexpr int swatch = 14;
constexpr int betweenParts = 6;
constexpr int buttonWidth = 110;

} // namespace

ColorChoice::ColorChoice(QWidget *parent)
    : QWidget(parent)
    , m_box(new QCheckBox)
    , m_button(new QPushButton)
{
    auto *row = new QHBoxLayout(this);
    row->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(row, betweenParts);
    row->addWidget(m_box);
    row->addWidget(m_button);
    m_button->setAutoDefault(false);
    setScaledFixedWidth(m_button, buttonWidth);
    setScaledIconSize(m_button, swatch);
    whenScaled(m_button, [this] { showColor(); });
    connect(m_button, &QPushButton::clicked, this, &ColorChoice::choose);
    connect(m_box, &QCheckBox::toggled, this, [this](bool isOn) {
        m_button->setEnabled(isOn);
        emit changed();
    });
}

void ColorChoice::show(const std::optional<QColor> &color, bool isOn, bool canBeOff, bool isInUse)
{
    const QSignalBlocker quiet(m_box);
    m_color = color;
    m_isInUse = isInUse;
    m_box->setChecked(color.has_value() && (isOn || !canBeOff));
    m_box->setEnabled(color.has_value());
    m_box->setVisible(canBeOff);
    m_button->setEnabled(m_box->isChecked());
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

void ColorChoice::choose()
{
    QColorDialog dialog(m_color.value_or(QColor(Qt::black)), window());
    dialog.setOption(QColorDialog::DontUseNativeDialog);
    dialog.setWindowTitle(m_name);
    if (dialog.exec() != QDialog::Accepted || dialog.currentColor().rgb() == m_color.value_or(QColor()).rgb())
        return;
    m_color = QColor(dialog.currentColor().rgb());
    showColor();
    emit changed();
}

void ColorChoice::showColor()
{
    m_button->setText(m_color ? m_color->name().toUpper() : QString());
    if (!m_color) {
        m_button->setIcon({});
        return;
    }
    const int size = scaledSize(swatch);
    QPixmap picture(size, size);
    picture.fill(*m_color);
    QPainter painter(&picture);
    painter.setPen(QColor(0x80, 0x80, 0x80));
    painter.drawRect(0, 0, size - 1, size - 1);
    painter.end();
    QIcon icon(picture);
    if (m_isInUse)
        icon.addPixmap(picture, QIcon::Disabled);
    m_button->setIcon(icon);
}

} // namespace chrono_text
