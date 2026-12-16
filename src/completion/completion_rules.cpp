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

#include "completion/completion_rules.h"

#include <QSettings>
#include <QStringList>

#include <algorithm>

// --- Version ------------------------------------------------------------
// completion_rules.cpp 0.2.79

// --- Version history ----------------------------------------------------
// v0.2.79: Initial release

namespace chrono_text {

namespace {

const QStringList signs{QStringLiteral("("), QStringLiteral("["), QStringLiteral("{"), QStringLiteral("\""), QStringLiteral("'")};
const QStringList closingSigns{QStringLiteral(")"), QStringLiteral("]"), QStringLiteral("}"), QStringLiteral("\""), QStringLiteral("'")};
const QStringList signNames{QStringLiteral("parenthesis"), QStringLiteral("bracket"), QStringLiteral("brace"), QStringLiteral("quote"), QStringLiteral("apostrophe")};
const QStringList kindNames{QStringLiteral("functions"), QStringLiteral("words"), QStringLiteral("both")};
const QString kindKey = QStringLiteral("completion/kind");
const QString fromKey = QStringLiteral("completion/from-character");

// Every tick with its key.
template<typename Rules, typename Use>
void forEachTick(Rules &rules, const Use &use)
{
    use(QStringLiteral("completion/suggests"), rules.suggests);
    use(QStringLiteral("completion/ignores-numbers"), rules.ignoresNumbers);
    use(QStringLiteral("completion/short-list"), rules.hasShortList);
    use(QStringLiteral("completion/inserts-with-tab"), rules.insertsWithTab);
    use(QStringLiteral("completion/inserts-with-enter"), rules.insertsWithEnter);
    use(QStringLiteral("completion/shows-parameters"), rules.showsParameters);
    use(QStringLiteral("completion/closes-tags"), rules.closesTags);
    for (std::size_t sign = 0; sign < rules.closes.size(); ++sign)
        use(QStringLiteral("completion/closes-") + signNames[static_cast<qsizetype>(sign)], rules.closes[sign]);
}

QString pairKey(std::size_t pair, const char *side)
{
    return QStringLiteral("completion/pair-%1-%2").arg(pair + 1).arg(QLatin1String(side));
}

} // namespace

QString CompletionRules::closingOf(const QString &opening) const
{
    if (opening.isEmpty())
        return {};
    for (const Pair &pair : ownPairs) {
        if (pair.open == opening && !pair.close.isEmpty())
            return pair.close;
    }
    const qsizetype sign = signs.indexOf(opening);
    return sign >= 0 && closes[static_cast<std::size_t>(sign)] ? closingSigns[sign] : QString();
}

CompletionRules keptCompletionRules(const QSettings *settings)
{
    CompletionRules rules;
    if (settings == nullptr)
        return rules;
    forEachTick(rules, [settings](const QString &key, bool &value) { value = settings->value(key, value).toBool(); });
    const qsizetype kind = kindNames.indexOf(settings->value(kindKey).toString());
    if (kind >= 0)
        rules.kind = static_cast<CompletionRules::Kind>(kind);
    const int from = settings->value(fromKey, rules.fromCharacter).toInt();
    if (from >= 1 && from <= CompletionRules::mostCharacters)
        rules.fromCharacter = from;
    for (std::size_t pair = 0; pair < rules.ownPairs.size(); ++pair)
        rules.ownPairs[pair] = {settings->value(pairKey(pair, "open")).toString().left(1), settings->value(pairKey(pair, "close")).toString().left(1)};
    return rules;
}

void keepCompletionRules(QSettings &settings, const CompletionRules &rules)
{
    forEachTick(rules, [&settings](const QString &key, const bool &value) { settings.setValue(key, value); });
    settings.setValue(kindKey, kindNames.at(static_cast<qsizetype>(rules.kind)));
    settings.setValue(fromKey, rules.fromCharacter);
    for (std::size_t pair = 0; pair < rules.ownPairs.size(); ++pair) {
        settings.setValue(pairKey(pair, "open"), rules.ownPairs[pair].open);
        settings.setValue(pairKey(pair, "close"), rules.ownPairs[pair].close);
    }
}

} // namespace chrono_text
