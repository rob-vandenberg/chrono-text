// SPDX-License-Identifier: AGPL-3.0-only
//
// CKeyQuestion, which asks for a new key in the Settings window of every Chrono program.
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

#include <QKeySequence>
#include <QList>
#include <QString>
#include <QStringList>

#include <functional>

class QWidget;

// --- Version ------------------------------------------------------------
// c_key_question.h 0.2.120

// --- Version history ----------------------------------------------------
// v0.2.120: A key of the number pad has one name, as Ctrl+Num+ and Ctrl+Num1
// v0.2.113: withBreaks(), so that a long word can go on at the next line
// v0.2.111: A key in use can always be re-assigned, with one question that names every action that loses its key
// v0.2.103: The new key stands in a window with OK, and can be two keys in a row; what is in the way of it
// v0.2.97: A program names the messages as its window
// v0.0.31: Initial release

// The questions and messages of the Keyboard shortcuts section (application-requirements.md, sections 19.3 to 19.6).
class CKeyQuestion
{
public:
    // What is in the way of a new key.
    struct Obstacle {
        enum class Kind {
            None,
            Taken,       // another command has it, and can lose it
            Own,         // the command has it already
            Reserved,    // it, or the first of two, can't be a shortcut
            FirstTaken,  // the first of two is a shortcut itself
            StartsPairs  // it is the first key of other shortcuts
        };
        Kind kind = Kind::None;
        QStringList names;  // of the commands it belongs to; with StartsPairs each with its keys

        bool canBeTakenAway() const { return kind != Kind::Own && kind != Kind::Reserved; }
    };
    using Judge = std::function<Obstacle(const QKeySequence &key)>;

    // Asks for a key for the action, one or two in a row. Empty when the user cancels; Esc cancels, so it is never returned.
    static QKeySequence newKey(QWidget *parent, const QString &action, const Judge &judge);
    // An action that loses its key, which is in the way of the new one: the same one, or one of them starts with the other.
    struct Owner {
        QString name;
        QKeySequence key;
    };
    // Returns whether the user takes the keys from the owners, of which there is at least one, and gives `key` to `action`.
    static bool reassign(QWidget *parent, const QKeySequence &key, const QList<Owner> &owners, const QString &action, const QString &title = {});
    // A text whose long words may go on at the next line, at places that show nothing.
    static constexpr QChar breakHere{0x200b};
    static QString withBreaks(const QString &text);
    // The key as it is shown; one of the number pad as "Ctrl+Num+", never Qt's "Ctrl+Num++": a "+" after a key means "together with".
    static QString text(const QKeySequence &key);
    // Says what is in the way; empty when nothing is.
    static QString text(const Obstacle &obstacle, const QKeySequence &key);
};
