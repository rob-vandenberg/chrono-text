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

#include "highlights/bracket_lights.h"
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "highlights/bracket_light.h"

#include <ScintillaEditBase.h>

// --- Version ------------------------------------------------------------
// bracket_lights.cpp 0.2.95

// --- Version history ----------------------------------------------------
// v0.2.95: Initial release

namespace chrono_text {

BracketLights::BracketLights(DocumentTabs *tabs, QObject *parent)
    : QObject(parent)
    , m_tabs(tabs)
{
    connect(m_tabs, &DocumentTabs::currentChanged, this, &BracketLights::follow);
    connect(m_tabs, &DocumentTabs::otherChanged, this, &BracketLights::follow);
    // Its language or its limits can be others.
    connect(m_tabs, &DocumentTabs::documentChanged, this, [](const Document *document) {
        for (const ScintillaEditBase *area : document->textAreas()) {
            if (auto *light = area->findChild<BracketLight *>(Qt::FindDirectChildrenOnly))
                light->renew();
        }
    });
    follow();
}

void BracketLights::follow()
{
    for (const int area : {m_tabs->areaInUse(), 1 - m_tabs->areaInUse()}) {
        Document *document = m_tabs->currentIn(area);
        if (document == nullptr)
            continue;
        for (ScintillaEditBase *each : document->textAreas()) {
            if (each->findChild<BracketLight *>(Qt::FindDirectChildrenOnly) == nullptr)
                new BracketLight(document, each);
        }
    }
}

} // namespace chrono_text
