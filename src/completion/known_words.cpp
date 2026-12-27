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

#include "completion/known_words.h"

#include "settings/settings_folder.h"

#include "documents/languages.h"
#include "user_languages/language_key.h"
#include <QFile>
#include <QHash>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QXmlStreamReader>

#include <algorithm>
#include <map>

// --- Version ------------------------------------------------------------
// known_words.cpp 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: A language of the user has only words of its own
// v0.2.93: The folder of the settings can be another one
// v0.2.79: Initial release

namespace chrono_text {

namespace {

// The files are named after the languages, with three exceptions.
QString fileNameOf(const QString &language)
{
    static const QHash<QString, QString> others{{QStringLiteral("baanc"), QStringLiteral("BaanC")}, {QStringLiteral("coffeescript"), QStringLiteral("coffee")},
                                                {QStringLiteral("javascript.js"), QStringLiteral("javascript")}};
    return others.value(language, language) + QStringLiteral(".xml");
}

bool readFile(const QString &path, KnownWords &words)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) && readDefinition(file.readAll(), words);
}

// Sorted, and a name that stands there twice once, with the forms of both.
void arrange(KnownWords &words)
{
    std::stable_sort(words.words.begin(), words.words.end(), [&words](const KnownWord &one, const KnownWord &other) { return words.compare(one.name, other.name) < 0; });
    std::vector<KnownWord> once;
    for (KnownWord &word : words.words) {
        if (once.empty() || once.back().name != word.name) {
            once.push_back(std::move(word));
            continue;
        }
        once.back().isFunction = once.back().isFunction || word.isFunction;
        for (FunctionForm &form : word.forms)
            once.back().forms.push_back(std::move(form));
    }
    words.words = std::move(once);
}

KnownWords read(const QString &language)
{
    KnownWords words;
    // One of the user can have the name of a language of the program: only a file of the user is for it.
    const bool isOfUser = user_language_key::isOne(language);
    const QString name = isOfUser ? user_language_key::nameIn(language) + QStringLiteral(".xml") : fileNameOf(language);
    if (readFile(ownDefinitionFolder() + name, words) || (!isOfUser && readFile(QStringLiteral(":/data/autoCompletion/") + name, words)))
        return words;
    words = {};
    words.terminal = u';';
    static const QRegularExpression blanks(QStringLiteral("\\s+"));
    for (const languages::Extensions &each : languages::extensionsFromFile()) {
        if (each.name != language)
            continue;
        for (const auto &[list, keywords] : each.keywords) {
            for (const QString &keyword : keywords.split(blanks, Qt::SkipEmptyParts))
                words.words.push_back({keyword});
        }
    }
    arrange(words);
    return words;
}

} // namespace

QString ownDefinitionFolder()
{
    return settings_folder::folder() + QStringLiteral("autoCompletion/");
}

int KnownWords::compare(const QString &one, const QString &other) const
{
    const int order = ignoresCase ? one.compare(other, Qt::CaseInsensitive) : 0;
    return order != 0 ? order : one.compare(other);
}

bool KnownWords::beginsWith(const QString &name, const QString &beginning) const
{
    return name.startsWith(beginning, ignoresCase ? Qt::CaseInsensitive : Qt::CaseSensitive);
}

bool KnownWords::hasBeginning(const QString &beginning) const
{
    const Qt::CaseSensitivity capitals = ignoresCase ? Qt::CaseInsensitive : Qt::CaseSensitive;
    const auto first = std::lower_bound(words.begin(), words.end(), beginning,
                                        [capitals](const KnownWord &word, const QString &text) { return word.name.compare(text, capitals) < 0; });
    return first != words.end() && beginsWith(first->name, beginning);
}

const KnownWord *KnownWords::find(const QString &name) const
{
    const Qt::CaseSensitivity capitals = ignoresCase ? Qt::CaseInsensitive : Qt::CaseSensitive;
    const auto first = std::lower_bound(words.begin(), words.end(), name,
                                        [capitals](const KnownWord &word, const QString &text) { return word.name.compare(text, capitals) < 0; });
    return first != words.end() && first->name.compare(name, capitals) == 0 ? &*first : nullptr;
}

bool readDefinition(const QByteArray &file, KnownWords &words)
{
    words = {};
    // Without the part Environment: the usual signs, and capitals don't count.
    words.ignoresCase = true;
    words.terminal = u';';
    QXmlStreamReader reader(file);
    while (!reader.atEnd()) {
        if (reader.readNext() != QXmlStreamReader::StartElement)
            continue;
        const auto value = [&reader](const char *name) { return reader.attributes().value(QLatin1String(name)).toString(); };
        if (reader.name() == QLatin1String("Environment")) {
            const auto sign = [&value](const char *name, QChar usual) { return value(name).isEmpty() ? usual : value(name).front(); };
            words.ignoresCase = value("ignoreCase") == QLatin1String("yes");
            words.start = sign("startFunc", words.start);
            words.stop = sign("stopFunc", words.stop);
            words.separator = sign("paramSeparator", words.separator);
            words.terminal = sign("terminal", QChar());
            words.extraCharacters = value("additionalWordChar");
        } else if (reader.name() == QLatin1String("KeyWord")) {
            if (const QString name = value("name"); !name.isEmpty())
                words.words.push_back({name, value("func") == QLatin1String("yes")});
        } else if (reader.name() == QLatin1String("Overload") && !words.words.empty()) {
            words.words.back().forms.push_back({value("retVal"), value("descr"), {}});
        } else if (reader.name() == QLatin1String("Param") && !words.words.empty() && !words.words.back().forms.empty()) {
            words.words.back().forms.back().parameters += value("name");
        }
    }
    if (reader.hasError())
        return false;
    arrange(words);
    return true;
}

const KnownWords &knownWords(const QString &language)
{
    static std::map<QString, KnownWords> known;  // its values never move
    auto found = known.find(language);
    if (found == known.end())
        found = known.emplace(language, read(language)).first;
    return found->second;
}

} // namespace chrono_text
