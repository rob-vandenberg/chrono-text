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

#include "search/search_options.h"

#include <QSettings>

// --- Version ------------------------------------------------------------
// search_options.cpp 0.2.94

// --- Version history ----------------------------------------------------
// v0.2.94: Mark
// v0.2.73: Find in Files
// v0.1.66: Import and Export
// v0.1.50: Regular expressions
// v0.1.49: The text to put in
// v0.1.45: Initial release

namespace chrono_text {

namespace {

const QString textKey = QStringLiteral("search/text");
const QString replacementKey = QStringLiteral("search/replacement");
const QString backwardKey = QStringLiteral("search/backward");
const QString wholeWordKey = QStringLiteral("search/whole-word");
const QString matchCaseKey = QStringLiteral("search/match-case");
const QString wrapKey = QStringLiteral("search/wrap-around");
const QString modeKey = QStringLiteral("search/mode");
const QString dotKey = QStringLiteral("search/dot-matches-newline");
const QString filtersKey = QStringLiteral("search/filters");
const QString folderKey = QStringLiteral("search/folder");
const QString subFoldersKey = QStringLiteral("search/in-sub-folders");
const QString hiddenFoldersKey = QStringLiteral("search/in-hidden-folders");
const QString extendedMode = QStringLiteral("extended");
const QString bookmarksKey = QStringLiteral("search/mark-with-bookmarks");
const QString purgeKey = QStringLiteral("search/mark-purges");
const QString regularMode = QStringLiteral("regular-expression");
const QString normalMode = QStringLiteral("normal");
const QString transparencyKey = QStringLiteral("search/transparency");
const QString alwaysKey = QStringLiteral("search/transparency-always");
const QString opacityKey = QStringLiteral("search/opacity");

} // namespace

SearchOptions keptSearchOptions(const QSettings *settings)
{
    SearchOptions options;
    if (settings == nullptr)
        return options;
    options.text = settings->value(textKey).toString();
    options.replacement = settings->value(replacementKey).toString();
    options.isBackward = settings->value(backwardKey, options.isBackward).toBool();
    options.isWholeWord = settings->value(wholeWordKey, options.isWholeWord).toBool();
    options.matchesCase = settings->value(matchCaseKey, options.matchesCase).toBool();
    options.wrapsAround = settings->value(wrapKey, options.wrapsAround).toBool();
    if (settings->value(modeKey).toString() == extendedMode)
        options.mode = SearchMode::Extended;
    else if (settings->value(modeKey).toString() == regularMode)
        options.mode = SearchMode::RegularExpression;
    options.dotMatchesNewline = settings->value(dotKey, options.dotMatchesNewline).toBool();
    options.filters = settings->value(filtersKey).toString();
    options.folder = settings->value(folderKey).toString();
    options.isInSubFolders = settings->value(subFoldersKey, options.isInSubFolders).toBool();
    options.isInHiddenFolders = settings->value(hiddenFoldersKey, options.isInHiddenFolders).toBool();
    options.hasBookmarks = settings->value(bookmarksKey, options.hasBookmarks).toBool();
    options.purgesMarks = settings->value(purgeKey, options.purgesMarks).toBool();
    return options;
}

void keepSearchOptions(QSettings &settings, const SearchOptions &options)
{
    settings.setValue(textKey, options.text);
    settings.setValue(replacementKey, options.replacement);
    settings.setValue(filtersKey, options.filters);
    settings.setValue(folderKey, options.folder);
    keepSearchChoices(settings, options);
}

void keepSearchChoices(QSettings &settings, const SearchOptions &options)
{
    settings.setValue(backwardKey, options.isBackward);
    settings.setValue(wholeWordKey, options.isWholeWord);
    settings.setValue(matchCaseKey, options.matchesCase);
    settings.setValue(wrapKey, options.wrapsAround);
    settings.setValue(modeKey, options.mode == SearchMode::Extended            ? extendedMode
                               : options.mode == SearchMode::RegularExpression ? regularMode
                                                                               : normalMode);
    settings.setValue(dotKey, options.dotMatchesNewline);
    settings.setValue(subFoldersKey, options.isInSubFolders);
    settings.setValue(hiddenFoldersKey, options.isInHiddenFolders);
    settings.setValue(bookmarksKey, options.hasBookmarks);
    settings.setValue(purgeKey, options.purgesMarks);
}

WindowTransparency keptTransparency(const QSettings *settings)
{
    WindowTransparency transparency;
    if (settings == nullptr)
        return transparency;
    transparency.isOn = settings->value(transparencyKey, transparency.isOn).toBool();
    transparency.isAlways = settings->value(alwaysKey, transparency.isAlways).toBool();
    const int opacity = settings->value(opacityKey, transparency.opacity).toInt();
    if (opacity >= WindowTransparency::least && opacity <= WindowTransparency::most)
        transparency.opacity = opacity;
    return transparency;
}

void keepTransparency(QSettings &settings, const WindowTransparency &transparency)
{
    settings.setValue(transparencyKey, transparency.isOn);
    settings.setValue(alwaysKey, transparency.isAlways);
    settings.setValue(opacityKey, transparency.opacity);
}

} // namespace chrono_text
