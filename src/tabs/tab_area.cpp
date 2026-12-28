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

#include "tabs/tab_area.h"

#include "documents/document_tab_bar.h"
#include "documents/pending_changes_dot.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "files_on_disk/shown_path.h"
#include "tabs/tab_board.h"
#include "tabs/tab_look.h"
#include "tabs/text_stack.h"
#include "chrono/look/toolbar_icon.h"

#include <ScintillaEditBase.h>

#include <QCoreApplication>
#include <QEvent>
#include <QHBoxLayout>
#include <QMouseEvent>
#include <QPainter>
#include <QPixmap>
#include <QSplitter>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>

// --- Version ------------------------------------------------------------
// tab_area.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v1.3.181: Comment: small tabs have the smaller text
// v1.2.174: Paths are shown as Windows writes them
// v1.0.133: Uses the Chrono C++ library
// v0.3.127: A tab dragged out of the window can go to another instance
// v0.2.92: A large file says so in its hint
// v0.2.83: Initial release

namespace chrono_text {

namespace {

constexpr int tabIconPixels = 16;     // at 100%
constexpr const char *pinButtonName = "pin";

// Empty for no icon.
QString stateIconName(const Document *document, bool isOther)
{
    const QString set = isOther ? QStringLiteral("tab-other-") : QStringLiteral("tab-");
    if (document->isFollowing())
        return QStringLiteral("tab-monitoring");
    // Pending changes go before all else; in the first set they are the dot, and a saved file has no icon.
    if (document->isUnsaved())
        return isOther ? set + QStringLiteral("unsaved") : QString();
    if (document->isReadOnly() || document->isReadOnlyOnDisk() || document->isUnreachable())
        return set + QStringLiteral("read-only");
    return isOther ? set + QStringLiteral("saved") : QString();
}

QToolButton *tabButton(QWidget *parent, const QString &objectName)
{
    auto *button = new QToolButton(parent);
    button->setObjectName(objectName);
    button->setAutoRaise(true);
    button->setFocusPolicy(Qt::NoFocus);
    return button;
}

} // namespace

TabArea::TabArea(QWidget *parent)
    : QWidget(parent)
    , m_tabBar(new DocumentTabBar(this))
    , m_board(new TabBoard(m_tabBar, this))
    , m_splitter(new QSplitter(this))
    , m_stack(new TextStack(m_splitter))
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(m_tabBar);
    layout->addWidget(m_splitter, 1);
    m_board->hide();
    m_splitter->setChildrenCollapsible(false);
    connect(m_splitter, &QSplitter::splitterMoved, this, [this] {
        constexpr int full = 100;
        m_columnWidth = qRound(static_cast<double>(m_board->width()) * full / programScale());
        emit columnWidthChanged();
    });
    m_tabBar->setColors([this](int index) { return colorOf(index); });
    connect(m_tabBar, &DocumentTabBar::emptyDoubleClicked, this, &TabArea::newRequested);
    connect(m_tabBar, &DocumentTabBar::tabMiddleClicked, this, [this](int index) { emit closeRequested(documentAt(index)); });
    connect(m_tabBar, &DocumentTabBar::menuAsked, this, [this](int index, const QPoint &place) {
        m_tabBar->setCurrentIndex(index);
        emit menuAsked(place);
    });
    connect(m_tabBar, &DocumentTabBar::pointedAt, this, [this](int index, const QRect &place) {
        // Never the active tab: its text is there.
        Document *document = index == m_tabBar->currentIndex() ? nullptr : documentAt(index);
        emit pointedAt(document, document == nullptr ? nullptr : textAreaOf(document), place);
    });
    connect(m_tabBar, &QTabBar::currentChanged, this, [this](int index) {
        Document *document = documentAt(index);
        if (document == nullptr)
            return;
        m_stack->setCurrentWidget(textAreaOf(document));
        showButtons();
        m_board->showCurrent();
        emit currentChanged(document);
    });
    connect(m_tabBar, &DocumentTabBar::tabDoubleClicked, this, [this](int index) {
        if (m_settings.doubleClickCloses)
            emit closeRequested(documentAt(index));
    });
    connect(m_tabBar, &QTabBar::tabMoved, this, &TabArea::arrangementChanged);
    connect(m_tabBar, &DocumentTabBar::pressed, this, &TabArea::used);
    connect(m_tabBar, &DocumentTabBar::currentPressed, this, &TabArea::currentPressed);
    connect(m_tabBar, &DocumentTabBar::letGo, this, [this](int index, const QPoint &place) { emit letGo(documentAt(index), place); });
    connect(m_tabBar, &DocumentTabBar::draggedOut, this, [this](int index) { emit draggedOut(documentAt(index)); });
    whenScaled(m_tabBar, [this] {
        m_tabBar->setIconSize(QSize(scaledSize(tabIconPixels), scaledSize(tabIconPixels)));
        for (int index = 0; index < m_tabBar->count(); ++index)
            showDot(index, false);  // the next one has the new size
        m_tabBar->setSettings(m_settings);  // the smaller text of small tabs
        showStates();
        arrange();
    });
}

void TabArea::setTabBarShown(bool isShown)
{
    m_isShown = isShown;
    arrange();
}

// Where the tabs are: above the text in one row or more, at its left side, or nowhere.
void TabArea::arrange()
{
    const bool isShown = m_isShown && !m_settings.isHidden;
    const bool isColumn = m_settings.isVertical;
    const bool hasBoard = isColumn || m_settings.hasRows;
    m_tabBar->setVisible(isShown && !hasBoard);
    if (!isShown || !hasBoard) {
        m_board->hide();
        return;
    }
    constexpr int narrowest = 80;
    if (isColumn) {
        m_splitter->insertWidget(0, m_board);
        m_board->setMinimumWidth(scaledSize(narrowest));
    } else {
        qobject_cast<QVBoxLayout *>(layout())->insertWidget(1, m_board);
        m_board->setMinimumWidth(0);
    }
    m_board->show();
    m_board->setShape(isColumn ? TabBoard::Shape::Column : TabBoard::Shape::Rows);
    if (isColumn) {
        const int width = scaledSize(m_columnWidth);
        m_splitter->setStretchFactor(0, 0);
        m_splitter->setStretchFactor(1, 1);
        m_splitter->setSizes({width, std::max(1, m_splitter->width() - width - m_splitter->handleWidth())});
    }
}

void TabArea::setColumnWidth(int width)
{
    m_columnWidth = width;
    arrange();
}

void TabArea::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    m_board->placeTabs();  // the most rows there may be follow the height of the window
}

void TabArea::move(Document *document, int index)
{
    const int from = indexOf(document);
    if (from >= 0 && index >= 0 && index < m_tabBar->count() && index != from)
        m_tabBar->moveTab(from, index);
}

void TabArea::setColors(const std::array<QColor, Document::tabColors> &colors)
{
    m_colors = colors;
    showStates();
}

QColor TabArea::colorOf(int index) const
{
    const Document *document = documentAt(index);
    return document == nullptr || document->tabColor() == 0 ? QColor() : m_colors.at(static_cast<std::size_t>(document->tabColor() - 1));
}

QIcon TabArea::iconOf(const Document *document) const
{
    if (document->isUnsaved() && !m_settings.hasOtherIcons) {
        // In the middle of a picture as large as the icons.
        const PendingChangesDot dot;
        const double ratio = devicePixelRatio();
        const QSize size = m_tabBar->iconSize();
        QPixmap picture(size * ratio);
        picture.setDevicePixelRatio(ratio);
        picture.fill(Qt::transparent);
        QPainter painter(&picture);
        dot.draw(painter, QRect(QPoint((size.width() - dot.width()) / 2, (size.height() - dot.height()) / 2), dot.size()));
        return picture;
    }
    const QString icon = stateIconName(document, m_settings.hasOtherIcons);
    return icon.isEmpty() ? QIcon() : toolbarIcon(icon);
}

void TabArea::setSettings(const TabSettings &settings)
{
    m_settings = settings;
    m_tabBar->setSettings(settings);
    showStates();
    arrange();
}

void TabArea::showStates()
{
    for (Document *document : documents())
        showState(document);
    m_tabBar->placeTabs();
}

void TabArea::showButtons()
{
    for (int index = 0; index < m_tabBar->count(); ++index)
        showButtons(index);
    m_tabBar->placeTabs();
}

// The active tab has its buttons, the others only when the settings say so; a pinned tab always has its pin. A button that does not show takes
// no room.
void TabArea::showButtons(int index)
{
    const Document *document = documentAt(index);
    QWidget *buttons = m_tabBar->tabButton(index, QTabBar::RightSide);
    if (document == nullptr || buttons == nullptr)
        return;
    const bool hasButtons = index == m_tabBar->currentIndex() || m_settings.othersHaveButtons;
    for (QToolButton *button : buttons->findChildren<QToolButton *>()) {
        const bool isPin = button->objectName() == QLatin1String(pinButtonName);
        const bool isOn = isPin ? m_settings.hasPinButton && (!m_settings.onlyPinnedHavePins || document->isPinned()) : m_settings.hasCloseButton;
        button->setVisible(isOn && (hasButtons || (isPin && document->isPinned())));
    }
    buttons->adjustSize();  // the tab keeps the size this widget has, not the one its buttons need
    buttons->layout()->setGeometry(buttons->rect());  // while the tab bar is hidden too, where the board shows them
}

void TabArea::showDot(int index, bool isShown)
{
    QWidget *dot = m_tabBar->tabButton(index, QTabBar::LeftSide);
    if (isShown == (dot != nullptr))
        return;
    m_tabBar->setTabButton(index, QTabBar::LeftSide, isShown ? new PendingChangesDot(m_tabBar) : nullptr);
    delete dot;
}

// A tab that a click chose gets its buttons under the mouse: the second click of a double click belongs to the tab.
bool TabArea::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::MouseButtonPress || event->type() == QEvent::MouseButtonDblClick) {
        for (int index = 0; index < m_tabBar->count(); ++index) {
            const auto *mouse = static_cast<QMouseEvent *>(event);
            if (watched->parent() != m_tabBar->tabButton(index, QTabBar::RightSide) || !m_tabBar->isSecondClick(index, mouse))
                continue;
            // Not now: the button that is being clicked goes with its tab.
            if (event->type() == QEvent::MouseButtonDblClick && mouse->button() == Qt::LeftButton && m_settings.doubleClickCloses)
                QMetaObject::invokeMethod(documentAt(index), [this, document = documentAt(index)] { emit closeRequested(document); }, Qt::QueuedConnection);
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void TabArea::setBorder(int pixels)
{
    m_stack->setBorder(pixels);
}

void TabArea::add(Document *document, ScintillaEditBase *textArea, int index)
{
    m_stack->addWidget(textArea);
    const int at = m_tabBar->insertTab(index, QString());
    m_tabBar->setTabData(at, QVariant::fromValue(static_cast<QObject *>(document)));

    auto *buttons = new QWidget(m_tabBar);
    auto *row = new QHBoxLayout(buttons);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(0);
    QToolButton *pin = tabButton(buttons, QString::fromLatin1(pinButtonName));
    pin->setCheckable(true);
    QToolButton *close = tabButton(buttons, QStringLiteral("close"));
    row->addWidget(pin);
    row->addWidget(close);
    for (QToolButton *button : {pin, close})
        button->installEventFilter(this);
    m_tabBar->setTabButton(at, QTabBar::RightSide, buttons);
    connect(pin, &QToolButton::toggled, document, [document](bool pinned) {
        if (document->isPinned() != pinned)
            document->setPinned(pinned);
    });
    connect(close, &QToolButton::clicked, this, [this, document] { emit closeRequested(document); });
    showDocument(document);
    // The first tab became current while it was added, before it knew its document.
    if (m_tabBar->currentIndex() == at) {
        m_stack->setCurrentWidget(textArea);
        emit currentChanged(document);
    }
}

void TabArea::remove(const Document *document)
{
    const int index = indexOf(document);
    if (index < 0)
        return;
    ScintillaEditBase *textArea = textAreaOf(document);
    m_tabBar->removeTab(index);
    m_stack->removeWidget(textArea);
    m_tabBar->placeTabs();
}

void TabArea::showDocument(Document *document)
{
    showState(document);
    m_tabBar->placeTabs();
}

bool TabArea::has(const Document *document) const
{
    return indexOf(document) >= 0;
}

ScintillaEditBase *TabArea::textAreaOf(const Document *document) const
{
    for (ScintillaEditBase *each : document->textAreas()) {
        if (each->parentWidget() == m_stack)
            return each;
    }
    return nullptr;
}

ScintillaEditBase *TabArea::textArea() const
{
    const Document *document = current();
    return document == nullptr ? nullptr : textAreaOf(document);
}

void TabArea::setIsInUse(bool isInUse)
{
    m_tabBar->setIsInUse(isInUse);
    m_board->viewport()->update();
}

// Where a tab that is let go at this place on the screen comes; -1 is not on the tabs.
int TabArea::dropIndex(const QPoint &place) const
{
    const bool isBoard = m_board->isVisible();
    const QWidget *row = isBoard ? m_board->viewport() : static_cast<QWidget *>(m_tabBar);
    const QPoint inside = row->mapFromGlobal(place);
    if (!row->isVisible() || !row->rect().contains(inside))
        return -1;
    const int index = isBoard ? m_board->tabAt(inside) : m_tabBar->tabAt(inside);
    return index < 0 ? count() : index;
}

std::vector<Document *> TabArea::documents() const
{
    std::vector<Document *> all;
    for (int index = 0; index < m_tabBar->count(); ++index)
        all.push_back(documentAt(index));
    return all;
}

Document *TabArea::current() const
{
    return documentAt(m_tabBar->currentIndex());
}

void TabArea::setCurrent(Document *document)
{
    const int index = indexOf(document);
    if (index >= 0)
        m_tabBar->setCurrentIndex(index);
}

int TabArea::count() const
{
    return m_tabBar->count();
}

void TabArea::setMayLeave(const std::function<bool(const Document *)> &mayLeave)
{
    m_tabBar->setMayLeave([this, mayLeave](int index) {
        const Document *document = documentAt(index);
        return document != nullptr && mayLeave(document);
    });
}

DocumentTabBar *TabArea::tabBar() const
{
    return m_tabBar;
}

int TabArea::indexOf(const Document *document) const
{
    for (int index = 0; index < m_tabBar->count(); ++index) {
        if (documentAt(index) == document)
            return index;
    }
    return -1;
}

Document *TabArea::documentAt(int index) const
{
    if (index < 0 || index >= m_tabBar->count())
        return nullptr;
    return static_cast<Document *>(m_tabBar->tabData(index).value<QObject *>());
}

void TabArea::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange || event->type() == QEvent::ApplicationPaletteChange) {
        showStates();
    }
}

void TabArea::showState(Document *document)
{
    const int index = indexOf(document);
    if (index < 0)
        return;
    QString name = tab_look::shortened(document->displayName(), m_settings.longestName);
    if (const QString &sign = document->tabNote().sign; !sign.isEmpty())
        name += QLatin1Char(' ') + sign;
    m_tabBar->setTabText(index, name.replace(QLatin1Char('&'), QStringLiteral("&&")));  // never a mnemonic
    QString hint = document->isNew() ? document->displayName() : shownPath(document->path());
    if (document->limits().has_value() || document->isForLargeText())
        hint += QLatin1Char('\n') + QCoreApplication::translate("Documents", "Large file: no language colors, and some functions are off");
    if (const QString &note = document->tabNote().hint; !note.isEmpty())
        hint += QLatin1Char('\n') + note;
    m_tabBar->setTabToolTip(index, hint);
    const QString icon = stateIconName(document, m_settings.hasOtherIcons);
    m_tabBar->setTabIcon(index, icon.isEmpty() ? QIcon() : toolbarIcon(icon));
    showDot(index, document->isUnsaved() && !m_settings.hasOtherIcons);
    if (auto *dot = qobject_cast<PendingChangesDot *>(m_tabBar->tabButton(index, QTabBar::LeftSide))) {
        constexpr double least = 3;  // what a sign needs to be seen (WCAG 2)
        const QColor color = colorOf(index);
        const bool isHard = color.isValid() && tab_look::contrast(color, PendingChangesDot::color()) < least;
        dot->setRing(isHard ? palette().color(QPalette::WindowText) : QColor());
    }
    QWidget *buttons = m_tabBar->tabButton(index, QTabBar::RightSide);
    if (buttons == nullptr)
        return;
    const QSize iconSize(scaledSize(tabIconPixels), scaledSize(tabIconPixels));
    for (QToolButton *button : buttons->findChildren<QToolButton *>()) {
        button->setIconSize(iconSize);
        if (button->objectName() == QLatin1String(pinButtonName)) {
            button->setChecked(document->isPinned());
            button->setIcon(toolbarIcon(document->isPinned() ? QStringLiteral("pinned") : QStringLiteral("pin")));
            button->setToolTip(document->isPinned() ? QCoreApplication::translate("Documents", "Unpin")
                                                    : QCoreApplication::translate("Documents", "Pin"));
        } else {
            button->setIcon(toolbarIcon(QStringLiteral("close")));
            button->setToolTip(QCoreApplication::translate("Documents", "Close"));
        }
    }
    showButtons(index);
}

} // namespace chrono_text
