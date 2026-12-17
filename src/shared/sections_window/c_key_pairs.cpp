// SPDX-License-Identifier: AGPL-3.0-only
//
// CKeyPairs, which waits for the second key of a shortcut of two keys, in every Chrono program.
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

#include "shared/sections_window/c_key_pairs.h"

#include <QApplication>
#include <QInputMethodEvent>
#include <QKeyEvent>
#include <QWidget>
#include <QWindow>

#include <algorithm>
#include <utility>

// --- Version ------------------------------------------------------------
// c_key_pairs.cpp 0.2.120

// --- Version history ----------------------------------------------------
// v0.2.120: A key of the number pad is a key of its own, also as a single key, which Qt cannot run itself
// v0.2.103: Initial release

namespace {

constexpr Qt::KeyboardModifiers modifiersOfAKey =
    Qt::ShiftModifier | Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier | Qt::KeypadModifier;

// The ways in which a shortcut can name this key, the exact one first: Shift is already part of a character such as "+", and an arrow or Enter of
// the number pad is also the key itself. A digit or sign of the number pad is only itself.
QList<QKeyCombination> waysToWrite(QKeyCombination key)
{
    QList<QKeyCombination> ways{key};
    if (key.keyboardModifiers().testFlag(Qt::KeypadModifier) && !CKeyPairs::isNumberPadKey(key))
        ways.append(QKeyCombination(key.keyboardModifiers() & ~Qt::KeypadModifier, key.key()));
    const bool isSign = key.key() > Qt::Key_Space && key.key() < Qt::Key_Escape && !QChar::isLetter(static_cast<char32_t>(key.key()));
    if (isSign && key.keyboardModifiers().testFlag(Qt::ShiftModifier))
        ways.append(QKeyCombination(key.keyboardModifiers() & ~Qt::ShiftModifier, key.key()));
    return ways;
}

} // namespace

CKeyPairEvent::CKeyPairEvent(const QKeySequence &pair)
    : QEvent(ownType())
    , m_keys(pair)
{
    ignore();
}

QEvent::Type CKeyPairEvent::ownType()
{
    static const auto type = static_cast<QEvent::Type>(QEvent::registerEventType());
    return type;
}

CKeyPairs::CKeyPairs(QWidget *window, First first)
    : QObject(window)
    , m_window(window)
    , m_whoIsFirst(first)
{
    comeFirst();
    connect(qApp, &QApplication::focusChanged, this, &CKeyPairs::end);
}

void CKeyPairs::comeFirst()
{
    // Of the whole program. The filter that was installed last is asked first.
    qApp->installEventFilter(this);
}

void CKeyPairs::setPairs(const QList<Pair> &pairs)
{
    end();
    m_coming = {};
    m_pairs = pairs;
}

void CKeyPairs::letThrough(const std::function<void()> &run)
{
    m_isLettingThrough = true;
    run();
    m_isLettingThrough = false;
}

void CKeyPairs::end()
{
    if (!isWaiting())
        return;
    m_first = {};
    emit ended();
}

QKeySequence CKeyPairs::firstOf(const QKeySequence &keys)
{
    return keys.isEmpty() ? QKeySequence() : QKeySequence(keys[0]);
}

bool CKeyPairs::isNumberPadKey(QKeyCombination key)
{
    if (!key.keyboardModifiers().testFlag(Qt::KeypadModifier))
        return false;
    switch (key.key()) {
    case Qt::Key_Plus:
    case Qt::Key_Minus:
    case Qt::Key_Asterisk:
    case Qt::Key_Slash:
    case Qt::Key_Period:
    case Qt::Key_Comma:
        return true;
    default:
        return key.key() >= Qt::Key_0 && key.key() <= Qt::Key_9;
    }
}

QKeyCombination CKeyPairs::pressed(const QKeyEvent &press)
{
    // Shift+Tab has a name of its own in Qt.
    const int key = press.key() == Qt::Key_Backtab ? int(Qt::Key_Tab) : press.key();
    return QKeyCombination(press.modifiers() & modifiersOfAKey, static_cast<Qt::Key>(key));
}

bool CKeyPairs::isKey(const QKeyEvent &press)
{
    switch (press.key()) {
    case 0:
    case Qt::Key_unknown:
    case Qt::Key_Shift:
    case Qt::Key_Control:
    case Qt::Key_Alt:
    case Qt::Key_AltGr:
    case Qt::Key_Meta:
    case Qt::Key_Super_L:
    case Qt::Key_Super_R:
    case Qt::Key_CapsLock:
    case Qt::Key_NumLock:
    case Qt::Key_ScrollLock:
        return false;
    default:
        return true;
    }
}

bool CKeyPairs::eventFilter(QObject *watched, QEvent *event)
{
    if (m_isAsking)
        return false;
    if (m_isLettingThrough) {
        // Qt asks this before every press, also of one that the program sends.
        if (event->type() != QEvent::ShortcutOverride)
            return false;
        event->accept();
        return true;
    }
    switch (event->type()) {
    case QEvent::ShortcutOverride:
    case QEvent::KeyPress: {
        const auto &press = *static_cast<QKeyEvent *>(event);
        if (m_held != 0 && press.isAutoRepeat() && press.key() == m_held) {
            event->accept();
            return true;
        }
        if (!press.isAutoRepeat() && event->type() == QEvent::ShortcutOverride)
            m_held = 0;
        if (isWaiting())
            return takeWhileWaiting(event);
        return isNumberPadKey(pressed(press)) && startOf(press).isEmpty() ? takeNumberPadKey(watched, event) : takeBefore(watched, event);
    }
    case QEvent::KeyRelease:
        if (const auto &release = *static_cast<QKeyEvent *>(event); !release.isAutoRepeat() && release.key() == m_held)
            m_held = 0;
        return false;
    case QEvent::InputMethod:
        return isWaiting() && takeWhileWaiting(event);
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonDblClick:
        end();
        return false;
    default:
        return false;
    }
}

bool CKeyPairs::takeBefore(QObject *watched, QEvent *event)
{
    if (m_pairs.isEmpty())
        return false;
    const auto &press = *static_cast<QKeyEvent *>(event);
    const bool isBefore = event->type() == QEvent::ShortcutOverride;
    if (isBefore)
        m_coming = {};
    const QKeySequence first = startOf(press);
    if (first.isEmpty() || press.isAutoRepeat())
        return false;
    QWidget *window = ownWindow(watched);
    if (window == nullptr)
        return false;
    if (isBefore) {
        // The press itself comes next, and to this filter before any other.
        if (m_whoIsFirst == First::Field && isWantedByField(watched, window, press))
            return false;
        m_coming = first;
        comeFirst();
        event->accept();
        return true;
    }
    if (m_whoIsFirst == First::Field && m_coming != first)
        return false;
    m_coming = {};
    m_first = first;
    comeFirst();
    event->accept();
    emit waiting(first);
    return true;
}

bool CKeyPairs::takeNumberPadKey(QObject *watched, QEvent *event)
{
    QWidget *window = ownWindow(watched);
    if (window == nullptr)
        return false;
    const auto &press = *static_cast<QKeyEvent *>(event);
    if (event->type() == QEvent::ShortcutOverride) {
        // Qt itself would run the shortcut of the key of the main row; the press comes next, to this filter first.
        event->accept();
        return true;
    }
    const QKeySequence key(pressed(press));
    const auto found = std::find_if(m_pairs.cbegin(), m_pairs.cend(),
                                    [&key](const Pair &each) { return each.keys == key && (!each.isHere || each.isHere()); });
    if (found == m_pairs.cend() || (m_whoIsFirst == First::Field && isWantedByField(watched, window, press)))
        return false;  // typed as it is
    const std::function<void()> run = found->run;  // it can change the pairs
    event->accept();
    run();
    return true;
}

bool CKeyPairs::takeWhileWaiting(QEvent *event)
{
    event->accept();
    if (event->type() == QEvent::InputMethod) {
        // Text of an input method is a key too, never text. What it is still composing isn't one yet.
        const QString text = static_cast<QInputMethodEvent *>(event)->commitString();
        if (text.size() == 1)
            takeSecond(waysToWrite(QKeyCombination(text[0].isUpper() ? Qt::ShiftModifier : Qt::NoModifier, static_cast<Qt::Key>(text[0].toUpper().unicode()))));
        else if (!text.isEmpty())
            end();
        return true;
    }
    const auto &press = *static_cast<QKeyEvent *>(event);
    if (event->type() == QEvent::ShortcutOverride || press.isAutoRepeat() || !isKey(press))
        return true;
    m_held = press.key();
    if (press.key() == Qt::Key_Escape)
        end();
    else
        takeSecond(waysToWrite(pressed(press)));
    return true;
}

void CKeyPairs::takeSecond(const QList<QKeyCombination> &written)
{
    const QKeyCombination first = m_first[0];
    for (const QKeyCombination second : written) {
        const QKeySequence keys(first, second);
        const auto found = std::find_if(m_pairs.cbegin(), m_pairs.cend(),
                                        [&keys](const Pair &each) { return each.keys == keys && (!each.isHere || each.isHere()); });
        if (found == m_pairs.cend())
            continue;
        const std::function<void()> run = found->run;  // it can change the pairs
        end();
        for (QWidget *each = QApplication::focusWidget(); each != nullptr; each = each->isWindow() ? nullptr : each->parentWidget()) {
            CKeyPairEvent offered(keys);
            QCoreApplication::sendEvent(each, &offered);
            if (offered.isAccepted())
                return;
        }
        run();
        return;
    }
    end();
    emit unknown(QKeySequence(first, written.constFirst()));
}

QKeySequence CKeyPairs::startOf(const QKeyEvent &press) const
{
    if (!isKey(press))
        return {};
    for (const QKeyCombination each : waysToWrite(pressed(press))) {
        const QKeySequence first(each);
        if (std::any_of(m_pairs.cbegin(), m_pairs.cend(),
                        [&first](const Pair &pair) { return isPair(pair.keys) && firstOf(pair.keys) == first && (!pair.isHere || pair.isHere()); }))
            return first;
    }
    return {};
}

// Null where a shortcut of the window doesn't work.
QWidget *CKeyPairs::ownWindow(QObject *watched) const
{
    QWidget *window = nullptr;
    if (auto *widget = qobject_cast<QWidget *>(watched); widget != nullptr) {
        window = widget->window();
    } else {
        const QWidgetList all = QApplication::topLevelWidgets();
        const auto found = std::find_if(all.cbegin(), all.cend(), [watched](const QWidget *each) { return each->windowHandle() == watched; });
        window = found == all.cend() ? nullptr : *found;
    }
    if (window == nullptr || QApplication::activePopupWidget() != nullptr)
        return nullptr;
    if (const QWidget *modal = QApplication::activeModalWidget(); modal != nullptr && modal != window)
        return nullptr;
    // As Qt does it for a single key: they work in a loose panel of the window too.
    const bool isItsPanel = window->windowType() == Qt::Tool && window->parentWidget() != nullptr && window->parentWidget()->window() == m_window;
    return window == m_window || isItsPanel ? window : nullptr;
}

// Asks what Qt asks before a single key becomes a shortcut.
bool CKeyPairs::isWantedByField(QObject *watched, QWidget *window, const QKeyEvent &press)
{
    QObject *field = watched->isWidgetType() ? watched : window->focusWidget();
    QKeyEvent question(QEvent::ShortcutOverride, press.key(), press.modifiers(), press.text());
    m_isAsking = true;
    QCoreApplication::sendEvent(field != nullptr ? field : window, &question);
    m_isAsking = false;
    return question.isAccepted();
}
