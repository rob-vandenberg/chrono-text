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

#include "completion/completion_list.h"

#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/toolbar_icon.h"
#include "chrono/look/window_colours.h"

#include <QAbstractListModel>
#include <QIcon>
#include <QListView>
#include <QPalette>
#include <QScrollBar>
#include <QVBoxLayout>

#include <algorithm>

// --- Version ------------------------------------------------------------
// completion_list.cpp 1.1.153

// --- Version history ----------------------------------------------------
// v1.1.153: The chosen one shows as chosen while the text has the focus
// v1.0.133: Uses the Chrono C++ library
// v0.2.100: The place of the chosen one, for the Theme Editor
// v0.2.99: The colors of the theme
// v0.2.79: Initial release

namespace chrono_text {

class CompletionList::Rows : public QAbstractListModel
{
public:
    explicit Rows(CompletionList *list) : QAbstractListModel(list), m_list(list) {}

    int rowCount(const QModelIndex &) const override { return static_cast<int>(m_list->m_suggestions.size()); }
    QVariant data(const QModelIndex &index, int role) const override
    {
        const Suggestion &one = m_list->m_suggestions[static_cast<std::size_t>(index.row())];
        if (role == Qt::DisplayRole)
            return one.text;
        return role == Qt::DecorationRole ? m_icons[static_cast<std::size_t>(one.kind)] : QVariant();
    }
    void replace(std::vector<Suggestion> suggestions)
    {
        beginResetModel();
        makeIcons();
        m_list->m_suggestions = std::move(suggestions);
        endResetModel();
    }
    // Light and dark have their own.
    void makeIcons()
    {
        const QColor background = m_list->m_colors.background.value_or(coloursOf(m_list).colour(ColourRole::ListRowBackground));
        m_icons.clear();
        for (const QString &name : {QStringLiteral("completion-word"), QStringLiteral("completion-function"), QStringLiteral("file"), QStringLiteral("folder")})
            m_icons.emplace_back(toolbarIconOn(background, name, m_list->m_colors.chosenBackground.value_or(QColor())));
    }

private:
    CompletionList *m_list;
    std::vector<QVariant> m_icons;
};

CompletionList::CompletionList(QWidget *window)
    : QFrame(window)
    , m_rows(new Rows(this))
    , m_view(new QListView)
{
    setObjectName(QStringLiteral("completionList"));
    setFrameShape(QFrame::StyledPanel);
    setAutoFillBackground(true);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_view);
    for (QWidget *each : {static_cast<QWidget *>(this), static_cast<QWidget *>(m_view), m_view->viewport(), static_cast<QWidget *>(m_view->verticalScrollBar())})
        each->setFocusPolicy(Qt::NoFocus);
    m_view->setFrameShape(QFrame::NoFrame);
    // The keys work here while the text has the focus: the library then shows the row as focused.
    m_view->setProperty("chronoShowsFocus", true);
    m_view->setUniformItemSizes(true);
    m_view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_view->setTextElideMode(Qt::ElideRight);
    m_view->setModel(m_rows);
    connect(m_view, &QListView::clicked, this, &CompletionList::clicked);
    hide();
}

void CompletionList::setColors(const Colors &colors)
{
    QPalette palette;
    for (const auto &[role, color] : {std::pair(QPalette::Text, colors.text), std::pair(QPalette::Base, colors.background),
                                      std::pair(QPalette::HighlightedText, colors.chosenText), std::pair(QPalette::Highlight, colors.chosenBackground)}) {
        if (color)
            palette.setColor(role, *color);
    }
    m_view->setPalette(palette);
    m_colors = colors;
    m_rows->makeIcons();
    m_view->viewport()->update();
}

void CompletionList::showAll(std::vector<Suggestion> suggestions, int chosen)
{
    m_rows->replace(std::move(suggestions));
    choose(chosen);
    m_isNew = true;
}

const Suggestion *CompletionList::chosen() const
{
    const int row = chosenRow();
    return row < 0 || row >= static_cast<int>(m_suggestions.size()) ? nullptr : &m_suggestions[static_cast<std::size_t>(row)];
}

int CompletionList::chosenRow() const
{
    return m_view->currentIndex().row();
}

void CompletionList::choose(int row)
{
    const int last = static_cast<int>(m_suggestions.size()) - 1;
    if (last < 0)
        return;
    const QModelIndex index = m_rows->index(std::clamp(row, 0, last));
    m_view->setCurrentIndex(index);
    m_view->scrollTo(index);
}

QRect CompletionList::placeOfChosen() const
{
    const QRect row = m_view->visualRect(m_rows->index(std::max(0, chosenRow())));
    return {m_view->viewport()->mapTo(this, row.topLeft()), row.size()};
}

int CompletionList::rowsInView() const
{
    return std::max(1, m_view->viewport()->height() / std::max(1, m_view->sizeHintForRow(0)));
}

void CompletionList::placeAt(const QRect &line, const QRect &taken)
{
    constexpr int mostRows = 9;
    constexpr int iconSize = 16;
    constexpr int widest = 420;
    constexpr int narrowest = 120;
    constexpr std::size_t measured = 300;  // rows: to measure thousands would take time
    m_view->setIconSize(QSize(scaledSize(iconSize), scaledSize(iconSize)));
    int width = 0;
    const std::size_t first = static_cast<std::size_t>(std::max(0, chosenRow()));
    for (std::size_t row = first; row < std::min(m_suggestions.size(), first + measured); ++row)
        width = std::max(width, m_view->fontMetrics().horizontalAdvance(m_suggestions[row].text));
    width += scaledSize(iconSize) * 2 + m_view->verticalScrollBar()->sizeHint().width();
    const QRect inside = parentWidget()->rect();
    width = std::min(std::clamp(width, scaledSize(narrowest), scaledSize(widest)), inside.width());

    const int rowHeight = std::max(1, m_view->sizeHintForRow(0));
    const int frame = 2 * frameWidth();
    const int wanted = rowHeight * std::min(mostRows, static_cast<int>(m_suggestions.size())) + frame;
    const int upperEnd = !taken.isEmpty() && taken.top() < line.top() ? taken.top() : line.top();
    const int lowerStart = !taken.isEmpty() && taken.top() >= line.top() ? taken.bottom() + 1 : line.bottom() + 1;
    const int below = inside.bottom() + 1 - lowerStart;
    const int above = upperEnd - inside.top();
    const bool isBelow = wanted <= below || below >= above;
    // Whole rows, at least one.
    const int room = std::max(isBelow ? below : above, rowHeight + frame);
    const int height = std::min(wanted, (room - frame) / rowHeight * rowHeight + frame);
    const int x = std::clamp(line.left(), inside.left(), std::max(inside.left(), inside.right() + 1 - width));
    setGeometry(x, isBelow ? lowerStart : upperEnd - height, width, height);
    show();
    raise();
    if (m_isNew) {
        // The others that fit come behind it.
        m_view->scrollTo(m_rows->index(std::max(0, chosenRow())), QAbstractItemView::PositionAtTop);
        m_isNew = false;
    }
}

} // namespace chrono_text
