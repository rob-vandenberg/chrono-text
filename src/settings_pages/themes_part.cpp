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

#include "settings_pages/themes_part.h"

#include "documents/text_styler.h"
#include "documents/text_theme.h"
#include "documents/theme_folder.h"

#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QUrl>

#include <algorithm>
#include <utility>

// --- Version ------------------------------------------------------------
// themes_part.cpp 0.1.67

// --- Version history ----------------------------------------------------
// v0.1.67: Names the damaged themes that an export leaves out
// v0.1.66: Initial release

namespace chrono_text {

namespace {

const QString group = QStringLiteral("themes");
const QString inOtherBytes = QStringLiteral("base64:");  // before a text that is no UTF-8

bool isShipped(const QString &name)
{
    return QFileInfo::exists(text_themes::shippedFile(name));
}

QString toText(const QByteArray &file)
{
    const QString text = QString::fromUtf8(file);
    return text.toUtf8() == file ? text : inOtherBytes + QString::fromLatin1(file.toBase64());
}

QByteArray fromText(const QString &text)
{
    return text.startsWith(inOtherBytes) ? QByteArray::fromBase64(text.mid(inOtherBytes.size()).toLatin1()) : text.toUtf8();
}

// The name of a theme file and nothing more: no folder.
bool isThemeFile(const QString &name)
{
    const QString typed = name.chopped(std::min<qsizetype>(name.size(), theme_folder::fileOf(QString()).size()));
    const theme_folder::NameProblem problem = theme_folder::problemOf(typed);
    return theme_folder::fileOf(typed) == name && (problem == theme_folder::NameProblem::None || problem == theme_folder::NameProblem::Taken);
}

} // namespace

ThemesPart::ThemesPart(TextStyler &styler, std::function<void(const QStringList &files)> tellFailed)
    : m_styler(styler)
    , m_tellFailed(std::move(tellFailed))
{
}

std::optional<QByteArray> ThemesPart::ownText(const QString &name) const
{
    const theme_folder::ThemeFile own = theme_folder::read(text_themes::ownFile(name));
    return own.problem == theme_folder::FileProblem::None ? std::optional(own.text) : std::nullopt;
}

void ThemesPart::write(QSettings &settings) const
{
    for (const QString &name : m_styler.themeNames()) {
        const auto imported = m_imported.find(name);
        const std::optional<QByteArray> text = imported != m_imported.end() ? imported->second : ownText(name);
        if (text)
            settings.setValue(group + QLatin1Char('/') + QString::fromLatin1(QUrl::toPercentEncoding(name, " ")), toText(*text));
    }
}

void ThemesPart::load(const QSettings &settings)
{
    std::map<QString, std::optional<QByteArray>> imported;
    for (const QString &key : settings.allKeys()) {
        if (!key.startsWith(group + QLatin1Char('/')))
            continue;
        const QString name = QUrl::fromPercentEncoding(key.mid(group.size() + 1).toLatin1());
        const QByteArray text = fromText(settings.value(key).toString());
        if (isThemeFile(name) && theme_folder::themeIn(text))
            imported[name] = text;
    }
    for (const QString &name : text_themes::names()) {
        if (isShipped(name) && QFileInfo::exists(text_themes::ownFile(name)))
            imported.try_emplace(name, std::nullopt);
    }
    std::erase_if(imported, [this](const auto &each) { return each.second && each.second == ownText(each.first); });
    const auto before = std::exchange(m_imported, std::move(imported));
    for (const auto &[name, text] : before) {
        if (!m_imported.contains(name))
            m_styler.forgetChanges(name);
    }
    for (const auto &[name, text] : m_imported)
        m_styler.showChanged(name, (text ? theme_folder::themeIn(*text) : text_themes::read(text_themes::shippedFile(name))).value_or(TextTheme()));
    m_styler.readThemesAgain();
}

void ThemesPart::save()
{
    if (m_imported.empty())
        return;
    QStringList failed;
    for (auto each = m_imported.begin(); each != m_imported.end();) {
        const auto &[name, text] = *each;
        const QString file = text_themes::ownFile(name);
        if (text ? theme_folder::write(file, *text) : !QFileInfo::exists(file) || QFile::remove(file)) {
            m_styler.forgetChanges(name);
            each = m_imported.erase(each);
        } else {
            failed += file;
            ++each;
        }
    }
    m_styler.readThemesAgain();
    if (!failed.isEmpty())
        m_tellFailed(failed);
}

void ThemesPart::revert()
{
    if (m_imported.empty())
        return;
    for (const auto &[name, text] : std::exchange(m_imported, {}))
        m_styler.forgetChanges(name);
    m_styler.readThemesAgain();
}

QString ThemesPart::exportNote() const
{
    QStringList damaged;
    for (const QString &name : m_styler.themeNames()) {
        if (!m_imported.contains(name) && QFileInfo::exists(text_themes::ownFile(name)) && !ownText(name))
            damaged += text_themes::shownName(name);
    }
    return damaged.isEmpty() ? QString()
                             : QCoreApplication::translate("Settings", "Not in the file, because their theme files are damaged: %1. All else is in it.").arg(damaged.join(QStringLiteral(", ")));
}

QString ThemesPart::importNote() const
{
    QStringList replaced;
    for (const auto &[name, text] : m_imported) {
        if (!isShipped(name) && QFileInfo::exists(text_themes::ownFile(name)))
            replaced += text_themes::shownName(name);
    }
    return replaced.isEmpty() ? QString()
                              : QCoreApplication::translate("Settings", "Your own themes that OK or Apply replaces by those in the file: %1.").arg(replaced.join(QStringLiteral(", ")));
}

} // namespace chrono_text
