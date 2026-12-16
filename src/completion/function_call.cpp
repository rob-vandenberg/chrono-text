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

#include "completion/function_call.h"

#include "completion/word_finder.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <algorithm>
#include <optional>
#include <vector>

// --- Version ------------------------------------------------------------
// function_call.cpp 0.2.79

// --- Version history ----------------------------------------------------
// v0.2.79: Initial release

namespace chrono_text {

namespace {

using Scintilla::sptr_t;
using Scintilla::uptr_t;

// Asks the language about each style once.
class Styles
{
public:
    Styles(ScintillaEditBase *area, sptr_t end) : m_area(area)
    {
        const sptr_t known = area->send(SCI_GETENDSTYLED);
        if (known < end)
            area->send(SCI_COLOURISE, static_cast<uptr_t>(known), end);
    }
    bool isCode(sptr_t place)
    {
        const auto style = static_cast<std::size_t>(m_area->send(SCI_GETSTYLEINDEXAT, static_cast<uptr_t>(place)));
        std::optional<bool> &known = m_known[style];
        if (!known) {
            QByteArray tags(m_area->send(SCI_TAGSOFSTYLE, style) + 1, '\0');
            m_area->send(SCI_TAGSOFSTYLE, style, reinterpret_cast<sptr_t>(tags.data()));
            known = !tags.contains("comment") && !tags.contains("string");
        }
        return *known;
    }

private:
    ScintillaEditBase *m_area;
    std::vector<std::optional<bool>> m_known = std::vector<std::optional<bool>>(256);
};

// The name right before this place.
QString nameBefore(ScintillaEditBase *area, const KnownWords &words, sptr_t place)
{
    constexpr sptr_t longest = 200;
    const sptr_t from = std::max<sptr_t>(0, place - longest);
    QString text = QString::fromUtf8(reinterpret_cast<const char *>(area->send(SCI_GETRANGEPOINTER, static_cast<uptr_t>(from), place - from)), place - from);
    while (text.endsWith(u' ') || text.endsWith(u'\t'))
        text.chop(1);
    const WordCharacters characters(area);
    qsizetype start = text.size();
    while (start > 0 && (characters.has(text[start - 1].unicode()) || words.extraCharacters.contains(text[start - 1])))
        --start;
    return text.mid(start);
}

const KnownWord *functionOf(const KnownWords &words, QString name)
{
    while (!name.isEmpty()) {
        const KnownWord *word = words.find(name);
        if (word != nullptr && word->isFunction && !word->forms.empty())
            return word;
        // "list.append" is also the "append" that is known.
        const auto extra = std::find_if(name.begin(), name.end(), [&words](QChar character) { return words.extraCharacters.contains(character); });
        if (extra == name.end())
            break;
        name = name.mid(std::distance(name.begin(), extra) + 1);
    }
    return nullptr;
}

} // namespace

bool isCommentOrText(ScintillaEditBase *area, std::ptrdiff_t place)
{
    return place >= 0 && !Styles(area, place + 1).isCode(place);
}

FunctionCall callAt(ScintillaEditBase *area, const KnownWords &words)
{
    constexpr sptr_t furthest = 10'000;
    const sptr_t caret = area->send(SCI_GETCURRENTPOS);
    Styles styles(area, caret);
    int parameter = 0;
    int depth = 0;
    for (sptr_t place = caret - 1; place >= 0 && place >= caret - furthest; --place) {
        const auto character = static_cast<char>(area->send(SCI_GETCHARAT, static_cast<uptr_t>(place)));
        const QChar sign = QLatin1Char(character);
        const bool isOpening = sign == words.start || sign == u'(' || sign == u'[' || sign == u'{';
        const bool isClosing = sign == words.stop || sign == u')' || sign == u']' || sign == u'}';
        const bool isTerminal = !words.terminal.isNull() && sign == words.terminal;
        if ((!isOpening && !isClosing && !isTerminal && sign != words.separator) || !styles.isCode(place))
            continue;
        if (isClosing) {
            ++depth;
        } else if (depth > 0) {
            depth -= isOpening ? 1 : 0;
        } else if (isTerminal) {
            break;
        } else if (!isOpening) {
            ++parameter;
        } else if (sign == words.start) {
            if (const KnownWord *function = functionOf(words, nameBefore(area, words, place)))
                return {function, place, parameter};
            parameter = 0;  // of the call around this one
        } else {
            parameter = 0;  // those were the parts of a list
        }
    }
    return {};
}

} // namespace chrono_text
