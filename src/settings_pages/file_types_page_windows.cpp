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
#include "settings_pages/file_types_page_windows.h"

#include "chrono/look/program_scale.h"
#include "chrono/look/scaled_sizes.h"
#include "chrono_library.h"
#include "documents/file_commands.h"
#include "documents/languages.h"
#include "language_switch.h"

#include <QEvent>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLabel>
#include <QPushButton>
#include <QStyle>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

// --- Version ------------------------------------------------------------
// file_types_page_windows.cpp 1.3.182

// --- Version history ----------------------------------------------------
// v1.3.182: Tick boxes for the languages and their extensions, and three buttons for all at once
// v1.2.174: Initial release: Windows

namespace chrono_text {

using chrono::whenScaled;

namespace {

enum Column { Extension, Program };

// Windows runs these at a double click, or opens them in a browser: "Select all" leaves them as they are.
bool isLeftOut(const QString &extension)
{
    static const QStringList leftOut{"bat", "cmd", "vbs", "js", "reg", "hta", "py", "pyw", "url", "html", "htm"};
    return leftOut.contains(extension);
}

} // namespace

WindowsFileTypesPage::WindowsFileTypesPage(FileCommands &files, std::unique_ptr<FileTypesOfWindows> types, std::function<void()> openDefaultApps)
    : SettingsPage(QT_TRANSLATE_NOOP("Settings", "File types"), {QStringLiteral("File Association")})
    , m_files(files)
    , m_types(std::move(types))
    , m_list(new LanguageList(true, Qt::Unchecked))
    , m_extensions(new QTreeWidget)
    , m_note(new QLabel)
    , m_all(new QPushButton)
    , m_none(new QPushButton)
    , m_unused(new QPushButton)
    , m_defaultApps(new QPushButton)
{
    constexpr int leastListWidth = 160;
    constexpr int mostListWidth = 260;
    constexpr int space = 12;
    constexpr int betweenButtons = 6;
    QVBoxLayout *group = this->group(QT_TRANSLATE_NOOP("Settings", "Open with Chrono Text"));
    auto *lists = new QHBoxLayout;
    lists->setSpacing(space);
    fitToLanguageNames(m_list, leastListWidth, mostListWidth);
    m_list->setTicksApart(true);  // a look at a language changes nothing
    m_extensions->setColumnCount(2);
    m_extensions->setRootIsDecorated(false);
    m_extensions->setUniformRowHeights(true);
    m_extensions->setAllColumnsShowFocus(true);
    m_extensions->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_extensions->header()->setSectionsMovable(false);
    m_extensions->header()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_extensions->header()->setStretchLastSection(true);
    m_extensions->installEventFilter(this);
    lists->addWidget(m_list);
    lists->addWidget(m_extensions, 1);
    group->addLayout(lists, 1);
    m_note->setWordWrap(true);
    m_note->setTextFormat(Qt::PlainText);
    group->addWidget(m_note);
    auto *buttons = new QHBoxLayout;
    buttons->setSpacing(betweenButtons);
    for (QPushButton *button : {m_all, m_none, m_unused})
        buttons->addWidget(button);
    buttons->addStretch(1);
    group->addLayout(buttons);
    group->addWidget(m_defaultApps, 0, Qt::AlignLeft);
    letGroupGrow(0);
    m_list->setCurrentRow(0);
    connect(m_list, &QListWidget::currentItemChanged, this, [this] {
        showExtensions();
        showNote();
    });
    connect(m_list, &QListWidget::itemChanged, this, [this](const QListWidgetItem *item) {
        if (m_isShowing || !item->data(Qt::CheckStateRole).isValid())
            return;
        const bool isTicked = item->checkState() == Qt::Checked;
        for (const QString &extension : m_languages[item->data(Qt::UserRole).toString()])
            want(extension, isTicked);
        showAll();
        emit changed();
    });
    connect(m_extensions, &QTreeWidget::itemChanged, this, [this](const QTreeWidgetItem *item) {
        if (m_isShowing)
            return;
        want(item->data(Extension, Qt::UserRole).toString(), item->checkState(Extension) == Qt::Checked);
        showTicks();
        emit changed();
    });
    connect(m_all, &QPushButton::clicked, this, [this] {
        wantAll([this](const QString &extension, const State &) { return !isLeftOut(extension) || isWanted(extension); });
    });
    connect(m_none, &QPushButton::clicked, this, [this] { wantAll([](const QString &, const State &) { return false; }); });
    connect(m_unused, &QPushButton::clicked, this, [this] {
        wantAll([this](const QString &extension, const State &state) { return state.program.isEmpty() || isWanted(extension); });
    });
    connect(m_defaultApps, &QPushButton::clicked, this, std::move(openDefaultApps));
    showTranslated(this, [this] { showTexts(); });
    whenScaled(m_extensions, [this] { giveRoomForPrograms(); });
}

QListWidgetItem *WindowsFileTypesPage::rowOf(const QString &language) const
{
    for (int row = 0; row < m_list->count(); ++row) {
        if (m_list->item(row)->data(Qt::UserRole).toString() == language)
            return m_list->item(row);
    }
    return nullptr;
}

QTreeWidgetItem *WindowsFileTypesPage::rowOfExtension(const QString &extension) const
{
    for (int row = 0; row < m_extensions->topLevelItemCount(); ++row) {
        if (m_extensions->topLevelItem(row)->data(Extension, Qt::UserRole).toString() == extension)
            return m_extensions->topLevelItem(row);
    }
    return nullptr;
}

void WindowsFileTypesPage::readWindows()
{
    m_isInstalled = m_types->isInstalled();
    m_languages.clear();
    m_states.clear();
    for (int row = 0; row < m_list->count(); ++row) {
        const QString language = m_list->item(row)->data(Qt::UserRole).toString();
        QStringList &extensions = m_languages[language];
        for (const QString &each : languages::extensionsOf(language))
            extensions << each.toLower();
        extensions.removeDuplicates();
        for (const QString &each : std::as_const(extensions)) {
            if (!m_states.contains(each))
                m_states.emplace(each, m_types->stateOf(each));
        }
    }
    forgetWhatIsDone();
}

// Changes that Windows has by now, or that only Windows can make.
void WindowsFileTypesPage::forgetWhatIsDone()
{
    std::erase_if(m_changes, [this](const auto &change) {
        const auto state = m_states.find(change.first);
        return state == m_states.end() || state->second.isChosen || state->second.isOurs == change.second;
    });
}

bool WindowsFileTypesPage::isWanted(const QString &extension) const
{
    const auto change = m_changes.find(extension);
    return change != m_changes.end() ? change->second : m_states.at(extension).isOurs;
}

void WindowsFileTypesPage::want(const QString &extension, bool isWanted)
{
    const State &state = m_states.at(extension);
    if (state.isChosen || state.isOurs == isWanted)
        m_changes.erase(extension);
    else
        m_changes[extension] = isWanted;
}

void WindowsFileTypesPage::wantAll(const std::function<bool(const QString &, const State &)> &wanted)
{
    for (const auto &[extension, state] : m_states)
        want(extension, wanted(extension, state));
    showAll();
    emit changed();
}

void WindowsFileTypesPage::showAll()
{
    showTicks();
    showExtensions();
}

void WindowsFileTypesPage::showTicks()
{
    m_isShowing = true;
    for (int row = 0; row < m_list->count(); ++row) {
        QListWidgetItem *item = m_list->item(row);
        // Those that only Windows can change don't count: with them, a click would never fill or empty the tick box.
        int possible = 0;
        int wanted = 0;
        for (const QString &extension : m_languages[item->data(Qt::UserRole).toString()]) {
            if (m_isInstalled && !m_states.at(extension).isChosen) {
                ++possible;
                wanted += isWanted(extension) ? 1 : 0;
            }
        }
        if (possible == 0)
            item->setData(Qt::CheckStateRole, QVariant());  // no tick box: nothing can be ticked
        else
            item->setCheckState(wanted == 0 ? Qt::Unchecked : wanted == possible ? Qt::Checked : Qt::PartiallyChecked);
    }
    m_isShowing = false;
}

void WindowsFileTypesPage::showExtensions()
{
    const QListWidgetItem *language = m_list->currentItem();
    const QStringList extensions = language == nullptr ? QStringList() : m_languages[language->data(Qt::UserRole).toString()];
    m_isShowing = true;
    // The same rows stay, and with them the chosen one and the place in the list.
    QStringList shown;
    for (int row = 0; row < m_extensions->topLevelItemCount(); ++row)
        shown << m_extensions->topLevelItem(row)->data(Extension, Qt::UserRole).toString();
    if (shown != extensions) {
        m_extensions->clear();
        for (const QString &extension : extensions) {
            auto *item = new QTreeWidgetItem(m_extensions, {QLatin1Char('.') + extension});
            item->setData(Extension, Qt::UserRole, extension);
        }
    }
    for (int row = 0; row < extensions.size(); ++row) {
        const State &state = m_states.at(extensions.at(row));
        QTreeWidgetItem *item = m_extensions->topLevelItem(row);
        QString program = state.program.isEmpty() ? tr("no program chosen yet") : state.program;
        if (state.isChosen)
            program = tr("%1 (chosen in Windows)").arg(program);
        item->setText(Program, program);
        item->setToolTip(Program, program);
        item->setCheckState(Extension, isWanted(extensions.at(row)) ? Qt::Checked : Qt::Unchecked);
        item->setDisabled(state.isChosen || !m_isInstalled);
    }
    m_isShowing = false;
}

void WindowsFileTypesPage::showNote()
{
    const QListWidgetItem *language = m_list->currentItem();
    QString note;
    if (!m_isInstalled)
        note = tr("Windows doesn't know Chrono Text, because it isn't installed on this computer.");
    else if (language != nullptr && m_languages[language->data(Qt::UserRole).toString()].isEmpty())
        note = tr("This language has no extensions.");
    m_note->setText(note);
    m_note->setVisible(!note.isEmpty());
    for (QPushButton *button : {m_all, m_none, m_unused})
        button->setEnabled(m_isInstalled);
}

// Wide enough to read why a row is grey, with a program name of common length before it.
void WindowsFileTypesPage::giveRoomForPrograms()
{
    const QFontMetrics metrics(m_extensions->font(), m_extensions);
    const int name = 8 * metrics.averageCharWidth();
    const int beside = 4 * (m_extensions->style()->pixelMetric(QStyle::PM_FocusFrameHMargin, nullptr, m_extensions) + 1);
    const int program = std::max(metrics.horizontalAdvance(tr("no program chosen yet")),
                                 name + metrics.horizontalAdvance(tr("%1 (chosen in Windows)").arg(QString())));
    m_extensions->setMinimumWidth(m_extensions->header()->sectionSizeHint(Extension) + program + beside + 2 * m_extensions->frameWidth());
}

void WindowsFileTypesPage::showTexts()
{
    m_extensions->setHeaderLabels({tr("Extension"), tr("Now opens with")});
    m_all->setText(tr("Select all"));
    m_none->setText(tr("Select none"));
    m_unused->setText(tr("Select unused"));
    m_defaultApps->setText(tr("Default apps in Windows..."));
    showExtensions();
    showNote();
    giveRoomForPrograms();
}

void WindowsFileTypesPage::save()
{
    if (!hasChanges())
        return;
    readWindows();
    QStringList taken;
    QStringList givenBack;
    for (const auto &[extension, isWanted] : m_changes)
        (isWanted ? taken : givenBack) << extension;
    const bool isKept = m_types->change(taken, givenBack);
    m_changes.clear();
    readWindows();
    showAll();
    if (!isKept)
        m_files.askQuestion({.kind = Question::Kind::Error, .title = title(), .text = tr("Not every file type could be changed: Windows doesn't allow it.")});
}

void WindowsFileTypesPage::revert()
{
    m_changes.clear();
    showAll();
}

// Back from the Settings of Windows, it shows what was chosen there. What isn't applied yet stays.
bool WindowsFileTypesPage::event(QEvent *event)
{
    if (event->type() == QEvent::Show || (event->type() == QEvent::WindowActivate && isVisible())) {
        const bool hadChanges = hasChanges();
        readWindows();
        showAll();
        showNote();
        if (hasChanges() != hadChanges)
            emit changed();
    }
    return SettingsPage::event(event);
}

// The space bar ticks the chosen row, whichever of its columns was clicked.
bool WindowsFileTypesPage::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_extensions && event->type() == QEvent::KeyPress && static_cast<QKeyEvent *>(event)->key() == Qt::Key_Space) {
        if (QTreeWidgetItem *item = m_extensions->currentItem(); item != nullptr && !item->isDisabled())
            item->setCheckState(Extension, item->checkState(Extension) == Qt::Checked ? Qt::Unchecked : Qt::Checked);
        return true;
    }
    return SettingsPage::eventFilter(watched, event);
}

} // namespace chrono_text
