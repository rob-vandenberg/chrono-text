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
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/scaled_sizes.h"
#include "chrono/look/toolbar_icon.h"

#include <QAction>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QToolButton>
#include <QCloseEvent>
#include <QMainWindow>
#include <QSettings>
#include <QTimer>

#include <utility>

// --- Version ------------------------------------------------------------
// dock_panel.cpp 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.2.88: A panel can open again at the next start
// v0.2.85: Delete belongs to the panel with the keyboard
// v0.2.78: Panels at the same side share it with tabs; the side is remembered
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
    if (settings != nullptr)
        m_reopens = isKeptReopening(*settings);
    // Another scale: the panel keeps its share of the window.
    whenScaled(this, [this] {
        const int before = std::exchange(m_scale, programScale());
        if (isVisible() && !isFloating() && before != m_scale)
            resizeTo(shownSize() * m_scale / before);
    });
    // Put back, by its button or by the mouse: once the window has given it its place.
    connect(this, &QDockWidget::topLevelChanged, this, [this](bool isLoose) {
        if (!isLoose)
            QTimer::singleShot(0, this, [this] { joinOthers(); });
    });
}

void DockPanel::resizeTo(int size)
{
    m_window->resizeDocks({this}, {size}, isAcross() ? Qt::Vertical : Qt::Horizontal);
}

void DockPanel::followedBy(QAction *item)
{
    item->setCheckable(true);
    // Also while it stands behind another one as a tab.
    connect(toggleViewAction(), &QAction::toggled, item, &QAction::setChecked);
    connect(item, &QAction::triggered, this, [this, item] {
        isHidden() ? open() : static_cast<void>(close());
        item->setChecked(!isHidden());
    });
}

Qt::DockWidgetArea DockPanel::side() const
{
    return m_window->dockWidgetArea(const_cast<DockPanel *>(this));
}

bool DockPanel::joinOthers()
{
    if (isHidden() || isFloating())
        return false;
    for (DockPanel *other : m_window->findChildren<DockPanel *>(Qt::FindDirectChildrenOnly)) {
        if (other == this || other->isHidden() || other->isFloating() || other->side() != side())
            continue;
        if (!m_window->tabifiedDockWidgets(other).contains(this))
            m_window->tabifyDockWidget(other, this);
        raise();
        return true;
    }
    return false;
}

int DockPanel::shownSize() const
{
    const QWidget *shown = this;
    // Behind another tab it keeps an old size.
    for (const QDockWidget *other : m_window->tabifiedDockWidgets(const_cast<DockPanel *>(this))) {
        if (!other->isHidden() && other->geometry().left() >= 0)
            shown = other;
    }
    if (geometry().left() >= 0)
        shown = this;
    return isAcross() ? shown->height() : shown->width();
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
    m_title->setMinimumWidth(1);  // a narrow panel cuts its title, and keeps its buttons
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

bool DockPanel::event(QEvent *event)
{
    // Pressed in a panel, Delete is never the one of the Edit menu: that would take something out of the text.
    if (event->type() == QEvent::ShortcutOverride) {
        if (const auto *key = static_cast<QKeyEvent *>(event); key->key() == Qt::Key_Delete && key->modifiers() == Qt::NoModifier) {
            event->accept();
            return true;
        }
    }
    return QDockWidget::event(event);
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
    return side() == Qt::BottomDockWidgetArea || side() == Qt::TopDockWidgetArea;
}

void DockPanel::open(bool takesKeyboard)
{
    const bool isNew = !m_isPlaced;
    const bool wasHidden = isHidden();
    m_isPlaced = true;
    if (isNew && m_settings != nullptr) {
        const auto kept = static_cast<Qt::DockWidgetArea>(m_settings->value(nameOf("side"), 0).toInt());
        if ((kept == Qt::LeftDockWidgetArea || kept == Qt::RightDockWidgetArea) && isAreaAllowed(kept) && kept != side())
            m_window->addDockWidget(kept, this);
    }
    if (isNew && m_settings != nullptr && m_settings->value(nameOf("loose"), false).toBool()) {
        setFloating(true);
        restoreGeometry(m_settings->value(nameOf("window")).toByteArray());  // it keeps to the screens there are
    }
    setAttribute(Qt::WA_ShowWithoutActivating, !takesKeyboard);  // a loose one is a window of its own
    show();
    const bool isShared = wasHidden && joinOthers();
    if (isNew && !isFloating() && !isShared) {
        const int kept = m_settings == nullptr ? 0 : m_settings->value(nameOf("size"), 0).toInt();
        resizeTo(scaledSize(kept > 0 ? kept : m_size));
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

void DockPanel::keepReopens()
{
    if (m_settings != nullptr)
        writeReopens(*m_settings, m_reopens);
}

void DockPanel::writeReopens(QSettings &settings, bool reopens) const
{
    settings.setValue(nameOf("reopens"), reopens);
}

bool DockPanel::isKeptReopening(const QSettings &settings) const
{
    return settings.value(nameOf("reopens"), false).toBool();
}

void DockPanel::keepOpen(bool isOpen, bool isInFront)
{
    if (m_settings == nullptr)
        return;
    m_settings->setValue(nameOf("open"), isOpen);
    m_settings->setValue(nameOf("in-front"), isOpen && isInFront);
}

bool DockPanel::wasOpen() const
{
    return m_settings != nullptr && m_reopens && m_settings->value(nameOf("open"), false).toBool();
}

bool DockPanel::wasInFront() const
{
    return m_settings != nullptr && m_settings->value(nameOf("in-front"), false).toBool();
}

void DockPanel::keep()
{
    // A window that is being destroyed hides its panels too, and no longer knows their places.
    const bool isClosing = qobject_cast<QMainWindow *>(static_cast<QObject *>(m_window)) == nullptr;
    if (m_settings == nullptr || !m_isPlaced || isClosing)
        return;
    m_settings->setValue(nameOf("loose"), isFloating());
    if (isFloating())
        m_settings->setValue(nameOf("window"), saveGeometry());
    else
        m_settings->setValue(nameOf("size"), qRound(shownSize() * 100.0 / programScale()));  // at 100%
    if (!isAcross() && side() != Qt::NoDockWidgetArea)
        m_settings->setValue(nameOf("side"), static_cast<int>(side()));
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
