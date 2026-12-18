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

#include "search/go_to_window.h"

#include "search/text_search.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QRegularExpressionValidator>
#include <QVBoxLayout>

#include <algorithm>

// --- Version ------------------------------------------------------------
// go_to_window.cpp 1.0.139

// --- Version history ----------------------------------------------------
// v1.0.139: Localization is called Regional Formats
// v0.2.69: Initial release

namespace chrono_text {

GoToWindow::GoToWindow(ScintillaEditBase *area, const CRegionalFormats &regionalFormats, QWidget *parent)
    : FixedDialog(parent)
    , m_area(area)
    , m_regionalFormats(regionalFormats)
    , m_line(new QRadioButton(tr("&Line")))
    , m_offset(new QRadioButton(tr("&Offset")))
    , m_here(new QLabel)
    , m_wanted(new QLineEdit)
    , m_last(new QLabel)
{
    setWindowTitle(tr("Go to..."));
    setModal(true);
    setAttribute(Qt::WA_DeleteOnClose);
    m_line->setObjectName(QStringLiteral("line"));
    m_offset->setObjectName(QStringLiteral("offset"));
    m_here->setObjectName(QStringLiteral("here"));
    m_wanted->setObjectName(QStringLiteral("wanted"));
    m_last->setObjectName(QStringLiteral("last"));
    m_wanted->setValidator(new QRegularExpressionValidator(QRegularExpression(QStringLiteral("[0-9]{0,18}")), m_wanted));
    m_line->setChecked(true);

    auto *kinds = new QHBoxLayout;
    kinds->addWidget(m_line);
    kinds->addWidget(m_offset);
    kinds->addStretch(1);
    auto *places = new QFormLayout;
    places->addRow(tr("You are here:"), m_here);
    places->addRow(tr("You &want to go to:"), m_wanted);
    places->addRow(tr("You can't go further than:"), m_last);
    auto *buttons = new QDialogButtonBox;
    m_go = buttons->addButton(tr("&Go"), QDialogButtonBox::AcceptRole);
    m_go->setDefault(true);
    buttons->addButton(tr("Cancel"), QDialogButtonBox::RejectRole);
    auto *rows = new QVBoxLayout(this);
    rows->addLayout(kinds);
    rows->addLayout(places);
    rows->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::accepted, this, &GoToWindow::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &GoToWindow::reject);
    connect(m_line, &QRadioButton::toggled, this, &GoToWindow::showPlace);
    connect(m_wanted, &QLineEdit::textChanged, this, &GoToWindow::showPlace);
    showPlace();
    m_wanted->setFocus();
}

qint64 GoToWindow::here() const
{
    const auto caret = m_area->send(SCI_GETCURRENTPOS);
    return (m_line->isChecked() ? m_area->send(SCI_LINEFROMPOSITION, static_cast<Scintilla::uptr_t>(caret)) : caret) + 1;
}

qint64 GoToWindow::last() const
{
    return m_line->isChecked() ? m_area->send(SCI_GETLINECOUNT) : m_area->send(SCI_GETLENGTH) + 1;
}

void GoToWindow::showPlace()
{
    const auto number = [this](qint64 value) { return m_regionalFormats.number(static_cast<double>(value), 0); };
    m_here->setText(number(here()));
    m_last->setText(number(last()));
    m_go->setEnabled(!m_wanted->text().isEmpty());
}

void GoToWindow::accept()
{
    if (m_wanted->text().isEmpty())
        return;
    const qint64 wanted = std::clamp<qint64>(m_wanted->text().toLongLong(), 1, last()) - 1;
    text_search::Position place = wanted;
    if (m_line->isChecked()) {
        place = m_area->send(SCI_POSITIONFROMLINE, static_cast<Scintilla::uptr_t>(wanted));
    } else if (wanted > 0 && wanted < m_area->send(SCI_GETLENGTH)) {
        // Inside a character or a line ending: the place before it.
        const auto behind = m_area->send(SCI_POSITIONAFTER, static_cast<Scintilla::uptr_t>(wanted));
        place = m_area->send(SCI_POSITIONBEFORE, static_cast<Scintilla::uptr_t>(behind));
    }
    text_search::select(m_area, {place, place});
    FixedDialog::accept();
}

} // namespace chrono_text
