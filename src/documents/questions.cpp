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

#include "documents/questions.h"

#include "chrono/dialog/c_dialog_box.h"

#include <QCoreApplication>

// --- Version ------------------------------------------------------------
// questions.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v1.2.163: Icons on OK, Cancel, Yes and No
// v1.2.156: The shared CDialogBox
// v1.0.133: Uses the Chrono C++ library
// v0.2.93: Which settings to keep
// v0.2.74: Replace in Files
// v0.2.70: Bookmarks and changed lines
// v0.1.55: The answer Always Yes
// v0.0.11: Initial release

namespace chrono_text {

namespace {

// With the icon of the predefined button, where there is one.
CDialogBox::Button buttonOf(Answer answer)
{
    switch (answer) {
    case Answer::Ok:
        return {CDialogBox::Ok, QCoreApplication::translate("Questions", "OK")};
    case Answer::Yes:
        return {CDialogBox::Yes, QCoreApplication::translate("Questions", "&Yes")};
    case Answer::No:
        return {CDialogBox::No, QCoreApplication::translate("Questions", "&No")};
    case Answer::Cancel:
        return {CDialogBox::Cancel, QCoreApplication::translate("Questions", "&Cancel")};
    case Answer::YesToAll:
        return {CDialogBox::YesToAll, QCoreApplication::translate("Questions", "Yes to &all")};
    case Answer::NoToAll:
        return {CDialogBox::NoToAll, QCoreApplication::translate("Questions", "N&o to all")};
    case Answer::AlwaysYes:
        return QCoreApplication::translate("Questions", "&Always Yes");
    case Answer::Clear:
        return QCoreApplication::translate("Questions", "C&lear");
    case Answer::Replace:
        return QCoreApplication::translate("Questions", "&Replace");
    case Answer::ThoseOfNow:
        return QCoreApplication::translate("Questions", "&The settings of now");
    case Answer::ThoseInFolder:
        return QCoreApplication::translate("Questions", "Those in the &folder");
    case Answer::Compare:
        return QCoreApplication::translate("Questions", "C&ompare");
    }
    return {};
}

CDialogBox::Type typeOf(Question::Kind kind)
{
    switch (kind) {
    case Question::Kind::Information:
        return CDialogBox::Type::Information;
    case Question::Kind::Question:
        return CDialogBox::Type::Confirmation;
    case Question::Kind::Warning:
        return CDialogBox::Type::Warning;
    case Question::Kind::Error:
        return CDialogBox::Type::Critical;
    }
    return CDialogBox::Type::Generic;
}

} // namespace

Answer askWithMessageBox(QWidget *parent, const Question &question)
{
    CDialogBox::Buttons::Group buttons;
    for (Answer answer : question.answers)
        buttons.append(buttonOf(answer));
    CDialogBox box(question.title, question.text, typeOf(question.kind), {{}, buttons}, parent);
    box.setDefaultButton(buttonOf(question.defaultAnswer));
    // Esc and the close button: Cancel, else No, else the only button.
    for (Answer answer : {Answer::No, Answer::Cancel}) {
        if (box.pushButton(buttonOf(answer)) != nullptr)
            box.setEscapeButton(buttonOf(answer));
    }
    const CDialogBox::Button clicked = box.ask();
    for (Answer answer : question.answers) {
        if (clicked == buttonOf(answer))
            return answer;
    }
    for (Answer answer : question.answers) {
        if (answer == Answer::Cancel)
            return Answer::Cancel;
    }
    return question.answers.back();
}

} // namespace chrono_text
