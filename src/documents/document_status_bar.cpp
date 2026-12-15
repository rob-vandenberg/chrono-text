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


#include "documents/document_status_bar.h"

#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/languages.h"
#include "settings/program_scale.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QCoreApplication>
#include <QEvent>
#include <QKeyEvent>
#include <QLabel>
#include <QLocale>
#include <QStatusBar>

#include <functional>

// --- Version ------------------------------------------------------------
// document_status_bar.cpp 0.0.16

// --- Version history ----------------------------------------------------
// v0.0.16: The language's long name
// v0.0.15: Initial release

namespace chrono_text {

namespace {

enum Field { Language, Size, Position, LineEnding, Encoding, TypingMode };

// The widths of the fixed fields at 100%; the language field takes the rest.
constexpr std::array<int, 6> fieldWidths{0, 220, 260, 110, 120, 45};
constexpr Scintilla::sptr_t mostSelectionsWithLines = 99;

QString number(Scintilla::sptr_t value)
{
    return QLocale::system().toString(static_cast<qlonglong>(value));
}

QString translated(const char *text)
{
    return QCoreApplication::translate("StatusBar", text);
}

// Tells the status bar when Insert switches the typing mode, which the text area does not report itself.
class InsertKeyWatcher : public QObject
{
public:
    InsertKeyWatcher(QObject *parent, std::function<void()> changed)
        : QObject(parent)
        , m_changed(std::move(changed))
    {
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (event->type() == QEvent::KeyRelease && static_cast<QKeyEvent *>(event)->key() == Qt::Key_Insert)
            m_changed();
        return QObject::eventFilter(watched, event);
    }

private:
    std::function<void()> m_changed;
};

} // namespace

DocumentStatusBar::DocumentStatusBar(QStatusBar *statusBar, DocumentTabs *tabs)
    : QObject(statusBar)
    , m_tabs(tabs)
{
    for (std::size_t index = 0; index < m_fields.size(); ++index) {
        m_fields[index] = new QLabel(statusBar);
        if (index == Language)
            statusBar->addWidget(m_fields[index], 1);
        else
            statusBar->addPermanentWidget(m_fields[index]);
    }
    whenScaled(statusBar, [this] {
        for (std::size_t index = Size; index < m_fields.size(); ++index)
            m_fields[index]->setFixedWidth(scaledSize(fieldWidths[index]));
    });
    connect(m_tabs, &DocumentTabs::currentChanged, this, &DocumentStatusBar::follow);
    connect(m_tabs, &DocumentTabs::documentChanged, this, [this](Document *document) {
        if (document == m_document) {
            showLanguage();
            showEncoding();
            showLineEnding();
        }
    });
    follow(m_tabs->current());
}

QStringList DocumentStatusBar::fieldTexts() const
{
    QStringList texts;
    for (const QLabel *field : m_fields)
        texts.append(field->text());
    return texts;
}

void DocumentStatusBar::showLanguage()
{
    if (m_document != nullptr)
        m_fields[Language]->setText(languages::longName(m_document->language()));
}

void DocumentStatusBar::follow(Document *document)
{
    if (m_document != nullptr)
        disconnect(m_document->textArea(), nullptr, this, nullptr);
    m_document = document;
    if (document == nullptr)
        return;
    ScintillaEditBase *area = document->textArea();
    connect(area, &ScintillaEditBase::updateUi, this, [this] {
        showPosition();
        showTypingMode();
    });
    connect(area, &ScintillaEditBase::modified, this, [this](Scintilla::ModificationFlags type) {
        if (Scintilla::FlagSet(type, Scintilla::ModificationFlags::InsertText | Scintilla::ModificationFlags::DeleteText))
            showSize();
    });
    if (!area->property("insertWatched").toBool()) {
        area->setProperty("insertWatched", true);
        area->installEventFilter(new InsertKeyWatcher(area, [this, area] {
            if (m_document != nullptr && m_document->textArea() == area)
                showTypingMode();
        }));
    }
    showAll();
}

void DocumentStatusBar::showAll()
{
    showLanguage();
    showSize();
    showPosition();
    showLineEnding();
    showEncoding();
    showTypingMode();
}

void DocumentStatusBar::showSize()
{
    if (m_document == nullptr)
        return;
    ScintillaEditBase *area = m_document->textArea();
    // The length is the number of bytes of the text as UTF-8, which is how the text area holds it.
    m_fields[Size]->setText(translated("length: %1    lines: %2")
                                .arg(number(area->send(SCI_GETLENGTH)), number(area->send(SCI_GETLINECOUNT))));
}

void DocumentStatusBar::showPosition()
{
    if (m_document == nullptr)
        return;
    ScintillaEditBase *area = m_document->textArea();
    const auto caret = area->send(SCI_GETCURRENTPOS);
    const auto line = area->send(SCI_LINEFROMPOSITION, static_cast<Scintilla::uptr_t>(caret));
    const auto column = area->send(SCI_GETCOLUMN, static_cast<Scintilla::uptr_t>(caret));  // a tab counts as the columns it takes
    const QString place = translated("Ln: %1    Col: %2    ").arg(number(line + 1), number(column + 1));
    const auto selections = area->send(SCI_GETSELECTIONS);
    auto charactersOf = [area](Scintilla::sptr_t index) {
        return area->send(SCI_COUNTCHARACTERS, static_cast<Scintilla::uptr_t>(area->send(SCI_GETSELECTIONNSTART, static_cast<Scintilla::uptr_t>(index))),
                          area->send(SCI_GETSELECTIONNEND, static_cast<Scintilla::uptr_t>(index)));
    };
    auto linesOf = [area](Scintilla::sptr_t index) {
        const auto start = area->send(SCI_GETSELECTIONNSTART, static_cast<Scintilla::uptr_t>(index));
        const auto end = area->send(SCI_GETSELECTIONNEND, static_cast<Scintilla::uptr_t>(index));
        if (start == end)
            return Scintilla::sptr_t(0);
        return area->send(SCI_LINEFROMPOSITION, static_cast<Scintilla::uptr_t>(end))
               - area->send(SCI_LINEFROMPOSITION, static_cast<Scintilla::uptr_t>(start)) + 1;
    };
    QString selection;
    if (area->send(SCI_SELECTIONISRECTANGLE) != 0) {
        // Rows of the column selection: "=" when every row has as many characters, else "->".
        const auto firstRow = charactersOf(0);
        Scintilla::sptr_t total = 0;
        Scintilla::sptr_t widest = 0;
        bool even = true;
        for (Scintilla::sptr_t index = 0; index < selections; ++index) {
            const auto characters = charactersOf(index);
            even = even && characters == firstRow;
            total += characters;
            widest = qMax(widest, characters);
        }
        selection = translated("Sel: %1x%2").arg(number(selections), number(widest))
                    + (even ? QStringLiteral(" = ") : QStringLiteral(" -> ")) + number(total);
    } else if (selections > 1) {
        Scintilla::sptr_t characters = 0;
        Scintilla::sptr_t lines = 0;
        for (Scintilla::sptr_t index = 0; index < selections; ++index) {
            characters += charactersOf(index);
            lines += linesOf(index);
        }
        const QString linesText = selections > mostSelectionsWithLines ? QStringLiteral("...") : number(lines);
        selection = translated("Sel %1 : %2 | %3").arg(number(selections), number(characters), linesText);
    } else if (area->send(SCI_GETSELECTIONEMPTY) == 0) {
        selection = translated("Sel: %1 | %2").arg(number(charactersOf(0)), number(linesOf(0)));
    } else {
        selection = translated("Pos: %1").arg(number(caret + 1));
    }
    m_fields[Position]->setText(place + selection);
}

void DocumentStatusBar::showLineEnding()
{
    if (m_document == nullptr)
        return;
    switch (m_document->lineEnding()) {
    case SC_EOL_CRLF:
        m_fields[LineEnding]->setText(translated("Windows (CR LF)"));
        break;
    case SC_EOL_CR:
        m_fields[LineEnding]->setText(translated("Macintosh (CR)"));
        break;
    default:
        m_fields[LineEnding]->setText(translated("Unix (LF)"));
        break;
    }
}

void DocumentStatusBar::showEncoding()
{
    if (m_document != nullptr)
        m_fields[Encoding]->setText(m_document->encoding());
}

void DocumentStatusBar::showTypingMode()
{
    if (m_document != nullptr)
        m_fields[TypingMode]->setText(m_document->textArea()->send(SCI_GETOVERTYPE) != 0 ? translated("OVR") : translated("INS"));
}

} // namespace chrono_text
