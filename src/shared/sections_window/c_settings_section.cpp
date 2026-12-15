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

#include "shared/sections_window/c_settings_section.h"

#include "settings/program_scale.h"
#include "settings/theme.h"

#include <QFrame>
#include <QLabel>
#include <QPainter>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// c_settings_section.cpp 0.0.28

// --- Version history ----------------------------------------------------
// v0.0.28: Initial release

namespace chrono_text {

namespace {

constexpr int headingToFrame = 6;    // A
constexpr int frameToHeading = 18;   // B
constexpr int insideFrame = 12;      // C
constexpr int betweenControls = 6;   // D
constexpr int rounding = 4;

// The frame of a group: a 1 px rounded outline in the theme's frame colour, the window's own background inside.
class GroupFrame : public QFrame
{
public:
    using QFrame::QFrame;

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(QPen(themeColour(ThemeColour::Frame), 1));
        painter.setBrush(Qt::NoBrush);
        // Through the middle of the outer pixels, so the line covers whole pixels.
        painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), scaledSize(rounding), scaledSize(rounding));
    }
};

} // namespace

CSettingsSection::CSettingsSection(QWidget *parent)
    : QWidget(parent)
    , m_groups(new QVBoxLayout(this))
{
    m_groups->setContentsMargins(0, 0, 0, 0);
    m_groups->setSpacing(0);
    m_groups->addStretch(1);  // the room left over stays empty below the last group
}

QVBoxLayout *CSettingsSection::addGroup(const QString &heading)
{
    const bool first = m_groups->count() == 1;
    auto *label = new QLabel(heading);
    label->setObjectName(QStringLiteral("groupHeading"));
    auto *frame = new GroupFrame;
    auto *inside = new QVBoxLayout(frame);
    inside->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    const int at = m_groups->count() - 1;  // before the stretch
    auto *spaceAbove = new QWidget;
    spaceAbove->setFixedHeight(0);
    m_groups->insertWidget(at, spaceAbove);
    m_groups->insertWidget(at + 1, label);
    auto *spaceBetween = new QWidget;
    m_groups->insertWidget(at + 2, spaceBetween);
    m_groups->insertWidget(at + 3, frame);
    whenScaled(frame, [=] {
        spaceAbove->setFixedHeight(first ? 0 : scaledSize(frameToHeading));
        spaceBetween->setFixedHeight(scaledSize(headingToFrame));
        inside->setContentsMargins(scaledSize(insideFrame), scaledSize(insideFrame), scaledSize(insideFrame), scaledSize(insideFrame));
        inside->setSpacing(scaledSize(betweenControls));
    });
    return inside;
}

QLabel *CSettingsSection::groupHeading(int index) const
{
    const QList<QLabel *> headings = findChildren<QLabel *>(QStringLiteral("groupHeading"), Qt::FindDirectChildrenOnly);
    return index >= 0 && index < headings.size() ? headings.at(index) : nullptr;
}

} // namespace chrono_text
