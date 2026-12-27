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


#include "user_languages/user_languages.h"

#include "editor_themes/theme_folder.h"
#include "settings/settings_folder.h"
#include "user_languages/language_fields.h"
#include "user_languages/language_key.h"

#include <QDir>
#include <QFile>
#include <QRegularExpression>

#include <algorithm>
#include <utility>

// --- Version ------------------------------------------------------------
// user_languages.cpp 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Initial release

namespace chrono_text {

UserLanguages &UserLanguages::instance()
{
    static UserLanguages languages;
    return languages;
}

QString UserLanguages::folder()
{
    return settings_folder::folder() + QStringLiteral("userDefineLangs/");
}

std::optional<QByteArray> UserLanguages::textOf(const QString &file)
{
    QFile input(file);
    if (!input.open(QIODevice::ReadOnly))
        return std::nullopt;
    const QByteArray text = input.readAll();
    return input.error() == QFileDevice::NoError ? std::optional(text) : std::nullopt;
}

std::vector<user_language_file::Entry> UserLanguages::read()
{
    m_languages.clear();
    m_scratch = {};
    std::vector<user_language_file::Entry> entries;
    const QDir folder(UserLanguages::folder());
    for (const QString &name : folder.entryList({QStringLiteral("*.xml")}, QDir::Files, QDir::Name | QDir::IgnoreCase)) {
        const QString file = folder.filePath(name);
        const std::optional<QByteArray> text = textOf(file);
        for (user_language_file::Entry &entry : (text ? user_language_file::read(*text) : std::nullopt).value_or(std::vector<user_language_file::Entry>())) {
            if (known(user_language_key::of(entry.language.name)) != nullptr)
                continue;
            m_languages.push_back({entry.language, file, false, nullptr});
            entries.push_back(std::move(entry));
        }
    }
    emit listChanged();
    return entries;
}

const UserLanguages::Known *UserLanguages::known(const QString &key) const
{
    if (key == user_language_key::scratch)
        return &m_scratch;
    if (!user_language_key::isOne(key))
        return nullptr;
    const QString name = user_language_key::nameIn(key);
    const auto found = std::find_if(m_languages.begin(), m_languages.end(), [&name](const Known &each) { return each.language.name == name; });
    return found == m_languages.end() ? nullptr : &*found;
}

QStringList UserLanguages::names() const
{
    QStringList names;
    for (const Known &each : m_languages)
        names.append(each.language.name);
    std::sort(names.begin(), names.end(), [](const QString &one, const QString &other) {
        const int order = one.compare(other, Qt::CaseInsensitive);
        return order != 0 ? order < 0 : one < other;
    });
    return names;
}

const UserLanguage *UserLanguages::find(const QString &key) const
{
    const Known *one = known(key);
    return one == nullptr ? nullptr : &one->language;
}

std::shared_ptr<const LanguageRules> UserLanguages::rules(const QString &key) const
{
    const Known *one = known(key);
    if (one == nullptr)
        return std::make_shared<const LanguageRules>(UserLanguage());
    if (one->rules == nullptr)
        one->rules = std::make_shared<const LanguageRules>(one->language);
    return one->rules;
}

languages::CommentSigns UserLanguages::commentsOf(const QString &key) const
{
    const Known *one = known(key);
    if (one == nullptr)
        return {};
    const std::vector<QStringList> fields = language_fields::fieldsIn(one->language.lists[UserLanguage::Comments], language_fields::commentFields);
    const auto first = [&fields](int field) { return language_fields::alternativesOf(fields[static_cast<std::size_t>(field)].value(0)).value(0); };
    return {first(language_fields::lineCommentOpen), first(language_fields::commentOpen), first(language_fields::commentClose)};
}

QStringList UserLanguages::extensionsOf(const QString &key) const
{
    const Known *one = known(key);
    return one == nullptr ? QStringList() : one->language.extensions.toLower().split(QLatin1Char(' '), Qt::SkipEmptyParts);
}

QString UserLanguages::recognise(const QString &fileName) const
{
    const QString name = fileName.toLower();
    const qsizetype dot = name.lastIndexOf(QLatin1Char('.'));
    if (dot < 0)
        return {};
    QString found;
    for (const Known &each : m_languages) {
        const QString key = user_language_key::of(each.language.name);
        const QStringList extensions = extensionsOf(key);
        if (!extensions.contains(name.mid(dot + 1)) && !extensions.contains(name))
            continue;
        if (each.language.isForDark == m_isDark)
            return key;
        found = key;
    }
    return found;
}

void UserLanguages::change(const QString &key, const UserLanguage &language)
{
    Known *one = known(key);
    if (one == nullptr || one->language == language)
        return;
    // The extensions and the mode change nothing in a text.
    UserLanguage before = one->language;
    before.extensions = language.extensions;
    before.isForDark = language.isForDark;
    one->language = language;
    one->hasChanged = true;
    if (before == language)
        return;
    one->rules.reset();
    emit changed(key);
}

bool UserLanguages::hasChanged(const QString &name) const
{
    const Known *one = known(user_language_key::of(name));
    return one != nullptr && one->hasChanged;
}

// Without the characters and the names that a file can't have.
QString UserLanguages::fileNameOf(const QString &name)
{
    static const QRegularExpression unusable(QStringLiteral("[\\x00-\\x1F<>:\"/\\\\|?*]"));
    static const QRegularExpression ofWindows(QStringLiteral("^(CON|PRN|AUX|NUL|COM\\d|LPT\\d)(\\..*)?$"), QRegularExpression::CaseInsensitiveOption);
    QString base = name;
    base.replace(unusable, QStringLiteral("_"));
    if (base.startsWith(QLatin1Char('.')) || ofWindows.match(base).hasMatch())
        base.prepend(QLatin1Char('_'));
    return base + QStringLiteral(".xml");
}

QString UserLanguages::freeFile(const QString &name)
{
    const QString own = fileNameOf(name);
    const QString base = QFileInfo(own).completeBaseName();
    QString file = folder() + own;
    for (int number = 2; QFile::exists(file); ++number)
        file = folder() + QStringLiteral("%1 (%2).xml").arg(base).arg(number);
    return file;
}

bool UserLanguages::save(const UserLanguage &language, const UserLanguageLooks &looks)
{
    const QString key = user_language_key::of(language.name);
    if (known(key) != nullptr)
        return rename(language.name, language.name, looks, language);
    const QString file = freeFile(language.name);
    if (!theme_folder::write(file, user_language_file::write(language, looks)))
        return false;
    m_languages.push_back({language, file, false, nullptr});
    std::sort(m_languages.begin(), m_languages.end(), [](const Known &one, const Known &other) { return one.file.compare(other.file, Qt::CaseInsensitive) < 0; });
    emit listChanged();
    return true;
}

bool UserLanguages::rename(const QString &from, const QString &to, const UserLanguageLooks &looks, bool isForDark)
{
    const Known *one = known(user_language_key::of(from));
    if (one == nullptr)
        return false;
    UserLanguage language = one->language;
    language.name = to;
    language.isForDark = isForDark;
    return rename(from, to, looks, language);
}

bool UserLanguages::rename(const QString &from, const QString &to, const UserLanguageLooks &looks, const UserLanguage &language)
{
    Known *one = known(user_language_key::of(from));
    const std::optional<QByteArray> before = textOf(one->file);
    const std::optional<QByteArray> now = before ? user_language_file::withLanguage(*before, from, language, looks) : std::nullopt;
    // A file that is gone is made again. One that was damaged meanwhile can hold more and is left alone: the language gets a file of its own.
    const QString file = now || !QFile::exists(one->file) ? one->file : freeFile(to);
    if (!theme_folder::write(file, now.value_or(user_language_file::write(language, looks))))
        return false;
    one->file = file;
    const bool isOther = one->language != language;
    one->language = language;
    one->hasChanged = false;
    if (isOther)
        one->rules.reset();
    if (from != to)
        emit listChanged();
    else if (isOther)
        emit changed(user_language_key::of(to));
    return true;
}

bool UserLanguages::remove(const QString &name)
{
    const Known *one = known(user_language_key::of(name));
    if (one == nullptr)
        return false;
    const std::optional<QByteArray> before = textOf(one->file);
    const std::optional<QByteArray> now = before ? user_language_file::withoutLanguage(*before, name) : std::nullopt;
    // One that can't be read is left alone; the language can't come back from it.
    if (now && !(now->isEmpty() ? QFile::remove(one->file) : theme_folder::write(one->file, *now)))
        return false;
    std::erase_if(m_languages, [&name](const Known &each) { return each.language.name == name; });
    emit listChanged();
    return true;
}

} // namespace chrono_text
