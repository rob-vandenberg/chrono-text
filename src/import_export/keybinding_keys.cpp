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

#include "import_export/keybinding_keys.h"

#include <QHash>
#include <QRegularExpression>
#include <QStringList>

// --- Version ------------------------------------------------------------
// keybinding_keys.cpp 0.2.104

// --- Version history ----------------------------------------------------
// v0.2.104: Initial release

namespace chrono_text {

namespace keybinding_keys {

namespace {

constexpr int functionKeys = 24;
constexpr int numberPad = static_cast<int>(Qt::KeypadModifier);

std::optional<int> keyOf(const QString &name)
{
    static const QHash<QString, int> names{
        {QStringLiteral("left"), Qt::Key_Left}, {QStringLiteral("right"), Qt::Key_Right}, {QStringLiteral("up"), Qt::Key_Up},
        {QStringLiteral("down"), Qt::Key_Down}, {QStringLiteral("pageup"), Qt::Key_PageUp}, {QStringLiteral("pagedown"), Qt::Key_PageDown},
        {QStringLiteral("home"), Qt::Key_Home}, {QStringLiteral("end"), Qt::Key_End}, {QStringLiteral("tab"), Qt::Key_Tab},
        {QStringLiteral("enter"), Qt::Key_Return}, {QStringLiteral("escape"), Qt::Key_Escape}, {QStringLiteral("space"), Qt::Key_Space},
        {QStringLiteral("backspace"), Qt::Key_Backspace}, {QStringLiteral("delete"), Qt::Key_Delete}, {QStringLiteral("insert"), Qt::Key_Insert},
        {QStringLiteral("pausebreak"), Qt::Key_Pause}, {QStringLiteral("contextmenu"), Qt::Key_Menu},
        {QStringLiteral("numpad_add"), Qt::Key_Plus | numberPad}, {QStringLiteral("numpad_subtract"), Qt::Key_Minus | numberPad},
        {QStringLiteral("numpad_multiply"), Qt::Key_Asterisk | numberPad}, {QStringLiteral("numpad_divide"), Qt::Key_Slash | numberPad},
        {QStringLiteral("numpad_decimal"), Qt::Key_Period | numberPad},
        {QStringLiteral("oem_1"), Qt::Key_Semicolon}, {QStringLiteral("oem_plus"), Qt::Key_Equal}, {QStringLiteral("oem_comma"), Qt::Key_Comma},
        {QStringLiteral("oem_minus"), Qt::Key_Minus}, {QStringLiteral("oem_period"), Qt::Key_Period}, {QStringLiteral("oem_2"), Qt::Key_Slash},
        {QStringLiteral("oem_3"), Qt::Key_QuoteLeft}, {QStringLiteral("oem_4"), Qt::Key_BracketLeft}, {QStringLiteral("oem_5"), Qt::Key_Backslash},
        {QStringLiteral("oem_6"), Qt::Key_BracketRight}, {QStringLiteral("oem_7"), Qt::Key_Apostrophe},
    };
    if (const auto found = names.constFind(name); found != names.cend())
        return *found;
    static const QString signs = QStringLiteral("-=[]\\;'`,./");
    if (name.size() == 1) {
        const QChar sign = name[0].toUpper();
        const bool isKey = (sign >= QLatin1Char('A') && sign <= QLatin1Char('Z')) || (sign >= QLatin1Char('0') && sign <= QLatin1Char('9')) || signs.contains(sign);
        return isKey ? std::optional<int>(sign.unicode()) : std::nullopt;
    }
    static const QRegularExpression numbered(QStringLiteral("^(f|numpad)([0-9]{1,2})$"));
    const QRegularExpressionMatch match = numbered.match(name);
    const int number = match.captured(2).toInt();
    if (match.captured(1) == QLatin1String("f") && number >= 1 && number <= functionKeys)
        return Qt::Key_F1 + number - 1;
    if (match.captured(1) == QLatin1String("numpad") && match.capturedLength(2) == 1)
        return (Qt::Key_0 + number) | numberPad;
    return std::nullopt;
}

std::optional<QKeyCombination> oneKey(const QString &text)
{
    static const QHash<QString, Qt::KeyboardModifier> modifierNames{
        {QStringLiteral("ctrl"), Qt::ControlModifier}, {QStringLiteral("shift"), Qt::ShiftModifier}, {QStringLiteral("alt"), Qt::AltModifier},
        {QStringLiteral("cmd"), Qt::MetaModifier}, {QStringLiteral("win"), Qt::MetaModifier}, {QStringLiteral("meta"), Qt::MetaModifier},
    };
    static const QRegularExpression modifier(QStringLiteral("^(ctrl|shift|alt|cmd|win|meta)\\+"));
    QString rest = text;
    Qt::KeyboardModifiers modifiers;
    for (QRegularExpressionMatch match = modifier.match(rest); match.hasMatch(); match = modifier.match(rest)) {
        modifiers |= modifierNames.value(match.captured(1));
        rest = rest.sliced(match.capturedLength());
    }
    const std::optional<int> key = keyOf(rest);
    return key ? std::optional(QKeyCombination::fromCombined(*key | static_cast<int>(modifiers.toInt()))) : std::nullopt;
}

// With Shift held, the keyboard gives the other character of the key, and that is what two keys in a row are compared with.
QKeyCombination asPressed(QKeyCombination key)
{
    static const QString without = QStringLiteral("`1234567890-=[]\\;',./");
    static const QString with = QStringLiteral("~!@#$%^&*()_+{}|:\"<>?");
    const qsizetype place = key.key() < 0x80 ? without.indexOf(QChar(static_cast<int>(key.key()))) : -1;
    const bool isOther = place >= 0 && key.keyboardModifiers().testFlag(Qt::ShiftModifier) && !key.keyboardModifiers().testFlag(Qt::KeypadModifier);
    return isOther ? QKeyCombination(key.keyboardModifiers(), static_cast<Qt::Key>(with[place].unicode())) : key;
}

} // namespace

Keys read(const QString &text)
{
    const QStringList parts = text.toLower().split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);
    if (parts.size() > 2)
        return {{}, Problem::TooMany};
    const std::optional<QKeyCombination> first = oneKey(parts.value(0));
    if (!first)
        return {{}, Problem::Unknown};
    if (parts.size() == 1)
        return {QKeySequence(*first), Problem::None};
    const std::optional<QKeyCombination> second = oneKey(parts[1]);
    return second ? Keys{QKeySequence(asPressed(*first), asPressed(*second)), Problem::None} : Keys{{}, Problem::Unknown};
}

} // namespace keybinding_keys

} // namespace chrono_text
