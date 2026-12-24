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

#include "search/find_window.h"
#include "chrono/dialog/c_window_blocker.h"

#include "chrono_library.h"
#include "files_on_disk/shown_path.h"
#include "language_switch.h"
#include "search/history_field.h"
#include "view/kept_window_places.h"
#include "chrono/look/program_scale.h"
#include "chrono/look/scaled_sizes.h"
#include "chrono/look/toolbar_icon.h"

#include <QApplication>
#include <QButtonGroup>
#include <QCheckBox>
#include <QFileDialog>
#include <QGridLayout>
#include <QGroupBox>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QRadioButton>
#include <QSlider>
#include <QTabBar>
#include <QToolButton>
#include <QToolTip>

// --- Version ------------------------------------------------------------
// find_window.cpp 1.3.180

// --- Version history ----------------------------------------------------
// v1.3.180: This kind of window opens at the size and place where it was left
// v1.2.174: Paths are shown as Windows writes them
// v1.2.156: On the shared CDialogWindow
// v1.0.133: Uses the Chrono C++ library
// v0.2.94: Mark
// v0.2.74: Replace in Files
// v0.2.73: Find in Files
// v0.2.72: The list of search results
// v0.2.69: Select and Find
// v0.1.66: Import and Export
// v0.1.57: Replacing without a question or without going on, expressions backward, and how much is remembered
// v0.1.50: Regular expressions
// v0.1.49: The controls of Replace
// v0.1.45: Initial release

namespace chrono_text {

namespace {

// Sizes at 100%.
constexpr int edge = 10;
constexpr int betweenRows = 6;
constexpr int betweenColumns = 10;
constexpr int swapIcon = 16;
constexpr int sliderWidth = 110;

constexpr int fieldColumn = 1;
constexpr int swapColumn = 2;
constexpr int buttonColumn = 3;
constexpr int filtersRow = 2;
constexpr int folderRow = 3;

// A place for it on both tabs, so that nothing moves from one to the other.
void keepItsRoom(QWidget *widget)
{
    QSizePolicy policy = widget->sizePolicy();
    policy.setRetainSizeWhenHidden(true);
    widget->setSizePolicy(policy);
}

} // namespace

FindWindow::FindWindow(const SearchOptions &options, const WindowTransparency &transparency, QWidget *parent)
    : CDialogWindow(parent)
    , m_tabs(new QTabBar)
    , m_text(new HistoryField)
    , m_replaceLabel(new QLabel)
    , m_replacement(new HistoryField)
    , m_swap(new QToolButton)
    , m_filters(new HistoryField)
    , m_folder(new HistoryField)
    , m_currentFolder(new QToolButton)
    , m_hasBookmarks(new QCheckBox)
    , m_purges(new QCheckBox)
    , m_inSelection(new QCheckBox)
    , m_backward(new QCheckBox)
    , m_wholeWord(new QCheckBox)
    , m_matchCase(new QCheckBox)
    , m_wrap(new QCheckBox)
    , m_inSubFolders(new QCheckBox)
    , m_inHiddenFolders(new QCheckBox)
    , m_modes(new QButtonGroup(this))
    , m_dotMatchesNewline(new QCheckBox)
    , m_transparency(nullptr)
    , m_onLosingFocus(new QRadioButton)
    , m_always(new QRadioButton)
    , m_opacity(new QSlider(Qt::Horizontal))
    , m_findNext(new QPushButton)
    , m_replace(new QPushButton)
    , m_replaceAll(new QPushButton)
    , m_findInFiles(new QPushButton)
    , m_replaceInFiles(new QPushButton)
    , m_markAll(new QPushButton)
    , m_result(new ResultLine)
    , m_scale(programScale())
{
    // Its height is fixed, so it has nothing to maximize.
    setWindowFlags(Qt::Dialog | Qt::CustomizeWindowHint | Qt::WindowTitleHint | Qt::WindowCloseButtonHint);
    m_text->setObjectName(QStringLiteral("findWhat"));
    m_replacement->setObjectName(QStringLiteral("replaceWith"));
    m_filters->setObjectName(QStringLiteral("filters"));
    m_folder->setObjectName(QStringLiteral("folder"));
    m_result->setObjectName(QStringLiteral("result"));
    m_tabs->setDrawBase(true);
    m_tabs->setExpanding(false);
    m_tabs->setUsesScrollButtons(false);
    for (int tab = 0; tab <= static_cast<int>(Tab::Mark); ++tab)
        m_tabs->addTab(QString());

    auto *layout = new QVBoxLayout(this);
    auto *grid = new QGridLayout;
    layout->addWidget(m_tabs);
    layout->addLayout(grid);
    layout->addWidget(m_result);
    setScaledMargins(layout, QMargins(edge, edge, edge, edge));
    setScaledSpacing(layout, betweenColumns);
    whenScaled(this, [grid] {
        grid->setHorizontalSpacing(scaledSize(betweenColumns));
        grid->setVerticalSpacing(scaledSize(betweenRows));
    });
    m_grid = grid;
    addFields(grid);
    addFileFields(grid);
    m_options = optionBoxes();
    addButtons(grid);
    addFileButtons(grid);
    addMarkButtons(grid);
    grid->setColumnStretch(fieldColumn, 1);
    showTranslated(this, [this] {
        setWindowTitle(m_tabs->tabText(m_tabs->currentIndex()));
        m_tabs->setTabText(static_cast<int>(Tab::Find), tr("Find"));
        m_tabs->setTabText(static_cast<int>(Tab::Replace), tr("Replace"));
        m_tabs->setTabText(static_cast<int>(Tab::Files), tr("Find in Files"));
        m_tabs->setTabText(static_cast<int>(Tab::Mark), tr("Mark"));
        setWindowTitle(m_tabs->tabText(m_tabs->currentIndex()));
    });

    setText(options.text);
    m_replacement->setText(options.replacement);
    m_filters->setText(options.filters);
    m_folder->setText(shownPath(options.folder));
    showChoices(options, transparency);
    showChosen();

    connect(m_tabs, &QTabBar::currentChanged, this, &FindWindow::showChosen);
    for (const HistoryField *field : fields()) {
        connect(field->lineEdit(), &QLineEdit::textChanged, this, &FindWindow::optionsChanged);
        connect(field, &HistoryField::cutOff, this, &FindWindow::textCutOff);
    }
    for (QCheckBox *box : {m_hasBookmarks, m_purges, m_inSelection, m_backward, m_wholeWord, m_matchCase, m_wrap, m_dotMatchesNewline, m_inSubFolders, m_inHiddenFolders})
        connect(box, &QCheckBox::toggled, this, &FindWindow::optionsChanged);
    connect(m_inSelection, &QCheckBox::clicked, this, [this] { m_isTickedHere = false; });
    connect(m_modes, &QButtonGroup::idToggled, this, [this](int, bool isChosen) {
        if (!isChosen)
            return;
        showMode();
        emit optionsChanged();
    });
    const auto changeOpacity = [this] {
        showOpacity();
        emit transparencyChanged();
    };
    connect(m_transparency, &QGroupBox::toggled, this, changeOpacity);
    connect(m_always, &QRadioButton::toggled, this, changeOpacity);
    connect(m_opacity, &QSlider::valueChanged, this, changeOpacity);
    whenScaled(this, [this] { followScale(); });
}

void FindWindow::addFields(QGridLayout *grid)
{
    auto *label = new QLabel;
    label->setBuddy(m_text);
    m_replaceLabel->setBuddy(m_replacement);
    showTranslated(label, [label] { label->setText(tr("Fi&nd what:")); });
    showTranslated(m_replaceLabel, [this] { m_replaceLabel->setText(tr("Rep&lace with:")); });
    grid->addWidget(label, 0, 0);
    grid->addWidget(m_text, 0, fieldColumn);
    grid->addWidget(m_replaceLabel, 1, 0);
    grid->addWidget(m_replacement, 1, fieldColumn);
    addSwapButton(grid);
    m_ofReplace += {m_replaceLabel, m_replacement, m_swap};
}

void FindWindow::addFileFields(QGridLayout *grid)
{
    auto *filtersLabel = new QLabel;
    auto *folderLabel = new QLabel;
    auto *hint = new QToolButton;
    auto *choose = new QToolButton;
    filtersLabel->setBuddy(m_filters);
    folderLabel->setBuddy(m_folder);
    hint->setAutoRaise(true);
    hint->setText(QStringLiteral("?"));
    choose->setText(QStringLiteral("..."));
    m_currentFolder->setText(QStringLiteral("<<"));
    m_currentFolder->setEnabled(false);
    showTranslated(filtersLabel, [=, this] {
        filtersLabel->setText(tr("Filte&rs:"));
        folderLabel->setText(tr("&Directory:"));
        choose->setToolTip(tr("Choose a folder"));
        m_currentFolder->setToolTip(tr("The folder of the current file"));
        hint->setToolTip(tr("The names of the files to search, separated by spaces or semicolons. Empty: every file.\n\n"
                            "*.cpp *.h\tonly these files\n"
                            "!test*.cpp\tnot these files\n"
                            "!/build\tnot the folder \"build\" in this directory\n"
                            "!+/build\tno folder \"build\" at all"));
    });
    connect(hint, &QToolButton::clicked, hint, [hint] { QToolTip::showText(hint->mapToGlobal(QPoint(0, hint->height())), hint->toolTip(), hint); });
    connect(choose, &QToolButton::clicked, this, &FindWindow::chooseFolder);
    connect(m_currentFolder, &QToolButton::clicked, this, [this] { setFolder(m_folderOfFile); });
    auto *buttons = new QWidget;
    auto *row = new QHBoxLayout(buttons);
    row->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(row, betweenRows);
    row->addWidget(choose);
    row->addWidget(m_currentFolder);
    grid->addWidget(filtersLabel, filtersRow, 0);
    grid->addWidget(m_filters, filtersRow, fieldColumn);
    grid->addWidget(hint, filtersRow, swapColumn, Qt::AlignLeft);
    grid->addWidget(folderLabel, folderRow, 0);
    grid->addWidget(m_folder, folderRow, fieldColumn);
    grid->addWidget(buttons, folderRow, swapColumn);
    keepItsRoom(buttons);  // so that the fields are as wide on every tab
    m_ofFiles += {filtersLabel, m_filters, hint, folderLabel, m_folder, buttons};
}

void FindWindow::chooseFolder()
{
    QFileDialog dialog(this, tr("Choose a folder"), m_folder->text().isEmpty() ? m_folderOfFile : m_folder->text());
    dialog.setOption(QFileDialog::DontUseNativeDialog);
    dialog.setFileMode(QFileDialog::Directory);
    dialog.setOption(QFileDialog::ShowDirsOnly);
    kept_window_places::keep(&dialog, QStringLiteral("find-folder"));
    if (CWindowBlocker::ask(&dialog) == QDialog::Accepted && !dialog.selectedFiles().isEmpty())
        setFolder(dialog.selectedFiles().constFirst());
}

void FindWindow::addSwapButton(QGridLayout *grid)
{
    m_swap->setIcon(toolbarIcon(QStringLiteral("swap")));
    setScaledIconSize(m_swap, swapIcon);
    m_swap->setPopupMode(QToolButton::MenuButtonPopup);
    showTranslated(m_swap, [this] { m_swap->setToolTip(tr("Swap the two texts")); });
    grid->addWidget(m_swap, 1, swapColumn);
    auto *menu = new QMenu(m_swap);
    QAction *toReplacement = menu->addAction(QString());
    QAction *toText = menu->addAction(QString());
    showTranslated(menu, [toReplacement, toText] {
        toReplacement->setText(tr("Copy from Find to Replace"));
        toText->setText(tr("Copy from Replace to Find"));
    });
    m_swap->setMenu(menu);
    connect(m_swap, &QToolButton::clicked, this, [this] {
        const QString text = m_text->text();
        m_text->setText(m_replacement->text());
        m_replacement->setText(text);
    });
    connect(toReplacement, &QAction::triggered, this, [this] { m_replacement->setText(m_text->text()); });
    connect(toText, &QAction::triggered, this, [this] { m_text->setText(m_replacement->text()); });
}

QWidget *FindWindow::optionBoxes()
{
    auto *widget = new QWidget;
    auto *rows = new QVBoxLayout(widget);
    auto *boxes = new QHBoxLayout;
    rows->setContentsMargins(0, 0, 0, 0);
    setScaledSpacing(rows, betweenRows);
    setScaledSpacing(boxes, betweenColumns);
    const std::pair<QCheckBox *, const char *> ticks[] = {
        {m_hasBookmarks, QT_TR_NOOP("&Bookmark line")},
        {m_purges, QT_TR_NOOP("Purge fo&r each search")},
        {m_inSelection, QT_TR_NOOP("In select&ion")},
        {m_backward, QT_TR_NOOP("Back&ward direction")},
        {m_wholeWord, QT_TR_NOOP("Match whole w&ord only")},
        {m_matchCase, QT_TR_NOOP("Match &case")},
        {m_wrap, QT_TR_NOOP("Wrap aro&und")},
        {m_inSubFolders, QT_TR_NOOP("In all su&b-folders")},
        {m_inHiddenFolders, QT_TR_NOOP("In &hidden folders")},
    };
    for (const auto &[box, text] : ticks) {
        showTranslated(box, [box = box, text = text] { box->setText(tr(text)); });
        rows->addWidget(box, 0, Qt::AlignLeft);
    }
    m_ofText += {m_inSelection, m_backward, m_wrap};
    m_ofFiles += {m_inSubFolders, m_inHiddenFolders};
    m_ofMark += {m_hasBookmarks, m_purges};
    m_inSelection->setEnabled(false);
    m_transparency = transparencyBox();
    boxes->addWidget(modeBox());
    boxes->addWidget(m_transparency);
    boxes->addStretch(1);
    rows->addLayout(boxes);
    rows->addStretch(1);
    return widget;
}

QGroupBox *FindWindow::modeBox()
{
    auto *box = new QGroupBox;
    auto *grid = new QGridLayout(box);
    showTranslated(box, [box] { box->setTitle(tr("Search mode")); });
    const std::pair<SearchMode, const char *> modes[] = {
        {SearchMode::Normal, QT_TR_NOOP("Nor&mal")},
        {SearchMode::Extended, QT_TR_NOOP("E&xtended (\\n, \\r, \\t, \\0, \\x...)")},
        {SearchMode::RegularExpression, QT_TR_NOOP("Re&gular expression")},
    };
    for (const auto &[mode, text] : modes) {
        auto *button = new QRadioButton;
        showTranslated(button, [button, text = text] { button->setText(tr(text)); });
        m_modes->addButton(button, static_cast<int>(mode));
        grid->addWidget(button, static_cast<int>(mode), 0, 1, mode == SearchMode::RegularExpression ? 1 : 2, Qt::AlignLeft);
    }
    showTranslated(m_dotMatchesNewline, [this] { m_dotMatchesNewline->setText(tr("&. matches newline")); });
    grid->addWidget(m_dotMatchesNewline, static_cast<int>(SearchMode::RegularExpression), 1);
    return box;
}

QGroupBox *FindWindow::transparencyBox()
{
    auto *box = new QGroupBox;
    auto *rows = new QVBoxLayout(box);
    box->setCheckable(true);
    m_opacity->setRange(WindowTransparency::least, WindowTransparency::most);
    setScaledMinimumWidth(m_opacity, sliderWidth);
    rows->addWidget(m_onLosingFocus, 0, Qt::AlignLeft);
    rows->addWidget(m_always, 0, Qt::AlignLeft);
    rows->addWidget(m_opacity);
    showTranslated(box, [this, box] {
        box->setTitle(tr("Trans&parency"));
        m_onLosingFocus->setText(tr("On lo&sing focus"));
        m_always->setText(tr("Alwa&ys"));
        m_opacity->setAccessibleName(tr("Opacity"));
    });
    return box;
}

void FindWindow::addButtons(QGridLayout *grid)
{
    int row = 0;
    const auto add = [&row, grid](const char *text, QPushButton *button = new QPushButton) {
        showTranslated(button, [button, text] { button->setText(tr(text)); });
        button->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
        grid->addWidget(button, row++, buttonColumn, Qt::AlignTop);
        return button;
    };
    add(QT_TR_NOOP("&Find Next"), m_findNext)->setDefault(true);
    connect(m_findNext, &QPushButton::clicked, this, [this] { emit findAsked(options().searchesBackward()); });
    QPushButton *count = add(QT_TR_NOOP("Coun&t"));
    connect(count, &QPushButton::clicked, this, &FindWindow::countAsked);
    QPushButton *inCurrent = add(QT_TR_NOOP("Find &All in Current Document"));
    QPushButton *inAll = add(QT_TR_NOOP("Find All in All Opene&d Documents"));
    QPushButton *close = add(QT_TR_NOOP("Clos&e"));
    connect(close, &QPushButton::clicked, this, &FindWindow::reject);
    grid->setRowStretch(row, 1);
    m_ofFind += {count, inCurrent, inAll};
    row = 1;  // the same places on the other tab
    add(QT_TR_NOOP("&Replace"), m_replace);
    add(QT_TR_NOOP("Replace &All"), m_replaceAll);
    QPushButton *replaceInAll = add(QT_TR_NOOP("Replace All in All Opene&d Documents"));
    connect(m_replace, &QPushButton::clicked, this, &FindWindow::replaceAsked);
    connect(m_replaceAll, &QPushButton::clicked, this, &FindWindow::replaceAllAsked);
    connect(replaceInAll, &QPushButton::clicked, this, &FindWindow::replaceInAllAsked);
    m_ofReplace += {m_replace, m_replaceAll, replaceInAll};
    connect(inCurrent, &QPushButton::clicked, this, [this] { emit findAllAsked(false); });
    connect(inAll, &QPushButton::clicked, this, [this] { emit findAllAsked(true); });
    for (const QList<QWidget *> &each : {m_ofFind, m_ofReplace}) {
        for (QWidget *widget : each)
            keepItsRoom(widget);
    }
}

void FindWindow::addFileButtons(QGridLayout *grid)
{
    // On the places of the first two of the other tabs.
    int row = 0;
    for (QPushButton *button : {m_findInFiles, m_replaceInFiles}) {
        button->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
        grid->addWidget(button, row++, buttonColumn, Qt::AlignTop);
        keepItsRoom(button);
        m_ofFiles += button;
    }
    showTranslated(m_findInFiles, [this] {
        m_findInFiles->setText(tr("Find &All"));
        m_replaceInFiles->setText(tr("Replace &in Files"));
    });
    connect(m_findInFiles, &QPushButton::clicked, this, &FindWindow::findInFilesAsked);
    connect(m_replaceInFiles, &QPushButton::clicked, this, &FindWindow::replaceInFilesAsked);
    keepItsRoom(m_findNext);
}

void FindWindow::addMarkButtons(QGridLayout *grid)
{
    int row = 0;  // the places of those of Find
    const auto add = [&row, grid, this](QPushButton *button, const char *text) {
        showTranslated(button, [button, text] { button->setText(tr(text)); });
        button->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
        grid->addWidget(button, row++, buttonColumn, Qt::AlignTop);
        keepItsRoom(button);
        m_ofMark += button;
        return button;
    };
    connect(add(m_markAll, QT_TR_NOOP("Mark &All")), &QPushButton::clicked, this, &FindWindow::markAllAsked);
    connect(add(new QPushButton, QT_TR_NOOP("Clear all mar&ks")), &QPushButton::clicked, this, &FindWindow::clearMarksAsked);
    connect(add(new QPushButton, QT_TR_NOOP("Copy Marked &Text")), &QPushButton::clicked, this, &FindWindow::copyMarksAsked);
}

void FindWindow::showChoices(const SearchOptions &options, const WindowTransparency &transparency)
{
    m_backward->setChecked(options.isBackward);
    m_wholeWord->setChecked(options.isWholeWord);
    m_matchCase->setChecked(options.matchesCase);
    m_wrap->setChecked(options.wrapsAround);
    m_modes->button(static_cast<int>(options.mode))->setChecked(true);
    m_dotMatchesNewline->setChecked(options.dotMatchesNewline);
    m_inSubFolders->setChecked(options.isInSubFolders);
    m_inHiddenFolders->setChecked(options.isInHiddenFolders);
    m_hasBookmarks->setChecked(options.hasBookmarks);
    m_purges->setChecked(options.purgesMarks);
    showMode();
    m_transparency->setChecked(transparency.isOn);
    (transparency.isAlways ? m_always : m_onLosingFocus)->setChecked(true);
    m_opacity->setValue(transparency.opacity);
    showOpacity();
}

SearchOptions FindWindow::options() const
{
    SearchOptions options;
    options.text = m_text->text();
    options.replacement = m_replacement->text();
    options.isInSelection = m_inSelection->isChecked() && m_inSelection->isEnabled();
    options.isBackward = m_backward->isChecked();
    options.mayGoBackWithExpression = m_mayGoBackWithExpression;
    options.isWholeWord = m_wholeWord->isChecked();
    options.matchesCase = m_matchCase->isChecked();
    options.wrapsAround = m_wrap->isChecked();
    options.mode = static_cast<SearchMode>(m_modes->checkedId());
    options.dotMatchesNewline = m_dotMatchesNewline->isChecked();
    options.filters = m_filters->text();
    options.folder = QDir::fromNativeSeparators(m_folder->text());
    options.isInSubFolders = m_inSubFolders->isChecked();
    options.isInHiddenFolders = m_inHiddenFolders->isChecked();
    options.hasBookmarks = m_hasBookmarks->isChecked();
    options.purgesMarks = m_purges->isChecked();
    return options;
}

WindowTransparency FindWindow::transparency() const
{
    return {m_transparency->isChecked(), m_always->isChecked(), m_opacity->value()};
}

void FindWindow::setText(const QString &text)
{
    m_text->setText(text);
}

void FindWindow::setPlainText(const QString &text)
{
    m_modes->button(static_cast<int>(SearchMode::Normal))->setChecked(true);
    m_text->setText(text);
}

void FindWindow::startTyping()
{
    m_text->setFocus();
    m_text->lineEdit()->selectAll();
}

void FindWindow::showTab(Tab tab)
{
    m_tabs->setCurrentIndex(static_cast<int>(tab));
}

FindWindow::Tab FindWindow::tab() const
{
    return static_cast<Tab>(m_tabs->currentIndex());
}

QStringList FindWindow::history() const
{
    return m_text->history();
}

void FindWindow::setHistory(const QStringList &texts)
{
    m_text->setHistory(texts);
}

void FindWindow::remember()
{
    m_text->remember();
}

QStringList FindWindow::replacementHistory() const
{
    return m_replacement->history();
}

void FindWindow::setReplacementHistory(const QStringList &texts)
{
    m_replacement->setHistory(texts);
}

void FindWindow::rememberReplacement()
{
    m_replacement->remember();
}

QStringList FindWindow::filterHistory() const
{
    return m_filters->history();
}

void FindWindow::setFilterHistory(const QStringList &texts)
{
    m_filters->setHistory(texts);
}

QStringList FindWindow::folderHistory() const
{
    return m_folder->history();
}

void FindWindow::setFolderHistory(const QStringList &texts)
{
    m_folder->setHistory(texts);
}

void FindWindow::rememberFiles()
{
    m_filters->remember();
    m_folder->remember();
}

void FindWindow::setFolder(const QString &folder)
{
    m_folder->setText(shownPath(folder));
}

void FindWindow::setCurrentFolder(const QString &folder)
{
    m_folderOfFile = folder;
    m_currentFolder->setEnabled(!folder.isEmpty());
}

void FindWindow::setMayUseFiles(bool mayUse)
{
    m_findInFiles->setEnabled(mayUse);
    m_replaceInFiles->setEnabled(mayUse);
}

void FindWindow::setMayReplace(bool mayReplace)
{
    m_replace->setEnabled(mayReplace);
    m_replaceAll->setEnabled(mayReplace);
}

void FindWindow::setMonospaced(bool isMonospaced)
{
    for (HistoryField *field : fields()) {
        // Only the family is its own; the size follows the program's font and its scaling.
        QFont font;
        if (isMonospaced)
            font.setFamilies({QStringLiteral("Noto Sans Mono")});
        font.setResolveMask(isMonospaced ? QFont::FamiliesResolved : QFont::NoPropertiesResolved);
        field->setFont(font);
    }
}

void FindWindow::setSettings(const FindSettings &shown, const FindSettings &kept)
{
    setMonospaced(shown.isMonospaced);
    m_text->setLimits(shown.rememberedTexts, kept.rememberedTexts);
    m_replacement->setLimits(shown.rememberedReplacements, kept.rememberedReplacements);
    m_filters->setLimits(shown.rememberedFilters, kept.rememberedFilters);
    m_folder->setLimits(shown.rememberedFolders, kept.rememberedFolders);
    m_mayGoBackWithExpression = shown.searchesExpressionsBackward;
    showMode();
}

void FindWindow::showMode()
{
    const bool isExpression = m_modes->checkedId() == static_cast<int>(SearchMode::RegularExpression);
    m_dotMatchesNewline->setEnabled(isExpression);
    m_wholeWord->setEnabled(!isExpression);
    m_backward->setEnabled(!isExpression || m_mayGoBackWithExpression);
}

void FindWindow::setHasSelection(bool hasSelection)
{
    if (hasSelection == m_inSelection->isEnabled())
        return;
    m_inSelection->setEnabled(hasSelection);
    if (m_inSelection->isChecked())
        emit optionsChanged();  // a grey tick doesn't count
}

void FindWindow::searchInSelection(bool isLarge)
{
    if (isLarge && !m_inSelection->isChecked()) {
        m_inSelection->setChecked(true);
        m_isTickedHere = true;
    } else if (!isLarge && m_isTickedHere) {
        m_inSelection->setChecked(false);
        m_isTickedHere = false;
    }
}

void FindWindow::showChosen()
{
    const bool isFiles = tab() == Tab::Files;
    const bool isMark = tab() == Tab::Mark;
    // Filters and folder stand above the options; the other tabs have no empty place there.
    constexpr int optionsRows = 4;
    m_grid->removeWidget(m_options);
    m_grid->addWidget(m_options, isFiles ? folderRow + 1 : filtersRow, 0, optionsRows, buttonColumn);
    const auto show = [](const QList<QWidget *> &widgets, bool isShown) {
        for (QWidget *widget : widgets)
            widget->setVisible(isShown);
    };
    show(m_ofFind, tab() == Tab::Find);
    show(m_ofReplace, tab() == Tab::Replace);
    show(m_ofFiles, isFiles);
    show(m_ofText, !isFiles);
    show(m_ofMark, isMark);
    if (isFiles)
        show({m_replaceLabel, m_replacement, m_swap}, true);
    m_findNext->setVisible(!isFiles && !isMark);
    (isFiles ? m_findInFiles : isMark ? m_markAll : m_findNext)->setDefault(true);
    setWindowTitle(m_tabs->tabText(m_tabs->currentIndex()));
}

void FindWindow::showOpacity()
{
    constexpr double percent = 100.0;
    const WindowTransparency chosen = transparency();
    // An open dropdown belongs to the window: it hasn't lost the focus.
    const bool hasFocus = isActiveWindow() || !isVisible() || QApplication::activePopupWidget() != nullptr;
    const bool isSeeThrough = chosen.isOn && (chosen.isAlways || !hasFocus);
    setWindowOpacity(isSeeThrough ? chosen.opacity / percent : 1.0);
}

void FindWindow::followScale()
{
    // As wide as it was, at the new scale, also while it is closed; its height is that of its contents, see event().
    const int before = m_scale;
    m_scale = programScale();
    if (before == m_scale)
        return;
    m_wantedWidth = (m_wantedWidth > 0 ? m_wantedWidth : width()) * m_scale / before;
    if (isVisible())
        QMetaObject::invokeMethod(this, &FindWindow::takeWidth, Qt::QueuedConnection);  // after every widget was told
}

void FindWindow::takeWidth()
{
    if (m_wantedWidth <= 0)
        return;
    // The window can't be narrower than its contents: they measure themselves first, from the inside out.
    QCoreApplication::sendPostedEvents(nullptr, QEvent::LayoutRequest);
    layout()->activate();
    resize(m_wantedWidth, height());
    m_wantedWidth = 0;
}

bool FindWindow::event(QEvent *event)
{
    const bool isTaken = CDialogWindow::event(event);
    if (event->type() == QEvent::LayoutRequest || event->type() == QEvent::Show)
        setFixedHeight(sizeHint().height());
    if (event->type() == QEvent::Show)
        takeWidth();
    return isTaken;
}

void FindWindow::changeEvent(QEvent *event)
{
    CDialogWindow::changeEvent(event);
    if (event->type() == QEvent::ActivationChange)
        showOpacity();
    if (event->type() == QEvent::PaletteChange || event->type() == QEvent::ApplicationPaletteChange)
        m_swap->setIcon(toolbarIcon(QStringLiteral("swap")));  // light and dark have their own
}

void FindWindow::keyPressEvent(QKeyEvent *event)
{
    const bool isEnter = event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter;
    if (isEnter && (event->modifiers() & ~Qt::KeypadModifier) == Qt::ShiftModifier && tab() != Tab::Files && tab() != Tab::Mark) {
        emit findAsked(!options().searchesBackward());
        return;
    }
    CDialogWindow::keyPressEvent(event);
}

void FindWindow::done(int result)
{
    CDialogWindow::done(result);
    emit closed();
}

} // namespace chrono_text
