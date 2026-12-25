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

#include "highlights/text_links.h"

#include "editor_themes/own_parts.h"
#include "editor_themes/part_colors.h"
#include "documents/text_styler.h"
#include "files_on_disk/desktop_programs.h"
#include "highlights/link_finder.h"
#include "search/match_background.h"
#include "search/text_in_view.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QDesktopServices>
#include <QFile>
#include <QFileInfo>
#include <QMimeDatabase>

#include <algorithm>
#include <array>

// --- Version ------------------------------------------------------------
// text_links.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: Every part of the text area can differ per language
// v1.2.174: Windows: a program is known as Windows knows it
// v1.2.160: Files with clear names and places
// v0.2.101: The link under the mouse keeps its color when that of the theme is switched off
// v0.2.99: Links have the color of the theme, also without the mouse
// v0.2.92: Not in a large file
// v0.2.83: Links in both areas of tabs
// v0.2.71: Initial release

namespace chrono_text {

namespace {

using text_search::Position;
using text_search::Range;

// Whether the desktop would start this file in place of showing it.
bool isStarted(const QFileInfo &file)
{
#ifdef Q_OS_WIN
    return isProgram(file.filePath());
#else
    constexpr std::array<const char *, 11> kinds{"application/x-executable", "application/x-sharedlib", "application/x-shellscript", "application/x-desktop",
                                                "application/vnd.appimage", "application/x-java-archive", "application/x-msdownload", "application/x-ms-dos-executable",
                                                "application/vnd.microsoft.portable-executable", "application/x-perl",
                                                "text/x-python"};
    const QMimeType type = QMimeDatabase().mimeTypeForFile(file);
    if (std::any_of(kinds.begin(), kinds.end(), [&type](const char *kind) { return type.inherits(QLatin1String(kind)); }))
        return true;
    // On a drive of Windows every file may be started, as far as its permissions say: they count only for a file of no known kind.
    if (!file.isExecutable())
        return false;
    QFile script(file.filePath());
    return type.isDefault() || (script.open(QIODevice::ReadOnly) && script.read(2) == "#!");
#endif
}

} // namespace

TextLinks::TextLinks(DocumentTabs *tabs, TextStyler *styler, std::function<void(const QString &)> showProblem, QObject *parent,
                     DocumentTabs::Which which)
    : ViewHighlight(tabs, styler, parent, which)
    , m_showProblem(std::move(showProblem))
    , m_opener([](const QUrl &url) { return QDesktopServices::openUrl(url); })
{
    if (which == DocumentTabs::Which::Other) {
        m_line = otherLineIndicator;
        m_letter = otherLetterIndicator;
    }
}

void TextLinks::setRules(const HighlightRules &rules)
{
    m_rules = rules;
    m_starts = link_finder::startsWith(rules.extraLinkTypes);
    m_isStale = true;
    soon();
}

void TextLinks::arrive()
{
    disconnect(m_clicks);
    m_connected = area();
    m_clicks = connect(area(), &ScintillaEditBase::doubleClick, this, [this](Position place) { openAt(place); });
}

void TextLinks::leave()
{
    clear();
    hide(m_line);
    hide(m_letter);
    disconnect(m_clicks);
    m_connected = nullptr;
}

void TextLinks::clear()
{
    if (!m_shown.empty()) {
        mark(m_line, {});
        mark(m_letter, {});
    }
    m_shown.clear();
}

void TextLinks::showLook()
{
    const auto number = [](const QColor &colour) { return colour.red() | (colour.green() << 8) | (colour.blue() << 16); };
    const auto set = [this](unsigned int message, int indicator, Scintilla::sptr_t value) { area()->send(message, static_cast<Scintilla::uptr_t>(indicator), value); };
    const TextTheme &theme = styler().theme(document()->shownLanguage());
    // Without a colour of their own the words keep that of their language, and the line below them has that of normal text.
    const bool hasColour = own_parts::ownText(theme, own_parts::links).has_value();
    const Scintilla::sptr_t text = number(own_parts::text(theme, own_parts::links));
    const int letters = hasColour ? INDIC_TEXTFORE : INDIC_HIDDEN;
    const QString underMouse = QStringLiteral("URL hovered");
    const bool staysSame = part_colors::isOff(theme, underMouse, part_colors::Text);
    const Scintilla::sptr_t link = staysSame ? text : number(MatchBackground::textColourIn(theme, underMouse));
    const int lettersUnderMouse = staysSame ? letters : INDIC_TEXTFORE;
    const int line = m_rules.underlinesLinks ? INDIC_PLAIN : INDIC_HIDDEN;
    const int lineUnderMouse = m_rules.boxesLinks ? INDIC_FULLBOX : line;
    const auto is = [this](unsigned int message, int indicator, Scintilla::sptr_t value) { return area()->send(message, static_cast<Scintilla::uptr_t>(indicator)) == value; };
    if (is(SCI_INDICGETSTYLE, m_line, line) && is(SCI_INDICGETHOVERSTYLE, m_line, lineUnderMouse) && is(SCI_INDICGETFORE, m_line, text)
        && is(SCI_INDICGETHOVERFORE, m_line, link) && is(SCI_INDICGETHOVERSTYLE, m_letter, lettersUnderMouse)
        && is(SCI_INDICGETSTYLE, m_letter, letters) && is(SCI_INDICGETFORE, m_letter, text) && is(SCI_INDICGETHOVERFORE, m_letter, link))
        return;
    constexpr int boxFill = 40;  // of 255
    constexpr int boxLine = 160;
    set(SCI_INDICSETSTYLE, m_line, line);
    set(SCI_INDICSETHOVERSTYLE, m_line, lineUnderMouse);
    set(SCI_INDICSETFORE, m_line, text);
    set(SCI_INDICSETHOVERFORE, m_line, link);
    set(SCI_INDICSETALPHA, m_line, boxFill);
    set(SCI_INDICSETOUTLINEALPHA, m_line, boxLine);
    set(SCI_INDICSETSTYLE, m_letter, letters);
    set(SCI_INDICSETHOVERSTYLE, m_letter, lettersUnderMouse);
    set(SCI_INDICSETFORE, m_letter, text);
    set(SCI_INDICSETHOVERFORE, m_letter, link);
}

void TextLinks::update()
{
    if (m_connected != area())
        arrive();
    showLook();
    const Document *shown = document();
    const bool mayShow = shown == nullptr || !shown->limits().has_value() || shown->limits()->hasLinks;
    std::vector<Range> links = m_rules.showsLinks && mayShow ? linksInView() : std::vector<Range>();
    // Showing tells that the text area changed, which brings us here again: then nothing is left to do.
    if (links == m_shown && !m_isStale)
        return;
    m_isStale = false;
    if (links.empty() && m_shown.empty())
        return;
    mark(m_line, links);
    mark(m_letter, links);
    m_shown = std::move(links);
}

std::vector<Range> TextLinks::linksInView() const
{
    constexpr Position around = 4096;  // an address can start before the view, and go on behind it
    const auto ask = [this](unsigned int message, Position value) { return area()->send(message, static_cast<Scintilla::uptr_t>(value)); };
    std::vector<Range> links;
    for (const Range &part : text_search::partsInView(area())) {
        const Position lineStart = ask(SCI_POSITIONFROMLINE, ask(SCI_LINEFROMPOSITION, part.start));
        const Position lineEnd = std::max(part.end, ask(SCI_GETLINEENDPOSITION, ask(SCI_LINEFROMPOSITION, part.end)));
        const Range wide{std::max(lineStart, part.start - around), std::min(lineEnd, part.end + around)};
        const text_search::TextPart text = text_search::textIn(area(), wide);
        const std::string_view bytes(text.bytes + (wide.start - text.part.start), static_cast<std::size_t>(wide.end - wide.start));
        for (const Range &link : link_finder::in(bytes, m_starts)) {
            const Range found{wide.start + link.start, wide.start + link.end};
            // Cut off by the limit above it would be another address.
            if (found.end <= part.start || found.start >= part.end || (found.end == wide.end && wide.end != lineEnd))
                continue;
            if (links.empty() || links.back().end <= found.start)
                links.push_back(found);
        }
    }
    return links;
}

void TextLinks::openAt(Position place)
{
    update();  // the text can have changed a moment ago
    for (const Range &link : m_shown) {
        if (link.start <= place && place <= link.end) {
            // After the text area is done with the click.
            QMetaObject::invokeMethod(this, [this, address = text_search::textOf(area(), link)] { open(address); }, Qt::QueuedConnection);
            return;
        }
    }
}

QUrl TextLinks::toOpen(const QString &address)
{
    const QUrl url(address);
    if (!url.isLocalFile())
        return url;
    const QFileInfo file(url.toLocalFile());
    if (file.isFile() && isStarted(file))
        return QUrl::fromLocalFile(file.absolutePath());
    return file.exists() ? QUrl::fromLocalFile(file.absoluteFilePath()) : QUrl();
}

void TextLinks::open(const QString &address) const
{
    const QUrl url = toOpen(address);
    if (!url.isValid() || !m_opener(url))
        m_showProblem(tr("The link can't be opened: \"%1\".").arg(address));
}

} // namespace chrono_text
