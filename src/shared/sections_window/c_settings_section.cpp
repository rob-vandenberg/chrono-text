// SPDX-License-Identifier: AGPL-3.0-only
//
// CSettingsSection, a page of the Settings window of every Chrono program.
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

#include "shared/sections_window/c_window_look.h"

#include <QAbstractButton>
#include <QFrame>
#include <QLabel>
#include <QHBoxLayout>
#include <QPainter>
#include <QVBoxLayout>

#include <algorithm>
#include <initializer_list>

// --- Version ------------------------------------------------------------
// c_settings_section.cpp 0.2.125

// --- Version history ----------------------------------------------------
// v0.2.125: A whole group can be left out
// v0.1.68: A group can have a dropdown as its heading
// v0.1.63: Two groups can stand side by side
// v0.1.57: A group can fill the page
// v0.0.36: A group without a heading
// v0.0.29: In no namespace; the scaling, colours, icons and window place come from CWindowLook
// v0.0.28: Initial release

namespace {

constexpr int headingToFrame = 6;    // A
constexpr int frameToHeading = 18;   // B
constexpr int insideFrame = 12;      // C
constexpr int betweenControls = 6;   // D
constexpr int betweenFrames = 12;    // of groups side by side
constexpr int rounding = 4;
constexpr int choiceHeight = 18;     // a line of the program's font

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
        painter.setPen(QPen(CWindowLook::frameColour(), 1));
        painter.setBrush(Qt::NoBrush);
        // Through the middle of the outer pixels, so the line covers whole pixels.
        painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), CWindowLook::scaledSize(rounding), CWindowLook::scaledSize(rounding));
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
    return insertGroup(groupCount(), heading);
}

QVBoxLayout *CSettingsSection::insertGroup(int index, const QString &heading)
{
    constexpr int partsOfAGroup = 4;  // the space above, the heading, the space between, the frame
    index = std::clamp(index, 0, groupCount());
    auto *spaceAbove = new QWidget;
    auto *label = new QLabel(heading);
    auto *spaceBetween = new QWidget;
    auto *frame = new GroupFrame;
    auto *inside = new QVBoxLayout(frame);
    int at = index * partsOfAGroup;
    for (QWidget *part : std::initializer_list<QWidget *>{spaceAbove, label, spaceBetween, frame})
        m_groups->insertWidget(at++, part);
    m_list.insert(m_list.begin() + index, {spaceAbove, label, spaceBetween, frame});
    CWindowLook::whenScaled(frame, [this, spaceBetween, inside] {
        const int room = CWindowLook::scaledSize(insideFrame);
        spaceBetween->setFixedHeight(CWindowLook::scaledSize(headingToFrame));
        inside->setContentsMargins(room, room, room, room);
        inside->setSpacing(CWindowLook::scaledSize(betweenControls));
        fitSpaces();
    });
    return inside;
}

void CSettingsSection::letGroupGrow(int index)
{
    if (index < 0 || index >= groupCount())
        return;
    m_groups->setStretch(m_groups->count() - 1, 0);  // the empty room below the last group
    m_groups->setStretchFactor(m_list[static_cast<std::size_t>(index)].frame, 1);
}

void CSettingsSection::putSideBySide(int index)
{
    if (index < 0 || index + 1 >= groupCount())
        return;
    auto *row = new QHBoxLayout;
    m_groups->insertLayout(m_groups->indexOf(m_list[static_cast<std::size_t>(index)].heading), row, 1);
    m_groups->setStretch(m_groups->count() - 1, 0);  // the empty room below the last group
    for (const Group &group : {m_list[static_cast<std::size_t>(index)], m_list[static_cast<std::size_t>(index) + 1]}) {
        auto *column = new QVBoxLayout;
        column->setSpacing(0);
        for (QWidget *part : std::initializer_list<QWidget *>{group.heading, group.spaceBetween, group.frame}) {
            m_groups->removeWidget(part);
            column->addWidget(part, part == group.frame ? 1 : 0);
        }
        row->addLayout(column, row->count());  // the first 0, the second 1
    }
    QWidget *between = m_list[static_cast<std::size_t>(index) + 1].spaceAbove;
    m_groups->removeWidget(between);
    between->hide();  // it stands above no frame now
    CWindowLook::whenScaled(this, [row] { row->setSpacing(CWindowLook::scaledSize(betweenFrames)); });
}

void CSettingsSection::addChoice(QBoxLayout *group, QAbstractButton *choice)
{
    group->addWidget(choice, 0, Qt::AlignLeft);
    CWindowLook::whenScaled(choice, [choice] { choice->setFixedHeight(CWindowLook::scaledSize(choiceHeight)); });
}

int CSettingsSection::groupCount() const
{
    return static_cast<int>(m_list.size());
}

QLabel *CSettingsSection::groupHeading(int index) const
{
    return index >= 0 && index < groupCount() ? m_list[static_cast<std::size_t>(index)].heading : nullptr;
}

void CSettingsSection::setGroupHeading(const QWidget *control, const QString &heading)
{
    for (const Group &group : m_list) {
        if (group.frame->isAncestorOf(control))
            group.heading->setText(heading);
    }
}

void CSettingsSection::replaceGroupHeading(int index, QWidget *widget)
{
    if (index < 0 || index >= groupCount())
        return;
    QLabel *heading = m_list[static_cast<std::size_t>(index)].heading;
    delete m_groups->replaceWidget(heading, widget);
    m_groups->setAlignment(widget, Qt::AlignLeft);
    heading->hide();
}

void CSettingsSection::hideGroupHeading(int index)
{
    if (index < 0 || index >= groupCount())
        return;
    m_list[static_cast<std::size_t>(index)].heading->hide();
    m_list[static_cast<std::size_t>(index)].spaceBetween->hide();
}

void CSettingsSection::hideGroup(int index)
{
    if (index < 0 || index >= groupCount())
        return;
    const Group &group = m_list[static_cast<std::size_t>(index)];
    for (QWidget *part : std::initializer_list<QWidget *>{group.spaceAbove, group.heading, group.spaceBetween, group.frame})
        part->hide();
}

void CSettingsSection::fitSpaces()
{
    // The first group starts at the top of the page.
    for (std::size_t index = 0; index < m_list.size(); ++index)
        m_list[index].spaceAbove->setFixedHeight(index == 0 ? 0 : CWindowLook::scaledSize(frameToHeading));
}
