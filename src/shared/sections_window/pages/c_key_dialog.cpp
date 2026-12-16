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

#include "shared/sections_window/pages/c_key_dialog.h"

#include "shared/sections_window/c_key_pairs.h"
#include "shared/sections_window/c_window_look.h"

#include <QApplication>
#include <QDialogButtonBox>
#include <QFrame>
#include <QKeyEvent>
#include <QLabel>
#include <QPalette>
#include <QPushButton>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

// --- Version ------------------------------------------------------------
// c_key_dialog.cpp 0.2.113

// --- Version history ----------------------------------------------------
// v0.2.113: What is in the way of the key is bold, and orange or red
// v0.2.103: Initial release

namespace {

constexpr int textWidth = 420;
constexpr int fieldHeight = 44;
constexpr double fieldFont = 1.4;  // times the font of the window
constexpr int edge = 12;
constexpr int between = 8;

// Of the warning triangle and of the icon of Cancel, as they are on a dark window; on a light one the orange is darker, so that it can be read.
constexpr QRgb orangeOnDark = 0xfff67400;
constexpr QRgb orangeOnLight = 0xffa84f00;
constexpr QRgb redOnDark = 0xffef6f5f;
constexpr QRgb redOnLight = 0xffc0392b;
constexpr int middleLightness = 128;

QLabel *sentence(const QString &text)
{
    auto *label = new QLabel(text);
    label->setTextFormat(Qt::PlainText);
    label->setWordWrap(true);
    return label;
}

} // namespace

CKeyDialog::CKeyDialog(const QString &action, CKeyQuestion::Judge judge, QWidget *parent)
    : QDialog(parent)
    , m_judge(std::move(judge))
    , m_shown(new QLabel)
    , m_problem(sentence(QString()))
{
    setWindowTitle(tr("Press the new key"));
    m_shown->setObjectName(QStringLiteral("keys"));
    m_problem->setObjectName(QStringLiteral("problem"));
    m_problem->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    QFont bold;
    bold.setBold(true);
    m_problem->setFont(bold);
    m_shown->setTextFormat(Qt::PlainText);
    m_shown->setAlignment(Qt::AlignCenter);
    m_shown->setFrameShape(QFrame::StyledPanel);

    auto *buttons = new QDialogButtonBox;
    m_ok = buttons->addButton(tr("OK"), QDialogButtonBox::AcceptRole);
    auto *cancel = buttons->addButton(tr("Cancel"), QDialogButtonBox::RejectRole);
    m_ok->setDefault(true);
    m_ok->setIcon(CWindowLook::icon(QStringLiteral("ok")));
    cancel->setIcon(CWindowLook::icon(QStringLiteral("cancel")));
    // Every key goes to the new shortcut, so none walks over the buttons.
    m_ok->setFocusPolicy(Qt::NoFocus);
    cancel->setFocusPolicy(Qt::NoFocus);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto *column = new QVBoxLayout(this);
    column->addWidget(sentence(tr("Press a key for \"%1\"").arg(action)));
    column->addWidget(m_shown);
    column->addWidget(sentence(tr("You can also press two keys in a row.")));
    column->addWidget(m_problem, 1);
    column->addWidget(buttons);
    column->setSizeConstraint(QLayout::SetMinimumSize);
    CWindowLook::whenScaled(this, [this, column] {
        const int margin = CWindowLook::scaledSize(edge);
        column->setContentsMargins(margin, margin, margin, margin);
        column->setSpacing(CWindowLook::scaledSize(between));
        QFont large = font();
        large.setPointSizeF(large.pointSizeF() * fieldFont);
        m_shown->setFont(large);
        m_shown->setMinimumSize(CWindowLook::scaledSize(textWidth), CWindowLook::scaledSize(fieldHeight));
        makeRoom();
    });
    showKeys();
    QApplication::instance()->installEventFilter(this);
}

bool CKeyDialog::eventFilter(QObject *watched, QEvent *event)
{
    const auto *widget = qobject_cast<QWidget *>(watched);
    if (widget == nullptr || widget->window() != this)
        return false;
    if (event->type() == QEvent::ShortcutOverride) {
        event->accept();  // no shortcut of the program runs
        return true;
    }
    if (event->type() != QEvent::KeyPress)
        return false;
    take(*static_cast<QKeyEvent *>(event));
    return true;
}

void CKeyDialog::changeEvent(QEvent *event)
{
    QDialog::changeEvent(event);
    if (event->type() == QEvent::PaletteChange)
        colourTheProblem();
}

void CKeyDialog::take(const QKeyEvent &press)
{
    if (press.isAutoRepeat() || !CKeyPairs::isKey(press))
        return;
    if (press.key() == Qt::Key_Escape) {
        reject();
        return;
    }
    const QKeyCombination key = CKeyPairs::pressed(press);
    const bool isEnter = key.key() == Qt::Key_Return || key.key() == Qt::Key_Enter;
    if (isEnter && (key.keyboardModifiers() & ~Qt::KeypadModifier) == 0 && !m_keys.isEmpty()) {
        if (m_ok->isEnabled())
            accept();
        return;
    }
    m_keys = m_keys.count() == 1 ? QKeySequence(m_keys[0], key) : QKeySequence(key);
    showKeys();
}

void CKeyDialog::showKeys()
{
    const CKeyQuestion::Obstacle obstacle = m_keys.isEmpty() ? CKeyQuestion::Obstacle() : m_judge(m_keys);
    m_shown->setText(CKeyQuestion::text(m_keys));
    m_problem->setText(CKeyQuestion::withBreaks(CKeyQuestion::text(obstacle, m_keys)));
    m_canBeUsed = obstacle.canBeTakenAway();
    m_ok->setEnabled(!m_keys.isEmpty() && m_canBeUsed);
    colourTheProblem();
    makeRoom();
}

void CKeyDialog::colourTheProblem()
{
    const bool isDark = palette().color(QPalette::Window).lightness() < middleLightness;
    QPalette colours;
    colours.setColor(QPalette::WindowText, QColor::fromRgba(m_canBeUsed ? (isDark ? orangeOnDark : orangeOnLight) : (isDark ? redOnDark : redOnLight)));
    m_problem->setPalette(colours);
}

void CKeyDialog::makeRoom()
{
    // Two lines always: the window stays as it is when a usual problem comes. Long names can need more.
    const int usual = 2 * m_problem->fontMetrics().lineSpacing();
    const int width = std::max(m_problem->width(), m_shown->minimumWidth());
    m_problem->setMinimumHeight(std::max(usual, m_problem->heightForWidth(width)));
    layout()->activate();
    if (const int needed = layout()->totalMinimumHeightForWidth(this->width()); isVisible() && needed > height())
        resize(this->width(), needed);
}
