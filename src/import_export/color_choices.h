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

#include "editor_themes/layered_theme.h"
#include "editor_themes/vs_code_theme.h"
#include "chrono/look/colour_table.h"

#include <QString>
#include <QVariantMap>
#include <QWidget>

#include <optional>
#include <utility>
#include <vector>

class QCheckBox;
class QFileDialog;

// --- Version ------------------------------------------------------------
// color_choices.h 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: Initial release

namespace chrono_text {

// What is taken of a file that can have both: a color theme of VS Code. All other files are what they are.
struct ColorChoices {
    bool editorColors = true;
    bool uiColors = true;
};

// The two tick boxes for it. A box is gray when no chosen file has those colors.
class ColorTicks : public QWidget
{
public:
    explicit ColorTicks(QWidget *parent = nullptr);

    QCheckBox *editorColors() const { return m_editorColors; }
    QCheckBox *uiColors() const { return m_uiColors; }
    ColorChoices choices() const;
    void showFor(const std::vector<const VsCodeTheme *> &chosen);

private:
    QCheckBox *m_editorColors;
    QCheckBox *m_uiColors;
};

// Puts the two into a window that asks for files; they go along with the files that are chosen in it. `choices` is as at first again, and then
// follows them.
void addColorChoices(QFileDialog &dialog, ColorChoices &choices);

// The theme in the file; nothing when it is something else, or can't be read.
std::optional<VsCodeTheme> vsCodeThemeIn(const QString &path);

// What an import of such themes puts in use: editor themes, each for the mode that it is for, by the names of their files; and the UI colors of
// Custom.
struct ImportedColors {
    std::vector<std::pair<QString, LayeredTheme>> editorThemes;
    std::optional<chrono::ColourTable> uiColors;

    bool isEmpty() const { return editorThemes.empty() && !uiColors; }
    // Takes the chosen colors of a theme; `file` is the name that its editor theme gets.
    void add(const VsCodeTheme &theme, const QString &file, ColorChoices choices);
    // As settings that the Preferences window can load.
    void addTo(QVariantMap &settings) const;
};

} // namespace chrono_text
