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

#include "highlights/tag_finder.h"

#include <algorithm>
#include <array>
#include <optional>

// --- Version ------------------------------------------------------------
// tag_finder.cpp 0.2.71

// --- Version history ----------------------------------------------------
// v0.2.71: Initial release

namespace chrono_text {

namespace tag_finder {

namespace {

using text_search::Position;
using text_search::Range;

struct Tag {
    Position start = 0;
    Position nameEnd = 0;
    Position end = 0;
    std::string_view name;
    bool closes = false;
    bool closesItself = false;
};

// A part with rules of its own: a comment, PHP, ASP, or a declaration.
struct Zone {
    Position innerStart = 0;
    Position innerEnd = 0;
    Position end = 0;
    bool hasTags = true;
};

struct ZoneKind {
    std::string_view open;
    std::string_view close;
    bool isInXml;
};
// The longer ones first.
constexpr std::array<ZoneKind, 5> zoneKinds{{{"<!--", "-->", true}, {"<![CDATA[", "]]>", true}, {"<%--", "--%>", false}, {"<%", "%>", false}, {"<?", "?>", true}}};

bool isSpace(char letter)
{
    return letter == ' ' || letter == '\t' || letter == '\n' || letter == '\r' || letter == '\f';
}

bool startsName(char letter)
{
    return (letter >= 'a' && letter <= 'z') || (letter >= 'A' && letter <= 'Z') || letter == '_' || letter == ':' || static_cast<unsigned char>(letter) >= 0x80;
}

char small(char letter)
{
    return letter >= 'A' && letter <= 'Z' ? static_cast<char>(letter - 'A' + 'a') : letter;
}

bool isSame(std::string_view left, std::string_view right, bool capitalsCount)
{
    return capitalsCount ? left == right
                         : std::equal(left.begin(), left.end(), right.begin(), right.end(), [](char one, char other) { return small(one) == small(other); });
}

class Reader
{
public:
    Reader(std::string_view text, const Manner &manner) : m_text(text), m_manner(manner) {}

    Found partners(Position place, const QDeadlineTimer &until) const;

private:
    std::optional<Zone> zoneAt(Position start, Position end) const;
    std::optional<Tag> tagAt(Position start, Position end, std::vector<Range> *attributes = nullptr) const;
    std::optional<Position> afterValue(Position start, Position end) const;
    bool isNamed(const Tag &tag, std::string_view name) const { return isSame(tag.name, name, m_manner.isXml); }
    bool needsNoEnd(const Tag &tag) const;
    Position endOfScript(const Tag &tag, Position end) const;
    Found shown(const std::vector<Tag> &tags, Position end) const;
    char letter(Position place) const { return m_text[static_cast<std::size_t>(place)]; }
    std::string_view part(Position start, Position end) const { return m_text.substr(static_cast<std::size_t>(start), static_cast<std::size_t>(end - start)); }
    // The start of `words` from `start` on, or `end`.
    Position find(std::string_view words, Position start, Position end) const
    {
        const std::size_t found = part(start, end).find(words);
        return found == std::string_view::npos ? end : start + static_cast<Position>(found);
    }

    std::string_view m_text;
    Manner m_manner;
};

std::optional<Zone> Reader::zoneAt(Position start, Position end) const
{
    const std::string_view rest = part(start, end);
    for (const ZoneKind &kind : zoneKinds) {
        if ((m_manner.isXml && !kind.isInXml) || !rest.starts_with(kind.open))
            continue;
        const Position inner = start + static_cast<Position>(kind.open.size());
        const Position close = find(kind.close, inner, end);
        return Zone{inner, close, std::min(close + static_cast<Position>(kind.close.size()), end)};
    }
    if (!rest.starts_with("<!"))
        return std::nullopt;
    // <!DOCTYPE ...>, which can hold declarations between [ and ].
    const Position close = find(">", start, end);
    const Position bracket = find("[", start, close);
    const Position last = bracket == close ? close : find("]", bracket, end);
    return Zone{start, last, std::min(find(">", last, end) + 1, end), false};
}

// Behind the value of an attribute that starts here; nothing when it has no end.
std::optional<Position> Reader::afterValue(Position start, Position end) const
{
    const char quote = letter(start);
    const bool isQuoted = quote == '"' || quote == '\'';
    for (Position place = isQuoted ? start + 1 : start; place < end;) {
        const char here = letter(place);
        if (here == '<' && !m_manner.isXml && place + 1 < end && (letter(place + 1) == '?' || letter(place + 1) == '%')) {
            place = zoneAt(place, end)->end;
            continue;
        }
        if (isQuoted && here == quote)
            return place + 1;
        if (!isQuoted && (isSpace(here) || here == '>' || here == '<'))
            return place;
        ++place;
    }
    return std::nullopt;
}

std::optional<Tag> Reader::tagAt(Position start, Position end, std::vector<Range> *attributes) const
{
    Tag tag{.start = start, .name = {}};
    Position place = start + 1;
    if (place < end && letter(place) == '/') {
        tag.closes = true;
        ++place;
    }
    if (place >= end || !startsName(letter(place)))
        return std::nullopt;
    const Position nameStart = place;
    const auto endsName = [this](char here) { return isSpace(here) || here == '/' || here == '>' || here == '<' || here == '='; };
    while (place < end && !endsName(letter(place)))
        ++place;
    tag.nameEnd = place;
    tag.name = part(nameStart, place);
    while (place < end) {
        const char here = letter(place);
        if (here == '>') {
            tag.end = place + 1;
            return tag;
        }
        if (here == '<') {
            // PHP or ASP between the attributes; anything else is the next tag, and this one was none.
            if (place + 1 >= end || (letter(place + 1) != '?' && letter(place + 1) != '%') || m_manner.isXml)
                return std::nullopt;
            place = zoneAt(place, end)->end;
            continue;
        }
        if (here == '/' && place + 1 < end && letter(place + 1) == '>')
            tag.closesItself = !tag.closes;
        if (isSpace(here) || here == '/' || here == '=') {
            ++place;
            continue;
        }
        Range attribute{place, place};
        while (place < end && !endsName(letter(place)))
            ++place;
        attribute.end = place;
        Position value = place;
        while (value < end && isSpace(letter(value)))
            ++value;
        if (value < end && letter(value) == '=') {
            do
                ++value;
            while (value < end && isSpace(letter(value)));
            const std::optional<Position> after = value < end ? afterValue(value, end) : std::nullopt;
            if (!after)
                return std::nullopt;
            place = attribute.end = *after;
        }
        if (attributes != nullptr)
            attributes->push_back(attribute);
    }
    return std::nullopt;
}

bool Reader::needsNoEnd(const Tag &tag) const
{
    constexpr std::array<std::string_view, 14> alone{"area", "base", "br", "col", "embed", "hr", "img", "input", "link", "meta", "param", "source", "track", "wbr"};
    return tag.closesItself || (!m_manner.isXml && std::any_of(alone.begin(), alone.end(), [&](std::string_view name) { return isNamed(tag, name); }));
}

// A script and a style sheet hold no tags: where the tag that ends this one starts.
Position Reader::endOfScript(const Tag &tag, Position end) const
{
    for (Position place = find("</", tag.end, end); place < end; place = find("</", place + 2, end)) {
        const std::string_view name = part(place + 2, std::min(place + 2 + static_cast<Position>(tag.name.size()), end));
        if (isNamed(tag, name))
            return place;
    }
    return end;
}

Found Reader::shown(const std::vector<Tag> &tags, Position end) const
{
    Found found;
    for (const Tag &tag : tags) {
        if (tag.closes) {
            found.tags.push_back({tag.start, tag.end});
            continue;
        }
        const std::size_t before = found.attributes.size();
        tagAt(tag.start, end, &found.attributes);
        const Position sign = tag.end - (tag.closesItself ? 2 : 1);
        if (found.attributes.size() == before && sign == tag.nameEnd) {
            found.tags.push_back({tag.start, tag.end});
            continue;
        }
        found.tags.push_back({tag.start, tag.nameEnd});
        found.tags.push_back({sign, tag.end});
    }
    return found;
}

Found Reader::partners(Position place, const QDeadlineTimer &until) const
{
    Position start = 0;
    Position end = static_cast<Position>(m_text.size());
    std::vector<Tag> open;
    std::optional<std::size_t> wanted;  // the place among the open ones of the tag at `place`
    for (Position here = find("<", start, end); here < end && !until.hasExpired(); here = find("<", here, end)) {
        if (here > place && !wanted)
            return {};
        if (const std::optional<Zone> zone = zoneAt(here, end)) {
            if (!wanted && place > here && place < zone->end) {
                if (!m_manner.looksInZones || !zone->hasTags)
                    return {};
                open.clear();
                here = start = zone->innerStart;
                end = zone->innerEnd;
            } else {
                here = zone->end;
            }
            continue;
        }
        const std::optional<Tag> tag = tagAt(here, end);
        if (!tag) {
            ++here;
            continue;
        }
        here = tag->end;
        // Between two tags the one behind the place counts.
        const bool isWanted = !wanted && tag->start <= place && (place < tag->end || (place == tag->end && (place == end || letter(place) != '<' || !tagAt(place, end))));
        if (!tag->closes && needsNoEnd(*tag)) {
            if (isWanted)
                return shown({*tag}, end);
            continue;
        }
        if (!tag->closes) {
            if (isWanted)
                wanted = open.size();
            open.push_back(*tag);
            if (!m_manner.isXml && (isNamed(*tag, "script") || isNamed(*tag, "style")))
                here = endOfScript(*tag, end);
            continue;
        }
        const auto partner = std::find_if(open.rbegin(), open.rend(), [&](const Tag &other) { return isNamed(other, tag->name); });
        if (partner == open.rend()) {
            if (isWanted)
                return {};
            continue;
        }
        const auto index = static_cast<std::size_t>(open.rend() - partner) - 1;
        if (isWanted || wanted == index)
            return shown({open[index], *tag}, end);
        if (wanted && *wanted > index)
            return {};  // it was never closed
        open.resize(index);
    }
    return {};
}

} // namespace

Found at(std::string_view text, Position place, const Manner &manner, const QDeadlineTimer &until)
{
    return Reader(text, manner).partners(place, until);
}

} // namespace tag_finder

} // namespace chrono_text
