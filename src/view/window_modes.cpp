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

#include "view/window_modes.h"

#include "documents/document_status_bar.h"
#include "documents/document_tabs.h"
#include "documents/document.h"
#include "documents/text_styler.h"
#include "settings/program_scale.h"
#include "toolbar/toolbar.h"
#include "toolbar_icon.h"
#include "window_place.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QApplication>
#include <QDockWidget>
#include <QKeyEvent>
#include <QLayout>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QStyle>
#include <QToolButton>
#include <QWindow>

// --- Version ------------------------------------------------------------
// window_modes.cpp 0.2.87

// --- Version history ----------------------------------------------------
// v0.2.87: The toolbar is gone in every mode
// v0.2.83: The area of tabs in use alone
// v0.2.81: Initial release

namespace chrono_text {

namespace {

constexpr int buttonIcon = 16;  // at 100%
constexpr int besideButton = 4;

} // namespace

bool WindowModes::canStayOnTop()
{
    return !QGuiApplication::platformName().startsWith(QLatin1String("wayland"));
}

WindowModes::WindowModes(const Parts &parts, const std::map<Command, QAction *> &actions, QObject *parent)
    : QObject(parent)
    , m_parts(parts)
    , m_onTop(actions.at(Command::AlwaysOnTop))
    , m_menuBar(parts.window->menuBar())
    , m_center(parts.window->centralWidget())
    , m_back(new QToolButton(m_center))
{
    m_onTop->setCheckable(true);
    m_onTop->setEnabled(canStayOnTop());
    m_back->setObjectName(QStringLiteral("back-to-window"));
    m_back->setFocusPolicy(Qt::NoFocus);
    m_back->hide();
    connect(m_back, &QToolButton::clicked, this, &WindowModes::leave);
    connect(m_parts.styler, &TextStyler::lookChanged, this, &WindowModes::showAround);
    for (const QAction *item : m_parts.window->menuBar()->actions()) {
        if (const QMenu *menu = item->menu()) {
            connect(menu, &QMenu::aboutToShow, this, [this] { m_parts.window->menuBar()->setMaximumHeight(QWIDGETSIZE_MAX); });
            connect(menu, &QMenu::aboutToHide, this, &WindowModes::showMenuBar, Qt::QueuedConnection);
        }
    }
    qApp->installEventFilter(this);
}

bool WindowModes::run(Command command)
{
    const auto turn = [this](Mode mode) { m_mode == mode ? leave() : enter(mode); };
    switch (command) {
    case Command::AlwaysOnTop: {
        const Qt::WindowFlags flags = (m_mode == Mode::PostIt ? m_flags : m_parts.window->windowFlags()).setFlag(Qt::WindowStaysOnTopHint, m_onTop->isChecked());
        if (m_mode == Mode::PostIt)
            m_flags = flags;  // it is on top already, and counts again after it
        else
            setFlags(flags);
        return true;
    }
    case Command::FullScreen:
        turn(Mode::FullScreen);
        return true;
    case Command::PostIt:
        turn(Mode::PostIt);
        return true;
    case Command::DistractionFree:
        turn(Mode::DistractionFree);
        return true;
    default:
        return false;
    }
}

void WindowModes::setFlags(Qt::WindowFlags flags, bool isNewWindow)
{
    QWidget *window = m_parts.window;
    if (window->windowHandle() == nullptr) {
        window->setWindowFlags(flags);
        return;
    }
    if (isNewWindow) {
        window->setWindowFlags(flags);
        window->show();
        return;
    }
    // setWindowFlags() would take the window away and bring it back, at another place on some desktops.
    window->overrideWindowFlags(flags);
    window->windowHandle()->setFlags(flags);
}

void WindowModes::enter(Mode mode)
{
    if (mode != Mode::FullScreen)
        emit textAlone();
    QMainWindow *window = m_parts.window;
    const auto isFull = [](Mode of) { return of == Mode::FullScreen || of == Mode::DistractionFree; };
    const bool isFirst = m_mode == Mode::None;
    const bool staysFull = isFull(m_mode) && isFull(mode);  // only what is around the text changes
    // Between a full screen and the Post-It a Wayland desktop mixes up who draws the title bar, unless the window is a new one.
    const bool isNewWindow = !isFirst && !canStayOnTop();
    if (!staysFull)
        end(isNewWindow);
    // Once: from one mode to another the window is still on its way back, and what it was before the first one counts.
    if (isFirst) {
        WindowPlace::pause(window, true);  // also when the program stops in the mode, the next start has the window of now
        m_flags = window->windowFlags();
        m_states = window->windowState();
        m_place = window->pos();
        m_inside = window->geometry();
        hidePanels();
        m_parts.statusBar->setAllowed(false);
        m_parts.toolbar->setAllowed(false);
    }
    m_mode = mode;
    m_parts.tabs->setTabBarShown(mode == Mode::FullScreen);
    m_parts.tabs->setAlone(mode != Mode::FullScreen);
    showMenuBar();
    if (mode == Mode::PostIt) {
        setFlags(m_flags | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint, isNewWindow);
        if (!(m_states & (Qt::WindowMaximized | Qt::WindowFullScreen)))
            window->setGeometry(m_inside);
    } else if (!staysFull) {
        window->setWindowState(m_states | Qt::WindowFullScreen);
    }
    showAround();
    if (const Document *document = m_parts.tabs->current(); document != nullptr)
        document->textArea()->setFocus();
}

void WindowModes::leave()
{
    if (m_mode == Mode::None)
        return;
    end(false);
    m_parts.statusBar->setAllowed(true);
    m_parts.toolbar->setAllowed(true);
    showAround();  // first: the panels need that room
    showPanels();
    WindowPlace::pause(m_parts.window, false);
}

void WindowModes::end(bool isNewWindow)
{
    if (m_mode == Mode::None)
        return;
    QMainWindow *window = m_parts.window;
    const bool isPostIt = m_mode == Mode::PostIt;
    m_mode = Mode::None;
    if (isPostIt) {
        setFlags(m_flags, isNewWindow);
        if (!(m_states & Qt::WindowMaximized)) {
            window->resize(m_inside.size());
            window->move(m_place);
            if (window->windowHandle() != nullptr)
                window->windowHandle()->setFramePosition(m_place);  // move() counts from the title bar only once its size is known
        }
    } else {
        window->setWindowState(m_states);
    }
    showMenuBar();
    m_parts.tabs->setTabBarShown(true);
    m_parts.tabs->setAlone(false);
}

void WindowModes::hidePanels()
{
    m_panels.clear();
    m_front.clear();
    for (QDockWidget *panel : m_parts.window->findChildren<QDockWidget *>(Qt::FindDirectChildrenOnly)) {
        if (panel->isHidden() || panel->isFloating())
            continue;
        m_panels.push_back(panel);
        if (!panel->visibleRegion().isEmpty())
            m_front.emplace_back(panel, panel->size());
    }
    for (QDockWidget *panel : m_panels)
        panel->hide();
}

void WindowModes::showPanels()
{
    for (QDockWidget *panel : m_panels)
        panel->show();
    for (const auto &[panel, size] : m_front) {
        panel->raise();
        m_parts.window->resizeDocks({panel}, {size.width()}, Qt::Horizontal);
        m_parts.window->resizeDocks({panel}, {size.height()}, Qt::Vertical);
    }
    m_panels.clear();
    m_front.clear();
}

void WindowModes::showAround()
{
    QWidget *center = m_parts.window->centralWidget();
    const Document *document = m_parts.tabs->current();
    const bool isFree = m_mode == Mode::DistractionFree;
    const int side = isFree ? center->width() / m_parts.styler->look().margins.distractionFreePart : 0;
    center->layout()->setContentsMargins(side, 0, side, 0);
    if (isFree && document != nullptr) {
        // The room beside the text has its color.
        const auto back = static_cast<unsigned int>(document->textArea()->send(SCI_STYLEGETBACK, STYLE_DEFAULT));
        QPalette palette;
        palette.setColor(QPalette::Window, QColor(static_cast<int>(back & 0xFF), static_cast<int>((back >> 8) & 0xFF), static_cast<int>((back >> 16) & 0xFF)));
        center->setPalette(palette);
    } else {
        center->setPalette(QPalette());
    }
    center->setAutoFillBackground(isFree);
    m_back->setVisible(m_mode != Mode::None);
    if (m_mode == Mode::None)
        return;
    m_back->setIcon(toolbarIcon(QStringLiteral("back-to-window")));
    m_back->setIconSize(QSize(scaledSize(buttonIcon), scaledSize(buttonIcon)));
    m_back->setToolTip(tr("Back to the window (Esc)"));
    m_back->adjustSize();
    // Beside the scroll bar, so that both can be used.
    const int bar = isFree ? 0 : center->style()->pixelMetric(QStyle::PM_ScrollBarExtent);
    m_back->move(center->width() - bar - m_back->width() - scaledSize(besideButton), scaledSize(besideButton));
    m_back->raise();
}

void WindowModes::showMenuBar()
{
    QMenuBar *menuBar = m_parts.window->menuBar();
    const bool isInUse = menuBar->hasFocus() || qobject_cast<QMenu *>(QApplication::activePopupWidget()) != nullptr;
    // Without height, not hidden: the keys of a hidden menu bar don't work.
    menuBar->setMaximumHeight(m_mode == Mode::None || isInUse ? QWIDGETSIZE_MAX : 0);
}

bool WindowModes::leavesWith(QObject *receiver) const
{
    const auto *widget = qobject_cast<const QWidget *>(receiver);
    if (widget == nullptr || widget->window() != m_parts.window || QApplication::activePopupWidget() != nullptr)
        return false;
    const Document *document = m_parts.tabs->current();
    if (document != nullptr && (widget == document->textArea() || widget == document->textArea()->viewport()))
        return !m_parts.needsEscape() && document->textArea()->send(SCI_GETSELECTIONS) <= 1;
    // A panel, the bar of Incremental Search and the menu bar have their own use for it.
    return widget == m_parts.window || widget == m_parts.window->centralWidget() || m_parts.tabs->isAncestorOf(widget);
}

bool WindowModes::eventFilter(QObject *watched, QEvent *event)
{
    if (m_mode == Mode::None)
        return false;
    switch (event->type()) {
    case QEvent::KeyPress: {
        const auto *press = static_cast<const QKeyEvent *>(event);
        if (press->key() != Qt::Key_Escape || press->modifiers() != Qt::NoModifier || !leavesWith(watched))
            return false;
        leave();
        return true;
    }
    case QEvent::FocusIn:
    case QEvent::FocusOut:
        if (watched == m_menuBar)
            QMetaObject::invokeMethod(this, &WindowModes::showMenuBar, Qt::QueuedConnection);
        return false;
    case QEvent::Resize:
        if (watched == m_center)
            QMetaObject::invokeMethod(this, &WindowModes::showAround, Qt::QueuedConnection);
        return false;
    case QEvent::WindowStateChange:
        // The desktop took the window out of the full screen.
        if (watched == m_parts.window && m_mode != Mode::PostIt && !(m_parts.window->windowState() & (Qt::WindowFullScreen | Qt::WindowMinimized)))
            QMetaObject::invokeMethod(this, &WindowModes::leave, Qt::QueuedConnection);
        return false;
    default:
        return false;
    }
}

} // namespace chrono_text
