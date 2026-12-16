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

#include "highlights/highlight_rules.h"
#include "settings_pages/settings_page.h"

// --- Version ------------------------------------------------------------
// highlighting_page.h 0.2.94

// --- Version history ----------------------------------------------------
// v0.2.94: Mark
// v0.2.83: In the other view too
// v0.2.71: The same word elsewhere, matching tags and links
// v0.0.40: Initial release

namespace chrono_text {

class TextHighlights;

// Appearance › Highlighting. What lights up in the text by itself.
class HighlightingPage : public SettingsPage
{
    Q_OBJECT

public:
    HighlightingPage(TextHighlights &highlights, QSettings &settings);

    bool hasChanges() const override;
    void save() override;
    void revert() override;
    void restoreDefaults() override;
    void write(QSettings &settings) const override;
    void load(const QSettings &settings) override;

    QCheckBox *sameWordBox() const { return m_sameWord; }
    QCheckBox *sameWordCaseBox() const { return m_sameWordCase; }
    QCheckBox *sameWordWholeBox() const { return m_sameWordWhole; }
    QCheckBox *sameWordAsFindBox() const { return m_sameWordAsFind; }
    QCheckBox *sameWordOtherBox() const { return m_sameWordOther; }
    QCheckBox *marksCaseBox() const { return m_marksCase; }
    QCheckBox *marksWholeBox() const { return m_marksWhole; }
    QCheckBox *tagsBox() const { return m_tags; }
    QCheckBox *attributesBox() const { return m_attributes; }
    QCheckBox *zonesBox() const { return m_zones; }
    QCheckBox *linksBox() const { return m_links; }
    QCheckBox *underlineBox() const { return m_underline; }
    QCheckBox *boxBox() const { return m_box; }
    QLineEdit *extraTypesField() const { return m_extraTypes; }

private:
    void use(const HighlightRules &rules);
    void take();  // what the controls show

    TextHighlights &m_highlights;
    QSettings &m_settings;
    HighlightRules m_saved;
    QCheckBox *m_sameWord;
    QCheckBox *m_sameWordCase;
    QCheckBox *m_sameWordWhole;
    QCheckBox *m_sameWordAsFind;
    QCheckBox *m_sameWordOther;
    QCheckBox *m_marksCase;
    QCheckBox *m_marksWhole;
    QCheckBox *m_tags;
    QCheckBox *m_attributes;
    QCheckBox *m_zones;
    QCheckBox *m_links;
    QCheckBox *m_underline;
    QCheckBox *m_box;
    QLineEdit *m_extraTypes;
    bool m_isShowing = false;  // the controls are being filled
};

} // namespace chrono_text
