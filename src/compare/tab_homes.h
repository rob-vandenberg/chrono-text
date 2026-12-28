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

#include "documents/document_tabs.h"

#include <QPointer>

#include <array>
#include <vector>

// --- Version ------------------------------------------------------------
// tab_homes.h 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

namespace chrono_text {

// Where tabs belong that stand elsewhere while they are compared.
class TabHomes
{
public:
    // Before the first tab goes elsewhere: whether the user had two areas.
    void start(bool isSplit) { m_isSplit = isSplit; }
    // `lists`: how the tabs stand by the user's choice now.
    void remember(Document *document, const DocumentTabs::Lists &lists);
    void forget(const Document *document);
    bool isEmpty() const { return m_homes.empty(); }

    // The tabs as they stand now, with each remembered one back in its area, beside the tabs that it stood beside.
    DocumentTabs::Lists back(DocumentTabs::Lists now) const;

private:
    using Row = std::vector<QPointer<Document>>;
    struct Home {
        QPointer<Document> document;
        std::size_t area = 0;
        Row row;
        std::size_t place = 0;
    };
    std::vector<Home> m_homes;
    bool m_isSplit = true;
};

} // namespace chrono_text
