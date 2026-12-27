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

#include "documents/languages.h"
#include "user_languages/language_rules.h"
#include "user_languages/user_language_file.h"

#include <QObject>
#include <QStringList>

#include <memory>
#include <optional>
#include <utility>
#include <vector>

// --- Version ------------------------------------------------------------
// user_languages.h 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Initial release

namespace chrono_text {

// The languages that the user made or imported, each with its file in the folder userDefineLangs of the settings folder, and the one without a name to try
// things out, which lives until the program ends. The look of their parts is in the themes (theme_languages.h).
class UserLanguages : public QObject
{
    Q_OBJECT

public:
    static UserLanguages &instance();

    // The folder, whether it is there or not, with a slash at its end.
    static QString folder();
    // The name of a file for a language with this name.
    static QString fileNameOf(const QString &name);
    // Forgets everything and reads the files. Gives what they say about the look, too.
    std::vector<user_language_file::Entry> read();

    // Their names, in the order in which they are shown.
    QStringList names() const;
    // By its key; null when there is none.
    const UserLanguage *find(const QString &key) const;
    std::shared_ptr<const LanguageRules> rules(const QString &key) const;
    languages::CommentSigns commentsOf(const QString &key) const;
    // The language of a file, by its extension or its whole name: the first one made for the mode in use, else the last one. Empty: none.
    QString recognise(const QString &fileName) const;
    // Every extension of one, in small letters.
    QStringList extensionsOf(const QString &key) const;

    void setDark(bool isDark) { m_isDark = isDark; }
    bool isDark() const { return m_isDark; }

    // Counts at once in every text; save() writes it.
    void change(const QString &key, const UserLanguage &language);
    bool hasChanged(const QString &name) const;

    // Each writes the file, and does nothing at all when that fails: then it gives false. A language with the same name is replaced.
    bool save(const UserLanguage &language, const UserLanguageLooks &looks);
    bool rename(const QString &from, const QString &to, const UserLanguageLooks &looks, bool isForDark);
    bool remove(const QString &name);

signals:
    // Another language came, went or has another name.
    void listChanged();
    // The rules of one are others.
    void changed(const QString &key);

private:
    UserLanguages() = default;

    struct Known {
        UserLanguage language;
        QString file;
        bool hasChanged = false;
        mutable std::shared_ptr<const LanguageRules> rules;
    };
    const Known *known(const QString &key) const;
    Known *known(const QString &key) { return const_cast<Known *>(std::as_const(*this).known(key)); }
    bool rename(const QString &from, const QString &to, const UserLanguageLooks &looks, const UserLanguage &language);
    static QString freeFile(const QString &name);
    static std::optional<QByteArray> textOf(const QString &file);

    std::vector<Known> m_languages;  // in the order of their files
    Known m_scratch;
    bool m_isDark = false;
};

} // namespace chrono_text
