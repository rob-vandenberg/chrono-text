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

#include "documents/auto_indent.h"

#include "documents/tags.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QKeyEvent>
#include <QStringList>

#include <algorithm>

// --- Version ------------------------------------------------------------
// auto_indent.cpp 0.2.77

// --- Version history ----------------------------------------------------
// v0.2.77: Initial release

namespace chrono_text {

namespace {

using Scintilla::sptr_t;
using Scintilla::uptr_t;

uptr_t number(sptr_t value)
{
    return static_cast<uptr_t>(value);
}

bool isWordCharacter(char character)
{
    return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') || (character >= '0' && character <= '9') || character == '_';
}

bool startsWithWord(const QByteArray &text, QByteArrayView word)
{
    return text.startsWith(word) && (text.size() == word.size() || !isWordCharacter(text[word.size()]));
}

// The code is "if (...)" and the like, with nothing behind the last bracket.
bool isOpenHeader(QByteArray code)
{
    if (code.startsWith('}'))
        code = code.sliced(1).trimmed();
    else if (startsWithWord(code, "for") || startsWithWord(code, "foreach") || startsWithWord(code, "while"))
        code.prepend("if ");
    if (startsWithWord(code, "else")) {
        code = code.sliced(4).trimmed();
        if (code.isEmpty())
            return true;
    }
    if (!startsWithWord(code, "if"))
        return false;
    int depth = 0;
    for (qsizetype place = code.indexOf('('); place >= 0 && place < code.size(); ++place) {
        depth += code[place] == '(' ? 1 : code[place] == ')' ? -1 : 0;
        if (depth == 0)
            return place == code.size() - 1;
    }
    return false;
}

} // namespace

AutoIndent *AutoIndent::of(ScintillaEditBase *area)
{
    auto *own = area->findChild<AutoIndent *>(Qt::FindDirectChildrenOnly);
    return own != nullptr ? own : new AutoIndent(area);
}

AutoIndent::AutoIndent(ScintillaEditBase *area)
    : QObject(area)
    , m_area(area)
{
    area->installEventFilter(this);
    // Only typing gives this signal: not pasting, nor a command.
    connect(area, &ScintillaEditBase::charAdded, this, &AutoIndent::follow);
    connect(area, &ScintillaEditBase::keyPressed, this, &AutoIndent::endStep);
}

void AutoIndent::set(AutomaticIndent kind, const QString &language)
{
    static const QStringList braces{QStringLiteral("c"), QStringLiteral("cpp"), QStringLiteral("java"), QStringLiteral("cs"), QStringLiteral("objc"), QStringLiteral("php"),
                                    QStringLiteral("javascript"), QStringLiteral("javascript.js"), QStringLiteral("typescript"), QStringLiteral("jsp"), QStringLiteral("css"),
                                    QStringLiteral("perl"), QStringLiteral("rust"), QStringLiteral("powershell"), QStringLiteral("json"), QStringLiteral("json5"),
                                    QStringLiteral("go"), QStringLiteral("swift"), QStringLiteral("dart"), QStringLiteral("zig")};
    static const QStringList withoutHeaders{QStringLiteral("perl"), QStringLiteral("rust"), QStringLiteral("powershell"), QStringLiteral("json"), QStringLiteral("json5"),
                                            QStringLiteral("css")};
    static const QStringList tags{QStringLiteral("html"), QStringLiteral("xml"), QStringLiteral("asp")};
    m_kind = kind;
    m_family = braces.contains(language) ? Family::Braces : language == QStringLiteral("python") ? Family::Python : tags.contains(language) ? Family::Tags : Family::Other;
    m_hasHeaders = m_family == Family::Braces && !withoutHeaders.contains(language);
}

bool AutoIndent::eventFilter(QObject *, QEvent *event)
{
    if (event->type() == QEvent::KeyPress && m_kind != AutomaticIndent::None && !m_isInStep && hasOneCaret()) {
        const auto *press = static_cast<QKeyEvent *>(event);
        const bool isEnter = press->key() == Qt::Key_Return || press->key() == Qt::Key_Enter;
        if (isEnter && (press->modifiers() & (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier)) == 0) {
            m_isInStep = true;
            m_area->send(SCI_BEGINUNDOACTION);
        }
    }
    return false;
}

void AutoIndent::endStep()
{
    if (m_isInStep)
        m_area->send(SCI_ENDUNDOACTION);
    m_isInStep = false;
}

bool AutoIndent::hasOneCaret() const
{
    return m_area->send(SCI_GETSELECTIONS) == 1 && m_area->send(SCI_SELECTIONISRECTANGLE) == 0;
}

void AutoIndent::follow(int character)
{
    if (m_kind == AutomaticIndent::None || !hasOneCaret())
        return;
    const bool isLineEnd = character == (m_area->send(SCI_GETEOLMODE) == SC_EOL_CR ? '\r' : '\n');
    if (isLineEnd)
        indentNewLine();
    else if (m_kind == AutomaticIndent::Advanced && m_family == Family::Braces && (character == '{' || character == '}'))
        placeBrace(static_cast<char>(character));
    else if (m_kind == AutomaticIndent::Advanced && m_family == Family::Tags && character == '>')
        placeClosingTag();
}

void AutoIndent::indentNewLine()
{
    const sptr_t line = m_area->send(SCI_LINEFROMPOSITION, number(m_area->send(SCI_GETCURRENTPOS)));
    if (line == 0)
        return;
    const QByteArray before = textOf(line - 1);
    const QByteArray behind = textOf(line);
    // Enter at the start of a line or in the middle of its indent: the text only goes down.
    const bool hasText = !behind.trimmed().isEmpty();
    if (hasText && before.trimmed().isEmpty() && (before.isEmpty() || behind.front() == ' ' || behind.front() == '\t'))
        return;
    const qsizetype above = lineWithTextBefore(line);
    int indent = above < 0 ? 0 : indentOf(above);
    if (hasText && before.trimmed().isEmpty())
        indent = indentOf(line - 1);  // Enter right behind the indent: the text keeps it
    else if (above >= 0 && m_kind == AutomaticIndent::Advanced) {
        const bool isBetweenBraces = m_family == Family::Braces && above == line - 1 && behind.trimmed().startsWith('}') && codeOf(above).endsWith('{');
        const bool isBetweenTags = m_family == Family::Tags && above == line - 1 && behind.trimmed().startsWith("</");
        if (isBetweenBraces) {
            // "}" goes to its own line; the caret comes on the empty one above it.
            m_area->send(SCI_INSERTTEXT, number(m_area->send(SCI_POSITIONFROMLINE, number(line))),
                         reinterpret_cast<sptr_t>(m_area->send(SCI_GETEOLMODE) == SC_EOL_CRLF ? "\r\n" : m_area->send(SCI_GETEOLMODE) == SC_EOL_CR ? "\r" : "\n"));
            setIndent(line + 1, indent);
        }
        if (!isBetweenTags)
            indent = advancedIndent(above);
    }
    setIndent(line, indent);
    m_area->send(SCI_GOTOPOS, number(m_area->send(SCI_GETLINEINDENTPOSITION, number(line))));
}

int AutoIndent::advancedIndent(qsizetype line) const
{
    const int indent = indentOf(line);
    const int further = indent + oneIndent();
    switch (m_family) {
    case Family::Other:
        return indent;
    case Family::Python:
        return codeOf(line).endsWith(':') ? further : indent;
    case Family::Tags: {
        const sptr_t end = m_area->send(SCI_GETLINEENDPOSITION, number(line));
        const std::optional<qsizetype> tag = tags::startTagBefore(m_area, end);
        return tag ? indentOf(m_area->send(SCI_LINEFROMPOSITION, number(*tag))) + oneIndent() : indent;
    }
    case Family::Braces:
        break;
    }
    if (codeOf(line).endsWith('{') || isHeader(line))
        return further;
    // Behind the one line of an "if" without braces: back to it, and to the one around it.
    int back = indent;
    for (qsizetype above = lineWithTextBefore(line); above >= 0 && indentOf(above) < back && isHeader(above); above = lineWithTextBefore(above))
        back = indentOf(above);
    return back;
}

void AutoIndent::placeBrace(char brace)
{
    const sptr_t position = m_area->send(SCI_GETCURRENTPOS) - 1;
    const sptr_t line = m_area->send(SCI_LINEFROMPOSITION, number(position));
    if (textOf(line).trimmed() != QByteArray(1, brace) || codeOf(line).isEmpty())
        return;
    if (brace == '{') {
        const qsizetype above = lineWithTextBefore(line);
        if (above >= 0 && isHeader(above))
            setIndent(line, indentOf(above));
        return;
    }
    const sptr_t pair = m_area->send(SCI_BRACEMATCH, number(position));
    if (pair >= 0)
        setIndent(line, indentOf(m_area->send(SCI_LINEFROMPOSITION, number(pair))));
}

void AutoIndent::placeClosingTag()
{
    const sptr_t line = m_area->send(SCI_LINEFROMPOSITION, number(m_area->send(SCI_GETCURRENTPOS)));
    const QByteArray text = textOf(line).trimmed();
    if (!text.startsWith("</") || text.indexOf('>') != text.size() - 1)
        return;
    const std::optional<qsizetype> start = tags::startOfPair(m_area, text.sliced(2, text.size() - 3).trimmed(), m_area->send(SCI_POSITIONFROMLINE, number(line)));
    if (start)
        setIndent(line, indentOf(m_area->send(SCI_LINEFROMPOSITION, number(*start))));
}

int AutoIndent::indentOf(qsizetype line) const
{
    return static_cast<int>(m_area->send(SCI_GETLINEINDENTATION, number(line)));
}

void AutoIndent::setIndent(qsizetype line, int columns)
{
    if (indentOf(line) != columns)
        m_area->send(SCI_SETLINEINDENTATION, number(line), columns);
}

int AutoIndent::oneIndent() const
{
    const sptr_t indent = m_area->send(SCI_GETINDENT);
    return static_cast<int>(indent > 0 ? indent : m_area->send(SCI_GETTABWIDTH));
}

QByteArray AutoIndent::textOf(qsizetype line) const
{
    const sptr_t start = m_area->send(SCI_POSITIONFROMLINE, number(line));
    const sptr_t length = m_area->send(SCI_GETLINEENDPOSITION, number(line)) - start;
    return QByteArray(reinterpret_cast<const char *>(m_area->send(SCI_GETRANGEPOINTER, number(start), length)), length);
}

QByteArray AutoIndent::codeOf(qsizetype line) const
{
    const sptr_t start = m_area->send(SCI_POSITIONFROMLINE, number(line));
    const sptr_t end = m_area->send(SCI_GETLINEENDPOSITION, number(line));
    const sptr_t known = m_area->send(SCI_GETENDSTYLED);
    if (known < end)
        m_area->send(SCI_COLOURISE, number(std::min(known, start)), end);
    const QByteArray text = textOf(line);
    QByteArray code;
    for (qsizetype place = 0; place < text.size(); ++place) {
        const uptr_t style = number(m_area->send(SCI_GETSTYLEINDEXAT, number(start + place)));
        QByteArray tags(m_area->send(SCI_TAGSOFSTYLE, style) + 1, '\0');
        m_area->send(SCI_TAGSOFSTYLE, style, reinterpret_cast<sptr_t>(tags.data()));
        if (!tags.contains("comment") && !tags.contains("string"))
            code += text[place];
    }
    return code.trimmed();
}

qsizetype AutoIndent::lineWithTextBefore(qsizetype line) const
{
    do {
        --line;
    } while (line >= 0 && textOf(line).trimmed().isEmpty());
    return line;
}

bool AutoIndent::isHeader(qsizetype line) const
{
    return m_hasHeaders && isOpenHeader(codeOf(line));
}

} // namespace chrono_text
