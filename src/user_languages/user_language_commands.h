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

#include "user_languages/theme_languages.h"
#include "user_languages/user_language_file.h"

#include <QObject>

// --- Version ------------------------------------------------------------
// user_language_commands.h 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Initial release

class QSettings;
class QWidget;

namespace chrono_text {

class DocumentTabs;
class TextStyler;

// What the user does with the languages of their own: each of these takes care of the file, of the look in the themes and of the open texts. One that can't be
// written does nothing at all and gives false; tellUnwritten() says so.
class UserLanguageCommands : public QObject
{
    Q_OBJECT

public:
    UserLanguageCommands(DocumentTabs *tabs, TextStyler *styler, QSettings *settings, QObject *parent);

    ThemeLanguages &themes() { return m_themes; }

    // At the start: the files in the folder. One that the program sees for the first time gives its colors, as an import does.
    void readFiles();

    // A new language with this name, with everything that the one with the key has.
    bool copy(const QString &key, const QString &name);
    bool rename(const QString &from, const QString &to);
    bool remove(const QString &name);
    // Writes the changes of the rules of one, or of every one that has any.
    bool save(const QString &name);
    bool saveAll();
    // A language from elsewhere, under this name; it replaces the one that has it. `hasLook`: whether what its file says about the look counts.
    bool take(user_language_file::Entry entry, const QString &name, bool hasLook = true);
    // The text of a file with one language, with the look that shows now.
    QByteArray fileOf(const QString &name) const;

    // A sentence for each theme that couldn't take the look at the last of copy(), rename(), remove() and take(), which did the rest.
    QStringList unwrittenThemes() const;
    void tellUnwrittenThemes(QWidget *parent) const;

    // Makes the folder when it isn't there, and says so when it can't be opened.
    static void openFolder(QWidget *parent);
    static void openCollection();
    static void tellUnwritten(const QString &path, QWidget *parent);
    static void tellUnwritten(QWidget *parent);
private:
    UserLanguageLooks shownLooks(const QString &key) const;
    // The rules as they are written now: for the mode of the theme that shows.
    void useMode(UserLanguage &language) const;
    LanguageValues valuesOf(const user_language_file::Entry &entry) const;
    void replaceInTabs(const QString &from, const QString &to) const;
    void recogniseAgain() const;
    void keepKnown(const QStringList &without = {}) const;

    DocumentTabs *m_tabs;
    TextStyler *m_styler;
    QSettings *m_settings;
    ThemeLanguages m_themes;
    QStringList m_unwrittenThemes;
};

} // namespace chrono_text
