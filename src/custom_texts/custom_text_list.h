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

#include <QElapsedTimer>
#include <QList>
#include <QMenu>
#include <QRect>
#include <QString>

// --- Version ------------------------------------------------------------
// custom_text_list.h 0.1.52

// --- Version history ----------------------------------------------------
// v0.1.52: Initial release

namespace chrono_text {

// The list of "Custom Text...": a menu at the caret, in which typing the first letters goes to a text.
class CustomTextList : public QMenu
{
    Q_OBJECT

public:
    CustomTextList(const QList<QAction *> &items, QWidget *window);

    // Opens under `caret`, or above it when there is no room for it inside the window; the first item is chosen.
    void openAt(const QRect &caret);

protected:
    void keyPressEvent(QKeyEvent *event) override;

private:
    QString m_typed;
    QElapsedTimer m_lastKey;
};

} // namespace chrono_text
