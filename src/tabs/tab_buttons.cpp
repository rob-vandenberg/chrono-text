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

#include "tabs/tab_buttons.h"

#include "documents/document.h"
#include "documents/document_tabs.h"
#include "language_switch.h"
#include "chrono/look/scaled_sizes.h"
#include "chrono_library.h"
#include "toolbar/toolbar_button.h"
#include "chrono/look/toolbar_icon.h"

#include <QEvent>
#include <QHBoxLayout>
#include <QMenu>
#include <QPointer>

#include <algorithm>

// --- Version ------------------------------------------------------------
// tab_buttons.cpp 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.2.88: Initial release

namespace chrono_text {

TabButtons::TabButtons(DocumentTabs *tabs, QAction *newItem, QAction *closeItem)
    : m_tabs(tabs)
    , m_new(new ToolbarButton(QStringLiteral("add"), newItem, nullptr, false, this))
    , m_list(new QToolButton(this))
    , m_close(new ToolbarButton(QStringLiteral("close"), closeItem, nullptr, false, this))
{
    auto *row = new QHBoxLayout(this);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(0);
    m_list->setObjectName(QStringLiteral("open-list"));
    m_list->setAutoRaise(true);
    m_list->setFocusPolicy(Qt::NoFocus);
    constexpr int icon = 14;
    for (QToolButton *button : {m_new, m_list, m_close}) {
        setScaledIconSize(button, icon);
        row->addWidget(button);
    }
    connect(m_list, &QToolButton::clicked, this, &TabButtons::showList);
    showTranslated(this, [this] { m_list->setToolTip(tr("List of the open files")); });
    showIcons();
}

void TabButtons::showList()
{
    auto *menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    for (Document *document : m_tabs->documents()) {
        QAction *item = menu->addAction(document->displayName().replace(QLatin1Char('&'), QStringLiteral("&&")), this, [this, document = QPointer(document)] {
            if (document != nullptr)
                m_tabs->setCurrent(document);
        });
        item->setCheckable(true);
        item->setChecked(document == m_tabs->current());
    }
    // Below the button, with its right side there too: the window ends close by.
    const QPoint corner = m_list->mapToGlobal(QPoint(m_list->width(), m_list->height()));
    menu->popup(corner - QPoint(menu->sizeHint().width(), 0));
}

void TabButtons::showIcons()
{
    for (QToolButton *button : {m_new, m_list, m_close})
        button->setIcon(toolbarIcon(button->objectName()));
}

void TabButtons::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange)
        showIcons();  // light and dark have their own
}

} // namespace chrono_text
