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

#include "settings_pages/custom_colors_part.h"

#include "settings/appearance.h"

#include <QSettings>

// --- Version ------------------------------------------------------------
// custom_colors_part.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: Initial release

namespace chrono_text {

const QString CustomColorsPart::key = QStringLiteral("custom-ui-colors/imported");
const QString CustomColorsPart::isNew = QStringLiteral("new");

bool CustomColorsPart::hasChanges() const
{
    return m_appearance.isCustomNew();
}

void CustomColorsPart::write(QSettings &settings) const
{
    if (m_appearance.isCustomNew())
        settings.setValue(key, isNew);
}

void CustomColorsPart::load(const QSettings &settings)
{
    if (const std::optional<chrono::ColourTable> colors = std::exchange(m_offered, std::nullopt); colors && settings.value(key).toString() == isNew)
        m_appearance.showCustom(*colors);
}

} // namespace chrono_text
