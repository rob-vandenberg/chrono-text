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

#include "custom_texts/custom_text_inserter.h"

#include "custom_texts/custom_text_list.h"
#include "custom_texts/custom_texts.h"
#include "custom_texts/text_words.h"
#include "documents/column_editing.h"
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/encodings.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QDateTime>
#include <QMenu>

#include <vector>

// --- Version ------------------------------------------------------------
// custom_text_inserter.cpp 0.1.52

// --- Version history ----------------------------------------------------
// v0.1.52: Initial release

namespace chrono_text {

namespace {

QByteArray lineEndingOf(const Document &document)
{
    switch (document.lineEnding()) {
    case SC_EOL_CRLF:
        return "\r\n";
    case SC_EOL_CR:
        return "\r";
    default:
        return "\n";
    }
}

// The first character that the encoding doesn't have.
QString firstUnknown(const QByteArray &text, const QString &encoding)
{
    for (const char32_t character : QString::fromUtf8(text).toStdU32String()) {
        const QString one = QString::fromUcs4(&character, 1);
        if (!encodings::canHold(one.toUtf8(), encoding))
            return one;
    }
    return {};
}

} // namespace

CustomTextInserter::CustomTextInserter(CustomTexts *texts, DocumentTabs *tabs, QAction *listItem, std::function<void(const QString &)> showMessage,
                                       QWidget *window)
    : QObject(window)
    , m_texts(texts)
    , m_tabs(tabs)
    , m_listItem(listItem)
    , m_menu(qobject_cast<QMenu *>(listItem->parent()))
    , m_showMessage(std::move(showMessage))
    , m_window(window)
{
    connect(m_texts, &CustomTexts::chosen, this, &CustomTextInserter::insert);
    connect(m_texts, &CustomTexts::changed, this, &CustomTextInserter::showItems);
    connect(m_tabs, &DocumentTabs::currentChanged, this, &CustomTextInserter::showMayInsert);
    connect(m_tabs, &DocumentTabs::documentChanged, this, &CustomTextInserter::showMayInsert);
    // Another program can have made the file read-only in the meantime.
    connect(m_menu, &QMenu::aboutToShow, this, &CustomTextInserter::showMayInsert);
    showItems();
}

void CustomTextInserter::showItems()
{
    // Behind "Custom Text...", in the order of the texts; an item that is in the menu already moves.
    for (const CustomText &text : m_texts->all())
        m_menu->addAction(m_texts->action(text.id));
    showMayInsert();
}

void CustomTextInserter::showMayInsert()
{
    const bool mayInsert = m_tabs->current() != nullptr && m_tabs->current()->mayChange();
    for (const CustomText &text : m_texts->all())
        m_texts->action(text.id)->setEnabled(mayInsert);
    m_listItem->setEnabled(mayInsert && !m_texts->all().isEmpty());
}

void CustomTextInserter::insert(const QString &id)
{
    const Document *document = m_tabs->current();
    const QByteArray text = m_texts->text(id).toUtf8().replace("\n", document == nullptr ? "\n" : lineEndingOf(*document));
    if (document == nullptr || !document->mayChange() || text.isEmpty())
        return;
    ScintillaEditBase *area = document->textArea();
    const text_words::Values values = text_words::valuesFor(*document, QDateTime::currentDateTime(), m_localization);
    const auto count = static_cast<std::size_t>(area->send(SCI_GETSELECTIONS));
    std::vector<QByteArray> filled;
    std::vector<qsizetype> cursors;
    for (std::size_t index = 0; index < count; ++index) {
        const Scintilla::sptr_t start = area->send(SCI_GETSELECTIONNSTART, index);
        const Scintilla::sptr_t length = area->send(SCI_GETSELECTIONNEND, index) - start;
        const auto *bytes = reinterpret_cast<const char *>(area->send(SCI_GETRANGEPOINTER, static_cast<Scintilla::uptr_t>(start), length));
        text_words::Filled one = text_words::fill(text, values, length > 0 ? QByteArray(bytes, length) : QByteArray());
        if (!encodings::canHold(one.text, document->encoding())) {
            m_showMessage(tr("Can't insert this text: the encoding %1 doesn't have the character \"%2\".")
                              .arg(encodings::shortName(document->encoding()), firstUnknown(one.text, document->encoding())));
            return;
        }
        filled.push_back(std::move(one.text));
        cursors.push_back(one.cursor);
    }
    column_editing::splitIntoCarets(area);  // each row of a column has its own part
    column_editing::replaceEachSelection(area, filled, true);
    // Each selection holds its new text now; its caret goes to the place the text asks for.
    for (std::size_t index = 0; index < count; ++index) {
        const Scintilla::sptr_t place = area->send(SCI_GETSELECTIONNSTART, index) + cursors[index];
        area->send(SCI_SETSELECTIONNANCHOR, index, place);
        area->send(SCI_SETSELECTIONNCARET, index, place);
    }
    area->send(SCI_SCROLLCARET);
    area->send(SCI_CHOOSECARETX);
}

void CustomTextInserter::showList()
{
    const Document *document = m_tabs->current();
    if (document == nullptr || m_texts->all().isEmpty())
        return;
    QList<QAction *> items;
    for (const CustomText &text : m_texts->all())
        items.append(m_texts->action(text.id));
    ScintillaEditBase *area = document->textArea();
    area->send(SCI_SCROLLCARET);
    const Scintilla::sptr_t caret = area->send(SCI_GETCURRENTPOS);
    const QPoint place(static_cast<int>(area->send(SCI_POINTXFROMPOSITION, 0, caret)), static_cast<int>(area->send(SCI_POINTYFROMPOSITION, 0, caret)));
    m_list = new CustomTextList(items, m_window);
    m_list->setAttribute(Qt::WA_DeleteOnClose);
    static_cast<CustomTextList *>(m_list.data())->openAt(QRect(area->viewport()->mapToGlobal(place), QSize(1, static_cast<int>(area->send(SCI_TEXTHEIGHT)))));
}

} // namespace chrono_text
