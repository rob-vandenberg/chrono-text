// SPDX-License-Identifier: AGPL-3.0-only
//
// CKeyDialog, in which the user presses the new key of a command, in every Chrono program.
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

#include "shared/sections_window/pages/c_reassign_question.h"

#include "c_message_box.h"
#include "shared/sections_window/c_key_pairs.h"
#include "shared/sections_window/c_window_look.h"

#include <QDialogButtonBox>
#include <QFontMetrics>
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QVBoxLayout>

#include <algorithm>

// --- Version ------------------------------------------------------------
// c_reassign_question.cpp 0.2.113

// --- Version history ----------------------------------------------------
// v0.2.113: The window is as wide as its text, and 560 is only the most
// v0.2.111: Initial release

namespace {

constexpr int mostTextWidth = 560;
constexpr int edge = 12;
constexpr int besideIcon = 18;
constexpr int aboveButtons = 18;
constexpr int mostLines = 10;  // of the list, before it scrolls
constexpr qsizetype longestName = 200;

// A name of any length can be shown: of a name without end the middle goes.
QString quoted(QString name)
{
    name = name.simplified();
    if (name.size() > longestName)
        name = name.left(longestName / 2) + QChar(0x2026) + name.right(longestName / 2);
    return QStringLiteral("\"%1\"").arg(CKeyQuestion::withBreaks(name));
}

QLabel *plainLabel(const char *name)
{
    auto *label = new QLabel;
    label->setObjectName(QLatin1String(name));
    label->setTextFormat(Qt::PlainText);
    label->setWordWrap(true);
    label->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    return label;
}

// The width of the longest line of the label when no line may be wider than that.
int widthOfLines(const QLabel *label, int most)
{
    const int width = label->fontMetrics().boundingRect(QRect(0, 0, most, QWIDGETSIZE_MAX), Qt::TextWordWrap | Qt::AlignLeft | Qt::AlignTop, label->text()).width();
    return std::min(most, width + 1);  // the metrics round to whole pixels
}

void setWidth(QLabel *label, int width)
{
    label->setFixedSize(width, label->heightForWidth(width));
}

} // namespace

CReassignQuestion::CReassignQuestion(const QKeySequence &key, const QList<CKeyQuestion::Owner> &owners, const QString &action, const QString &title, QWidget *parent)
    : QDialog(parent)
    , m_question{tr("Are you sure you want to re-assign it to %1?"), quoted(action)}
    , m_icon(new QLabel)
    , m_hasShown(plainLabel("has"))
    , m_listShown(plainLabel("list"))
    , m_scroll(new QScrollArea)
    , m_questionShown(plainLabel("question"))
{
    setWindowTitle(title);
    const QString shownKey = CKeyQuestion::text(key);
    const bool isOneKey = std::all_of(owners.cbegin(), owners.cend(), [&owners](const CKeyQuestion::Owner &owner) { return owner.key == owners.constFirst().key; });
    const QString ownersKey = CKeyQuestion::text(owners.constFirst().key);
    const bool isSame = owners.constFirst().key.count() == key.count();
    if (owners.size() == 1) {
        m_has = {isSame ? tr("This key has already been assigned to %1!") : tr("%1 has already been assigned to %2!").arg(ownersKey, QStringLiteral("%1")),
                 quoted(owners.constFirst().name)};
    } else {
        m_has.words = !isOneKey ? tr("Multiple keys that start with %1 have been assigned to").arg(CKeyQuestion::text(CKeyPairs::firstOf(key)))
                      : isSame  ? tr("This key has already been assigned to")
                                : tr("%1 has already been assigned to").arg(ownersKey);
        if (!isOneKey)
            m_question.words = tr("Are you sure you want to re-assign %1 to %2?").arg(shownKey, QStringLiteral("%1"));
        QStringList names;
        for (const CKeyQuestion::Owner &owner : owners)
            names.append(isOneKey ? quoted(owner.name) : QStringLiteral("%1 (%2)").arg(quoted(owner.name), CKeyQuestion::text(owner.key)));
        m_list = names.join(QLatin1Char('\n')) + QLatin1Char('!');
    }

    m_scroll->setWidget(m_listShown);
    m_scroll->setFrameShape(QFrame::NoFrame);
    m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_scroll->viewport()->setAutoFillBackground(false);
    m_listShown->setAutoFillBackground(false);
    m_scroll->setVisible(!m_list.isEmpty());

    auto *buttons = new QDialogButtonBox;
    auto *ok = buttons->addButton(tr("OK"), QDialogButtonBox::AcceptRole);
    auto *cancel = buttons->addButton(tr("Cancel"), QDialogButtonBox::RejectRole);
    ok->setIcon(CWindowLook::icon(QStringLiteral("ok")));
    cancel->setIcon(CWindowLook::icon(QStringLiteral("cancel")));
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto *words = new QVBoxLayout;
    words->setSpacing(0);
    words->addWidget(m_hasShown);
    words->addWidget(m_scroll);
    words->addWidget(m_questionShown);
    words->addStretch();
    auto *grid = new QGridLayout(this);
    grid->addWidget(m_icon, 0, 0, Qt::AlignTop);
    grid->addLayout(words, 0, 1, Qt::AlignLeft);
    grid->setColumnStretch(1, 1);  // the room that only the buttons need
    grid->addWidget(buttons, 1, 0, 1, 2);
    grid->setSizeConstraint(QLayout::SetFixedSize);
    // Only now the button stands in this window.
    cancel->setDefault(true);
    cancel->setFocus();
    CWindowLook::whenScaled(this, [this, grid] {
        const int margin = CWindowLook::scaledSize(edge);
        grid->setContentsMargins(margin, margin, margin, margin);
        grid->setHorizontalSpacing(CWindowLook::scaledSize(besideIcon));
        grid->setVerticalSpacing(CWindowLook::scaledSize(aboveButtons));
        layOut();
    });
}

QString CReassignQuestion::text() const
{
    QStringList parts{m_hasShown->text()};
    if (!m_list.isEmpty())
        parts.append(m_listShown->text());
    parts.append(m_questionShown->text());
    return parts.join(QLatin1Char('\n')).remove(CKeyQuestion::breakHere);
}

QString CReassignQuestion::lines(const Sentence &sentence, int width) const
{
    const qsizetype place = sentence.words.lastIndexOf(QLatin1String("%1"));
    if (place < 0)
        return sentence.words;
    const QString before = sentence.words.left(place);
    const QString rest = sentence.name + sentence.words.mid(place + 2);
    if (before.trimmed().isEmpty() || fontMetrics().horizontalAdvance(before + rest) < width)
        return before + rest;
    return before.trimmed() + QLatin1Char('\n') + rest;
}

void CReassignQuestion::layOut()
{
    const int most = CWindowLook::scaledSize(mostTextWidth);
    m_icon->setPixmap(CMessageBox::standardIcon(CMessageBox::Warning));
    m_hasShown->setText(lines(m_has, most));
    m_questionShown->setText(lines(m_question, most));
    int width = std::max(widthOfLines(m_hasShown, most), widthOfLines(m_questionShown, most));
    if (!m_list.isEmpty()) {
        const int mostHeight = mostLines * fontMetrics().lineSpacing();
        m_listShown->setText(m_list);
        const bool scrolls = m_listShown->heightForWidth(most) > mostHeight;
        const int bar = scrolls ? m_scroll->verticalScrollBar()->sizeHint().width() : 0;
        width = std::max(width, widthOfLines(m_listShown, most - bar) + bar);
        setWidth(m_listShown, width - bar);
        m_scroll->setFixedSize(width, std::min(mostHeight, m_listShown->height()));
    }
    setWidth(m_hasShown, width);
    setWidth(m_questionShown, width);
}
