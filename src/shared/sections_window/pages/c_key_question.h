// SPDX-License-Identifier: AGPL-3.0-only
//
// CKeyQuestion, which asks for a new key in the Settings window of every Chrono program.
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

#include <QKeySequence>
#include <QString>

class QWidget;

// --- Version ------------------------------------------------------------
// c_key_question.h 0.2.97

// --- Version history ----------------------------------------------------
// v0.2.97: A program names the messages as its window
// v0.0.31: Initial release

// The questions and messages of the Keyboard shortcuts section (application-requirements.md, sections 19.3 to 19.6).
class CKeyQuestion
{
public:
    // Asks for a key for the action. Empty when the user cancels; Esc cancels, so it is never returned.
    static QKeySequence newKey(QWidget *parent, const QString &action);
    // The key belongs to `owner`. Returns whether the user gives it to `action`.
    static bool reassign(QWidget *parent, const QKeySequence &key, const QString &owner, const QString &action, const QString &title = {});
    static void tellReserved(QWidget *parent, const QKeySequence &key, const QString &title = {});
    // The key as it is shown.
    static QString text(const QKeySequence &key);
};
