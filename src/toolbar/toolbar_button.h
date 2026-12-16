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

#include <QPointer>
#include <QToolButton>

// --- Version ------------------------------------------------------------
// toolbar_button.h 0.2.87

// --- Version history ----------------------------------------------------
// v0.2.87: Initial release

namespace chrono_text {

// A button of the toolbar: the same command as a menu item, so with its name, its key, its tick and its gray. Without an item, because
// the command isn't built yet, it is gray and has a name of its own.
class ToolbarButton : public QToolButton
{
    Q_OBJECT

public:
    // `icon`: the name of its drawing. `name`: its own name, in the translations of "Toolbar"; null for the one of the item.
    ToolbarButton(const QString &icon, QAction *item, const char *name, bool startsGroup, QWidget *parent);

    const QString &drawing() const { return m_drawing; }
    // A line stands before it.
    bool startsGroup() const { return m_startsGroup; }
    // The name of the item, without what stands behind it.
    QString name() const;

private:
    void follow();

    QString m_drawing;
    QPointer<QAction> m_item;
    const char *m_name;
    bool m_startsGroup;
};

} // namespace chrono_text
