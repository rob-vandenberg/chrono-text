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

#include "settings_pages/file_types_page_windows.h"

#include "chrono/look/scaled_sizes.h"
#include "chrono_library.h"
#include "documents/languages.h"
#include "files_on_disk/default_apps_windows.h"
#include "language_switch.h"

#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include <utility>

// --- Version ------------------------------------------------------------
// file_types_page_windows.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Initial release: Windows

namespace chrono_text {

WindowsFileTypesPage::WindowsFileTypesPage(std::function<void()> openDefaultApps)
    : SettingsPage(QT_TRANSLATE_NOOP("Settings", "File types"), {QStringLiteral("File Association")})
    , m_list(new LanguageList(true, Qt::Unchecked))
    , m_details(new QLabel)
    , m_button(new QPushButton)
{
    constexpr int listWidth = 260;
    constexpr int space = 12;
    QVBoxLayout *types = group(QT_TRANSLATE_NOOP("Settings", "Open with Chrono Text"));
    auto *row = new QHBoxLayout;
    row->setSpacing(space);
    setScaledFixedWidth(m_list, listWidth);
    for (int each = 0; each < m_list->count(); ++each)
        m_list->item(each)->setData(Qt::CheckStateRole, QVariant());  // no tick box: only Windows chooses
    m_details->setWordWrap(true);
    m_details->setTextFormat(Qt::PlainText);
    m_details->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_details->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    row->addWidget(m_list);
    row->addWidget(m_details, 1);
    types->addLayout(row, 1);
    types->addWidget(m_button, 0, Qt::AlignLeft);
    letGroupGrow(0);
    m_list->setCurrentRow(0);
    connect(m_list, &QListWidget::currentItemChanged, this, &WindowsFileTypesPage::showDetails);
    connect(m_button, &QPushButton::clicked, this, std::move(openDefaultApps));
    showDetails();
}

void WindowsFileTypesPage::showDetails()
{
    m_button->setText(tr("Default apps in Windows..."));
    const QListWidgetItem *item = m_list->currentItem();
    if (item == nullptr) {
        m_details->clear();
        return;
    }
    QStringList extensions = languages::extensionsOf(item->data(Qt::UserRole).toString());
    extensions.removeDuplicates();
    QStringList parts;
    if (extensions.isEmpty()) {
        parts << tr("This language has no extensions.");
    } else {
        QStringList dotted;
        QStringList programs;
        for (const QString &each : std::as_const(extensions)) {
            dotted << QLatin1Char('.') + each;
            const QString program = default_apps::programFor(each);
            programs << (program.isEmpty() ? tr("no program yet") : program);
        }
        programs.removeDuplicates();
        parts << tr("Files: %1").arg(dotted.join(QLatin1Char(' '))) << tr("They open with: %1").arg(programs.join(QStringLiteral(", ")));
    }
    parts << tr("Windows lets only you choose the program for a kind of file, in its own Settings.");
    m_details->setText(parts.join(QStringLiteral("\n\n")));
}

void WindowsFileTypesPage::changeEvent(QEvent *event)
{
    SettingsPage::changeEvent(event);
    if (event->type() == QEvent::LanguageChange)
        showDetails();
}

// Back from the Settings of Windows, it shows what was chosen there.
bool WindowsFileTypesPage::event(QEvent *event)
{
    if (event->type() == QEvent::WindowActivate || event->type() == QEvent::Show)
        showDetails();
    return SettingsPage::event(event);
}

} // namespace chrono_text
