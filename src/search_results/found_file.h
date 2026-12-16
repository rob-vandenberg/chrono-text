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

#include "documents/document.h"
#include "search_results/moving_places.h"

#include <QObject>
#include <QPointer>
#include <QString>

// --- Version ------------------------------------------------------------
// found_file.h 0.2.72

// --- Version history ----------------------------------------------------
// v0.2.72: Initial release

namespace chrono_text {

// A file or a new tab with search results. While its tab is open, the results move along with the text, also from before
// they are known.
class FoundFile : public QObject
{
    Q_OBJECT

public:
    FoundFile(QString name, QString path) : m_name(std::move(name)), m_path(std::move(path)) {}

    const QString &name() const { return m_name; }  // the full path, or the name of a new tab
    const QString &path() const { return m_path; }  // empty for a new tab
    Document *document() const { return m_document; }
    // `isSure`: the results were found in this very text.
    void follow(Document *document, bool isSure);
    // Whether the places are right; else the file can be another one than it was.
    bool isSure() const { return m_isSure; }

    void setPlaces(std::vector<text_search::Position> places);
    std::vector<int> shownAt;  // see FoundText
    text_search::Range place(int hit) const { return m_places.at(static_cast<std::size_t>(hit)); }

private:
    struct Change {
        text_search::Position place;
        text_search::Position length;
        bool isInsert;
    };
    void change(const Change &change);

    QString m_name;
    QString m_path;
    QPointer<Document> m_document;
    MovingPlaces m_places;
    bool m_hasPlaces = false;
    bool m_isSure = false;
    std::vector<Change> m_changes;  // made before the places were known
};

} // namespace chrono_text
