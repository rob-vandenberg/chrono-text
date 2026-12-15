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

#include "documents/language_settings.h"

#include "documents/languages.h"

#include <QSettings>

// --- Version ------------------------------------------------------------
// language_settings.cpp 0.1.63

// --- Version history ----------------------------------------------------
// v0.1.63: The user's own keywords and extensions
// v0.1.56: Initial release

namespace chrono_text {

namespace {

const QString hiddenKey = QStringLiteral("languages/hidden");
const QString compactKey = QStringLiteral("languages/compact");
const QString backslashKey = QStringLiteral("languages/sql-backslash-escapes");
const QString extensionsKey = QStringLiteral("languages/own-extensions");  // "extension language", the last added last
const QString keywordsKey = QStringLiteral("languages/own-keywords/%1-%2");  // language and list

} // namespace

LanguageSettings keptLanguageSettings(const QSettings *settings)
{
    LanguageSettings kept;
    if (settings == nullptr)
        return kept;
    const QStringList hidden = settings->value(hiddenKey).toStringList();
    for (const LanguageInfo &language : languages::all()) {
        if (language.name != languages::normal && hidden.contains(language.name))
            kept.hidden.append(language.name);
    }
    kept.isCompact = settings->value(compactKey, kept.isCompact).toBool();
    kept.sqlHasBackslashEscapes = settings->value(backslashKey, kept.sqlHasBackslashEscapes).toBool();
    for (const QString &line : settings->value(extensionsKey).toStringList()) {
        const QStringList parts = line.split(QLatin1Char(' '));
        if (parts.size() == 2 && languages::find(parts.last()) != nullptr && own_words::typedExtensions(parts.first()) == QStringList(parts.first()))
            kept.extensions.push_back({parts.first(), parts.last()});
    }
    for (const LanguageInfo &language : languages::all()) {
        for (const QString &list : own_words::listsOf(language.name))
            own_words::setKeywords(kept.keywords, language.name, list, settings->value(keywordsKey.arg(language.name, list)).toString());
    }
    return kept;
}

void keepLanguageSettings(QSettings &settings, const LanguageSettings &languages)
{
    settings.setValue(hiddenKey, languages.hidden);
    settings.setValue(compactKey, languages.isCompact);
    settings.setValue(backslashKey, languages.sqlHasBackslashEscapes);
    QStringList extensions;
    for (const own_words::Extension &each : languages.extensions)
        extensions.append(each.extension + QLatin1Char(' ') + each.language);
    if (extensions.isEmpty())
        settings.remove(extensionsKey);
    else
        settings.setValue(extensionsKey, extensions);
    for (const LanguageInfo &language : languages::all()) {
        for (const QString &list : own_words::listsOf(language.name)) {
            const QString key = keywordsKey.arg(language.name, list);
            const QString words = own_words::keywordsOf(languages.keywords, language.name, list);
            if (!words.isEmpty())
                settings.setValue(key, words);
            else if (settings.contains(key))
                settings.remove(key);
        }
    }
}

} // namespace chrono_text
