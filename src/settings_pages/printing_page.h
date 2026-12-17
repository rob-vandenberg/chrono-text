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

#include "printing/print_settings.h"
#include "settings_pages/settings_page.h"

#include <array>

class QButtonGroup;
class QCheckBox;
class QComboBox;
class QLineEdit;
class QPushButton;
class QSettings;
class QSpinBox;

// --- Version ------------------------------------------------------------
// printing_page.h 0.2.114

// --- Version history ----------------------------------------------------
// v0.2.114: Fonts that were installed while the program runs
// v0.2.91: Printing works
// v0.1.56: Initial release

namespace chrono_text {

class PrintCommands;

// Printing: what comes on paper, and how.
class PrintingPage : public SettingsPage
{
    Q_OBJECT

public:
    PrintingPage(PrintCommands &printing, QSettings &settings);

    bool hasChanges() const override;
    void save() override;
    void revert() override;
    void restoreDefaults() override;
    void write(QSettings &settings) const override;
    void load(const QSettings &settings) override;

    // The header or the footer: its three texts and their font.
    struct LineFields {
        std::array<QLineEdit *, 3> texts;
        QComboBox *font;
        QSpinBox *size;
        QCheckBox *bold;
        QCheckBox *italic;
    };
    QCheckBox *lineNumbersBox() const { return m_lineNumbers; }
    QCheckBox *formFeedBox() const { return m_formFeed; }
    QButtonGroup *colorsChoice() const { return m_colors; }
    const std::array<QSpinBox *, 4> &marginFields() const { return m_margins; }
    const LineFields &header() const { return m_header; }
    const LineFields &footer() const { return m_footer; }
    QComboBox *variableList() const { return m_variable; }
    QPushButton *insertButton() const { return m_insert; }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    // Keeps the font that is chosen.
    static void fillFonts(QComboBox *list);
    LineFields addLine(const char *heading);
    // Puts the variable in the field that had the keyboard last.
    void insertVariable();
    void showSettings(const PrintSettings &printing);
    PrintSettings read() const;
    void use(const PrintSettings &printing);
    void take();

    PrintCommands &m_printing;
    QSettings &m_settings;
    PrintSettings m_saved;
    bool m_isShowing = false;  // the controls are being filled
    QCheckBox *m_lineNumbers;
    QCheckBox *m_formFeed;
    QButtonGroup *m_colors;
    std::array<QSpinBox *, 4> m_margins{};
    LineFields m_header{};
    LineFields m_footer{};
    QComboBox *m_variable;
    QPushButton *m_insert;
    QLineEdit *m_lastField = nullptr;
};

} // namespace chrono_text
