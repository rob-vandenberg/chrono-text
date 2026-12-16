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

#include "documents/status_bar_menu.h"

#include <QCoreApplication>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QSettings>

#include <array>
#include <utility>

// --- Version ------------------------------------------------------------
// status_bar_menu.cpp 0.1.66

// --- Version history ----------------------------------------------------
// v0.1.66: Import and Export
// v0.1.54: Settings shows and changes the same boxes
// v0.1.46: Initial release

namespace chrono_text {

namespace {

using Sections = StatusBarSections;

struct Box
{
    Sections::Section section;
    const char *text;
    const char *key;
};

constexpr std::array<Box, Sections::sectionCount> boxes{{
    {Sections::Language, QT_TRANSLATE_NOOP("StatusBar", "Text type"), "status-bar/text-type"},
    {Sections::Size, QT_TRANSLATE_NOOP("StatusBar", "Length"), "status-bar/length"},
    {Sections::Position, QT_TRANSLATE_NOOP("StatusBar", "Position"), "status-bar/position"},
    {Sections::LineEnding, QT_TRANSLATE_NOOP("StatusBar", "Line endings"), "status-bar/line-endings"},
    {Sections::Encoding, QT_TRANSLATE_NOOP("StatusBar", "Encoding"), "status-bar/encoding"},
    {Sections::TypingMode, QT_TRANSLATE_NOOP("StatusBar", "Edit mode"), "status-bar/edit-mode"},
}};

} // namespace

StatusBarMenu::StatusBarMenu(StatusBarSections *sections, QSettings *settings)
    : QMenu(sections)
    , m_sections(sections)
    , m_settings(settings)
{
    for (const Box &box : boxes) {
        QAction *action = addAction(QString());
        action->setCheckable(true);
        connect(action, &QAction::triggered, this, [this, section = box.section](bool isShown) {
            show(section, isShown);
            keep(section);
            emit chosen(section);
        });
        if (m_settings != nullptr)
            m_sections->setSwitchedOn(box.section, m_settings->value(QLatin1String(box.key), true).toBool());
    }
    connect(this, &QMenu::aboutToShow, this, &StatusBarMenu::showState);
}

const std::vector<std::pair<Sections::Section, const char *>> &StatusBarMenu::sections()
{
    static const std::vector<std::pair<Sections::Section, const char *>> all = [] {
        std::vector<std::pair<Sections::Section, const char *>> made;
        for (const Box &box : boxes)
            made.emplace_back(box.section, box.text);
        return made;
    }();
    return all;
}

bool StatusBarMenu::isShown(Sections::Section section) const
{
    return m_sections->isSwitchedOn(section);
}

void StatusBarMenu::show(Sections::Section section, bool isShown)
{
    m_sections->setSwitchedOn(section, isShown);
    showState();
}

void StatusBarMenu::keep(Sections::Section section)
{
    if (m_settings != nullptr)
        write(*m_settings, section);
}

void StatusBarMenu::write(QSettings &settings, Sections::Section section) const
{
    for (const Box &box : boxes) {
        if (box.section == section)
            settings.setValue(QLatin1String(box.key), isShown(section));
    }
}

bool StatusBarMenu::isKeptShown(const QSettings &settings, Sections::Section section)
{
    return std::all_of(boxes.begin(), boxes.end(), [&](const Box &box) { return box.section != section || settings.value(QLatin1String(box.key), true).toBool(); });
}

void StatusBarMenu::showState()
{
    const QList<QAction *> all = actions();
    for (std::size_t index = 0; index < boxes.size(); ++index) {
        QAction *action = all[static_cast<qsizetype>(index)];
        action->setText(QCoreApplication::translate("StatusBar", boxes[index].text));
        action->setChecked(m_sections->isSwitchedOn(boxes[index].section));
    }
}

// A menu closes when an item is chosen: here the click and the key are answered first, and the menu stays.
void StatusBarMenu::mousePressEvent(QMouseEvent *event)
{
    m_pressed = rect().contains(event->position().toPoint()) ? actionAt(event->position().toPoint()) : nullptr;
    QMenu::mousePressEvent(event);
}

void StatusBarMenu::mouseReleaseEvent(QMouseEvent *event)
{
    QAction *pressed = std::exchange(m_pressed, nullptr);
    if (pressed == nullptr)
        QMenu::mouseReleaseEvent(event);
    else if (actionAt(event->position().toPoint()) == pressed)
        pressed->trigger();
}

void StatusBarMenu::keyPressEvent(QKeyEvent *event)
{
    const bool isChoosing = event->key() == Qt::Key_Space || event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter;
    if (isChoosing && activeAction() != nullptr)
        activeAction()->trigger();
    else
        QMenu::keyPressEvent(event);
}

} // namespace chrono_text
