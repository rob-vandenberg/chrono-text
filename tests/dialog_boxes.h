// SPDX-License-Identifier: AGPL-3.0-only
//
// Tests of the shortcuts of two keys in a row.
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

#include "chrono/dialog/c_dialog.h"
#include "chrono/dialog/c_dialog_box.h"

#include <QList>
#include <QPushButton>
#include <QString>

// --- Version ------------------------------------------------------------
// dialog_boxes.h 1.2.156

// --- Version history ----------------------------------------------------
// v1.2.156: New: the buttons of a CDialogBox, for the tests that answer one

// From left to right.
inline QList<QPushButton *> buttonsOf(const CDialog &box)
{
    QList<QPushButton *> all;
    for (const CDialogBox::Button &each : box.buttons())
        all.append(box.pushButton(each));
    return all;
}

// The button with this text, its underlined letter left out; null without one.
inline QPushButton *buttonNamed(const CDialog &box, const QString &text)
{
    for (QPushButton *each : buttonsOf(box)) {
        if (each->text().remove(QLatin1Char('&')) == text)
            return each;
    }
    return nullptr;
}

