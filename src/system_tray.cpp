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

#include "system_tray.h"

#include "documents/document.h"
#include "documents/document_tabs.h"
#include "language_switch.h"
#include "main_window.h"

#include <QAction>
#include <QApplication>
#include <QEvent>
#include <QMenu>
#include <QSettings>
#include <QTimer>

// --- Version ------------------------------------------------------------
// system_tray.cpp 0.3.130

// --- Version history ----------------------------------------------------
// v0.3.130: Find in Files in the menu, and a line below Activate
// v0.2.125: Initial release

namespace chrono_text {

namespace {

const QString useKey = QStringLiteral("window/system-tray");

std::function<bool()> &availability()
{
    static std::function<bool()> isAvailable = [] { return QSystemTrayIcon::isSystemTrayAvailable(); };
    return isAvailable;
}

} // namespace

SystemTray::SystemTray(MainWindow &window, QSettings *settings)
    : QObject(&window)
    , m_window(window)
    , m_settings(settings)
    , m_menu(new QMenu)
{
    if (m_settings != nullptr)
        m_use = keptUse(*m_settings);
    QAction *activate = m_menu->addAction(QString(), this, &SystemTray::activate);
    m_menu->addSeparator();
    QAction *newTab = m_menu->addAction(QString(), this, &SystemTray::newTab);
    QAction *newAndPaste = m_menu->addAction(QString(), this, &SystemTray::newAndPaste);
    QAction *open = m_menu->addAction(QString(), this, &SystemTray::open);
    QAction *findInFiles = m_menu->addAction(QString(), this, &SystemTray::findInFiles);
    m_menu->addSeparator();
    QAction *close = m_menu->addAction(QString(), this, &SystemTray::closeIcon);
    showTranslated(m_menu, [=] {
        activate->setText(QCoreApplication::translate("SystemTray", "Activate"));
        newTab->setText(QCoreApplication::translate("SystemTray", "New"));
        newAndPaste->setText(QCoreApplication::translate("SystemTray", "New and Paste"));
        open->setText(QCoreApplication::translate("SystemTray", "Open..."));
        findInFiles->setText(QCoreApplication::translate("SystemTray", "Find in Files..."));
        close->setText(QCoreApplication::translate("SystemTray", "Close Tray Icon"));
    });
    m_window.installEventFilter(this);
}

SystemTray::~SystemTray()
{
    removeIcon();
    delete m_menu;
}

bool SystemTray::isAvailable()
{
    return availability()();
}

void SystemTray::setAvailability(std::function<bool()> isAvailable)
{
    availability() = std::move(isAvailable);
}

void SystemTray::setUse(TrayUse use)
{
    m_use = use;
}

void SystemTray::keepUse()
{
    if (m_settings != nullptr)
        writeUse(*m_settings, m_use);
}

void SystemTray::writeUse(QSettings &settings, TrayUse use)
{
    settings.setValue(useKey, static_cast<int>(use));
}

TrayUse SystemTray::keptUse(const QSettings &settings)
{
    const int kept = settings.value(useKey, 0).toInt();
    return kept >= 0 && kept <= static_cast<int>(TrayUse::Both) ? static_cast<TrayUse>(kept) : TrayUse::Nothing;
}

bool SystemTray::minimizesToTray() const
{
    return (m_use == TrayUse::Minimize || m_use == TrayUse::Both) && isAvailable();
}

bool SystemTray::closesToTray() const
{
    return (m_use == TrayUse::Close || m_use == TrayUse::Both) && isAvailable();
}

void SystemTray::hideWindow()
{
    showIcon();
    m_window.hide();
}

void SystemTray::startInTray()
{
    m_isPinned = true;
    showIcon();
}

void SystemTray::showIcon()
{
    if (m_icon == nullptr) {
        m_icon = new QSystemTrayIcon(m_window.windowIcon(), this);
        m_icon->setToolTip(QStringLiteral("Chrono Text"));
        m_icon->setContextMenu(m_menu);
        connect(m_icon, &QSystemTrayIcon::activated, this, &SystemTray::clicked);
    }
    if (!m_isIconShown) {
        // The program goes on while it is only in the tray.
        m_quitsWithLastWindow = QApplication::quitOnLastWindowClosed();
        QApplication::setQuitOnLastWindowClosed(false);
    }
    m_icon->show();
    m_isIconShown = true;
}

void SystemTray::removeIcon()
{
    if (m_icon != nullptr)
        m_icon->hide();
    if (m_isIconShown)
        QApplication::setQuitOnLastWindowClosed(m_quitsWithLastWindow);
    m_isIconShown = false;
    m_isPinned = false;
}

void SystemTray::clicked(QSystemTrayIcon::ActivationReason reason)
{
    if (reason == QSystemTrayIcon::Trigger)
        activate();
    else if (reason == QSystemTrayIcon::MiddleClick)
        newAndPaste();
}

void SystemTray::showWindow()
{
    m_window.comeToFront();
}

void SystemTray::activate()
{
    showWindow();
}

void SystemTray::newTab()
{
    showWindow();
    m_window.actionFor(Command::New)->trigger();
}

void SystemTray::newAndPaste()
{
    showWindow();
    // An untitled tab that is still empty takes the text itself.
    const Document *current = m_window.documentTabs()->current();
    if (current == nullptr || !current->isEmptyUnchangedNew())
        m_window.actionFor(Command::New)->trigger();
    m_window.actionFor(Command::Paste)->trigger();
}

void SystemTray::open()
{
    showWindow();
    // After the menu has closed.
    QTimer::singleShot(0, this, [this] { m_window.actionFor(Command::Open)->trigger(); });
}

void SystemTray::findInFiles()
{
    showWindow();
    // After the menu has closed.
    QTimer::singleShot(0, this, [this] { m_window.actionFor(Command::FindInFiles)->trigger(); });
}

void SystemTray::closeIcon()
{
    const bool isHidden = !m_window.isVisible();
    removeIcon();
    if (!isHidden)
        return;
    // Chrono Text closes the normal way; when the user keeps it, the window comes back, so it never runs unseen.
    if (m_window.exit())
        emit exited();
    else
        showWindow();
}

bool SystemTray::eventFilter(QObject *watched, QEvent *event)
{
    // The window is back: the icon goes, unless the program was started in the tray. Only when the program shows it: the window system
    // may still tell of the minimizing afterwards, with a spontaneous Show of the window that is hidden by then.
    if (watched == &m_window && event->type() == QEvent::Show && !event->spontaneous() && m_isIconShown && !m_isPinned)
        removeIcon();
    return QObject::eventFilter(watched, event);
}

} // namespace chrono_text
