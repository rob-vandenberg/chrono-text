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


#include "documents/text_scaling.h"

#include "documents/document.h"
#include "documents/document_tabs.h"

#include <QSettings>
#include <Scintilla.h>
#include <ScintillaEditBase.h>

#include <algorithm>

// --- Version ------------------------------------------------------------
// text_scaling.cpp 1.0.137

// --- Version history ----------------------------------------------------
// v1.0.137: No level kept starts at the standard level, +1
// v0.2.121: Initial release

namespace chrono_text {

namespace {

const QString levelKey = QStringLiteral("text-area/scaling");

} // namespace

int text_scaling::kept(const QSettings &settings)
{
    bool isNumber = false;
    const int level = settings.value(levelKey, standard).toInt(&isNumber);
    return isNumber && level >= least && level <= most ? level : standard;
}

void text_scaling::keep(QSettings &settings, int level)
{
    settings.setValue(levelKey, level);
}

TextScaling::TextScaling(DocumentTabs *tabs)
    : QObject(tabs)
    , m_tabs(tabs)
{
    for (const Document *document : m_tabs->documents()) {
        for (ScintillaEditBase *textArea : document->textAreas())
            follow(textArea);
    }
    connect(m_tabs, &DocumentTabs::documentAdded, this, [this](Document *document) { follow(document->textArea()); });
}

void TextScaling::setLevel(int level)
{
    level = std::clamp(level, text_scaling::least, text_scaling::most);
    const bool isOther = level != m_level;
    m_level = level;
    for (const Document *document : m_tabs->documents()) {
        for (ScintillaEditBase *textArea : document->textAreas()) {
            if (textArea->send(SCI_GETZOOM) != m_level)
                textArea->send(SCI_SETZOOM, static_cast<Scintilla::uptr_t>(m_level));
        }
    }
    if (isOther)
        emit levelChanged(m_level);
}

void TextScaling::follow(ScintillaEditBase *textArea)
{
    textArea->send(SCI_SETZOOM, static_cast<Scintilla::uptr_t>(m_level));
    connect(textArea, &ScintillaEditBase::zoom, this, [this, textArea] { zoomed(textArea); });
}

void TextScaling::zoomed(ScintillaEditBase *textArea)
{
    const auto zoom = static_cast<int>(textArea->send(SCI_GETZOOM));
    if (zoom != m_level)
        setLevel(zoom);
}

} // namespace chrono_text
