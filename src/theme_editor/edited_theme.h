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

#include "documents/all_styles.h"
#include "documents/theme_changes.h"

#include <QObject>

#include <functional>

class QSettings;

// --- Version ------------------------------------------------------------
// edited_theme.h 0.1.60

// --- Version history ----------------------------------------------------
// v0.1.60: Initial release

namespace chrono_text {

class TextStyler;

// A part of a text that a theme gives a look: a style of a language, or a global one.
struct ThemePart {
    QString language;  // empty: a global style
    int style = 0;     // of a language
    QString name;      // of a global style, in the theme file

    bool operator==(const ThemePart &) const = default;
};

// The default style of a theme.
ThemePart normalText();

// The theme that the Theme Editor changes, with the values for all styles. Every change shows at once in all tabs.
class EditedTheme : public QObject
{
    Q_OBJECT

public:
    EditedTheme(TextStyler &styler, QSettings &settings, QObject *parent);

    // Edits another theme; what was not saved of the one before is gone.
    void open(const QString &name);
    // The tabs show the theme in use again.
    void close();
    const QString &name() const { return m_name; }
    const TextTheme &theme();
    TextStyler &styler() const { return m_styler; }
    bool isDamaged();

    // The style of a part; null when the theme has none.
    const ThemeStyle *style(const ThemePart &part);
    // When the colors of the normal text change, the styles of every language that had the same color when the theme was opened
    // or saved change along, unless the user gave them another one since.
    void change(const ThemePart &part, const std::function<void(ThemeStyle &)> &one);
    const AllStyles &allStyles() const;
    void setAllStyles(const AllStyles &styles);

    bool hasChanges() const;
    // Gives the files that could not be written; their changes stay.
    QStringList save();
    void revert();
    bool canBeRestored();
    void restore();

signals:
    void changed();

private:
    TextStyler &m_styler;
    QSettings &m_settings;
    ThemeChanges m_changes;
    AllStyles m_savedAll;
    QString m_name;
};

} // namespace chrono_text
