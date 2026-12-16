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

#include "panels/dock_panel.h"

#include "language_switch.h"
#include "settings/program_scale.h"
#include "settings/scaled_sizes.h"
#include "toolbar_icon.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QToolButton>
#include <QCloseEvent>
#include <QMainWindow>
#include <QSettings>

// --- Version ------------------------------------------------------------
// dock_panel.cpp 0.2.73

// --- Version history ----------------------------------------------------
// v0.2.73: Find in Files: opening without the keyboard
// v0.2.72: Initial release

namespace chrono_text {

DockPanel::DockPanel(const QString &key, Qt::DockWidgetAreas areas, Qt::DockWidgetArea first, int size, QSettings *settings, QMainWindow *window)
    : QDockWidget(window)
    , m_key(key)
    , m_size(size)
    , m_settings(settings)
    , m_window(window)
    , m_title(new QLabel)
    , m_loose(new QToolButton)
    , m_close(new QToolButton)
{
    setObjectName(key);
    setAllowedAreas(areas);
    setFeatures(DockWidgetClosable | DockWidgetMovable | DockWidgetFloatable);
    window->addDockWidget(first, this);
    hide();
    addTitleBar();
    window->installEventFilter(this);
}

void DockPanel::addTitleBar()
{
    // Its own one: a loose panel would get the frame of the desktop, which has no button to put it back.
    auto *bar = new QWidget;
    auto *row = new QHBoxLayout(bar);
    constexpr int beside = 4;
    setScaledMargins(row, QMargins(beside, 1, beside, 1));
    row->setSpacing(0);
    m_title->setAttribute(Qt::WA_TransparentForMouseEvents);  // the panel is dragged by its title
    row->addWidget(m_title, 1);
    for (QToolButton *button : {m_loose, m_close}) {
        constexpr int size = 16;
        button->setAutoRaise(true);
        button->setFocusPolicy(Qt::NoFocus);
        setScaledIconSize(button, size);
        row->addWidget(button);
    }
    setTitleBarWidget(bar);
    connect(this, &QDockWidget::windowTitleChanged, m_title, &QLabel::setText);
    connect(m_loose, &QToolButton::clicked, this, [this] {
        setFloating(!isFloating());
        if (isFloating())
            activateWindow();
    });
    connect(m_close, &QToolButton::clicked, this, &QWidget::close);
    const auto showHints = [this] {
        m_loose->setToolTip(isFloating() ? tr("Put it back") : tr("Pull it loose"));
        m_close->setToolTip(tr("Close"));
    };
    showTranslated(bar, showHints);
    connect(this, &QDockWidget::topLevelChanged, bar, showHints);
    showIcons();
}

void DockPanel::showIcons()
{
    m_loose->setIcon(toolbarIcon(QStringLiteral("panel-loose")));
    m_close->setIcon(toolbarIcon(QStringLiteral("close")));
}

void DockPanel::changeEvent(QEvent *event)
{
    QDockWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange)
        showIcons();  // light and dark have their own
}

bool DockPanel::eventFilter(QObject *watched, QEvent *event)
{
    // A loose panel is a window of its own: it isn't hidden along with the main window.
    if (watched == m_window && event->type() == QEvent::Hide && !event->spontaneous() && isVisible())
        keep();
    return QDockWidget::eventFilter(watched, event);
}

QString DockPanel::nameOf(const char *value) const
{
    return QStringLiteral("panels/%1/%2").arg(m_key, QLatin1String(value));
}

bool DockPanel::isAcross() const
{
    const Qt::DockWidgetArea area = m_window->dockWidgetArea(const_cast<DockPanel *>(this));
    return area == Qt::BottomDockWidgetArea || area == Qt::TopDockWidgetArea;
}

void DockPanel::open(bool takesKeyboard)
{
    const bool isNew = !m_isPlaced;
    m_isPlaced = true;
    if (isNew && m_settings != nullptr && m_settings->value(nameOf("loose"), false).toBool()) {
        setFloating(true);
        restoreGeometry(m_settings->value(nameOf("window")).toByteArray());  // it keeps to the screens there are
    }
    show();
    if (isNew && !isFloating()) {
        const int kept = m_settings == nullptr ? 0 : m_settings->value(nameOf("size"), 0).toInt();
        m_window->resizeDocks({this}, {kept > 0 ? kept : scaledSize(m_size)}, isAcross() ? Qt::Vertical : Qt::Horizontal);
    }
    if (!takesKeyboard)
        return;
    if (isFloating()) {
        raise();
        activateWindow();
    } else {
        m_window->activateWindow();
    }
    if (widget() != nullptr)
        widget()->setFocus();
}

void DockPanel::keep()
{
    if (m_settings == nullptr || !m_isPlaced)
        return;
    m_settings->setValue(nameOf("loose"), isFloating());
    if (isFloating())
        m_settings->setValue(nameOf("window"), saveGeometry());
    else
        m_settings->setValue(nameOf("size"), isAcross() ? height() : width());
}

void DockPanel::hideEvent(QHideEvent *event)
{
    if (!event->spontaneous())
        keep();
    QDockWidget::hideEvent(event);
}

void DockPanel::closeEvent(QCloseEvent *event)
{
    QDockWidget::closeEvent(event);
    if (event->isAccepted())
        emit closed();
}

} // namespace chrono_text
