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


#include "documents/document_tabs.h"

#include "documents/document.h"
#include "documents/document_tab_bar.h"
#include "settings/program_scale.h"
#include "toolbar_icon.h"

#include <ScintillaEditBase.h>

#include <QCoreApplication>
#include <QEvent>
#include <QHBoxLayout>
#include <QStackedWidget>
#include <QToolButton>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// document_tabs.cpp 0.1.57

// --- Version history ----------------------------------------------------
// v0.1.57: The other set of state icons
// v0.1.55: A file that cannot be reached shows as read-only
// v0.1.54: The settings of the tabs
// v0.0.40: The border around the text
// v0.0.38: The buttons of open tabs follow the UI scaling
// v0.0.27: The icons follow light and dark at once
// v0.0.20: The documentAdded signal
// v0.0.13: Tells when a tab is added, removed or moved
// v0.0.11: Initial release

namespace chrono_text {

namespace {

constexpr int tabIconPixels = 16;     // at 100%
constexpr const char *pinButtonName = "pin";

QString stateIconName(const Document *document, bool isOther)
{
    const QString set = isOther ? QStringLiteral("tab-other-") : QStringLiteral("tab-");
    if (document->isReadOnlyOnDisk() || document->isUnreachable())
        return set + QStringLiteral("read-only");
    if (document->isUnsaved())
        return set + QStringLiteral("unsaved");
    return set + QStringLiteral("saved");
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

DocumentTabs::DocumentTabs(QWidget *parent)
    : QWidget(parent)
    , m_tabBar(new DocumentTabBar(this))
    , m_stack(new QStackedWidget(this))
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(m_tabBar);
    layout->addWidget(m_stack, 1);
    connect(m_tabBar, &QTabBar::currentChanged, this, [this](int index) {
        Document *document = documentAt(index);
        if (document == nullptr)
            return;
        m_stack->setCurrentWidget(document->textArea());
        showButtons();
        emit currentChanged(document);
    });
    connect(m_tabBar, &DocumentTabBar::pointedTabChanged, this, qOverload<>(&DocumentTabs::showButtons));
    connect(m_tabBar, &DocumentTabBar::tabDoubleClicked, this, [this](int index) {
        if (m_settings.doubleClickCloses)
            emit closeRequested(documentAt(index));
    });
    connect(m_tabBar, &QTabBar::tabMoved, this, &DocumentTabs::arrangementChanged);
    whenScaled(m_tabBar, [this] {
        for (Document *document : documents())
            showState(document);
        // After the buttons have their new size: this places everything in the tabs again.
        m_tabBar->setIconSize(QSize(scaledSize(tabIconPixels), scaledSize(tabIconPixels)));
    });
}

void DocumentTabs::setSettings(const TabSettings &settings)
{
    m_settings = settings;
    m_tabBar->setSettings(settings);
    for (Document *document : documents())
        showState(document);
    // The buttons can have another size: this places everything in the tabs again.
    const QSize icons = m_tabBar->iconSize();
    m_tabBar->setIconSize(icons + QSize(1, 1));
    m_tabBar->setIconSize(icons);
}

void DocumentTabs::showButtons()
{
    for (int index = 0; index < m_tabBar->count(); ++index)
        showButtons(index);
}

// The active tab and the one under the mouse have their buttons; a pinned tab always has its pin. The room of a button that does
// not show stays, so that no tab moves; a button that is switched off takes none.
void DocumentTabs::showButtons(int index)
{
    const Document *document = documentAt(index);
    const QWidget *buttons = m_tabBar->tabButton(index, QTabBar::RightSide);
    if (document == nullptr || buttons == nullptr)
        return;
    const bool hasButtons = index == m_tabBar->currentIndex() || index == m_tabBar->pointedTab() || m_settings.othersHaveButtons;
    for (QToolButton *button : buttons->findChildren<QToolButton *>()) {
        const bool isPin = button->objectName() == QLatin1String(pinButtonName);
        const bool isOn = isPin ? m_settings.hasPinButton : m_settings.hasCloseButton;
        QSizePolicy policy = button->sizePolicy();
        policy.setRetainSizeWhenHidden(isOn);
        button->setSizePolicy(policy);
        button->setVisible(isOn && (hasButtons || (isPin && document->isPinned())));
    }
}

void DocumentTabs::setBorder(int pixels)
{
    m_stack->setContentsMargins(pixels, pixels, pixels, pixels);
}

DocumentTabs::~DocumentTabs()
{
    // The documents delete their text areas, which the stack would otherwise delete first.
    for (Document *document : documents())
        delete document;
}

Document *DocumentTabs::createDocument()
{
    return new Document(m_stack, this);
}

void DocumentTabs::append(Document *document)
{
    emit documentAdded(document);
    m_stack->addWidget(document->textArea());
    const int index = m_tabBar->addTab(QString());
    m_tabBar->setTabData(index, QVariant::fromValue(static_cast<QObject *>(document)));

    auto *buttons = new QWidget(m_tabBar);
    auto *row = new QHBoxLayout(buttons);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(0);
    QToolButton *pin = tabButton(buttons, QString::fromLatin1(pinButtonName));
    pin->setCheckable(true);
    QToolButton *close = tabButton(buttons, QStringLiteral("close"));
    row->addWidget(pin);
    row->addWidget(close);
    m_tabBar->setTabButton(index, QTabBar::RightSide, buttons);
    connect(pin, &QToolButton::toggled, document, [document](bool pinned) {
        if (document->isPinned() != pinned)
            document->setPinned(pinned);
    });
    connect(close, &QToolButton::clicked, this, [this, document] { emit closeRequested(document); });
    connect(document, &Document::stateChanged, this, [this, document] {
        showState(document);
        emit documentChanged(document);
    });
    showState(document);
    // The first tab became current while it was added, before it knew its document.
    if (m_tabBar->currentIndex() == index) {
        m_stack->setCurrentWidget(document->textArea());
        emit currentChanged(document);
    }
    emit arrangementChanged();
}

void DocumentTabs::remove(Document *document)
{
    const int index = indexOf(document);
    if (index < 0)
        return;
    m_tabBar->removeTab(index);
    m_stack->removeWidget(document->textArea());
    delete document;
    emit arrangementChanged();
}

std::vector<Document *> DocumentTabs::documents() const
{
    std::vector<Document *> all;
    for (int index = 0; index < m_tabBar->count(); ++index)
        all.push_back(documentAt(index));
    return all;
}

Document *DocumentTabs::current() const
{
    return documentAt(m_tabBar->currentIndex());
}

void DocumentTabs::setCurrent(Document *document)
{
    const int index = indexOf(document);
    if (index >= 0)
        m_tabBar->setCurrentIndex(index);
}

int DocumentTabs::count() const
{
    return m_tabBar->count();
}

DocumentTabBar *DocumentTabs::tabBar() const
{
    return m_tabBar;
}

int DocumentTabs::indexOf(const Document *document) const
{
    for (int index = 0; index < m_tabBar->count(); ++index) {
        if (documentAt(index) == document)
            return index;
    }
    return -1;
}

Document *DocumentTabs::documentAt(int index) const
{
    if (index < 0 || index >= m_tabBar->count())
        return nullptr;
    return static_cast<Document *>(m_tabBar->tabData(index).value<QObject *>());
}

void DocumentTabs::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange || event->type() == QEvent::ApplicationPaletteChange) {
        for (Document *document : documents())
            showState(document);
    }
}

void DocumentTabs::showState(Document *document)
{
    const int index = indexOf(document);
    if (index < 0)
        return;
    QString name = document->displayName();
    m_tabBar->setTabText(index, name.replace(QLatin1Char('&'), QStringLiteral("&&")));  // never a mnemonic
    m_tabBar->setTabToolTip(index, document->isNew() ? document->displayName() : document->path());
    m_tabBar->setTabIcon(index, toolbarIcon(stateIconName(document, m_settings.hasOtherIcons)));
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
    buttons->adjustSize();  // the tab keeps the size this widget has, not the one its buttons need
}

} // namespace chrono_text
