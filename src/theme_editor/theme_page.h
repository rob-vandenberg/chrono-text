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

class QListWidget;
class QTimer;

// --- Version ------------------------------------------------------------
// theme_page.h 0.1.62

// --- Version history ----------------------------------------------------
// v0.1.62: Finds a part by its name
// v0.1.61: The text color of selected text follows its setting
// v0.1.60: A page of the Theme Editor, with a sample
// v0.1.59: Edit theme: it changes the theme in use
// v0.1.58: Colors and fonts can be changed
// v0.1.57: Initial release

namespace chrono_text {

class ThemeSample;

// A page of the Theme Editor, for one language or for all of them: a sample on which the user clicks what to change, the look of
// that part, and a list of every part.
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
    // Whether the list under More... is open; a page without a sample always shows it.
    void openList(bool isOpen);

    ThemeSample *sample() const { return m_sample; }  // null without one
    QListWidget *partList() const { return m_list; }
    QPushButton *moreButton() const { return m_more; }  // null without a sample
    ColorChoice *textColor() const { return m_foreground; }
    ColorChoice *backgroundColor() const { return m_background; }
    QComboBox *fontList() const { return m_font; }
    QComboBox *sizeList() const { return m_size; }
    QCheckBox *boldBox() const { return m_bold; }
    QCheckBox *italicBox() const { return m_italic; }
    QCheckBox *underlineBox() const { return m_underline; }
    const std::vector<QCheckBox *> &allStylesBoxes() const { return m_all; }
    QLabel *damagedNote() const { return m_damaged; }
    QLabel *partNote() const { return m_note; }

signals:
    void listOpened(bool isOpen);

protected:
    void changeEvent(QEvent *event) override;

private:
    struct Listed {
        ThemePart part;
        QString fileName;  // in the theme file
        bool operator==(const Listed &) const = default;
    };

    void addList(QBoxLayout *group);
    void addAllStyles();
    std::vector<Listed> listed() const;
    QString shownName(const Listed &one) const;
    QString shownName() const;
    // The part that the page opens with: the comments.
    ThemePart firstPart() const;
    void fillList();
    void showPart();
    void showFont(const ThemeStyle &style, bool isNormalText);
    // Selected text has no text color of its own: a setting says so.
    bool isSelectionColorOff() const;
    // Shows the rows this part can have; those of a damaged theme are the rows of the default theme.
    void showRows(const ThemeStyle &style);
    void showNotes(bool hasStyle, bool isSameForAll);
    void showAll();
    void change(const std::function<void(ThemeStyle &)> &one);
    void takeSize();
    void takeBits(int bit, bool isOn);
    void takeAll();

    EditedTheme &m_edited;
    QString m_language;
    ThemePart m_part;
    std::vector<Listed> m_listed;
    QLabel *m_damaged;
    ThemeSample *m_sample = nullptr;
    QListWidget *m_list = nullptr;
    QPushButton *m_more = nullptr;
    int m_partGroup = 0;
    QLabel *m_everywhere;
    QLabel *m_note;
    ColorChoice *m_foreground;
    ColorChoice *m_background;
    QComboBox *m_font;
    QComboBox *m_size;
    QTimer *m_sizeTyped;
    QCheckBox *m_bold;
    QCheckBox *m_italic;
    QCheckBox *m_underline;
    std::vector<QCheckBox *> m_all;
};

} // namespace chrono_text
