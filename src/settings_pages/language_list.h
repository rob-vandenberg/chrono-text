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

#include <QListWidget>

// --- Version ------------------------------------------------------------
// language_list.h 0.1.57

// --- Version history ----------------------------------------------------
// v0.1.57: Initial release

namespace chrono_text {

// The languages with a tick box each, by their names in the Language menu. Qt::UserRole of an item is its key.
class LanguageList : public QListWidget
{
    Q_OBJECT

public:
    LanguageList(bool hasNormalText, Qt::CheckState state);

protected:
    void changeEvent(QEvent *event) override;

private:
    void nameLanguages();
};

} // namespace chrono_text
