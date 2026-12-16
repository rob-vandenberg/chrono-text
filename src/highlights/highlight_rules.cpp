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

#include "highlights/highlight_rules.h"

#include <QSettings>

// --- Version ------------------------------------------------------------
// highlight_rules.cpp 0.2.94

// --- Version history ----------------------------------------------------
// v0.2.94: Mark
// v0.2.83: The same word in the other area
// v0.2.71: Initial release

namespace chrono_text {

namespace {

const QString sameWordKey = QStringLiteral("editor/same-word");
const QString sameWordCaseKey = QStringLiteral("editor/same-word-matches-case");
const QString sameWordWholeKey = QStringLiteral("editor/same-word-whole");
const QString sameWordFindKey = QStringLiteral("editor/same-word-as-in-find");
const QString sameWordOtherKey = QStringLiteral("editor/same-word-in-other-view");
const QString marksCaseKey = QStringLiteral("editor/mark-all-matches-case");
const QString marksWholeKey = QStringLiteral("editor/mark-all-whole");
const QString tagsKey = QStringLiteral("editor/matching-tags");
const QString attributesKey = QStringLiteral("editor/matching-tags-attributes");
const QString zonesKey = QStringLiteral("editor/matching-tags-in-zones");
const QString linksKey = QStringLiteral("editor/links");
const QString underlineKey = QStringLiteral("editor/links-underlined");
const QString boxKey = QStringLiteral("editor/links-in-box");
const QString extraLinksKey = QStringLiteral("editor/links-extra-types");

} // namespace

HighlightRules keptHighlightRules(const QSettings *settings)
{
    HighlightRules rules;
    if (settings == nullptr)
        return rules;
    const auto take = [settings](const QString &key, bool &value) { value = settings->value(key, value).toBool(); };
    take(sameWordKey, rules.showsSameWord);
    take(sameWordCaseKey, rules.sameWordMatchesCase);
    take(sameWordWholeKey, rules.sameWordIsWhole);
    take(sameWordFindKey, rules.sameWordIsAsInFind);
    take(sameWordOtherKey, rules.sameWordIsInOther);
    take(marksCaseKey, rules.marksMatchCase);
    take(marksWholeKey, rules.marksWholeWords);
    take(tagsKey, rules.showsTags);
    take(attributesKey, rules.showsAttributes);
    take(zonesKey, rules.looksInZones);
    take(linksKey, rules.showsLinks);
    take(underlineKey, rules.underlinesLinks);
    take(boxKey, rules.boxesLinks);
    rules.extraLinkTypes = settings->value(extraLinksKey).toString().left(HighlightRules::mostLinkTypes);
    return rules;
}

void keepHighlightRules(QSettings &settings, const HighlightRules &rules)
{
    settings.setValue(sameWordKey, rules.showsSameWord);
    settings.setValue(sameWordCaseKey, rules.sameWordMatchesCase);
    settings.setValue(sameWordWholeKey, rules.sameWordIsWhole);
    settings.setValue(sameWordFindKey, rules.sameWordIsAsInFind);
    settings.setValue(sameWordOtherKey, rules.sameWordIsInOther);
    settings.setValue(marksCaseKey, rules.marksMatchCase);
    settings.setValue(marksWholeKey, rules.marksWholeWords);
    settings.setValue(tagsKey, rules.showsTags);
    settings.setValue(attributesKey, rules.showsAttributes);
    settings.setValue(zonesKey, rules.looksInZones);
    settings.setValue(linksKey, rules.showsLinks);
    settings.setValue(underlineKey, rules.underlinesLinks);
    settings.setValue(boxKey, rules.boxesLinks);
    settings.setValue(extraLinksKey, rules.extraLinkTypes);
}

} // namespace chrono_text
