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

#include <QColor>
#include <QString>

#include <optional>
#include <vector>

// --- Version ------------------------------------------------------------
// own_parts.h 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v1.2.160: Files with clear names and places
// v0.2.101: The colors of a part that is switched off
// v0.2.99: Initial release

namespace chrono_text {

struct TextTheme;

// Parts of the text area that only this program's themes can have. A theme without such a part, or with its colour switched
// off, leaves it as the program draws it by itself: that is in text() and background(), never the colour of normal text.
namespace own_parts {

struct Part {
    QString name;                 // in the theme file
    QString after;                // the part it stands behind in the list of parts
    bool hasBackground = false;
    bool hasText = true;
};

extern const QString bookmarkSign;  // the text colour is its edge, the background what is inside
extern const QString hiddenArrows;
extern const QString foldedLine;
extern const QString links;
extern const QString list;
extern const QString chosenInList;
extern const QString box;
extern const QString parameterInBox;
extern const QString inputMethod;
// Of two files that are compared: the text colour is that of the sign in the margin.
extern const QString compareAdded;
extern const QString compareRemoved;
extern const QString compareChanged;
extern const QString compareMoved;
extern const QString compareWords;  // of a changed line, only a background
extern const QString compareSpace;  // where the other text has lines; the text colour is that of its pattern
const std::vector<Part> &all();
// Null when it is no such part.
const Part *find(const QString &name);

// What the theme itself gives; empty when it gives nothing.
std::optional<QColor> ownText(const TextTheme &theme, const QString &name);
std::optional<QColor> ownBackground(const TextTheme &theme, const QString &name);
// What the part has without a colour of the theme.
QColor textWithout(const TextTheme &theme, const QString &name);
QColor backgroundWithout(const TextTheme &theme, const QString &name);
// The colours in use.
QColor text(const TextTheme &theme, const QString &name);
QColor background(const TextTheme &theme, const QString &name);

} // namespace own_parts

} // namespace chrono_text
