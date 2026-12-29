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

#include "search/incremental_bar.h"

#include "language_switch.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/scaled_sizes.h"
#include "chrono/sections_window/c_key_pairs.h"
#include "chrono/sections_window/c_keyboard_layout.h"
#include "chrono/look/toolbar_icon.h"

#include <QAction>
#include <QBoxLayout>
#include <QCheckBox>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QSettings>
#include <QToolButton>

#include <algorithm>

// --- Version ------------------------------------------------------------
// incremental_bar.cpp 2.0.199

// --- Version history ----------------------------------------------------
// v2.0.199: A shortcut with Shift and a sign is kept by its key: Ctrl+Shift+8 (D-014)
// v1.0.133: Uses the Chrono C++ library
// v0.2.103: Shortcuts of two keys in a row
// v0.2.69: Initial release

namespace chrono_text {

namespace {

const QString matchCaseKey = QStringLiteral("search/incremental-match-case");
const QString highlightKey = QStringLiteral("search/incremental-highlight-all");
const QString countKey = QStringLiteral("search/incremental-count");

// Sizes at 100%.
constexpr int edge = 4;
constexpr int between = 8;
constexpr int iconSize = 16;
constexpr int narrowestField = 90;
constexpr int widestField = 220;
constexpr int roomForResult = 60;
constexpr int roomForMessage = 330;  // the longest, with a count in front

} // namespace

IncrementalOptions keptIncrementalOptions(const QSettings *settings)
{
    if (settings == nullptr)
        return {};
    return {settings->value(matchCaseKey).toBool(), settings->value(highlightKey).toBool(), settings->value(countKey).toBool()};
}

void keepIncrementalOptions(QSettings &settings, const IncrementalOptions &options)
{
    settings.setValue(matchCaseKey, options.matchesCase);
    settings.setValue(highlightKey, options.highlightsAll);
    settings.setValue(countKey, options.counts);
}

IncrementalBar::IncrementalBar(QAction *next, QAction *previous, QWidget *parent)
    : QWidget(parent)
    , m_next(next)
    , m_previous(previous)
    , m_close(button([] { return tr("Close"); }))
    , m_move(button([this] { return m_isAtTop ? tr("Move this bar to the bottom") : tr("Move this bar to the top"); }))
    , m_back(button([] { return tr("Previous match"); }))
    , m_forward(button([] { return tr("Next match"); }))
    , m_field(new QLineEdit)
    , m_matchCase(new QCheckBox)
    , m_highlightAll(new QCheckBox)
    , m_count(new QCheckBox)
    , m_result(new ResultLine)
    , m_searching(new QWidget)
    , m_choosing(new QWidget)
{
    m_field->setObjectName(QStringLiteral("incrementalText"));
    auto *label = new QLabel;
    label->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Preferred);
    label->setBuddy(m_field);
    showTranslated(this, [this, label] {
        label->setText(tr("Find:"));
        m_matchCase->setText(tr("Match case"));
        m_highlightAll->setText(tr("Highlight all"));
        m_count->setText(tr("Count"));
        arrange();
    });

    auto *searching = new QHBoxLayout(m_searching);
    auto *choosing = new QHBoxLayout(m_choosing);
    m_halves = new QBoxLayout(QBoxLayout::LeftToRight, this);
    setScaledMargins(m_halves, QMargins(edge, edge, edge, edge));
    for (QBoxLayout *layout : {static_cast<QBoxLayout *>(searching), static_cast<QBoxLayout *>(choosing), m_halves})
        setScaledSpacing(layout, between);
    for (QBoxLayout *layout : {searching, choosing})
        layout->setContentsMargins(0, 0, 0, 0);
    for (QWidget *widget : std::initializer_list<QWidget *>{m_close, m_move, label})
        searching->addWidget(widget);
    searching->addWidget(m_field, 1);
    searching->addWidget(m_back);
    searching->addWidget(m_forward);
    for (QWidget *widget : {m_matchCase, m_highlightAll, m_count})
        choosing->addWidget(widget);
    choosing->addWidget(m_result, 1);
    m_halves->addWidget(m_searching);
    m_halves->addWidget(m_choosing, 1);

    connect(m_field, &QLineEdit::textEdited, this, &IncrementalBar::textEdited);
    for (QCheckBox *box : {m_matchCase, m_highlightAll, m_count})
        connect(box, &QCheckBox::toggled, this, &IncrementalBar::optionsChanged);
    connect(m_back, &QToolButton::clicked, this, [this] { emit searchAsked(true); });
    connect(m_forward, &QToolButton::clicked, this, [this] { emit searchAsked(false); });
    connect(m_move, &QToolButton::clicked, this, &IncrementalBar::moveAsked);
    connect(m_close, &QToolButton::clicked, this, &IncrementalBar::closeAsked);
    showIcons();
}

QToolButton *IncrementalBar::button(const std::function<QString()> &tip)
{
    auto *made = new QToolButton;
    made->setAutoRaise(true);
    setScaledIconSize(made, iconSize);
    showTranslated(made, [made, tip] {
        made->setToolTip(tip());
        made->setAccessibleName(tip());
    });
    return made;
}

void IncrementalBar::showIcons()
{
    // Light and dark have their own.
    m_close->setIcon(toolbarIcon(QStringLiteral("close")));
    m_move->setIcon(toolbarIcon(m_isAtTop ? QStringLiteral("bar-to-bottom") : QStringLiteral("bar-to-top")));
    m_back->setIcon(toolbarIcon(QStringLiteral("go-back")));
    m_forward->setIcon(toolbarIcon(QStringLiteral("go-forward")));
}

QString IncrementalBar::text() const
{
    return m_field->text();
}

void IncrementalBar::setText(const QString &text)
{
    m_field->setText(text);
}

void IncrementalBar::startTyping()
{
    m_field->setFocus();
    m_field->selectAll();
}

bool IncrementalBar::isTyping() const
{
    return m_field->hasFocus();
}

IncrementalOptions IncrementalBar::options() const
{
    return {m_matchCase->isChecked(), m_highlightAll->isChecked(), m_count->isChecked()};
}

void IncrementalBar::setOptions(const IncrementalOptions &options)
{
    m_matchCase->setChecked(options.matchesCase);
    m_highlightAll->setChecked(options.highlightsAll);
    m_count->setChecked(options.counts);
}

void IncrementalBar::setIsAtTop(bool isAtTop)
{
    m_isAtTop = isAtTop;
    const QString tip = m_isAtTop ? tr("Move this bar to the bottom") : tr("Move this bar to the top");
    m_move->setToolTip(tip);
    m_move->setAccessibleName(tip);
    showIcons();
}

void IncrementalBar::showResult(ResultLine::Kind kind, const QString &message)
{
    m_result->show(kind, message);
    m_isNotFound = kind == ResultLine::Kind::Problem;
    showField();
}

void IncrementalBar::showField()
{
    // A text that isn't found has the color of its message.
    QPalette colours;
    if (m_isNotFound)
        colours.setColor(QPalette::Text, m_result->palette().color(QPalette::WindowText));
    m_field->setPalette(colours);
}

QSize IncrementalBar::minimumSizeHint() const
{
    // The window can be as narrow as without the bar.
    return {0, QWidget::minimumSizeHint().height()};
}

void IncrementalBar::arrange()
{
    if (m_halves == nullptr)
        return;
    // Everything but the field.
    const int others = m_searching->minimumSizeHint().width() - m_field->minimumWidth() + m_choosing->minimumSizeHint().width() + scaledSize(between + 2 * edge);
    const int needed = others + scaledSize(narrowestField + roomForResult);
    const auto wanted = width() < needed ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight;
    if (m_halves->direction() != wanted)
        m_halves->setDirection(wanted);
    // Beside the choices, the message has its room first; on a row of its own the field takes the width there is.
    const bool isBeside = wanted == QBoxLayout::LeftToRight;
    const int room = std::clamp(width() - others - scaledSize(roomForMessage), scaledSize(narrowestField), scaledSize(widestField));
    m_field->setMinimumWidth(isBeside ? room : scaledSize(narrowestField));
    m_field->setMaximumWidth(isBeside ? room : QWIDGETSIZE_MAX);
}

QAction *IncrementalBar::commandOf(const QKeySequence &keys) const
{
    for (QAction *command : {m_next, m_previous}) {
        if (command != nullptr && command->shortcuts().contains(keys))
            return command;
    }
    return nullptr;
}

// A sign typed with Shift is written in more than one way.
QAction *IncrementalBar::commandOf(const QKeyEvent &press) const
{
    if (!CKeyboardLayout::isSign(press.key()))
        return commandOf(QKeySequence(press.keyCombination()));
    for (const QKeyCombination each : CKeyPairs::waysToWrite(press)) {
        if (QAction *command = commandOf(QKeySequence(each)); command != nullptr)
            return command;
    }
    return nullptr;
}

bool IncrementalBar::event(QEvent *event)
{
    // The keys of Find Next and Find Previous come here as keys, instead of going to those commands.
    if (event->type() == QEvent::ShortcutOverride && commandOf(*static_cast<QKeyEvent *>(event)) != nullptr) {
        event->accept();
        return true;
    }
    if (event->type() == CKeyPairEvent::ownType()) {
        if (const QAction *command = commandOf(static_cast<CKeyPairEvent *>(event)->keys()); command != nullptr) {
            event->accept();
            emit searchAsked(command == m_previous);
        }
        return true;
    }
    const bool isTaken = QWidget::event(event);
    if (event->type() == QEvent::LayoutRequest)
        arrange();
    return isTaken;
}

void IncrementalBar::keyPressEvent(QKeyEvent *event)
{
    if (const QAction *command = commandOf(*event); command != nullptr) {
        emit searchAsked(command == m_previous);
        return;
    }
    const Qt::KeyboardModifiers held = event->modifiers() & ~Qt::KeypadModifier;
    if (event->key() == Qt::Key_Escape && held == Qt::NoModifier) {
        emit closeAsked();
        return;
    }
    const bool isEnter = event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter;
    if (isEnter && (held == Qt::NoModifier || held == Qt::ShiftModifier)) {
        if (auto *pressed = qobject_cast<QToolButton *>(focusWidget()); pressed != nullptr && pressed->hasFocus())
            pressed->click();
        else
            emit searchAsked(held == Qt::ShiftModifier);
        return;
    }
    QWidget::keyPressEvent(event);
}

void IncrementalBar::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    arrange();
}

void IncrementalBar::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange && m_halves != nullptr)
        showIcons();
}

} // namespace chrono_text
