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

#include "function_list/function_list.h"

#include "documents/document.h"
#include "documents/document_tabs.h"
#include "language_switch.h"
#include "search/text_search.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/scaled_sizes.h"
#include "chrono/look/toolbar_icon.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QHBoxLayout>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QSettings>
#include <QSignalBlocker>
#include <QStackedWidget>
#include <QToolButton>
#include <QTreeView>
#include <QVBoxLayout>

#include <utility>

// --- Version ------------------------------------------------------------
// function_list.cpp 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.2.86: Initial release

namespace chrono_text {

namespace {

const QString sortKey = QStringLiteral("function-list/sorted");
constexpr int iconSide = 16;         // pixels at 100%
constexpr int markAfter = 50;        // milliseconds after the caret moved
constexpr int mostChanges = 200;     // of the text at once; after more the list is made again

Scintilla::uptr_t number(Scintilla::sptr_t value)
{
    return static_cast<Scintilla::uptr_t>(value);
}

} // namespace

FunctionList::FunctionList(DocumentTabs *tabs, QSettings *settings)
    : m_tabs(tabs)
    , m_settings(settings)
    , m_field(new QLineEdit)
    , m_sort(new QToolButton)
    , m_reload(new QToolButton)
    , m_preferences(new QToolButton)
    , m_menu(new QMenu(this))
    , m_sortsByDefault(m_menu->addAction(QString()))
    , m_pages(new QStackedWidget)
    , m_tree(new QTreeView)
    , m_sentence(new QLabel)
    , m_model(new FunctionModel(this))
    , m_search(new FunctionSearch(this))
{
    auto *column = new QVBoxLayout(this);
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(0);
    auto *row = new QHBoxLayout;
    row->setSpacing(0);
    m_field->setClearButtonEnabled(true);
    m_field->setMinimumWidth(1);
    row->addWidget(m_field, 1);
    for (QToolButton *button : {m_sort, m_reload, m_preferences}) {
        button->setAutoRaise(true);
        button->setFocusPolicy(Qt::NoFocus);
        setScaledIconSize(button, iconSide);
        row->addWidget(button);
    }
    column->addLayout(row);
    column->addWidget(m_pages, 1);
    m_sort->setCheckable(true);
    m_sortsByDefault->setCheckable(true);
    m_sortsByDefault->setChecked(m_settings != nullptr && m_settings->value(sortKey, false).toBool());
    connect(m_preferences, &QToolButton::clicked, this, [this] { m_menu->popup(m_preferences->mapToGlobal(QPoint(0, m_preferences->height()))); });

    m_tree->setModel(m_model);
    m_tree->header()->hide();
    m_tree->header()->setStretchLastSection(false);
    m_tree->header()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_tree->setUniformRowHeights(true);
    m_tree->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_tree->setAutoScroll(false);
    m_sentence->setWordWrap(true);
    m_sentence->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    constexpr int around = 6;
    setScaledMargins(m_sentence, QMargins(around, around, around, around));
    m_pages->addWidget(m_tree);
    m_pages->addWidget(m_sentence);
    setFocusProxy(m_tree);
    for (QWidget *each : {static_cast<QWidget *>(m_field), static_cast<QWidget *>(m_tree)})
        each->installEventFilter(this);
    m_tree->viewport()->installEventFilter(this);

    whenScaled(this, [this] {
        m_tree->setIconSize(QSize(scaledSize(iconSide), scaledSize(iconSide)));
        showIcons();
    });
    showTranslated(this, [this] {
        m_field->setPlaceholderText(tr("Search"));
        m_sort->setToolTip(tr("Sort"));
        m_reload->setToolTip(tr("Reload"));
        m_preferences->setToolTip(tr("Preferences"));
        m_sortsByDefault->setText(tr("Sort functions (A to Z) by default"));
        showSentence(m_problem);
    });

    for (QTimer *timer : {&m_marks, &m_makes})
        timer->setSingleShot(true);
    connect(&m_marks, &QTimer::timeout, this, &FunctionList::mark);
    connect(&m_makes, &QTimer::timeout, this, &FunctionList::make);
    connect(m_search, &FunctionSearch::finished, this, &FunctionList::show);
    connect(m_field, &QLineEdit::textChanged, this, [this](const QString &wanted) {
        look().wanted = wanted;
        arrange();
    });
    connect(m_sort, &QToolButton::toggled, this, [this](bool isOn) {
        look().isSorted = isOn;
        arrange();
    });
    connect(m_reload, &QToolButton::clicked, this, [this] {
        m_search->forgetDefinitions();
        make();
    });
    connect(m_sortsByDefault, &QAction::toggled, this, [this](bool isOn) {
        if (m_settings != nullptr)
            m_settings->setValue(sortKey, isOn);
        if (m_document != nullptr && !look().isSorted.has_value()) {
            const QSignalBlocker quiet(m_sort);
            m_sort->setChecked(isOn);
            arrange();
        }
    });
    connect(m_tree, &QTreeView::doubleClicked, this, &FunctionList::goTo);
    const auto keepFolded = [this](const QModelIndex &row, bool isFolded) {
        // While something is searched everything is unfolded; that says nothing about the list without it.
        const QString name = m_model->classOf(row);
        if (m_isArranging || name.isEmpty() || !look().wanted.isEmpty())
            return;
        if (isFolded)
            look().folded.insert(name);
        else
            look().folded.erase(name);
    };
    connect(m_tree, &QTreeView::collapsed, this, [keepFolded](const QModelIndex &row) { keepFolded(row, true); });
    connect(m_tree, &QTreeView::expanded, this, [keepFolded](const QModelIndex &row) { keepFolded(row, false); });
    connect(m_tabs, &DocumentTabs::currentChanged, this, &FunctionList::follow);
    connect(m_tabs, &DocumentTabs::documentChanged, this, &FunctionList::documentChanged);
}

FunctionList::Look &FunctionList::look()
{
    return m_looks[m_document];
}

bool FunctionList::isSorted()
{
    return look().isSorted.value_or(m_sortsByDefault->isChecked());
}

QString FunctionList::sentence() const
{
    return m_pages->currentWidget() == m_sentence ? m_sentence->text() : QString();
}

void FunctionList::showSentence(FunctionsFound::Problem problem)
{
    m_problem = problem;
    m_sentence->setText(problem == FunctionsFound::Problem::NoDefinition     ? tr("There is no function list for this language.")
                            : problem == FunctionsFound::Problem::TakesTooLong ? tr("The function list was stopped: finding the functions of this file takes too long.")
                                                                               : QString());
    const bool hadKeyboard = m_tree->hasFocus();
    m_pages->setCurrentWidget(problem == FunctionsFound::Problem::None ? static_cast<QWidget *>(m_tree) : m_sentence);
    if (hadKeyboard && problem != FunctionsFound::Problem::None)
        m_field->setFocus();
}

void FunctionList::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    follow();
}

void FunctionList::hideEvent(QHideEvent *event)
{
    QWidget::hideEvent(event);
    m_search->stop();
    m_makes.stop();
    m_marks.stop();
    if (m_area != nullptr)
        disconnect(m_area, nullptr, this, nullptr);
    if (m_document != nullptr)
        disconnect(m_document, nullptr, this, nullptr);
    m_area = nullptr;
    m_document = nullptr;
}

void FunctionList::follow()
{
    if (!isVisible())
        return;
    Document *document = m_tabs->current();
    if (document == nullptr)
        return;
    if (ScintillaEditBase *area = document->textArea(); area != m_area) {
        if (m_area != nullptr)
            disconnect(m_area, nullptr, this, nullptr);
        m_area = area;
        connect(m_area, &ScintillaEditBase::updateUi, this, [this] {
            if (!m_marks.isActive())
                m_marks.start(markAfter);
        });
    }
    if (document == m_document) {
        m_marks.start(0);  // the other area
        return;
    }
    if (m_document != nullptr)
        disconnect(m_document, nullptr, this, nullptr);
    if (!m_looks.contains(document))
        connect(document, &QObject::destroyed, m_model, [this, document] { m_looks.erase(document); });  // m_model: disconnect() above keeps it
    m_document = document;
    connect(m_document, &Document::modified, this, &FunctionList::textChanged);
    {
        const QSignalBlocker quietField(m_field);
        const QSignalBlocker quietSort(m_sort);
        m_field->setText(look().wanted);
        m_sort->setChecked(isSorted());
    }
    m_model->setFileName(document->displayName());
    m_model->setFunctions({});  // those of the other tab go at once
    m_tree->expand(m_model->index(0, 0));
    showSentence(FunctionsFound::Problem::None);
    make();
}

void FunctionList::documentChanged()
{
    if (m_document == nullptr || m_document != m_tabs->current())
        return;
    m_model->setFileName(m_document->displayName());
    const bool isSaved = std::exchange(m_wasUnsaved, m_document->isUnsaved()) && !m_wasUnsaved;
    if (isSaved || m_document->language() != m_language)
        m_makes.start(0);
}

void FunctionList::make()
{
    if (m_document == nullptr)
        return;
    m_makes.stop();
    m_language = m_document->language();
    m_wasUnsaved = m_document->isUnsaved();
    m_since.clear();
    m_search->start(m_document->bytes(), m_language);
}

void FunctionList::show(const FunctionsFound &found)
{
    if (m_document == nullptr)
        return;
    showSentence(found.problem);
    m_model->setFunctions(found);
    for (const auto &[place, length] : std::exchange(m_since, {}))
        m_model->moveBehind(place, length);  // typed while it searched
    arrange();
}

void FunctionList::arrange()
{
    m_isArranging = true;
    const QString wanted = look().wanted;
    m_model->arrange(wanted, isSorted());
    const QModelIndex file = m_model->index(0, 0);
    m_tree->expand(file);
    for (int row = 0; row < m_model->rowCount(file); ++row) {
        const QModelIndex group = m_model->index(row, 0, file);
        const QString name = m_model->classOf(group);
        if (name.isEmpty())
            break;  // the functions without a class come last
        if (!wanted.isEmpty() || !look().folded.contains(name))
            m_tree->expand(group);
    }
    m_isArranging = false;
    mark();
}

void FunctionList::textChanged(Scintilla::ModificationFlags type, Scintilla::Position place, Scintilla::Position length)
{
    const bool isAdded = Scintilla::FlagSet(type, Scintilla::ModificationFlags::InsertText);
    if (!isAdded && !Scintilla::FlagSet(type, Scintilla::ModificationFlags::DeleteText))
        return;
    if (m_makes.isActive())
        return;
    // Many at once, as Replace All makes them, or another text: what is known of the places is worth nothing any more.
    if (m_changes++ == 0)
        QTimer::singleShot(0, this, [this] { m_changes = 0; });
    if (m_changes > mostChanges || (!isAdded && m_document->textArea()->send(SCI_GETLENGTH) == 0)) {
        m_search->stop();
        m_makes.start(0);
        return;
    }
    m_model->moveBehind(place, isAdded ? length : -length);
    if (m_search->isRunning())
        m_since.emplace_back(place, isAdded ? length : -length);
}

void FunctionList::mark()
{
    if (m_area == nullptr || m_document == nullptr || m_model->isEmpty())
        return;
    const auto line = m_area->send(SCI_LINEFROMPOSITION, number(m_area->send(SCI_GETCURRENTPOS)));
    const QModelIndex row = m_model->rowAt(m_area->send(SCI_GETLINEENDPOSITION, number(line)));
    if (row == m_tree->currentIndex() && row.isValid())
        return;
    if (!row.isValid()) {
        m_tree->setCurrentIndex({});
        return;
    }
    // In a folded class the class is marked: the user folded it.
    const QModelIndex group = row.parent();
    const QModelIndex shown = group.parent().isValid() && !m_tree->isExpanded(group) ? group : row;
    m_tree->setCurrentIndex(shown);
    m_tree->scrollTo(shown);
}

void FunctionList::goTo(const QModelIndex &row)
{
    const text_search::Position place = m_model->placeOf(row);
    if (place < 0 || m_area == nullptr)
        return;
    const auto line = m_area->send(SCI_LINEFROMPOSITION, number(place));
    const auto start = m_area->send(SCI_POSITIONFROMLINE, number(line));
    text_search::select(m_area, {start, start});  // unfolds it
    m_area->send(SCI_SETSELECTION, number(start), m_area->send(SCI_GETLINEENDPOSITION, number(line)));  // the caret at its start
    m_area->send(SCI_SETFIRSTVISIBLELINE, number(m_area->send(SCI_VISIBLEFROMDOCLINE, number(line))));
    emit left();
}

bool FunctionList::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_tree->viewport()) {
        if (event->type() == QEvent::Resize)
            m_tree->header()->setMinimumSectionSize(m_tree->viewport()->width());  // rows as wide as the panel
        return false;
    }
    if (event->type() != QEvent::KeyPress)
        return QWidget::eventFilter(watched, event);
    switch (static_cast<QKeyEvent *>(event)->key()) {
    case Qt::Key_Escape:
        m_field->text().isEmpty() ? emit left() : m_field->clear();
        return true;
    case Qt::Key_Tab:
    case Qt::Key_Backtab:
        watched == m_field && m_pages->currentWidget() == m_tree ? m_tree->setFocus(Qt::TabFocusReason) : m_field->setFocus(Qt::TabFocusReason);
        return true;
    case Qt::Key_Return:
    case Qt::Key_Enter:
        if (watched == m_tree) {
            const QModelIndex row = m_tree->currentIndex();
            if (m_model->placeOf(row) >= 0)
                goTo(row);
            else if (row.isValid())
                m_tree->setExpanded(row, !m_tree->isExpanded(row));
            return true;
        }
        break;
    default:
        break;
    }
    return QWidget::eventFilter(watched, event);
}

void FunctionList::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange)
        showIcons();  // light and dark have their own
}

void FunctionList::showIcons()
{
    m_sort->setIcon(toolbarIcon(QStringLiteral("sort")));
    m_reload->setIcon(toolbarIcon(QStringLiteral("reload")));
    m_preferences->setIcon(toolbarIcon(QStringLiteral("preferences")));
    m_model->setIcons(toolbarIcon(QStringLiteral("file")), toolbarIcon(QStringLiteral("class")), toolbarIcon(QStringLiteral("completion-function")));
    m_tree->viewport()->update();
}

} // namespace chrono_text
