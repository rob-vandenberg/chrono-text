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

#include "documents/editing_rules.h"

#include "documents/languages.h"

#include <QSettings>
#include <QStringList>

#include <optional>


// --- Version ------------------------------------------------------------
// editing_rules.cpp 0.2.80

// --- Version history ----------------------------------------------------
// v0.2.80: Fold and unfold with the same command
// v0.2.77: Several selections, automatic indent, and selecting between two characters
// v0.2.76: Comments, inserting, clipboard, On Selection, Paste Special and Read-Only
// v0.1.57: Control characters
// v0.1.43: Initial release

namespace chrono_text {

namespace {

constexpr int spacesBit = 128;

const QString ctrlClickKey = QStringLiteral("editor/ctrl-click-adds-caret");
const QString columnCaretsKey = QStringLiteral("editor/column-becomes-carets");
const QString pastLineEndKey = QStringLiteral("editor/caret-past-line-end");
const QString pastLastLineKey = QStringLiteral("editor/scroll-past-last-line");
const QString wholeLineKey = QStringLiteral("editor/copy-whole-line");
const QString rightClickKey = QStringLiteral("editor/right-click-keeps-selection");
const QString dragKey = QStringLiteral("editor/drag-selection");
const QString wordCharactersKey = QStringLiteral("editor/extra-word-characters");
const QString openingKey = QStringLiteral("editor/select-between-opening");
const QString closingKey = QStringLiteral("editor/select-between-closing");
const QString acrossLinesKey = QStringLiteral("editor/select-between-across-lines");
const QString controlKey = QStringLiteral("editor/control-characters-kept-out");
const QString foldCommandsKey = QStringLiteral("editor/fold-commands-switch");
const QString timeFirstKey = QStringLiteral("editor/insert-time-first");
const QString dateFormatKey = QStringLiteral("editor/insert-date-format");
const QString automaticIndentKey = QStringLiteral("editor/automatic-indent");
const QStringList automaticNames{QStringLiteral("none"), QStringLiteral("basic"), QStringLiteral("advanced")};
const QString generalIndentKey = QStringLiteral("editor/indent");
const QString ownIndentsKey = QStringLiteral("editor/indent-per-language");

bool isInLimits(int size)
{
    return size >= Indent::smallest && size <= Indent::largest;
}

// Kept as "spaces,4,false".
QString written(const Indent &indent)
{
    return QStringLiteral("%1,%2,%3").arg(indent.hasSpaces ? QStringLiteral("spaces") : QStringLiteral("tab")).arg(indent.size)
        .arg(indent.backspaceRemovesIt ? QStringLiteral("true") : QStringLiteral("false"));
}

std::optional<Indent> readIndent(const QString &text)
{
    const QStringList parts = text.split(QLatin1Char(','));
    constexpr qsizetype partCount = 3;
    if (parts.size() != partCount || !isInLimits(parts[1].toInt()))
        return std::nullopt;
    return Indent{parts[0] == QStringLiteral("spaces"), parts[1].toInt(), parts[2] == QStringLiteral("true")};
}

} // namespace

const Indent &Indentation::of(const QString &language) const
{
    const auto found = own.find(language);
    return found == own.end() ? general : found->second;
}

Indentation defaultIndentation()
{
    Indentation indentation;
    for (const languages::Extensions &language : languages::extensionsFromFile()) {
        if (!language.tabSettings)
            continue;
        const int size = *language.tabSettings & ~spacesBit;
        if (*language.tabSettings > 0 && isInLimits(size))
            indentation.own[language.name] = Indent{(*language.tabSettings & spacesBit) != 0, size, false};
    }
    return indentation;
}

TypingRules keptTypingRules(const QSettings *settings)
{
    TypingRules rules;
    if (settings == nullptr)
        return rules;
    const auto take = [settings](const QString &key, bool &value) { value = settings->value(key, value).toBool(); };
    take(ctrlClickKey, rules.ctrlClickAddsCaret);
    take(controlKey, rules.keepsControlCharactersOut);
    take(columnCaretsKey, rules.columnBecomesCarets);
    take(pastLineEndKey, rules.caretGoesPastLineEnd);
    take(pastLastLineKey, rules.scrollsPastLastLine);
    take(wholeLineKey, rules.copiesWholeLine);
    take(rightClickKey, rules.keepsSelectionOnRightClick);
    take(dragKey, rules.dragsSelection);
    rules.extraWordCharacters = settings->value(wordCharactersKey).toString().left(TypingRules::mostWordCharacters);
    rules.openingCharacter = settings->value(openingKey, rules.openingCharacter).toString().left(1);
    rules.closingCharacter = settings->value(closingKey, rules.closingCharacter).toString().left(1);
    take(acrossLinesKey, rules.selectsAcrossLines);
    take(timeFirstKey, rules.insertsTimeFirst);
    take(foldCommandsKey, rules.foldCommandsSwitch);
    rules.dateFormat = settings->value(dateFormatKey, rules.dateFormat).toString();
    return rules;
}

void keepTypingRules(QSettings &settings, const TypingRules &rules)
{
    settings.setValue(ctrlClickKey, rules.ctrlClickAddsCaret);
    settings.setValue(controlKey, rules.keepsControlCharactersOut);
    settings.setValue(columnCaretsKey, rules.columnBecomesCarets);
    settings.setValue(pastLineEndKey, rules.caretGoesPastLineEnd);
    settings.setValue(pastLastLineKey, rules.scrollsPastLastLine);
    settings.setValue(wholeLineKey, rules.copiesWholeLine);
    settings.setValue(rightClickKey, rules.keepsSelectionOnRightClick);
    settings.setValue(dragKey, rules.dragsSelection);
    settings.setValue(wordCharactersKey, rules.extraWordCharacters);
    settings.setValue(openingKey, rules.openingCharacter);
    settings.setValue(closingKey, rules.closingCharacter);
    settings.setValue(acrossLinesKey, rules.selectsAcrossLines);
    settings.setValue(timeFirstKey, rules.insertsTimeFirst);
    settings.setValue(foldCommandsKey, rules.foldCommandsSwitch);
    settings.setValue(dateFormatKey, rules.dateFormat);
}

Indentation keptIndentation(const QSettings *settings)
{
    Indentation indentation = defaultIndentation();
    if (settings == nullptr)
        return indentation;
    const qsizetype automatic = automaticNames.indexOf(settings->value(automaticIndentKey).toString());
    if (automatic >= 0)
        indentation.automatic = static_cast<AutomaticIndent>(automatic);
    indentation.general = readIndent(settings->value(generalIndentKey).toString()).value_or(indentation.general);
    if (!settings->contains(ownIndentsKey))
        return indentation;
    // Once kept, the list holds every language with its own indentation: one that is not in it uses the general one.
    indentation.own.clear();
    for (const QString &entry : settings->value(ownIndentsKey).toStringList()) {
        const qsizetype split = entry.indexOf(QLatin1Char('='));
        if (split <= 0)
            continue;
        if (const std::optional<Indent> indent = readIndent(entry.mid(split + 1)))
            indentation.own[entry.left(split)] = *indent;
    }
    return indentation;
}

void keepIndentation(QSettings &settings, const Indentation &indentation)
{
    settings.setValue(automaticIndentKey, automaticNames.at(static_cast<qsizetype>(indentation.automatic)));
    settings.setValue(generalIndentKey, written(indentation.general));
    QStringList own;
    for (const auto &[language, indent] : indentation.own)
        own.append(language + QLatin1Char('=') + written(indent));
    settings.setValue(ownIndentsKey, own);
}

} // namespace chrono_text
