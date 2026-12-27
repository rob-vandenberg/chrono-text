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

#include "chrono/dialog/c_dialog_window.h"
#include "chrono_library.h"
#include "editor_themes/layered_theme.h"

#include <vector>

// --- Version ------------------------------------------------------------
// language_style_dialog.h 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Initial release

class QCheckBox;
class QComboBox;
class QSettings;

namespace chrono_text {

class ColorChoice;
class FontFamilyList;
class TextStyler;
class ThemeLanguages;

// Styler: the look of one kind of text of a language in the theme that shows, and what may stand inside it. Each change shows at once in the texts; OK keeps it,
// and every other way to close the window brings back what there was.
class LanguageStyleDialog : public CDialogWindow
{
    Q_OBJECT

public:
    // `part`: the number of the kind of text; `name`: how it is called.
    LanguageStyleDialog(const QString &key, int part, const QString &name, ThemeLanguages &themes, const TextStyler &styler, QSettings &settings, QWidget *parent);

    ColorChoice *textColor() const { return m_text; }
    ColorChoice *backgroundColor() const { return m_background; }
    QCheckBox *textTransparent() const { return m_noText; }
    QCheckBox *backgroundTransparent() const { return m_noBackground; }
    QComboBox *fontList() const { return m_font; }
    QComboBox *sizeList() const { return m_size; }
    QCheckBox *boldBox() const { return m_bold; }
    QCheckBox *italicBox() const { return m_italic; }
    QCheckBox *underlineBox() const { return m_underline; }
    const std::vector<QCheckBox *> &nestingBoxes() const { return m_nesting; }

private:
    void accept() override;
    void reject() override;
    QWidget *fontOptions(QSettings &settings);
    QWidget *nestingOptions();
    void showValues(const TextStyler &styler);
    void showPreview();
    PartValues chosen() const;
    int nesting() const;

    QString m_key;
    int m_part;
    ThemeLanguages &m_themes;
    PartValues m_before;
    int m_nestingBefore = 0;
    int m_styleBelow = 0;  // bold and so on of what the layers below give
    ColorChoice *m_text;
    ColorChoice *m_background;
    QCheckBox *m_noText;
    QCheckBox *m_noBackground;
    QComboBox *m_font;
    FontFamilyList *m_fonts = nullptr;
    QCheckBox *m_onlyMonospaced;
    QComboBox *m_size;
    QCheckBox *m_bold;
    QCheckBox *m_italic;
    QCheckBox *m_underline;
    std::vector<QCheckBox *> m_nesting;
    std::vector<int> m_nestingBits;
};

} // namespace chrono_text
