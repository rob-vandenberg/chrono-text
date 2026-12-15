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
#include "main_window.h"
#include "settings/program_scale.h"
#include "settings/scaled_sizes.h"

#include <QCheckBox>
#include <QCoreApplication>
#include <QEvent>
#include <QHBoxLayout>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

#include <utility>

// --- Version ------------------------------------------------------------
// languages_page.cpp 0.1.56

// --- Version history ----------------------------------------------------
// v0.1.56: Initial release

namespace chrono_text {

LanguagesPage::LanguagesPage(MainWindow &window, QSettings &settings)
    : SettingsPage(QT_TRANSLATE_NOOP("Settings", "Languages"), {QStringLiteral("Language")})
    , m_window(window)
    , m_settings(settings)
    , m_saved(window.languageSettings())
    , m_list(new QListWidget)
{
    constexpr int listWidth = 260;
    constexpr int listHeight = 340;
    constexpr int besideList = 14;
    constexpr int betweenButtons = 6;
    QVBoxLayout *menu = group(QT_TRANSLATE_NOOP("Settings", "The Language menu shows"));
    auto *both = new QHBoxLayout;
    auto *buttons = new QVBoxLayout;
    menu->addLayout(both);
    both->addWidget(m_list);
    both->addLayout(buttons);
    both->addStretch(1);
    m_all = button(buttons, QT_TRANSLATE_NOOP("Settings", "All"));
    m_none = button(buttons, QT_TRANSLATE_NOOP("Settings", "None"));
    buttons->addStretch(1);
    setScaledFixedWidth(m_list, listWidth);
    whenScaled(this, [this, both, buttons] {
        m_list->setFixedHeight(scaledSize(listHeight));
        both->setSpacing(scaledSize(besideList));
        buttons->setSpacing(scaledSize(betweenButtons));
    });
    m_compact = tick(menu, QT_TRANSLATE_NOOP("Settings", "Compact: a submenu for each letter"));
    QVBoxLayout *sql = group("SQL");
    m_backslash = tick(sql, QT_TRANSLATE_NOOP("Settings", "Backslash is an escape character"));
    for (const LanguageInfo &language : languages::all()) {
        auto *item = new QListWidgetItem(m_list);
        item->setData(Qt::UserRole, language.name);
        item->setCheckState(Qt::Checked);
        if (language.name == languages::normal)
            item->setFlags(Qt::ItemIsSelectable);  // it always stays in the menu
    }
    nameLanguages();
    m_list->setCurrentRow(1);

    use(m_saved);
    connect(m_list, &QListWidget::itemChanged, this, &LanguagesPage::take);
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

void LanguagesPage::restoreDefaults()
{
    use({});
}

void LanguagesPage::changeEvent(QEvent *event)
{
    SettingsPage::changeEvent(event);
    if (event->type() == QEvent::LanguageChange)
        nameLanguages();
}

void LanguagesPage::nameLanguages()
{
    const bool wasShowing = std::exchange(m_isShowing, true);
    for (int row = 0; row < m_list->count(); ++row) {
        QListWidgetItem *item = m_list->item(row);
        item->setText(QCoreApplication::translate("Menu", languages::find(item->data(Qt::UserRole).toString())->menuText));
    }
    m_isShowing = wasShowing;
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
        item->setCheckState(languages.hidden.contains(item->data(Qt::UserRole).toString()) ? Qt::Unchecked : Qt::Checked);
    }
    m_compact->setChecked(languages.isCompact);
    m_backslash->setChecked(languages.sqlHasBackslashEscapes);
    m_isShowing = false;
    take();
}

void LanguagesPage::take()
{
    if (m_isShowing)
        return;
    LanguageSettings languages;
    for (int row = 0; row < m_list->count(); ++row) {
        if (const QListWidgetItem *item = m_list->item(row); item->checkState() != Qt::Checked)
            languages.hidden.append(item->data(Qt::UserRole).toString());
    }
    languages.isCompact = m_compact->isChecked();
    languages.sqlHasBackslashEscapes = m_backslash->isChecked();
    m_window.setLanguageSettings(languages);
    emit changed();
}

} // namespace chrono_text
