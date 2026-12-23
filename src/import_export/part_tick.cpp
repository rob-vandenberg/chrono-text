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

#include "import_export/part_tick.h"

#include "chrono/dialog/c_wrapped_label.h"

#include <QCheckBox>
#include <QHBoxLayout>
#include <QStyle>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// part_tick.cpp 1.2.156

// --- Version history ----------------------------------------------------
// v1.2.156: A long word in the note wraps too
// v0.2.97: Initial release

namespace chrono_text {

PartTick::PartTick(const QString &name, const QString &note, QWidget *parent)
    : QWidget(parent)
    , m_box(new QCheckBox(QString(name).replace(QLatin1Char('&'), QStringLiteral("&&"))))
    , m_note(new CWrappedLabel(note))
{
    constexpr double smaller = 0.9;
    QFont font = m_note->font();
    if (font.pointSizeF() > 0)
        font.setPointSizeF(font.pointSizeF() * smaller);
    else
        font.setPixelSize(qRound(font.pixelSize() * smaller));
    m_note->setFont(font);
    m_note->setForegroundRole(QPalette::PlaceholderText);
    m_note->setTextFormat(Qt::PlainText);
    // Under the text of the box.
    const int indent = style()->pixelMetric(QStyle::PM_IndicatorWidth, nullptr, m_box) + style()->pixelMetric(QStyle::PM_CheckBoxLabelSpacing, nullptr, m_box);
    auto *below = new QHBoxLayout;
    below->setContentsMargins(indent, 0, 0, 0);
    below->addWidget(m_note);
    auto *column = new QVBoxLayout(this);
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(0);
    column->addWidget(m_box);
    column->addLayout(below);
}

} // namespace chrono_text
