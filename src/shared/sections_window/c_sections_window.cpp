// SPDX-License-Identifier: AGPL-3.0-only
//
// CSectionsWindow, the window with a list of sections of every Chrono program.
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

#include "shared/sections_window/c_sections_window.h"

#include "shared/sections_window/c_search_field.h"
#include "shared/sections_window/c_window_look.h"

#include <QEvent>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QItemSelectionModel>
#include <QListWidget>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QStackedWidget>
#include <QStyle>
#include <QStyleOptionViewItem>
#include <QStyledItemDelegate>

#include <algorithm>
#include <numeric>

// --- Version ------------------------------------------------------------
// c_sections_window.cpp 0.3.132

// --- Version history ----------------------------------------------------
// v0.3.132: Tab goes by the part of a field that shows, not by the part that its scroll area hides
// v0.2.110: A text and buttons at the right of the rows of the list; a sentence above the buttons
// v0.2.109: A section can be taken away
// v0.2.103: Shortcuts of two keys in a row
// v0.2.102: The search field and the list are one: the list never takes the keyboard
// v0.2.96: The list is as wide as the buttons below it when those need more
// v0.1.67: The buttons under the page always have room between them
// v0.1.62: A row above the page, right of the search field, in place of the one above it; a window can say itself what its search finds
// v0.1.60: A place above the search field; a search of the names only
// v0.1.59: A section with sub-sections is never selected in the list
// v0.1.57: The list has room for its scroll bar
// v0.1.53: The window stays above its parent
// v0.0.37: The page starts level with the search field
// v0.0.36: The keys to the search field and the sections, with their focus; the order of Tab; an exact match opens first
// v0.0.34: A search field, for a window that switches it on; the list keeps the width of its longest name
// v0.0.29: In no namespace; the scaling, colours, icons and window place come from CWindowLook
// v0.0.28: Initial release

namespace {

constexpr int edge = 12;              // between the window edge and the content
constexpr int besideList = 18;        // between the list and the page
constexpr int aboveButtons = 24;      // above the row of buttons
constexpr int betweenButtons = 6;     // between two buttons
constexpr int listWidth = 160;        // the list at least
constexpr int afterLongestName = 12;  // room after the longest name
constexpr int indent = 18;            // a sub-section under its section

constexpr int underSearch = 12;       // between the search field and the list

// The rows of the window: the two gaps are rows of their own, because they differ.
enum Row { SearchRow, SearchGap, SectionsRow, ButtonsGap, ButtonsRow };

constexpr int subSectionRole = CRowEnds::isIndentedRole;

// Draws a sub-section's row indented under its section.
class IndentedRows : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;

protected:
    void initStyleOption(QStyleOptionViewItem *option, const QModelIndex &index) const override
    {
        QStyledItemDelegate::initStyleOption(option, index);
        if (index.data(subSectionRole).toBool())
            option->rect.setLeft(option->rect.left() + CWindowLook::scaledSize(indent));
    }
};

// The scrolling page of a section. It leaves PgUp and PgDn to the window, which may use them for the sections.
class PageArea : public QScrollArea
{
public:
    using QScrollArea::QScrollArea;

protected:
    void keyPressEvent(QKeyEvent *event) override
    {
        if (event->key() == Qt::Key_PageUp || event->key() == Qt::Key_PageDown)
            event->ignore();
        else
            QScrollArea::keyPressEvent(event);
    }
};

// A section with sub-sections is the header of a group: whatever selects its row, a click, a key or a letter, selects its
// first sub-section. The list selects a row after it made it the current one, so a later correction would come too early.
class RowSelection : public QItemSelectionModel
{
public:
    using QItemSelectionModel::QItemSelectionModel;

    void setCurrentIndex(const QModelIndex &index, SelectionFlags command) override { QItemSelectionModel::setCurrentIndex(row(index), command); }
    void select(const QModelIndex &index, SelectionFlags command) override { QItemSelectionModel::select(row(index), command); }
    void select(const QItemSelection &selection, SelectionFlags command) override
    {
        QItemSelection rows;
        for (const QModelIndex &index : selection.indexes())
            rows.select(row(index), row(index));
        QItemSelectionModel::select(rows, command);
    }

private:
    static QModelIndex row(const QModelIndex &index)
    {
        const QModelIndex next = index.siblingAtRow(index.row() + 1);
        return index.isValid() && !index.data(subSectionRole).toBool() && next.data(subSectionRole).toBool() ? next : index;
    }
};

// The UI scaling as a factor.
double scaleFactor()
{
    constexpr double large = 1000.0;
    return CWindowLook::scaledSize(large) / large;
}

QBoxLayout *buttonRow()
{
    auto *row = new QHBoxLayout;
    row->setContentsMargins(0, 0, 0, 0);
    return row;
}

} // namespace

CSectionsWindow::CSectionsWindow(QSettings *settings, const QString &placeKey, QSize firstSize, QSize smallestSize, QWidget *parent)
    // A dialog stays above its parent's window, which stays usable; a plain window does not on X11. Its other buttons are those
    // of a window.
    : QWidget(parent, Qt::Dialog | Qt::WindowTitleHint | Qt::WindowSystemMenuHint | Qt::WindowMinMaxButtonsHint | Qt::WindowCloseButtonHint)
    , m_list(new QListWidget(this))
    , m_pages(new QStackedWidget(this))
    , m_listButtons(buttonRow())
    , m_pageButtons(buttonRow())
    , m_rightButtons(buttonRow())
    , m_underPage(buttonRow())
    , m_betweenRows(new QSpacerItem(0, 0, QSizePolicy::MinimumExpanding, QSizePolicy::Minimum))
    , m_layout(new QGridLayout(this))
    , m_pageArea(new QWidget(this))
    , m_smallest(smallestSize)
    , m_factor(scaleFactor())
{
    m_list->setObjectName(QStringLiteral("sections"));
    m_list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_list->setSelectionModel(new RowSelection(m_list->model(), m_list));
    m_list->installEventFilter(this);
    // The list, the search field and the buttons below share one column, as wide as the widest of the three needs.
    m_list->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Expanding);
    m_list->setItemDelegate(new IndentedRows(m_list));
    QGridLayout *layout = m_layout;
    layout->addWidget(m_list, SectionsRow, 0);
    auto *column = new QVBoxLayout(m_pageArea);
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(0);
    column->addWidget(m_pages, 1);
    placePage();
    layout->addLayout(m_listButtons, ButtonsRow, 0);
    m_underPage->addLayout(m_pageButtons);
    m_underPage->addSpacerItem(m_betweenRows);
    m_underPage->addLayout(m_rightButtons);
    layout->addLayout(m_underPage, ButtonsRow, 1);
    layout->setColumnStretch(1, 1);
    layout->setRowStretch(SectionsRow, 1);
    CWindowLook::whenScaled(this, [this, layout] {
        layout->setContentsMargins(CWindowLook::scaledSize(edge), CWindowLook::scaledSize(edge), CWindowLook::scaledSize(edge), CWindowLook::scaledSize(edge));
        layout->setHorizontalSpacing(CWindowLook::scaledSize(besideList));
        layout->setVerticalSpacing(0);
        layout->setRowMinimumHeight(ButtonsGap, CWindowLook::scaledSize(aboveButtons));
        if (m_search != nullptr)
            layout->setRowMinimumHeight(SearchGap, CWindowLook::scaledSize(underSearch));
        for (QBoxLayout *row : {m_listButtons, m_pageButtons, m_rightButtons})
            row->setSpacing(CWindowLook::scaledSize(betweenButtons));
        m_betweenRows->changeSize(CWindowLook::scaledSize(betweenButtons), 0, QSizePolicy::MinimumExpanding, QSizePolicy::Minimum);
        m_underPage->invalidate();
        fitList();
        fitScale();
    });
    connect(m_list, &QListWidget::currentRowChanged, this, [this](int row) {
        if (row < 0)
            return;
        takeKeyboard();  // before the page with the cursor goes away (step)
        setCurrentSection(m_list->item(row)->data(Qt::UserRole).toInt());
    });
    if (settings != nullptr)
        CWindowLook::keepPlace(this, *settings, placeKey, firstSize, QSize());
    else
        resize(firstSize * scaleFactor());
}

int CSectionsWindow::addSection(const QString &name, QWidget *page, int parentSection)
{
    auto *scroll = new PageArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setFocusPolicy(Qt::NoFocus);
    scroll->setWidget(page);
    page->installEventFilter(this);
    m_pages->addWidget(scroll);
    const bool isSubSection = parentSection >= 0 && parentSection < sectionCount();
    m_sections.push_back({name, page, scroll, isSubSection ? parentSection : -1});
    showList();
    if (m_current < 0)
        setCurrentSection(sectionCount() - 1);
    return sectionCount() - 1;
}

void CSectionsWindow::setSectionName(int section, const QString &name)
{
    if (section < 0 || section >= sectionCount())
        return;
    m_sections[static_cast<std::size_t>(section)].name = name;
    showList();
    queueSearch();
}

void CSectionsWindow::removeSection(int section)
{
    if (section < 0 || section >= sectionCount())
        return;
    const int row = std::max(0, m_list->currentRow());
    for (int sub = sectionCount() - 1; sub >= 0; --sub) {
        if (sub != section && m_sections[static_cast<std::size_t>(sub)].parent == section) {
            removeOne(sub);
            section -= sub < section ? 1 : 0;
        }
    }
    removeOne(section);
    showList();
    if (m_nothing != nullptr)
        showFound();
    if (m_current >= 0)
        return;
    if (m_list->count() > 0)
        setCurrentSection(m_list->item(std::min(row, m_list->count() - 1))->data(Qt::UserRole).toInt());
    else if (m_sections.empty())
        emit currentSectionChanged(-1);
}

void CSectionsWindow::removeOne(int section)
{
    const auto place = static_cast<std::ptrdiff_t>(section);
    if (section == m_current)
        m_marks.mark(nullptr, QString());
    QScrollArea *scroll = m_sections[static_cast<std::size_t>(section)].scroll;
    m_pages->removeWidget(scroll);
    scroll->hide();
    scroll->deleteLater();  // later: a button on the page may be handling its own click
    if (m_found.size() == m_sections.size())
        m_found.erase(m_found.begin() + place);
    m_sections.erase(m_sections.begin() + place);
    for (Section &each : m_sections) {
        if (each.parent > section)
            --each.parent;
    }
    if (m_current == section)
        m_current = -1;
    else if (m_current > section)
        --m_current;
}

int CSectionsWindow::sectionCount() const
{
    return static_cast<int>(m_sections.size());
}

int CSectionsWindow::currentSection() const
{
    return m_nothing != nullptr && !m_nothing->isHidden() ? -1 : m_current;
}

void CSectionsWindow::setCurrentSection(int section)
{
    if (section < 0 || section >= sectionCount())
        return;
    // A section with sub-sections opens its first one.
    for (int other = 0; other < sectionCount(); ++other) {
        if (m_sections[static_cast<std::size_t>(other)].parent == section && isShown(other)) {
            section = other;
            break;
        }
    }
    const bool changed = section != m_current;
    m_current = section;
    m_pages->setCurrentWidget(m_sections[static_cast<std::size_t>(section)].scroll);
    const int row = rowOf(section);
    if (m_list->currentRow() != row) {
        const QSignalBlocker quiet(m_list);
        m_list->setCurrentRow(row);
    }
    showMarks(changed);
    if (changed)
        emit currentSectionChanged(section);
}

bool CSectionsWindow::showNextSection(int step)
{
    // A section with sub-sections opens its first one, so moving passes over its own row; going up would else stop there.
    const auto hasSubSections = [this](int section) {
        return std::any_of(m_sections.begin(), m_sections.end(), [section](const Section &other) { return other.parent == section; });
    };
    int row = m_list->currentRow() + step;
    while (row >= 0 && row < m_list->count() && hasSubSections(m_list->item(row)->data(Qt::UserRole).toInt()))
        row += step;
    if (row < 0 || row >= m_list->count())
        return false;
    setCurrentSection(m_list->item(row)->data(Qt::UserRole).toInt());
    return true;
}

void CSectionsWindow::step(int step)
{
    // First the keyboard: from a field on a page that goes away it would go on as with Tab, which selects the words of the
    // search field.
    takeKeyboard();
    showNextSection(step);
}

void CSectionsWindow::takeKeyboard()
{
    // Not as Tab or a shortcut does it: those select the words, and the caret has to stay where it was.
    QWidget *holder = m_search != nullptr ? static_cast<QWidget *>(m_search) : m_list;
    holder->setFocus(Qt::OtherFocusReason);
}

QWidget *CSectionsWindow::page(int section) const
{
    return section < 0 || section >= sectionCount() ? nullptr : m_sections[static_cast<std::size_t>(section)].page;
}

QBoxLayout *CSectionsWindow::abovePage()
{
    if (m_above == nullptr) {
        m_above = new QWidget(this);
        auto *row = new QHBoxLayout(m_above);
        row->setContentsMargins(0, 0, 0, 0);
        CWindowLook::whenScaled(m_above, [row] { row->setSpacing(CWindowLook::scaledSize(betweenButtons)); });
        m_layout->addWidget(m_above, SearchRow, 1);
        placePage();
    }
    return static_cast<QBoxLayout *>(m_above->layout());
}

QBoxLayout *CSectionsWindow::pageColumn() const
{
    return static_cast<QBoxLayout *>(m_pageArea->layout());
}

// The page starts at the top of the window, level with the search field, or under the row above the page.
void CSectionsWindow::placePage()
{
    m_layout->removeWidget(m_pageArea);
    const int first = m_above == nullptr ? SearchRow : SectionsRow;
    m_layout->addWidget(m_pageArea, first, 1, SectionsRow - first + 1, 1);
}

QBoxLayout *CSectionsWindow::listButtons() const
{
    return m_listButtons;
}

QBoxLayout *CSectionsWindow::pageButtons() const
{
    return m_pageButtons;
}

QBoxLayout *CSectionsWindow::rightButtons() const
{
    return m_rightButtons;
}

QListWidget *CSectionsWindow::sectionList() const
{
    return m_list;
}

bool CSectionsWindow::event(QEvent *event)
{
    // The buttons measured themselves again (a change of scale or of language): the smallest width follows them.
    if (event->type() == QEvent::LayoutRequest)
        QMetaObject::invokeMethod(this, &CSectionsWindow::fitSmallest, Qt::QueuedConnection);
    return QWidget::event(event);
}

bool CSectionsWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_messageLine) {
        if (event->type() == QEvent::Resize || event->type() == QEvent::FontChange)
            showMessage();
        return QWidget::eventFilter(watched, event);
    }
    // The list got the font of a new scale: its names are measured again.
    if (watched == m_list && event->type() == QEvent::FontChange)
        QMetaObject::invokeMethod(this, &CSectionsWindow::fitList, Qt::QueuedConnection);
    // Another height: its scroll bar can come or go.
    if (watched == m_list && event->type() == QEvent::Resize)
        QMetaObject::invokeMethod(this, &CSectionsWindow::fitList, Qt::QueuedConnection);
    // A page measured itself again (a change of scale or of language): the smallest size follows it.
    if (watched != m_list && watched != m_search && event->type() == QEvent::LayoutRequest) {
        QMetaObject::invokeMethod(this, &CSectionsWindow::fitSmallest, Qt::QueuedConnection);
        queueSearch();  // its texts may be others
    }
    // In the search field, and in the list of a window without one, PgUp and PgDn are keys of the window (setKeys), or do
    // as Up and Down.
    if ((watched == m_list || watched == m_search) && event->type() == QEvent::KeyPress) {
        const int key = static_cast<QKeyEvent *>(event)->key();
        const bool isArrow = key == Qt::Key_Up || key == Qt::Key_Down;
        if (isArrow || key == Qt::Key_PageUp || key == Qt::Key_PageDown) {
            if (isArrow || m_keys == nullptr)
                step(key == Qt::Key_PageUp || key == Qt::Key_Up ? -1 : 1);
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}

QSize CSectionsWindow::smallestContent() const
{
    return (m_smallest * scaleFactor()).expandedTo(QSize(leastWidth(), 0));
}

int CSectionsWindow::leastWidth() const
{
    const int list = std::max(m_list->minimumWidth(), m_listButtons->minimumSize().width());
    return 2 * CWindowLook::scaledSize(edge) + list + CWindowLook::scaledSize(besideList) + m_underPage->minimumSize().width();
}

void CSectionsWindow::enableSearch(const Finds &finds)
{
    if (m_search != nullptr)
        return;
    m_finds = finds;
    m_search = new CSearchField(this);
    m_search->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
    m_nothing = new QLabel(this);
    m_nothing->setForegroundRole(QPalette::PlaceholderText);
    m_nothing->hide();
    m_layout->addWidget(m_search, SearchRow, 0);
    pageColumn()->addWidget(m_nothing, 1, Qt::AlignTop | Qt::AlignLeft);
    m_layout->setRowMinimumHeight(SearchGap, CWindowLook::scaledSize(underSearch));
    fitList();
    m_list->setFocusPolicy(Qt::NoFocus);
    connect(m_list, &QListWidget::itemPressed, this, &CSectionsWindow::takeKeyboard);  // the open section too
    connect(m_search, &QLineEdit::textChanged, this, &CSectionsWindow::search);
    m_search->installEventFilter(this);
}

void CSectionsWindow::goToSearch()
{
    if (m_search != nullptr)
        m_search->setFocus(Qt::ShortcutFocusReason);
}

void CSectionsWindow::setKeys(const CSectionKeys::Keys &keys, const QList<CKeyPairs::Pair> &others)
{
    if (m_keys == nullptr) {
        m_keys = new CSectionKeys(this);
        connect(m_keys, &CSectionKeys::searchAsked, this, &CSectionsWindow::goToSearch);
        connect(m_keys, &CSectionKeys::stepAsked, this, &CSectionsWindow::step);
    }
    m_keys->setKeys(keys, others);
}

void CSectionsWindow::setRowEnds(const CRowEnds::Make &make, int share)
{
    constexpr int all = 100;
    m_ends = new CRowEnds(m_list, indent, make, [this](int section) {
        if (section == m_current)
            return;
        takeKeyboard();  // before the page with the cursor goes away
        setCurrentSection(section);
    });
    m_list->setItemDelegate(m_ends);
    m_layout->setColumnStretch(0, share);
    m_layout->setColumnStretch(1, all - share);
    showList();
}

void CSectionsWindow::refreshRowEnds()
{
    if (m_ends == nullptr)
        return;
    m_ends->refresh();
    fitList();
}

void CSectionsWindow::queueRowButtons()
{
    if (m_ends == nullptr || m_areButtonsQueued)
        return;
    m_areButtonsQueued = true;
    QMetaObject::invokeMethod(
        this,
        [this] {
            m_areButtonsQueued = false;
            m_ends->addButtons();
        },
        Qt::QueuedConnection);
}

void CSectionsWindow::setMessage(const QString &text, const QString &hint)
{
    if (m_messageLine == nullptr) {
        m_messageLine = new QLabel(this);
        m_messageLine->setObjectName(QStringLiteral("message"));
        m_messageLine->setTextFormat(Qt::PlainText);
        m_messageLine->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);  // the room stays as it is
        m_messageLine->installEventFilter(this);
        m_layout->addWidget(m_messageLine, ButtonsGap, 1);
    }
    m_message = text;
    m_messageHint = hint;
    showMessage();
}

void CSectionsWindow::showMessage()
{
    const QString shown = m_messageLine->fontMetrics().elidedText(m_message, Qt::ElideRight, m_messageLine->width());
    m_messageLine->setText(shown);
    const QString whole = shown == m_message ? QString() : m_message;
    QStringList hint{whole.toHtmlEscaped(), m_messageHint.toHtmlEscaped()};
    hint.removeAll(QString());
    m_messageLine->setToolTip(hint.join(QStringLiteral("<br>")));
}

CKeyPairs *CSectionsWindow::keyPairs() const
{
    return m_keys == nullptr ? nullptr : m_keys->pairs();
}

QList<QWidget *> CSectionsWindow::tabStops(const QWidget *part) const
{
    struct Stop {
        QWidget *field;
        QRect place;
    };
    std::vector<Stop> stops;
    for (QWidget *field : part->findChildren<QWidget *>()) {
        if (field->window() != this)
            continue;  // a dropdown's list
        // The field with the focus also when it was just hidden or greyed: Tab goes on from its place.
        const bool isStop = (field->focusPolicy() & Qt::TabFocus) != 0 && field->focusProxy() == nullptr && field->isEnabled() && field->isVisibleTo(this);
        if (isStop || field == focusWidget()) {
            // Where it shows: a field partly scrolled out of its area takes its place by what is seen of it.
            const QRect seen = field->visibleRegion().boundingRect();
            const QRect place = seen.isEmpty() ? field->rect() : seen;
            stops.push_back({field, QRect(field->mapTo(this, place.topLeft()), place.size())});
        }
    }
    std::stable_sort(stops.begin(), stops.end(), [](const Stop &a, const Stop &b) { return a.place.top() < b.place.top(); });
    // Fields beside each other may differ in height: a line holds those whose middle is in the height of its first.
    QList<QWidget *> order;
    const bool isRightToLeft = layoutDirection() == Qt::RightToLeft;
    for (auto line = stops.begin(); line != stops.end();) {
        const QRect first = line->place;
        const auto end = std::find_if(line, stops.end(), [&first](const Stop &stop) { return stop.place.center().y() > first.bottom(); });
        std::stable_sort(line, end, [isRightToLeft](const Stop &a, const Stop &b) {
            return isRightToLeft ? a.place.right() > b.place.right() : a.place.left() < b.place.left();
        });
        for (; line != end; ++line)
            order.append(line->field);
    }
    return order;
}

bool CSectionsWindow::focusNextPrevChild(bool next)
{
    QList<QWidget *> order;
    if (m_search != nullptr)
        order.append(m_search);
    else
        order.append(m_list);
    if (m_ends != nullptr && m_list->currentRow() >= 0) {
        for (QPushButton *button : m_ends->buttons(m_list->currentRow())) {
            if (button->isEnabled() || button == focusWidget())
                order.append(button);
        }
    }
    if (m_above != nullptr)
        order += tabStops(m_above);
    if (m_current >= 0)
        order += tabStops(m_sections[static_cast<std::size_t>(m_current)].scroll);
    for (QWidget *button : tabStops(this)) {
        if (!order.contains(button) && !m_pages->isAncestorOf(button) && !m_list->isAncestorOf(button))
            order.append(button);
    }
    const qsizetype from = order.indexOf(focusWidget());
    const qsizetype to = from < 0 ? (next ? 0 : order.size() - 1) : (from + (next ? 1 : -1) + order.size()) % order.size();
    QWidget *field = order[to];
    field->setFocus(next ? Qt::TabFocusReason : Qt::BacktabFocusReason);
    if (m_current >= 0 && m_pages->isAncestorOf(field))
        m_sections[static_cast<std::size_t>(m_current)].scroll->ensureWidgetVisible(field);
    return true;
}

CSearchField *CSectionsWindow::searchField() const
{
    return m_search;
}

QLabel *CSectionsWindow::nothingFound() const
{
    return m_nothing;
}

QString CSectionsWindow::searched() const
{
    return m_search == nullptr ? QString() : m_search->text().trimmed();
}

bool CSectionsWindow::isShown(int section) const
{
    if (searched().isEmpty() || m_found.size() != m_sections.size())
        return true;
    const auto isFound = [this](int each) { return static_cast<bool>(m_found[static_cast<std::size_t>(each)]); };
    const int parent = m_sections[static_cast<std::size_t>(section)].parent;
    // A section whose own name is meant shows all its sub-sections; a sub-section that matches keeps its section.
    if (isFound(section) || (parent >= 0 && m_sections[static_cast<std::size_t>(parent)].name.contains(searched(), Qt::CaseInsensitive)))
        return true;
    for (int sub = 0; sub < sectionCount(); ++sub) {
        if (m_sections[static_cast<std::size_t>(sub)].parent == section && isFound(sub))
            return true;
    }
    return false;
}

void CSectionsWindow::search()
{
    findSections();
    showList();
    showFound();
    if (!searched().isEmpty())
        openFirstFound();
    else if (m_current < 0 && m_list->count() > 0)
        setCurrentSection(m_list->item(0)->data(Qt::UserRole).toInt());  // the open one was taken away during the search
    showMarks(true);
}

void CSectionsWindow::queueSearch()
{
    if (m_isSearchQueued || searched().isEmpty())
        return;
    m_isSearchQueued = true;
    QMetaObject::invokeMethod(this, &CSectionsWindow::searchAgain, Qt::QueuedConnection);
}

// The pages changed under the search (a switch of language, an extra key): the section that is open stays open.
void CSectionsWindow::searchAgain()
{
    m_isSearchQueued = false;
    const std::vector<bool> before = m_found;
    findSections();
    if (m_found != before) {
        showList();
        showFound();
        if (!searched().isEmpty() && (m_current < 0 || !isShown(m_current)))
            openFirstFound();
    }
    showMarks(false);
}

void CSectionsWindow::findSections()
{
    const QString words = searched();
    m_found.clear();
    for (const Section &section : m_sections) {
        const int number = static_cast<int>(m_found.size());
        m_found.push_back(!words.isEmpty() && (hasNameWith(number, words) || (m_finds ? m_finds(number, words) : CPageSearch::matches(section.page, words))));
    }
}

bool CSectionsWindow::hasNameWith(int section, const QString &words) const
{
    return m_sections[static_cast<std::size_t>(section)].name.contains(words, Qt::CaseInsensitive);
}

void CSectionsWindow::openFirstFound()
{
    if (m_list->count() == 0)
        return;
    // One with exactly the words goes first, so F1 is found before F11.
    int first = m_list->item(0)->data(Qt::UserRole).toInt();
    for (int row = 0; row < m_list->count(); ++row) {
        const int section = m_list->item(row)->data(Qt::UserRole).toInt();
        const Section &each = m_sections[static_cast<std::size_t>(section)];
        if (each.name.compare(searched(), Qt::CaseInsensitive) == 0 || (!m_finds && CPageSearch::matchesWhole(each.page, searched()))) {
            first = section;
            break;
        }
    }
    setCurrentSection(first);
}

// The pages, or that nothing is found.
void CSectionsWindow::showFound()
{
    const bool isNothing = !searched().isEmpty() && m_list->count() == 0;
    if (isNothing == !m_nothing->isHidden())
        return;
    m_nothing->setText(tr("Nothing found"));
    m_nothing->setVisible(isNothing);
    m_pages->setVisible(!isNothing);
    emit currentSectionChanged(currentSection());
}

void CSectionsWindow::showMarks(bool scrollToFirst)
{
    if (m_search == nullptr || m_finds || m_current < 0)
        return;
    const Section &open = m_sections[static_cast<std::size_t>(m_current)];
    m_marks.mark(open.page, searched());
    if (!scrollToFirst || searched().isEmpty())
        return;
    // Once the page, which may be shown for the first time, has given its controls their places.
    QMetaObject::invokeMethod(
        this,
        [this, section = m_current] {
            if (section != m_current || section >= sectionCount())
                return;
            const Section &shown = m_sections[static_cast<std::size_t>(section)];
            if (QWidget *first = m_marks.first(shown.page); first != nullptr)
                shown.scroll->ensureWidgetVisible(first, 0, CWindowLook::scaledSize(aboveButtons));
        },
        Qt::QueuedConnection);
}

void CSectionsWindow::showEvent(QShowEvent *event)
{
    setMinimumSize(smallestContent().boundedTo(screen()->availableGeometry().size()).expandedTo(QSize(leastWidth(), 0)));
    if (!event->spontaneous())
        takeKeyboard();
    QWidget::showEvent(event);
}

void CSectionsWindow::fitScale()
{
    // The window scales with its content, up and down, from the size at 100% the user gave it (section 10.4 item 2).
    const double factor = scaleFactor();
    if (factor == m_factor)
        return;
    if (isVisible() && !isMaximized()) {
        if (size() != m_shownSize)
            m_sizeAtFull = QSizeF(size()) / m_factor;
        m_shownSize = size();
    }
    m_factor = factor;
    // Without the smallest size of before: the pages and the buttons have not measured themselves at the new scale yet. They
    // tell the window when they have (eventFilter, event), and their smallest size is set then.
    fitTo(m_smallest * factor, 0);
}

void CSectionsWindow::fitSmallest()
{
    fitTo(smallestContent(), leastWidth());
}

void CSectionsWindow::fitTo(QSize content, int least)
{
    if (!isVisible())
        return;
    const QSize room = screen()->availableGeometry().size() - (frameGeometry().size() - size());
    const QSize smallest = content.boundedTo(room).expandedTo(QSize(least, 0));
    // Not when the user has resized it since the last change of scale, and a maximized window stays maximized.
    const bool asScaled = size() == m_shownSize && !isMaximized();
    setMinimumSize(smallest);
    if (asScaled) {
        resize((m_sizeAtFull * m_factor).toSize().boundedTo(room).expandedTo(smallest));
        m_shownSize = size();
    }
}

void CSectionsWindow::showList()
{
    const QSignalBlocker quiet(m_list);
    m_list->clear();
    // Each section, then its sub-sections indented under it; a row is known by its section, never by its words.
    std::vector<int> order(m_sections.size());
    std::iota(order.begin(), order.end(), 0);
    if (m_finds && !searched().isEmpty())
        std::stable_partition(order.begin(), order.end(), [this](int section) { return hasNameWith(section, searched()); });
    for (const int section : order) {
        if (m_sections[static_cast<std::size_t>(section)].parent >= 0 || !isShown(section))
            continue;
        auto *item = new QListWidgetItem(m_sections[static_cast<std::size_t>(section)].name, m_list);
        item->setData(Qt::UserRole, section);
        for (int sub = 0; sub < sectionCount(); ++sub) {
            if (m_sections[static_cast<std::size_t>(sub)].parent != section || !isShown(sub))
                continue;
            auto *subItem = new QListWidgetItem(m_sections[static_cast<std::size_t>(sub)].name, m_list);
            subItem->setData(Qt::UserRole, sub);
            subItem->setData(subSectionRole, true);
        }
    }
    m_list->setCurrentRow(rowOf(m_current));
    if (m_ends != nullptr)
        m_ends->refresh();
    fitList();
    queueRowButtons();
}

void CSectionsWindow::fitList()
{
    int longest = 0;
    // Of every section, also those a search hides: the list keeps its width while the user types.
    for (const Section &section : m_sections) {
        const int extra = section.parent >= 0 ? CWindowLook::scaledSize(indent) : 0;
        longest = std::max(longest, m_list->fontMetrics().horizontalAdvance(section.name) + extra);
    }
    // The room the style puts around a row's words, both sides, as the list measures it.
    QStyleOptionViewItem option;
    option.initFrom(m_list);
    const int padding = 2 * (m_list->style()->pixelMetric(QStyle::PM_FocusFrameHMargin, &option, m_list) + 1);
    const int frame = 2 * m_list->frameWidth();
    int least = std::max(CWindowLook::scaledSize(listWidth), longest + padding + CWindowLook::scaledSize(afterLongestName) + frame);
    if (m_ends != nullptr) {
        m_ends->measure(sectionCount());
        least = CWindowLook::scaledSize(listWidth) + m_ends->width() + frame;
    }
    m_list->setMinimumWidth(least + scrollBarWidth());
    if (m_search != nullptr)
        m_search->setMinimumWidth(m_list->minimumWidth());
    m_layout->setColumnMinimumWidth(0, m_list->minimumWidth());
}

int CSectionsWindow::scrollBarWidth() const
{
    // Of every section here too: the width stays while a search shortens the list.
    if (m_list->count() > 0)
        m_rowHeight = m_list->sizeHintForRow(0);
    const QMargins room = m_list->contentsMargins();
    const int height = m_list->height() - room.top() - room.bottom();
    if (m_ends != nullptr)
        return m_ends->height() > height ? m_list->verticalScrollBar()->sizeHint().width() : 0;
    return sectionCount() * m_rowHeight > height ? m_list->verticalScrollBar()->sizeHint().width() : 0;
}

int CSectionsWindow::rowOf(int section) const
{
    for (int row = 0; row < m_list->count(); ++row) {
        if (m_list->item(row)->data(Qt::UserRole).toInt() == section)
            return row;
    }
    return -1;
}
