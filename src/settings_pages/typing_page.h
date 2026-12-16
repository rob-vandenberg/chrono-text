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

#include "documents/editing_rules.h"
#include "settings_pages/settings_page.h"

class QSettings;


// --- Version ------------------------------------------------------------
// typing_page.h 0.2.80

// --- Version history ----------------------------------------------------
// v0.2.80: Fold commands works
// v0.2.77: Several selections, automatic indent, and selecting between two characters
// v0.2.76: Comments, inserting, clipboard, On Selection, Paste Special and Read-Only
// v0.1.66: Import and Export
// v0.1.57: Control characters
// v0.1.43: Initial release

namespace chrono_text {

class TextEditing;

// Editing › Typing and selecting: carets, scrolling, copying, dragging and the characters of a word.
class TypingPage : public SettingsPage
{
    Q_OBJECT

public:
    TypingPage(TextEditing &editing, QSettings &settings);

    bool hasChanges() const override;
    void save() override;
    void revert() override;
    void restoreDefaults() override;
    void write(QSettings &settings) const override;
    void load(const QSettings &settings) override;

    QCheckBox *ctrlClickBox() const { return m_ctrlClick; }
    QCheckBox *columnCaretsBox() const { return m_columnCarets; }
    QCheckBox *pastLineEndBox() const { return m_pastLineEnd; }
    QCheckBox *pastLastLineBox() const { return m_pastLastLine; }
    QCheckBox *wholeLineBox() const { return m_wholeLine; }
    QCheckBox *rightClickBox() const { return m_rightClick; }
    QCheckBox *dragBox() const { return m_drag; }
    QCheckBox *controlBox() const { return m_control; }
    QLineEdit *wordField() const { return m_word; }
    QLineEdit *openingField() const { return m_opening; }
    QLineEdit *closingField() const { return m_closing; }
    QCheckBox *acrossLinesBox() const { return m_acrossLines; }
    QCheckBox *foldCommandsBox() const { return m_foldCommands; }
    QCheckBox *timeFirstBox() const { return m_timeFirst; }
    QLineEdit *dateFormatField() const { return m_dateFormat; }

private:
    void use(const TypingRules &rules);
    void take();  // what the controls show

    TextEditing &m_editing;
    QSettings &m_settings;
    TypingRules m_saved;
    QCheckBox *m_ctrlClick;
    QCheckBox *m_columnCarets;
    QCheckBox *m_pastLineEnd;
    QCheckBox *m_pastLastLine;
    QCheckBox *m_wholeLine;
    QCheckBox *m_rightClick;
    QCheckBox *m_drag;
    QLineEdit *m_word;
    QCheckBox *m_control;
    QLineEdit *m_opening;
    QLineEdit *m_closing;
    QCheckBox *m_acrossLines;
    QCheckBox *m_foldCommands;
    QCheckBox *m_timeFirst;
    QLineEdit *m_dateFormat;
    bool m_isShowing = false;  // the controls are being filled
};

} // namespace chrono_text
