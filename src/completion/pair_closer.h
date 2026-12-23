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

#pragma once

#include "completion/completion_rules.h"

#include <QByteArray>
#include <QObject>

#include <vector>

class ScintillaEditBase;

namespace Scintilla {
struct NotificationData;
}

// --- Version ------------------------------------------------------------
// pair_closer.h 1.2.162

// --- Version history ----------------------------------------------------
// v1.2.162: Comment: the window is called Preferences
// v0.2.106: Forgets what it closed
// v0.2.79: Initial release

namespace chrono_text {

// Preferences › Editing › Auto-Completion, Close automatically, in one text area. With several carets or a block of columns it does nothing.
class PairCloser : public QObject
{
    Q_OBJECT

public:
    // The one of this text area, made at the first use; it lives as long as the text area.
    static PairCloser *of(ScintillaEditBase *area);

    void set(const CompletionRules &rules);
    // What it closed before is text like any other.
    void forget() { m_pairs.clear(); }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    // Two signs of which the second one came by itself.
    struct OpenPair {
        std::ptrdiff_t open = 0;   // right behind the first
        std::ptrdiff_t close = 0;  // right before the second
        QByteArray sign;           // the second
    };

    explicit PairCloser(ScintillaEditBase *area);

    bool mayAct() const;
    void follow(int character);
    void notice(const Scintilla::NotificationData &change);
    bool surround(const QString &typed);
    bool removePair();
    bool mayOpenQuote(const QByteArray &sign, std::ptrdiff_t start, std::ptrdiff_t caret) const;
    void closeTag(std::ptrdiff_t caret);
    void endStep();

    ScintillaEditBase *m_area;
    CompletionRules m_rules;
    std::vector<OpenPair> m_pairs;
    bool m_isInStep = false;  // one step for Undo with the typed sign
};

} // namespace chrono_text
