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

#include "search_results/found_file.h"

#include "documents/document.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

// --- Version ------------------------------------------------------------
// found_file.cpp 0.2.83

// --- Version history ----------------------------------------------------
// v0.2.83: Documents with two text areas
// v0.2.72: Initial release

namespace chrono_text {

void FoundFile::follow(Document *document, bool isSure)
{
    if (m_document != nullptr)
        disconnect(m_document, nullptr, this, nullptr);
    m_document = document;
    m_isSure = isSure;
    connect(document, &Document::modified, this,
            [this](Scintilla::ModificationFlags type, Scintilla::Position place, Scintilla::Position length) {
                const bool isInsert = Scintilla::FlagSet(type, Scintilla::ModificationFlags::InsertText);
                if (!isInsert && !Scintilla::FlagSet(type, Scintilla::ModificationFlags::DeleteText))
                    return;
                const auto whole = m_document == nullptr ? 0 : m_document->textArea()->send(SCI_GETLENGTH);
                // The file is read again: the places stay as they were, for what they are worth then.
                if (whole == (isInsert ? length : 0)) {
                    m_isSure = false;
                    return;
                }
                if (m_hasPlaces)
                    change({place, length, isInsert});
                else
                    m_changes.push_back({place, length, isInsert});
            });
    connect(document, &QObject::destroyed, this, [this] { m_isSure = false; });
}

void FoundFile::setPlaces(std::vector<text_search::Position> places)
{
    m_places.set(std::move(places));
    m_hasPlaces = true;
    for (const Change &each : m_changes)
        change(each);
    m_changes.clear();
}

void FoundFile::change(const Change &change)
{
    if (change.isInsert)
        m_places.insert(change.place, change.length);
    else
        m_places.remove(change.place, change.length);
}

} // namespace chrono_text
