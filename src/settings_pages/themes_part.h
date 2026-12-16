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

#include "shared/sections_window/c_settings_part.h"

#include <QByteArray>
#include <QString>
#include <QStringList>

#include <functional>
#include <map>
#include <optional>


// --- Version ------------------------------------------------------------
// themes_part.h 0.1.67

// --- Version history ----------------------------------------------------
// v0.1.67: Names the damaged themes that an export leaves out
// v0.1.66: Initial release

namespace chrono_text {

class TextStyler;

// The theme files in Export and Import: the user's own themes and the changes to those that came with the program. Imported ones are shown at
// once, and written when the Settings window saves.
class ThemesPart : public CSettingsPart
{
public:
    // `tellFailed` gets the files that could not be written.
    ThemesPart(TextStyler &styler, std::function<void(const QStringList &files)> tellFailed);

    bool hasChanges() const override { return !m_imported.empty(); }
    void save() override;
    void revert() override;
    void write(QSettings &settings) const override;
    void load(const QSettings &settings) override;
    QString exportNote() const override;
    QString importNote() const override;

private:
    // The text of the user's own file of this theme as it is now; nothing when there is none.
    std::optional<QByteArray> ownText(const QString &name) const;

    TextStyler &m_styler;
    std::function<void(const QStringList &files)> m_tellFailed;
    std::map<QString, std::optional<QByteArray>> m_imported;  // without a text: as it came with the program
};

} // namespace chrono_text
