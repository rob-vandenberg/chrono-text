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

#include "search/find_settings.h"

#include <QSettings>
#include <QStringList>

// --- Version ------------------------------------------------------------
// find_settings.cpp 0.2.76

// --- Version history ----------------------------------------------------
// v0.2.76: Comments, inserting, clipboard, On Selection, Paste Special and Read-Only
// v0.2.73: Find in Files
// v0.2.72: The list of search results
// v0.1.57: Replacing without a question or without going on, expressions backward, and how much is remembered
// v0.1.45: Initial release

namespace chrono_text {

namespace {

const QString selectionKey = QStringLiteral("search/start-with-selection");
const QString wordKey = QStringLiteral("search/start-with-word");
const QString longestKey = QStringLiteral("search/longest-start");
const QString searchInKey = QStringLiteral("search/selection-to-search-in");
const QString monospacedKey = QStringLiteral("search/monospaced");
const QString matchesKey = QStringLiteral("search/show-all-matches");
const QString asksKey = QStringLiteral("search/ask-before-replacing-in-all");
const QString staysKey = QStringLiteral("search/stay-after-replace");
const QString backwardKey = QStringLiteral("search/expressions-backward");
const QString oneResultKey = QStringLiteral("search/one-result-per-line");
const QString engineKey = QStringLiteral("search/internet-engine");
const QString ownAddressKey = QStringLiteral("search/internet-address");
const QStringList engineNames{QStringLiteral("duckduckgo"), QStringLiteral("google"), QStringLiteral("yahoo"), QStringLiteral("stackoverflow"), QStringLiteral("own")};
const QString staysOpenKey = QStringLiteral("search/stay-open-after-find-all");
const QString rememberedTextsKey = QStringLiteral("search/remembered-texts");
const QString rememberedReplacementsKey = QStringLiteral("search/remembered-replacements");
const QString rememberedFiltersKey = QStringLiteral("search/remembered-filters");
const QString rememberedFoldersKey = QStringLiteral("search/remembered-folders");
const QString currentFolderKey = QStringLiteral("search/start-in-current-folder");
const QString savedFilesKey = QStringLiteral("search/search-saved-files");

} // namespace

FindSettings keptFindSettings(const QSettings *settings)
{
    FindSettings find;
    if (settings == nullptr)
        return find;
    const auto take = [settings](const QString &key, bool &value) { value = settings->value(key, value).toBool(); };
    const auto takeBetween = [settings](const QString &key, int &value, int least, int most) {
        bool isNumber = false;
        const int kept = settings->value(key, value).toInt(&isNumber);
        if (isNumber && kept >= least && kept <= most)
            value = kept;
    };
    const auto takeNumber = [&takeBetween](const QString &key, int &value) { takeBetween(key, value, FindSettings::fewestCharacters, FindSettings::mostCharacters); };
    take(selectionKey, find.startsWithSelection);
    take(wordKey, find.startsWithWord);
    takeNumber(longestKey, find.longestStart);
    takeNumber(searchInKey, find.selectionToSearchIn);
    take(monospacedKey, find.isMonospaced);
    take(matchesKey, find.showsAllMatches);
    take(asksKey, find.asksBeforeReplacingInAll);
    take(staysKey, find.staysAfterReplace);
    take(backwardKey, find.searchesExpressionsBackward);
    take(oneResultKey, find.hasOneResultPerRow);
    take(staysOpenKey, find.staysOpenAfterFindAll);
    takeBetween(rememberedTextsKey, find.rememberedTexts, 0, FindSettings::mostRemembered);
    takeBetween(rememberedReplacementsKey, find.rememberedReplacements, 0, FindSettings::mostRemembered);
    takeBetween(rememberedFiltersKey, find.rememberedFilters, 0, FindSettings::mostRemembered);
    takeBetween(rememberedFoldersKey, find.rememberedFolders, 0, FindSettings::mostRemembered);
    take(currentFolderKey, find.startsInCurrentFolder);
    take(savedFilesKey, find.searchesSavedFiles);
    const qsizetype engine = engineNames.indexOf(settings->value(engineKey).toString());
    if (engine >= 0)
        find.searchEngine = static_cast<FindSettings::SearchEngine>(engine);
    find.ownSearchAddress = settings->value(ownAddressKey).toString();
    return find;
}

void keepFindSettings(QSettings &settings, const FindSettings &find)
{
    settings.setValue(selectionKey, find.startsWithSelection);
    settings.setValue(wordKey, find.startsWithWord);
    settings.setValue(longestKey, find.longestStart);
    settings.setValue(searchInKey, find.selectionToSearchIn);
    settings.setValue(monospacedKey, find.isMonospaced);
    settings.setValue(matchesKey, find.showsAllMatches);
    settings.setValue(asksKey, find.asksBeforeReplacingInAll);
    settings.setValue(staysKey, find.staysAfterReplace);
    settings.setValue(backwardKey, find.searchesExpressionsBackward);
    settings.setValue(oneResultKey, find.hasOneResultPerRow);
    settings.setValue(staysOpenKey, find.staysOpenAfterFindAll);
    settings.setValue(rememberedTextsKey, find.rememberedTexts);
    settings.setValue(rememberedReplacementsKey, find.rememberedReplacements);
    settings.setValue(rememberedFiltersKey, find.rememberedFilters);
    settings.setValue(rememberedFoldersKey, find.rememberedFolders);
    settings.setValue(currentFolderKey, find.startsInCurrentFolder);
    settings.setValue(savedFilesKey, find.searchesSavedFiles);
    settings.setValue(engineKey, engineNames.at(static_cast<qsizetype>(find.searchEngine)));
    settings.setValue(ownAddressKey, find.ownSearchAddress);
}

} // namespace chrono_text
