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

#include "documents/text_look.h"
#include "settings_pages/settings_page.h"

class QSettings;

// --- Version ------------------------------------------------------------
// margins_page.h 0.2.81

// --- Version history ----------------------------------------------------
// v0.2.81: Distraction free works
// v0.2.80: The signs to fold work
// v0.2.70: Bookmarks and changed lines
// v0.1.66: Import and Export
// v0.0.40: Initial release

namespace chrono_text {

class TextStyler;

// Appearance › Margins: the line numbers, the vertical edge and the space around the text.
class MarginsPage : public SettingsPage
{
    Q_OBJECT

public:
    MarginsPage(TextStyler &styler, QSettings &settings);

    bool hasChanges() const override;
    void save() override;
    void revert() override;
    void restoreDefaults() override;
    void write(QSettings &settings) const override;
    void load(const QSettings &settings) override;

    QCheckBox *lineNumbersBox() const { return m_lineNumbers; }
    QButtonGroup *widthChoice() const { return m_width; }  // 0 dynamic, 1 constant
    QCheckBox *bookmarksBox() const { return m_bookmarks; }
    QCheckBox *changesInMarginBox() const { return m_changesInMargin; }
    QCheckBox *changesInTextBox() const { return m_changesInText; }
    QLineEdit *edgeField() const { return m_edge; }
    QCheckBox *beyondEdgeBox() const { return m_beyondEdge; }
    QSpinBox *leftBox() const { return m_left; }
    QSpinBox *rightBox() const { return m_right; }
    QSpinBox *borderBox() const { return m_border; }
    QComboBox *emptyPartList() const { return m_emptyPart; }  // 0 is one third
    QButtonGroup *foldChoice() const { return m_foldSigns; }

private:
    void use(const MarginsLook &look);
    void take();  // what the controls show

    TextStyler &m_styler;
    QSettings &m_settings;
    MarginsLook m_saved;
    QCheckBox *m_lineNumbers;
    QButtonGroup *m_width;
    QCheckBox *m_bookmarks;
    QCheckBox *m_changesInMargin;
    QCheckBox *m_changesInText;
    QLineEdit *m_edge;
    QCheckBox *m_beyondEdge;
    QButtonGroup *m_foldSigns;
    QComboBox *m_emptyPart;
    QSpinBox *m_left;
    QSpinBox *m_right;
    QSpinBox *m_border;
    bool m_isShowing = false;  // the controls are being filled
};

} // namespace chrono_text
