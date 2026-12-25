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

#include "settings_pages/file_types_page.h"

#include "chrono/look/scaled_sizes.h"
#include "chrono_library.h"
#include "settings_pages/language_list.h"

#include "documents/file_commands.h"
#include "documents/languages.h"
#include "files_on_disk/file_associations.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

#include <algorithm>

// --- Version ------------------------------------------------------------
// file_types_page.cpp 1.3.183

// --- Version history ----------------------------------------------------
// v1.3.183: Only the languages and extensions that work here; gray where the program isn't installed
// v1.0.133: Uses the Chrono C++ library
// v0.2.93: The settings work
// v0.1.57: Initial release

namespace chrono_text {

namespace {

const QString ourselves = QStringLiteral("chrono-text.desktop");

QString withDots(const QStringList &extensions)
{
    QStringList dotted;
    for (const QString &each : extensions)
        dotted << QLatin1Char('.') + each;
    return dotted.join(QLatin1Char(' '));
}

} // namespace

FileTypesPage::FileTypesPage(FileCommands &files, std::function<void()> tellDesktop)
    : SettingsPage(QT_TRANSLATE_NOOP("Settings", "File types"), {QStringLiteral("File Association")})
    , m_files(files)
    , m_tellDesktop(std::move(tellDesktop))
    , m_list(new LanguageList(true, Qt::Unchecked))
    , m_details(new QLabel)
{
    constexpr int listWidth = 260;
    constexpr int space = 12;
    QVBoxLayout *types = group(QT_TRANSLATE_NOOP("Settings", "Open with Chrono Text"));
    auto *row = new QHBoxLayout;
    row->setSpacing(space);
    setScaledFixedWidth(m_list, listWidth);
    m_list->setTicksApart(true);  // a look at a language changes nothing
    m_details->setWordWrap(true);
    m_details->setTextFormat(Qt::PlainText);
    m_details->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_details->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    row->addWidget(m_list);
    row->addWidget(m_details, 1);
    types->addLayout(row, 1);
    letGroupGrow(0);
    readDesktop();
    m_list->setCurrentRow(0);
    connect(m_list, &QListWidget::itemChanged, this, [this](const QListWidgetItem *item) {
        if (!m_isShowing)
            take(item);
    });
    connect(m_list, &QListWidget::currentItemChanged, this, &FileTypesPage::showDetails);
    showDetails();
}

QListWidgetItem *FileTypesPage::rowOf(const QString &language) const
{
    for (int row = 0; row < m_list->count(); ++row) {
        if (m_list->item(row)->data(Qt::UserRole).toString() == language)
            return m_list->item(row);
    }
    return nullptr;
}

void FileTypesPage::readLanguages()
{
    m_languages.clear();
    for (int row = 0; row < m_list->count(); ++row) {
        const QString language = m_list->item(row)->data(Qt::UserRole).toString();
        Kinds &found = m_languages[language];
        for (const QString &extension : languages::extensionsOf(language)) {
            const QStringList kinds = file_associations::kindsOf(extension, language == languages::normal);
            if (!kinds.isEmpty())
                found.extensions << extension;
            found.kinds += kinds;
        }
        found.kinds.removeDuplicates();
    }
}

void FileTypesPage::readDesktop()
{
    // The kinds too: they come and go with the program and with others.
    readLanguages();
    m_isInstalled = file_associations::isInstalled(ourselves);
    m_saved.clear();
    for (const auto &[language, each] : m_languages) {
        for (const QString &kind : each.kinds) {
            if (m_isInstalled && !m_saved.contains(kind) && file_associations::programFor(kind) == ourselves)
                m_saved.insert(kind);
        }
    }
    m_wanted = m_saved;
    showTicks();
}

void FileTypesPage::showTicks()
{
    m_isShowing = true;
    for (int row = 0; row < m_list->count(); ++row) {
        QListWidgetItem *item = m_list->item(row);
        const QStringList &kinds = m_languages.at(item->data(Qt::UserRole).toString()).kinds;
        const auto chosen = std::count_if(kinds.begin(), kinds.end(), [this](const QString &kind) { return m_wanted.contains(kind); });
        item->setHidden(m_isInstalled && kinds.isEmpty());
        m_list->setGray(item, !m_isInstalled);
        item->setCheckState(chosen == 0 ? Qt::Unchecked : chosen == kinds.size() ? Qt::Checked : Qt::PartiallyChecked);
    }
    if (m_list->currentItem() != nullptr && m_list->currentItem()->isHidden())
        m_list->setCurrentRow(0);  // None has plain text on every desktop
    m_isShowing = false;
}

void FileTypesPage::take(const QListWidgetItem *item)
{
    if (LanguageList::isGray(item))
        return;
    for (const QString &kind : m_languages.at(item->data(Qt::UserRole).toString()).kinds) {
        if (item->checkState() == Qt::Checked)
            m_wanted.insert(kind);
        else
            m_wanted.remove(kind);
    }
    showTicks();
    showDetails();
    emit changed();
}

void FileTypesPage::showDetails()
{
    if (!m_isInstalled) {
        m_details->setText(tr("The desktop doesn't know Chrono Text, because it isn't installed on this computer."));
        return;
    }
    const QListWidgetItem *item = m_list->currentItem();
    if (item == nullptr) {
        m_details->clear();
        return;
    }
    const Kinds &found = m_languages.at(item->data(Qt::UserRole).toString());
    QStringList programs;
    for (const QString &kind : found.kinds) {
        const QString program = file_associations::programFor(kind);
        programs << (program.isEmpty() ? tr("what the desktop chooses") : file_associations::nameOf(program));
    }
    programs.removeDuplicates();
    m_details->setText(tr("Files: %1").arg(withDots(found.extensions)) + QStringLiteral("\n\n") + tr("They open with: %1").arg(programs.join(QStringLiteral(", "))));
}

void FileTypesPage::save()
{
    if (!hasChanges())
        return;
    const bool isKept = file_associations::change(ourselves, m_wanted - m_saved, m_saved - m_wanted);
    if (isKept && m_tellDesktop)
        m_tellDesktop();
    readDesktop();
    showDetails();
    if (!isKept)
        m_files.askQuestion({.kind = Question::Kind::Error, .title = title(), .text = tr("The file types can't be changed: the file mimeapps.list in your settings can't be written.")});
}

void FileTypesPage::revert()
{
    m_wanted = m_saved;
    showTicks();
    showDetails();
}

void FileTypesPage::showEvent(QShowEvent *event)
{
    SettingsPage::showEvent(event);
    // Another program can have changed it meanwhile.
    if (!hasChanges()) {
        readDesktop();
        showDetails();
    }
}

void FileTypesPage::changeEvent(QEvent *event)
{
    SettingsPage::changeEvent(event);
    if (event->type() == QEvent::LanguageChange)
        showDetails();
}

} // namespace chrono_text
