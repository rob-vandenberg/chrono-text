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

#include <QList>

#include <optional>

class QPushButton;
class QRadioButton;

// --- Version ------------------------------------------------------------
// theme_target_dialog.h 2.0.196

// --- Version history ----------------------------------------------------
// v2.0.196: Initial release

namespace chrono_text {

// The program that an exported theme is for: it decides the format of the file.
enum class ThemeTarget { ChronoText, ReferenceProgram, VsCode };

// Asks for which program a theme is exported.
class ThemeTargetDialog : public CDialogWindow
{
    Q_OBJECT

public:
    explicit ThemeTargetDialog(QWidget *parent);

    // None when the user cancels.
    static std::optional<ThemeTarget> ask(QWidget *parent);

    ThemeTarget target() const;
    QRadioButton *choice(ThemeTarget target) const { return m_choices[static_cast<int>(target)]; }
    QPushButton *exportButton() const { return m_export; }

private:
    QList<QRadioButton *> m_choices;  // in the order of ThemeTarget
    QPushButton *m_export;
};

} // namespace chrono_text
