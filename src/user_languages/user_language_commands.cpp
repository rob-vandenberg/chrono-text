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


#include "user_languages/user_language_commands.h"

#include "chrono/dialog/c_dialog_box.h"
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/text_styler.h"
#include "import_export/reference_program.h"
#include "files_on_disk/shown_path.h"
#include "user_languages/language_key.h"
#include "user_languages/language_looks.h"
#include "user_languages/user_languages.h"

#include <QCoreApplication>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QSettings>
#include <QUrl>

// --- Version ------------------------------------------------------------
// user_language_commands.cpp 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Initial release

namespace chrono_text {

namespace {

// The languages that the program has seen: the files of others are new.
const QString knownKey = QStringLiteral("user-languages/known");

} // namespace

UserLanguageCommands::UserLanguageCommands(DocumentTabs *tabs, TextStyler *styler, QSettings *settings, QObject *parent)
    : QObject(parent)
    , m_tabs(tabs)
    , m_styler(styler)
    , m_settings(settings)
    , m_themes(*styler)
{
    connect(styler, &TextStyler::modeChanged, this, &UserLanguageCommands::recogniseAgain);
}

void UserLanguageCommands::readFiles()
{
    UserLanguages &languages = UserLanguages::instance();
    const std::vector<user_language_file::Entry> entries = languages.read();
    const QStringList known = m_settings == nullptr ? QStringList() : m_settings->value(knownKey).toStringList();
    QStringList failed;
    for (const user_language_file::Entry &entry : entries) {
        const QString key = user_language_key::of(entry.language.name);
        if (known.contains(entry.language.name) || m_themes.theme().languages.contains(key))
            continue;
        if (!m_themes.keep(key, valuesOf(entry)))
            failed.append(entry.language.name);
    }
    keepKnown(failed);
}

void UserLanguageCommands::keepKnown(const QStringList &without) const
{
    if (m_settings == nullptr)
        return;
    QStringList names = UserLanguages::instance().names();
    names.removeIf([&without](const QString &name) { return without.contains(name); });
    if (names != m_settings->value(knownKey).toStringList())
        names.isEmpty() ? m_settings->remove(knownKey) : m_settings->setValue(knownKey, names);
}

LanguageValues UserLanguageCommands::valuesOf(const user_language_file::Entry &entry) const
{
    return language_looks::valuesOf(entry.looks, entry.isDark() == m_themes.theme().isDark);
}

UserLanguageLooks UserLanguageCommands::shownLooks(const QString &key) const
{
    return language_looks::shownIn(m_styler->ownTheme(), key);
}

void UserLanguageCommands::useMode(UserLanguage &language) const
{
    language.isForDark = m_styler->ownTheme().isDark;
}

bool UserLanguageCommands::copy(const QString &key, const QString &name)
{
    UserLanguages &languages = UserLanguages::instance();
    const UserLanguage *original = languages.find(key);
    if (original == nullptr)
        return false;
    UserLanguage language = *original;
    language.name = name;
    useMode(language);
    if (!languages.save(language, shownLooks(key)))
        return false;
    m_unwrittenThemes = m_themes.copy(key, user_language_key::of(name));
    keepKnown();
    return true;
}

bool UserLanguageCommands::rename(const QString &from, const QString &to)
{
    if (!UserLanguages::instance().rename(from, to, shownLooks(user_language_key::of(from)), m_styler->ownTheme().isDark))
        return false;
    m_unwrittenThemes = m_themes.rename(user_language_key::of(from), user_language_key::of(to));
    replaceInTabs(user_language_key::of(from), user_language_key::of(to));
    keepKnown();
    return true;
}

bool UserLanguageCommands::remove(const QString &name)
{
    if (!UserLanguages::instance().remove(name))
        return false;
    m_unwrittenThemes = m_themes.remove(user_language_key::of(name));
    replaceInTabs(user_language_key::of(name), user_language_key::scratch);
    keepKnown();
    return true;
}

bool UserLanguageCommands::save(const QString &name)
{
    UserLanguages &languages = UserLanguages::instance();
    if (!languages.hasChanged(name))
        return true;
    UserLanguage language = *languages.find(user_language_key::of(name));
    useMode(language);
    return languages.save(language, shownLooks(user_language_key::of(name)));
}

bool UserLanguageCommands::saveAll()
{
    bool isSaved = true;
    for (const QString &name : UserLanguages::instance().names())
        isSaved = save(name) && isSaved;
    return isSaved;
}

bool UserLanguageCommands::take(user_language_file::Entry entry, const QString &name, bool hasLook)
{
    // Its file says itself for which mode it is.
    entry.language.isForDark = entry.isDark();
    entry.language.name = name;
    if (!UserLanguages::instance().save(entry.language, entry.looks))
        return false;
    m_unwrittenThemes.clear();
    if (hasLook && !m_themes.keep(user_language_key::of(name), valuesOf(entry)))
        m_unwrittenThemes.append(m_themes.shownTheme());
    keepKnown();
    return true;
}

QStringList UserLanguageCommands::unwrittenThemes() const
{
    QStringList sentences;
    for (const QString &theme : m_unwrittenThemes)
        sentences.append(QCoreApplication::translate("Import", "Theme \"%1\": the file %2 can't be written").arg(text_themes::shownName(theme), shownPath(text_themes::ownFile(theme))));
    return sentences;
}

QByteArray UserLanguageCommands::fileOf(const QString &name) const
{
    const QString key = user_language_key::of(name);
    const UserLanguage *known = UserLanguages::instance().find(key);
    if (known == nullptr)
        return {};
    UserLanguage language = *known;
    useMode(language);
    return user_language_file::write(language, shownLooks(key));
}

void UserLanguageCommands::replaceInTabs(const QString &from, const QString &to) const
{
    for (Document *document : m_tabs->documents()) {
        if (document->language() == from)
            document->setLanguage(to, document->isLanguageChosen());
    }
}

// Another mode can have another language for the same files.
void UserLanguageCommands::recogniseAgain() const
{
    for (Document *document : m_tabs->documents()) {
        if (document->isNew() || document->isLanguageChosen() || !user_language_key::isOne(document->language()))
            continue;
        if (const QString key = UserLanguages::instance().recognise(QFileInfo(document->path()).fileName()); !key.isEmpty() && key != document->language())
            document->setLanguage(key);
    }
}

void UserLanguageCommands::openFolder(QWidget *parent)
{
    const QString folder = QFileInfo(UserLanguages::folder()).absolutePath();
    if (!QDir().mkpath(folder) || !QDesktopServices::openUrl(QUrl::fromLocalFile(folder)))
        CDialogBox::ask(tr("User Defined Language"), QCoreApplication::translate("chrono_text::StartupPage", "The folder can't be opened: \"%1\".").arg(shownPath(folder)),
                        CDialogBox::Type::Critical, CDialogBox::Ok, parent);
}
void UserLanguageCommands::openCollection()
{
    QDesktopServices::openUrl(QUrl(reference_program::addressOf(reference_program::languagesCollectionPage)));
}

void UserLanguageCommands::tellUnwritten(QWidget *parent)
{
    tellUnwritten(UserLanguages::folder(), parent);
}

void UserLanguageCommands::tellUnwritten(const QString &path, QWidget *parent)
{
    CDialogBox::ask(tr("User Defined Language"), tr("The file can't be written. Your changes are still there.\n\n%1").arg(QDir::toNativeSeparators(path)), CDialogBox::Type::Critical,
                    CDialogBox::Ok, parent);
}

void UserLanguageCommands::tellUnwrittenThemes(QWidget *parent) const
{
    if (const QStringList sentences = unwrittenThemes(); !sentences.isEmpty())
        CDialogBox::ask(tr("User Defined Language"), sentences.join(QLatin1Char('\n')), CDialogBox::Type::Critical, CDialogBox::Ok, parent);
}

} // namespace chrono_text
