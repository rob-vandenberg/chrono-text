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

#include "settings_pages/language_list.h"

#include "documents/languages.h"

#include <QCoreApplication>
#include <QEvent>
#include <QSignalBlocker>

// --- Version ------------------------------------------------------------
// language_list.cpp 0.1.57

// --- Version history ----------------------------------------------------
// v0.1.57: Initial release

namespace chrono_text {

LanguageList::LanguageList(bool hasNormalText, Qt::CheckState state)
{
    for (const LanguageInfo &language : languages::all()) {
        if (language.name == languages::normal && !hasNormalText)
            continue;
        auto *item = new QListWidgetItem(this);
        item->setData(Qt::UserRole, language.name);
        item->setCheckState(state);
    }
    nameLanguages();
}

void LanguageList::changeEvent(QEvent *event)
{
    QListWidget::changeEvent(event);
    if (event->type() == QEvent::LanguageChange)
        nameLanguages();
}

void LanguageList::nameLanguages()
{
    const QSignalBlocker quiet(this);  // another name is no other choice
    for (int row = 0; row < count(); ++row)
        item(row)->setText(QCoreApplication::translate("Menu", languages::find(item(row)->data(Qt::UserRole).toString())->menuText));
}

} // namespace chrono_text
