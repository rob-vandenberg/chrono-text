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

#pragma once

#include <QEvent>
#include <QKeySequence>
#include <QList>
#include <QObject>

#include <functional>

class QKeyEvent;
class QWidget;

// --- Version ------------------------------------------------------------
// c_key_pairs.h 0.2.120

// --- Version history ----------------------------------------------------
// v0.2.120: A key of the number pad is a key of its own, also as a single key, which Qt cannot run itself
// v0.2.103: Initial release

// Offered to the widget with the focus, and to those around it, before a pair runs: one that has its own use for the keys of a command takes it.
class CKeyPairEvent : public QEvent
{
public:
    explicit CKeyPairEvent(const QKeySequence &pair);

    static QEvent::Type ownType();
    const QKeySequence &keys() const { return m_keys; }

private:
    QKeySequence m_keys;
};

// The shortcuts of two keys in a row of one window. After the first key it waits, without a limit, and the next key goes to nothing else; Esc, a
// click and another window end it. A key that starts no pair is never held back.
class CKeyPairs : public QObject
{
    Q_OBJECT

public:
    // Two keys in a row, or one key of the number pad: Qt never runs a shortcut of the number pad itself (it matches only the key of the
    // main row), so those are run here as well.
    struct Pair {
        QKeySequence keys;
        std::function<void()> run;
        std::function<bool()> isHere = {};  // whether it works where the keyboard is now; none: everywhere in the window
    };
    // Who gets the first key when a field uses it too.
    enum class First { Field, Window };

    // Works in `window`, and goes with it.
    CKeyPairs(QWidget *window, First first);

    void setPairs(const QList<Pair> &pairs);
    bool isWaiting() const { return !m_first.isEmpty(); }
    // For a pair that does its work with a key it sends itself: that one starts no pair and is no shortcut.
    void letThrough(const std::function<void()> &run);
    // Nothing waits any longer.
    void end();

    static bool isPair(const QKeySequence &keys) { return keys.count() == 2; }
    // A digit or sign of the number pad: a key of its own, never the same as that of the main row.
    static bool isNumberPadKey(QKeyCombination key);
    static QKeySequence firstOf(const QKeySequence &keys);
    // The key as a shortcut names it; `isKey` is false for Shift, Ctrl and the like, and for a key without a name.
    static QKeyCombination pressed(const QKeyEvent &press);
    static bool isKey(const QKeyEvent &press);

signals:
    void waiting(const QKeySequence &first);
    void ended();
    // The second key made no pair.
    void unknown(const QKeySequence &keys);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    bool takeBefore(QObject *watched, QEvent *event);
    bool takeNumberPadKey(QObject *watched, QEvent *event);
    bool takeWhileWaiting(QEvent *event);
    void takeSecond(const QList<QKeyCombination> &written);
    QKeySequence startOf(const QKeyEvent &press) const;
    QWidget *ownWindow(QObject *watched) const;
    bool isWantedByField(QObject *watched, QWidget *window, const QKeyEvent &press);
    void comeFirst();

    QWidget *m_window;
    First m_whoIsFirst;
    QList<Pair> m_pairs;
    QKeySequence m_coming;  // the first key, on its way
    QKeySequence m_first;   // what is waited after
    int m_held = 0;         // the last key while it is held down: it counts once
    bool m_isAsking = false;
    bool m_isLettingThrough = false;
};
