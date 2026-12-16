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

// --- Version ------------------------------------------------------------
// bracket_lights.h 0.2.95

// --- Version history ----------------------------------------------------
// v0.2.95: Initial release

namespace chrono_text {

class BracketLight;
class Document;
class DocumentTabs;

// Gives every text area that shows a light for its brackets.
class BracketLights : public QObject
{
    Q_OBJECT

public:
    BracketLights(DocumentTabs *tabs, QObject *parent);

private:
    void follow();

    DocumentTabs *m_tabs;
};

} // namespace chrono_text
