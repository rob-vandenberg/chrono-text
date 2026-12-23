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
#include "macro_runs.h"

#include <QString>

class QComboBox;
class QLabel;
class QPushButton;
class QRadioButton;
class QSpinBox;
class QSettings;

// --- Version ------------------------------------------------------------
// run_macro_window.h 1.2.156

// --- Version history ----------------------------------------------------
// v1.2.156: On the shared CDialogWindow
// v1.0.133: Uses the Chrono C++ library
// v0.2.107: Initial release

namespace chrono_text {

class Macros;

// Macro › Run a Macro Multiple Times...: which macro, and how often. It stays open.
class RunMacroWindow : public CDialogWindow
{
    Q_OBJECT

public:
    RunMacroWindow(const Macros &macros, QSettings *settings, QWidget *parent);

    // Nothing can run while a macro is recorded.
    void setRecording(bool isRecording);

signals:
    // `id` of the saved macro; empty: the last recording.
    void runAsked(const QString &id, const MacroRuns &runs);

private:
    void accept() override;
    void showMacros();
    void showUsable();
    void setTexts();

    const Macros &m_macros;
    bool m_isRecording = false;
    QLabel *m_macroLabel;
    QComboBox *m_macro;
    QRadioButton *m_byNumber;
    QSpinBox *m_times;
    QLabel *m_timesLabel;
    QRadioButton *m_untilEnd;
    QPushButton *m_run;
};

} // namespace chrono_text
