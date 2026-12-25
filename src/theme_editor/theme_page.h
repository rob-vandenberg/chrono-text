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

#include "settings_pages/settings_page.h"
#include "theme_editor/edited_theme.h"

class QTimer;

// --- Version ------------------------------------------------------------
// theme_page.h 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: Every part of the text area can differ per language; borders
// v1.3.179: Tick boxes for the font, size and line spacing of normal text
// v1.2.164: The page of all languages needs no scroll bar
// v1.2.162: Where a color comes from stands to the right of it
// v1.2.155: The standard colors, a tick box at every color, and where a color comes from
// v1.0.149: Tick boxes for the font family and the font size
// v1.0.148: Line spacing in place of Line height
// v1.0.147: Size is a number field; its lowest step is "Same as normal text"
// v0.2.116: The list of fonts is a FontFamilyList, with Only monospaced
// v0.2.115: The list of sizes is a FontSizeList; Font, Size and Line height are grey while Settings decides
// v0.2.114: The height of the lines; the keys walk through the list of sizes
// v0.2.101: A tick box for every color
// v0.2.99: The parts that only our themes have
// v0.1.68: A dropdown of the parts in place of the list of More...
// v0.1.62: Finds a part by its name
// v0.1.61: The text color of selected text follows its setting
// v0.1.60: A page of the Theme Editor, with a sample
// v0.1.59: Edit theme: it changes the theme in use
// v0.1.58: Colors and fonts can be changed
// v0.1.57: Initial release

namespace chrono_text {

class FontFamilyList;
class ThemeSample;

// A page of the Theme Editor, for one language or for all of them: a sample on which the user clicks what to change, a dropdown of every
// part, and the look of the chosen part.
class ThemePage : public SettingsPage
{
    Q_OBJECT

public:
    // Without a language: the page of all languages.
    ThemePage(EditedTheme &edited, const QString &language);

    // Shows the theme as it is now.
    void showTheme();
    // Shows the look of a part.
    void choose(const ThemePart &part);
    const ThemePart &part() const { return m_part; }
    // The first part of a language with these words in its name, in the theme that is edited: the plain name, or that in the theme file. A part
    // whose whole name they are goes first. Without a language: the parts of all languages.
    static std::optional<ThemePart> find(EditedTheme &edited, const QString &language, const QString &words);

    ThemeSample *sample() const { return m_sample; }
    // The parts in the sample first, in their order there, a line, and the others.
    QComboBox *partList() const { return m_parts; }
    ColorChoice *textColor() const { return m_foreground; }
    ColorChoice *backgroundColor() const { return m_background; }
    // Of the parts that can have a frame.
    ColorChoice *borderColor() const { return m_border; }
    // Those of the bookmark sign, in place of the two above.
    ColorChoice *edgeColor() const { return m_edge; }
    ColorChoice *insideColor() const { return m_inside; }
    QComboBox *fontList() const { return m_font; }
    QCheckBox *onlyMonospacedBox() const { return m_onlyMonospaced; }
    QSpinBox *sizeBox() const { return m_size; }
    // Whether the part has a font family and a font size of its own.
    QCheckBox *ownFontBox() const { return m_ownFont; }
    QCheckBox *ownSizeBox() const { return m_ownSize; }
    // Of normal text on the page of all languages alone.
    QSpinBox *lineSpacingBox() const { return m_lineSpacing; }
    QCheckBox *ownLineSpacingBox() const { return m_ownLineSpacing; }
    QCheckBox *boldBox() const { return m_bold; }
    QCheckBox *italicBox() const { return m_italic; }
    QCheckBox *underlineBox() const { return m_underline; }
    const std::vector<QCheckBox *> &allStylesBoxes() const { return m_all; }
    QLabel *damagedNote() const { return m_damaged; }
    QLabel *partNote() const { return m_note; }

protected:
    void changeEvent(QEvent *event) override;

private:
    struct Listed {
        ThemePart part;
        QString fileName;  // in the theme file
        bool operator==(const Listed &) const = default;
    };

    // A part as this page has it: in the sample global styles are those of all languages.
    ThemePart here(const ThemePart &part) const;
    void addAllStyles();
    std::vector<Listed> listed() const;
    QString shownName(const Listed &one) const;
    QString shownName() const;
    // The part that the page opens with: the comments.
    ThemePart firstPart() const;
    void fillList();
    void showPart();
    void followColors(ColorChoice *text, ColorChoice *background);
    void showBorder();
    // `style`: what the theme that is edited has for the part, with everything that its layers give.
    void showColors(const ThemeStyle &style, bool isUsable, bool canBeSame);
    void showFont(const ThemeStyle &style);
    // Shows the rows this part can have.
    void showRows();
    int heightOfMissingRows() const;
    void showNotes(bool isSameForAll);
    // To the right of each color that the part doesn't have itself: the layer that it comes from.
    void showSource();
    QString sourceOf(std::optional<QColor> PartValues::*color) const;
    void showAll();
    void change(const std::function<void(PartValues &)> &one);
    void takeColor(const std::vector<part_colors::Kind> &kinds, bool isOn, const QColor &color);
    void takeSize(int size);
    void takeBits(int bit, bool isOn);
    void takeAll();

    EditedTheme &m_edited;
    QString m_language;
    ThemePart m_part;
    std::vector<Listed> m_listed;  // in the order of the theme file
    QLabel *m_damaged;
    ThemeSample *m_sample;
    QComboBox *m_parts;
    QLabel *m_note;
    ColorChoice *m_foreground;
    ColorChoice *m_background;
    ColorChoice *m_border;
    ColorChoice *m_edge;
    ColorChoice *m_inside;
    QComboBox *m_font;
    FontFamilyList *m_fonts;
    QCheckBox *m_onlyMonospaced;
    QSpinBox *m_size;
    QCheckBox *m_ownFont;
    QCheckBox *m_ownSize;
    QSpinBox *m_lineSpacing;
    QCheckBox *m_ownLineSpacing;
    QCheckBox *m_bold;
    QCheckBox *m_italic;
    QCheckBox *m_underline;
    std::vector<QCheckBox *> m_all;
};

} // namespace chrono_text
