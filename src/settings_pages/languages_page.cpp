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

#include "settings_pages/languages_page.h"

#include "documents/languages.h"
#include "documents/text_styler.h"
#include "main_window.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/scaled_sizes.h"
#include "settings_pages/language_fields.h"
#include "settings_pages/language_list.h"
#include "chrono/sections_window/c_page_search.h"

#include <QCheckBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// languages_page.cpp 1.3.176

// --- Version history ----------------------------------------------------
// v1.3.176: The list is as wide as the names in it
// v1.2.171: The section is called Programming Languages
// v1.0.133: Uses the Chrono C++ library
// v0.2.116: Your own extensions count at once
// v0.2.98: The list gets narrower before the page is too wide
// v0.1.66: Import and Export
// v0.1.63: The user's own keywords and extensions of the chosen language
// v0.1.57: The list fills the page
// v0.1.56: Initial release

namespace chrono_text {

LanguagesPage::LanguagesPage(MainWindow &window, QSettings &settings)
    : SettingsPage(QT_TRANSLATE_NOOP("Settings", "Programming Languages"), {QStringLiteral("Language")})
    , m_window(window)
    , m_settings(settings)
    , m_saved(window.languageSettings())
    , m_list(new LanguageList(true, Qt::Checked))
    , m_fields(new LanguageFields)
{
    constexpr int listWidth = 230;
    constexpr int leastListWidth = 160;
    constexpr int leastListHeight = 90;
    constexpr int betweenButtons = 6;
    QVBoxLayout *menu = group(QT_TRANSLATE_NOOP("Settings", "The Language menu shows"));
    auto *buttons = new QHBoxLayout;
    menu->addWidget(m_list, 1);
    menu->addLayout(buttons);
    m_all = button(buttons, QT_TRANSLATE_NOOP("Settings", "All"));
    m_none = button(buttons, QT_TRANSLATE_NOOP("Settings", "None"));
    buttons->addStretch(1);
    fitToLanguageNames(m_list, leastListWidth, listWidth);
    whenScaled(this, [this, buttons] {
        m_list->setMinimumHeight(scaledSize(leastListHeight));
        buttons->setSpacing(scaledSize(betweenButtons));
    });
    m_compact = tick(menu, QT_TRANSLATE_NOOP("Settings", "Compact: a submenu for each letter"));
    // The fields of the chosen language beside it, under its name.
    addGroup(QString())->addWidget(m_fields, 1);
    QVBoxLayout *sql = group("SQL");
    m_backslash = tick(sql, QT_TRANSLATE_NOOP("Settings", "Backslash is an escape character"));
    for (const int each : {0, 1})
        groupHeading(each)->setWordWrap(true);  // where the page is narrow
    putSideBySide(0);  // only the list scrolls, never the page
    m_list->setTicksApart(true);
    CPageSearch::alsoFindBy(this, QStringList(QStringLiteral("Language")) + m_fields->names());
    // It opens at the language of the current tab.
    connect(m_list, &QListWidget::currentItemChanged, this, [this](const QListWidgetItem *item) {
        if (item == nullptr)
            return;
        groupHeading(1)->setText(item->text());
        m_fields->showLanguage(item->data(Qt::UserRole).toString());
    });
    const QString language = m_window.textStyler()->currentLanguage();
    m_list->setCurrentRow(0);
    for (int row = 0; row < m_list->count(); ++row) {
        if (m_list->item(row)->data(Qt::UserRole).toString() == language)
            m_list->setCurrentRow(row);
    }

    use(m_saved);
    connect(m_list, &QListWidget::itemChanged, this, [this](const QListWidgetItem *item) {
        if (item == m_list->currentItem())
            groupHeading(1)->setText(item->text());  // in another language of the program
        take();
    });
    connect(m_fields, &LanguageFields::changed, this, &LanguagesPage::take);
    connect(m_all, &QPushButton::clicked, this, [this] { tickAll(true); });
    connect(m_none, &QPushButton::clicked, this, [this] { tickAll(false); });
    for (QCheckBox *box : {m_compact, m_backslash})
        connect(box, &QCheckBox::toggled, this, &LanguagesPage::take);
}

bool LanguagesPage::hasChanges() const
{
    return m_window.languageSettings() != m_saved;
}

void LanguagesPage::save()
{
    m_saved = m_window.languageSettings();
    keepLanguageSettings(m_settings, m_saved);
}

void LanguagesPage::revert()
{
    use(m_saved);
}

void LanguagesPage::write(QSettings &settings) const
{
    keepLanguageSettings(settings, m_window.languageSettings());
}

void LanguagesPage::load(const QSettings &settings)
{
    use(keptLanguageSettings(&settings));
}

void LanguagesPage::restoreDefaults()
{
    use({});
}

QString LanguagesPage::restoreDefaultsText() const
{
    if (m_fields->extensions().empty() && m_fields->keywords().empty())
        return {};
    return tr("Restore the default values on this page? Your own keywords and extensions of all languages go too.");
}

void LanguagesPage::changeEvent(QEvent *event)
{
    SettingsPage::changeEvent(event);
    if (event->type() == QEvent::LanguageChange)
        CPageSearch::alsoFindBy(this, QStringList(QStringLiteral("Language")) + m_fields->names());
}

void LanguagesPage::tickAll(bool isOn)
{
    m_isShowing = true;
    for (int row = 0; row < m_list->count(); ++row) {
        if (QListWidgetItem *item = m_list->item(row); item->data(Qt::UserRole).toString() != languages::normal)
            item->setCheckState(isOn ? Qt::Checked : Qt::Unchecked);
    }
    m_isShowing = false;
    take();
}

void LanguagesPage::use(const LanguageSettings &languages)
{
    m_isShowing = true;
    for (int row = 0; row < m_list->count(); ++row) {
        QListWidgetItem *item = m_list->item(row);
        if (!item->data(Qt::CheckStateRole).isValid())
            continue;  // Normal Text always stays in the menu
        item->setCheckState(languages.hidden.contains(item->data(Qt::UserRole).toString()) ? Qt::Unchecked : Qt::Checked);
    }
    m_compact->setChecked(languages.isCompact);
    m_backslash->setChecked(languages.sqlHasBackslashEscapes);
    m_fields->use(languages.extensions, languages.keywords);
    m_isShowing = false;
    take();
}

void LanguagesPage::take()
{
    if (m_isShowing)
        return;
    LanguageSettings languages;
    for (int row = 0; row < m_list->count(); ++row) {
        if (const QListWidgetItem *item = m_list->item(row); item->data(Qt::CheckStateRole).isValid() && item->checkState() != Qt::Checked)
            languages.hidden.append(item->data(Qt::UserRole).toString());
    }
    languages.isCompact = m_compact->isChecked();
    languages.sqlHasBackslashEscapes = m_backslash->isChecked();
    languages.extensions = m_fields->extensions();
    languages.keywords = m_fields->keywords();
    m_window.setLanguageSettings(languages);
    // The own extensions count at once, also in open tabs and in Open and Save As.
    m_window.useOwnExtensions();
    emit changed();
}

} // namespace chrono_text
