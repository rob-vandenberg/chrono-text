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

#include <QStringList>

#include <functional>

class QButtonGroup;
class QComboBox;
class QGroupBox;
class QLineEdit;
class QRadioButton;
class QSettings;
class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// column_editor.h 1.2.156

// --- Version history ----------------------------------------------------
// v1.2.156: On the shared CDialogWindow
// v1.0.133: Uses the Chrono C++ library
// v0.1.66: Import and Export
// v0.0.26: Initial release

namespace chrono_text {

// Edit › Column Editor...: "Column / Multi-Selection Editor" inserts a text or a sequence of numbers on many rows at
// once. It is not modal; OK inserts into the text area `target` gives at that moment, and closes it. The values are
// kept in `settings` between starts (none kept without settings).
// What the Column Editor remembers of the last time, but for the text that was put in.
struct ColumnChoices {
    bool putsNumbers = false;
    QString initial;
    QString increase;
    QString repeat;
    int leading = 0;  // the place in its list
    int format = 0;
    bool isUpperCase = false;
    bool operator==(const ColumnChoices &) const = default;
};

ColumnChoices keptColumnChoices(const QSettings *settings);
void keepColumnChoices(QSettings &settings, const ColumnChoices &choices);

class ColumnEditor : public CDialogWindow
{
    Q_OBJECT

public:
    ColumnEditor(QSettings *settings, std::function<ScintillaEditBase *()> target, QWidget *parent = nullptr);

    // Inserts the texts `textsFor(count)` gives: at each row of a column or each of several selections, replacing
    // what is selected and leaving them selected around the inserted text; otherwise from the caret's line to the
    // last line, at the caret's column, padding short lines with spaces. One undo step.
    static void insertAtEachRow(ScintillaEditBase *textArea, const std::function<QStringList(int count)> &textsFor);

    // The last balloon shown on a field that did not read, and that field; empty and null when none was.
    QString balloonText() const;
    QLineEdit *balloonField() const;

private:
    void accept() override;
    void showChosen();
    void load();
    void save() const;
    void showBalloon(QLineEdit *field, const QString &text);

    QSettings *m_settings;
    std::function<ScintillaEditBase *()> m_target;
    QRadioButton *m_textMode;
    QRadioButton *m_numberMode;
    QLineEdit *m_text;
    QLineEdit *m_initial;
    QLineEdit *m_increase;
    QLineEdit *m_repeat;
    QComboBox *m_leading;
    QGroupBox *m_format;
    QButtonGroup *m_formats;
    QComboBox *m_letters;
    QString m_balloonText;
    QLineEdit *m_balloonField = nullptr;
};

} // namespace chrono_text
