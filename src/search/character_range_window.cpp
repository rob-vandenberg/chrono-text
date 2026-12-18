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

#include "search/character_range_window.h"

#include "language_switch.h"
#include "search/character_range.h"
#include "search/result_line.h"
#include "search/wait_cursor.h"
#include "chrono/look/scaled_sizes.h"
#include "chrono_library.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// character_range_window.cpp 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.2.69: Initial release

namespace chrono_text {

namespace {

constexpr int fieldWidth = 50;  // at 100%
constexpr int mostDigits = 3;
constexpr int lastOfCustom = 255;
constexpr char32_t lastOfAscii = 127;
constexpr char32_t lastOfAll = 0x10FFFF;

} // namespace

CharacterRangeWindow::CharacterRangeWindow(std::function<ScintillaEditBase *()> target, QWidget *parent)
    : FixedDialog(parent)
    , m_target(std::move(target))
    , m_nonAscii(new QRadioButton)
    , m_ascii(new QRadioButton)
    , m_custom(new QRadioButton)
    , m_first(new QLineEdit)
    , m_last(new QLineEdit)
    , m_up(new QRadioButton)
    , m_down(new QRadioButton)
    , m_wrap(new QCheckBox)
    , m_result(new ResultLine)
{
    setModal(false);
    m_first->setObjectName(QStringLiteral("first"));
    m_last->setObjectName(QStringLiteral("last"));
    for (QLineEdit *field : {m_first, m_last}) {
        setScaledFixedWidth(field, fieldWidth);
        field->setMaxLength(mostDigits);
        field->setEnabled(false);
    }
    m_nonAscii->setChecked(true);
    m_down->setChecked(true);

    auto *characters = new QGroupBox;
    auto *kinds = new QVBoxLayout(characters);
    auto *numbers = new QHBoxLayout;
    auto *between = new QLabel(QStringLiteral("-"));
    for (QWidget *widget : std::initializer_list<QWidget *>{m_custom, m_first, between, m_last})
        numbers->addWidget(widget);
    numbers->addStretch(1);
    kinds->addWidget(m_nonAscii);
    kinds->addWidget(m_ascii);
    kinds->addLayout(numbers);
    auto *direction = new QGroupBox;
    auto *ways = new QHBoxLayout(direction);
    ways->addWidget(m_up);
    ways->addWidget(m_down);
    ways->addStretch(1);
    auto *buttons = new QDialogButtonBox;
    QPushButton *find = buttons->addButton(QString(), QDialogButtonBox::AcceptRole);
    QPushButton *close = buttons->addButton(QString(), QDialogButtonBox::RejectRole);
    find->setDefault(true);
    auto *rows = new QVBoxLayout(this);
    rows->addWidget(characters);
    rows->addWidget(direction);
    rows->addWidget(m_wrap);
    rows->addWidget(buttons);
    rows->addWidget(m_result);

    showTranslated(this, [this, characters, direction, find, close] {
        setWindowTitle(tr("Find Characters in Range"));
        characters->setTitle(tr("Characters"));
        m_nonAscii->setText(tr("&Non-ASCII characters"));
        m_ascii->setText(tr("&ASCII characters (0-127)"));
        m_custom->setText(tr("Custom &range (0-255):"));
        m_first->setAccessibleName(tr("First number"));
        m_last->setAccessibleName(tr("Last number"));
        direction->setTitle(tr("Direction"));
        m_up->setText(tr("&Up"));
        m_down->setText(tr("&Down"));
        m_wrap->setText(tr("&Wrap around"));
        find->setText(tr("&Find"));
        close->setText(tr("&Close"));
    });
    connect(m_custom, &QRadioButton::toggled, this, [this](bool isChosen) {
        m_first->setEnabled(isChosen);
        m_last->setEnabled(isChosen);
        if (isChosen)
            m_first->setFocus();
    });
    connect(buttons, &QDialogButtonBox::accepted, this, &CharacterRangeWindow::find);
    connect(buttons, &QDialogButtonBox::rejected, this, &CharacterRangeWindow::reject);
}

std::optional<CharacterRange> CharacterRangeWindow::range() const
{
    if (m_nonAscii->isChecked())
        return CharacterRange{lastOfAscii + 1, lastOfAll};
    if (m_ascii->isChecked())
        return CharacterRange{0, lastOfAscii};
    bool isFirst = false;
    bool isLast = false;
    const uint first = m_first->text().trimmed().toUInt(&isFirst);
    const uint last = m_last->text().trimmed().toUInt(&isLast);
    if (!isFirst || !isLast || first > last || last > lastOfCustom)
        return std::nullopt;
    return CharacterRange{first, last};
}

void CharacterRangeWindow::find()
{
    m_result->clearMessage();
    const std::optional<CharacterRange> wanted = range();
    if (!wanted) {
        m_result->show(ResultLine::Kind::Problem, tr("Type numbers from 0 to 255, the smaller one first."));
        return;
    }
    ScintillaEditBase *area = m_target();
    if (area == nullptr)
        return;
    constexpr text_search::Position largeFile = 10'000'000;
    const WaitCursor cursor(area->send(SCI_GETLENGTH) > largeFile);
    bool isAround = false;
    const bool isBackward = m_up->isChecked();
    const auto found = findCharacter(area, *wanted, isBackward, m_wrap->isChecked(), isAround);
    if (!found) {
        m_result->show(ResultLine::Kind::Problem, tr("No such character was found."));
        return;
    }
    text_search::select(area, *found);
    if (isAround) {
        m_result->show(ResultLine::Kind::Wrapped, isBackward ? tr("Reached top of text, continued from the end")
                                                             : tr("Reached end of text, continued from the top"));
    }
}

} // namespace chrono_text
