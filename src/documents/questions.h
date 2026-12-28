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

#include <QString>

#include <functional>
#include <vector>

class QWidget;

// --- Version ------------------------------------------------------------
// questions.h 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v1.2.156: The shared CDialogBox
// v0.2.93: Which settings to keep
// v0.2.74: Replace in Files
// v0.2.70: Bookmarks and changed lines
// v0.1.55: The answer Always Yes
// v0.0.11: Initial release

namespace chrono_text {

// The answers a question about documents can offer, each with the reference program's button text.
enum class Answer { Ok, Yes, No, Cancel, YesToAll, NoToAll, AlwaysYes, Clear, Replace, ThoseOfNow, ThoseInFolder, Compare };

// A message or question as the user sees it: its title, its text, its kind of icon and its buttons, left to right.
struct Question {
    enum class Kind { Information, Question, Warning, Error };
    Kind kind = Kind::Question;
    QString title;
    QString text;
    std::vector<Answer> answers{Answer::Ok};
    Answer defaultAnswer = Answer::Ok;
};

// Shows a question and gives the answer; closing the box without a button gives Cancel when it is offered, else the
// last answer offered. The tests put their own in its place, which answers without a window.
using Asker = std::function<Answer(QWidget *parent, const Question &question)>;

// The Asker of the program: the shared CDialogBox.
Answer askWithMessageBox(QWidget *parent, const Question &question);

} // namespace chrono_text
