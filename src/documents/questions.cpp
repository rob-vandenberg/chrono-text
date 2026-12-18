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

#include "chrono/message_box/c_message_box.h"

#include <QCoreApplication>
#include <QPushButton>

#include <map>

// --- Version ------------------------------------------------------------
// questions.cpp 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.2.93: Which settings to keep
// v0.2.74: Replace in Files
// v0.2.70: Bookmarks and changed lines
// v0.1.55: The answer Always Yes
// v0.0.11: Initial release

namespace chrono_text {

namespace {

QString buttonText(Answer answer)
{
    switch (answer) {
    case Answer::Ok:
        return QCoreApplication::translate("Questions", "OK");
    case Answer::Yes:
        return QCoreApplication::translate("Questions", "&Yes");
    case Answer::No:
        return QCoreApplication::translate("Questions", "&No");
    case Answer::Cancel:
        return QCoreApplication::translate("Questions", "&Cancel");
    case Answer::YesToAll:
        return QCoreApplication::translate("Questions", "Yes to &all");
    case Answer::NoToAll:
        return QCoreApplication::translate("Questions", "N&o to all");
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
    }
    return {};
}

CMessageBox::ButtonRole roleOf(Answer answer)
{
    switch (answer) {
    case Answer::Ok:
    case Answer::Clear:
    case Answer::Replace:
    case Answer::ThoseOfNow:
    case Answer::ThoseInFolder:
        return CMessageBox::AcceptRole;
    case Answer::Yes:
    case Answer::YesToAll:
    case Answer::AlwaysYes:
        return CMessageBox::YesRole;
    case Answer::No:
    case Answer::NoToAll:
        return CMessageBox::NoRole;
    case Answer::Cancel:
        return CMessageBox::RejectRole;
    }
    return CMessageBox::InvalidRole;
}

CMessageBox::Icon iconOf(Question::Kind kind)
{
    switch (kind) {
    case Question::Kind::Information:
        return CMessageBox::Information;
    case Question::Kind::Question:
        return CMessageBox::Question;
    case Question::Kind::Warning:
        return CMessageBox::Warning;
    case Question::Kind::Error:
        return CMessageBox::Critical;
    }
    return CMessageBox::NoIcon;
}

} // namespace

Answer askWithMessageBox(QWidget *parent, const Question &question)
{
    CMessageBox box(iconOf(question.kind), question.title, question.text, CMessageBox::NoButton, parent);
    std::map<QAbstractButton *, Answer> answerOf;
    for (Answer answer : question.answers) {
        QPushButton *button = box.addButton(buttonText(answer), roleOf(answer));
        answerOf[button] = answer;
        if (answer == question.defaultAnswer)
            box.setDefaultButton(button);
        if (answer == Answer::Cancel)
            box.setEscapeButton(button);
    }
    box.exec();
    const auto clicked = answerOf.find(box.clickedButton());
    if (clicked != answerOf.end())
        return clicked->second;
    for (Answer answer : question.answers) {
        if (answer == Answer::Cancel)
            return Answer::Cancel;
    }
    return question.answers.back();
}

} // namespace chrono_text
