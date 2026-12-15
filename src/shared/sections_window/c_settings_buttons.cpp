// SPDX-License-Identifier: AGPL-3.0-only
//
// CSettingsButtons, the buttons OK, Apply and Cancel of the windows with settings of every Chrono program.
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

#include "shared/sections_window/c_settings_buttons.h"

#include "shared/sections_window/c_window_look.h"

#include <QEvent>
#include <QLayout>
#include <QPushButton>

// --- Version ------------------------------------------------------------
// c_settings_buttons.cpp 0.1.63

// --- Version history ----------------------------------------------------
// v0.1.63: Initial release, taken out of c_settings_window

namespace {

constexpr int betweenButtons = 6;

} // namespace

CSettingsButtons::CSettingsButtons(QWidget *parent)
    : QDialogButtonBox(parent)
    , m_ok(addButton(QDialogButtonBox::Ok))
    , m_apply(addButton(QDialogButtonBox::Apply))
    , m_cancel(addButton(QDialogButtonBox::Cancel))
{
    for (QPushButton *button : {m_ok, m_apply, m_cancel}) {
        button->setAutoDefault(false);
        button->setDefault(false);
    }
    CWindowLook::whenScaled(this, [this] { layout()->setSpacing(CWindowLook::scaledSize(betweenButtons)); });
    showTexts();
    showIcons();
}

bool CSettingsButtons::event(QEvent *event)
{
    const bool isDone = QDialogButtonBox::event(event);
    // The button box makes its accept button the default as it is shown.
    if (event->type() == QEvent::Show)
        m_ok->setDefault(false);
    return isDone;
}

void CSettingsButtons::changeEvent(QEvent *event)
{
    QDialogButtonBox::changeEvent(event);
    if (event->type() == QEvent::LanguageChange)
        showTexts();
    else if (event->type() == QEvent::PaletteChange)
        showIcons();
}

void CSettingsButtons::showTexts()
{
    m_ok->setText(tr("OK"));
    m_apply->setText(tr("Apply"));
    m_cancel->setText(tr("Cancel"));
}

void CSettingsButtons::showIcons()
{
    // Again after a switch between light and dark. On Windows buttons have no icons.
#ifndef Q_OS_WIN
    m_ok->setIcon(CWindowLook::icon(QStringLiteral("ok")));
    m_apply->setIcon(CWindowLook::icon(QStringLiteral("ok")));
    m_cancel->setIcon(CWindowLook::icon(QStringLiteral("cancel")));
#endif
}
