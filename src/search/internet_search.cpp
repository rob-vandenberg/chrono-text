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

#include "search/internet_search.h"

// --- Version ------------------------------------------------------------
// internet_search.cpp 0.2.76

// --- Version history ----------------------------------------------------
// v0.2.76: Initial release

namespace chrono_text {

QUrl internetSearch(const FindSettings &settings, const QString &words)
{
    const QString word = QStringLiteral("$(CURRENT_WORD)");
    QString address;
    switch (settings.searchEngine) {
    case FindSettings::SearchEngine::DuckDuckGo:
        address = QStringLiteral("https://duckduckgo.com/?q=") + word;
        break;
    case FindSettings::SearchEngine::Google:
        address = QStringLiteral("https://www.google.com/search?q=") + word;
        break;
    case FindSettings::SearchEngine::Yahoo:
        address = QStringLiteral("https://search.yahoo.com/search?p=") + word;
        break;
    case FindSettings::SearchEngine::StackOverflow:
        address = QStringLiteral("https://stackoverflow.com/search?q=") + word;
        break;
    case FindSettings::SearchEngine::OwnAddress:
        address = settings.ownSearchAddress.trimmed();
        break;
    }
    const bool isWeb = address.startsWith(QStringLiteral("http://"), Qt::CaseInsensitive) || address.startsWith(QStringLiteral("https://"), Qt::CaseInsensitive);
    if (!isWeb)
        return {};
    address.replace(word, QString::fromLatin1(QUrl::toPercentEncoding(words)));
    const QUrl url(address, QUrl::TolerantMode);
    return url.host().isEmpty() ? QUrl() : url;
}

} // namespace chrono_text
