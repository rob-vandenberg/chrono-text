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

#include <QObject>

class QSettings;
class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// text_scaling.h 1.0.137

// --- Version history ----------------------------------------------------
// v1.0.137: The standard level is +1
// v0.2.121: Initial release

namespace chrono_text {

class DocumentTabs;

// Text area scaling: one level for every tab and both areas, a number of points added to the size of every part of the text.
namespace text_scaling {
inline constexpr int least = -9;
inline constexpr int most = 9;
// The level of a first start and of View › Restore Default Zoom.
inline constexpr int standard = 1;
// The level kept with the settings; the standard level when there is none or it isn't a whole number from least to most.
int kept(const QSettings &settings);
void keep(QSettings &settings, int level);
} // namespace text_scaling

// Gives every text area the level, also one that comes later: a new tab, a moved tab and a clone. Zooming a text area
// itself, as Scintilla does with Ctrl and the mouse wheel, changes the level of all.
class TextScaling : public QObject
{
    Q_OBJECT

public:
    explicit TextScaling(DocumentTabs *tabs);

    int level() const { return m_level; }
    // Limited to least..most; every text area has it at once.
    void setLevel(int level);

signals:
    void levelChanged(int level);

private:
    void follow(ScintillaEditBase *textArea);
    void zoomed(ScintillaEditBase *textArea);

    DocumentTabs *m_tabs;
    int m_level = 0;
};

} // namespace chrono_text
