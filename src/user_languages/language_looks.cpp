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


#include "user_languages/language_looks.h"

#include "editor_themes/text_theme.h"

// --- Version ------------------------------------------------------------
// language_looks.cpp 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Initial release

namespace chrono_text::language_looks {

UserLanguageLooks shownIn(const TextTheme &theme, const QString &key)
{
    UserLanguageLooks looks;
    for (UserLanguageLook &look : looks) {
        look.text = theme.normalText();
        look.background = theme.normalBackground();
        look.countedColors = 0;
    }
    const LexerTheme *lexer = theme.lexer(key);
    if (lexer == nullptr)
        return looks;
    // Normal text can have a look for this language alone.
    const TextTheme own = theme.of(key);
    for (UserLanguageLook &look : looks) {
        look.text = own.normalText();
        look.background = own.normalBackground();
    }
    for (const ThemeStyle &style : lexer->styles) {
        if (style.id < 0 || style.id >= user_style::count)
            continue;
        UserLanguageLook &look = looks[static_cast<std::size_t>(style.id)];
        if (style.foreground)
            look.text = style.foreground;
        if (style.background)
            look.background = style.background;
        look.countedColors = (style.foreground ? 1 : 0) | (style.background ? 2 : 0);
        look.font = style.fontName;
        look.size = style.fontSize.value_or(0);
        look.style = style.fontStyle.value_or(0);
    }
    return looks;
}

LanguageValues valuesOf(const UserLanguageLooks &looks, bool takesColors)
{
    LanguageValues values;
    const std::optional<QColor> &paper = looks[user_style::normal].background;
    for (std::size_t style = 0; style < looks.size(); ++style) {
        const UserLanguageLook &look = looks[style];
        PartValues part;
        if (takesColors && (look.countedColors & 1) != 0)
            part.text = look.text;
        if (takesColors && (look.countedColors & 2) != 0 && look.background != paper)
            part.background = look.background;
        if (!look.font.isEmpty())
            part.font = look.font;
        if (look.size > 0)
            part.size = look.size;
        if (look.style != 0)
            part.style = look.style;
        if (!part.isEmpty())
            values.parts[static_cast<int>(style)] = part;
    }
    return values;
}

} // namespace chrono_text::language_looks
