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

#include "edit_macros_window.h"

#include "chrono/message_box/c_message_box.h"
#include "keyboard_commands.h"
#include "macro_page.h"
#include "search/finder.h"
#include "chrono/sections_window/c_settings_buttons.h"
#include "chrono/sections_window/pages/c_key_question.h"
#include "chrono/sections_window/pages/c_keyboard_shortcuts_section.h"

#include <QBoxLayout>
#include <QCloseEvent>
#include <QHash>
#include <QKeyEvent>
#include <QPushButton>
#include <QTimer>

#include <algorithm>

// --- Version ------------------------------------------------------------
// edit_macros_window.cpp 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.2.110: The keys stand in the list; a sentence above the buttons
// v0.2.109: A window with sections; tells a wrong regular expression; the last recording stands first
// v0.2.108: Initial release

namespace chrono_text {

namespace {

constexpr QSize firstSize(860, 540);
constexpr QSize smallestSize(700, 420);
constexpr int listShare = 46;  // percent of the room for the list and the page
const QString playback = QStringLiteral("Macro/Playback");  // its key is that of the last recording

} // namespace

EditMacrosWindow::EditMacrosWindow(KeyboardCommands &commands, QSettings *settings, QWidget *parent)
    : CSectionsWindow(settings, QStringLiteral("edit-macros/place"), firstSize, smallestSize, parent)
    , m_commands(commands)
    , m_edited(commands)
    , m_names(commands)
    , m_buttons(new CSettingsButtons)
{
    enableSearch([this](int section, const QString &words) { return hasWords(section, words); });
    setRowEnds([this](int section) { return endOf(section); }, listShare);
    rightButtons()->addWidget(m_buttons);
    showTexts();
    showMacros();
    // A recording that a saved macro has too isn't what the user comes for.
    if (m_edited.all().size() > 1 && EditedMacros::isRecording(m_edited.all().constFirst()) && commands.macros()->isRecordingSaved())
        setCurrentSection(1);
    connect(this, &CSectionsWindow::currentSectionChanged, this, &EditMacrosWindow::check);
    connect(okButton(), &QPushButton::clicked, this, [this] {
        if (hasChanges())
            apply();
        close();
    });
    connect(applyButton(), &QPushButton::clicked, this, &EditMacrosWindow::apply);
    connect(cancelButton(), &QPushButton::clicked, this, &QWidget::close);
    connect(commands.macros(), &Macros::changed, this, &EditMacrosWindow::queueTakeOver);
    connect(commands.macros(), &Macros::recordingChanged, this, &EditMacrosWindow::queueTakeOver);
    connect(&commands, &KeyboardCommands::keysChanged, this, &EditMacrosWindow::queueTakeOver);
}

QPushButton *EditMacrosWindow::okButton() const
{
    return m_buttons->okButton();
}

QPushButton *EditMacrosWindow::applyButton() const
{
    return m_buttons->applyButton();
}

QPushButton *EditMacrosWindow::cancelButton() const
{
    return m_buttons->cancelButton();
}

MacroPage *EditMacrosWindow::currentPage() const
{
    const int section = currentSection();
    return section < 0 ? nullptr : qobject_cast<MacroPage *>(page(section));
}

void EditMacrosWindow::showTexts()
{
    setWindowTitle(tr("Chrono Text - Edit Macros"));
}

void EditMacrosWindow::showMacros()
{
    const MacroPage *open = currentPage();
    const QString chosen = open == nullptr ? QString() : open->id();
    setUpdatesEnabled(false);
    while (sectionCount() > 0)
        removeSection(sectionCount() - 1);
    QHash<QString, int> submenus;
    for (const Macro &macro : m_edited.all()) {
        int submenu = -1;
        if (!macro.submenu.isEmpty()) {
            if (!submenus.contains(macro.submenu))
                submenus.insert(macro.submenu, addSection(macro.submenu, new QWidget));
            submenu = submenus.value(macro.submenu);
        }
        addMacro(macro, submenu);
    }
    setCurrentSection(0);
    for (int section = 0; section < sectionCount(); ++section) {
        if (const auto *each = qobject_cast<MacroPage *>(page(section)); each != nullptr && each->id() == chosen)
            setCurrentSection(section);
    }
    setUpdatesEnabled(true);
    queueSearch();
    check();
}

void EditMacrosWindow::addMacro(const Macro &macro, int submenu)
{
    auto *made = new MacroPage(m_edited, m_commands, macro.id);
    addSection(macro.name, made, submenu);
    connect(made, &MacroPage::renamed, this, [this, made](const QString &name) {
        for (int section = 0; section < sectionCount(); ++section) {
            if (page(section) == made)
                setSectionName(section, name);
        }
        check();
    });
    connect(made, &MacroPage::stepsChanged, this, &EditMacrosWindow::check);
    connect(made, &MacroPage::deleteAsked, this, &EditMacrosWindow::removeMacro);
}

QString EditMacrosWindow::keyOf(const QString &id) const
{
    const QList<QKeySequence> keys = m_edited.keys(id.isEmpty() ? playback : KeyboardCommands::macroCommand(id));
    return keys.isEmpty() ? QString() : CKeyQuestion::text(keys.constFirst());
}

CRowEnd EditMacrosWindow::endOf(int section)
{
    const auto *shown = qobject_cast<MacroPage *>(page(section));
    if (shown == nullptr)
        return {};
    const QString id = shown->id();
    const bool isRecording = id.isEmpty();
    const QString key = keyOf(id);
    CRowEnd end;
    end.text = key.isEmpty() ? tr("no key") : key;
    end.isGray = isRecording || key.isEmpty();
    if (!isRecording)
        end.buttons = {{QStringLiteral("\u00d7"), !key.isEmpty(), [this, id] { removeKey(id); }}, {QStringLiteral("+"), true, [this, id] { askKey(id); }}};
    return end;
}

void EditMacrosWindow::askKey(const QString &id)
{
    const Macro *macro = m_edited.find(id);
    if (macro == nullptr)
        return;
    CShortcutProgram::Keys changes;
    CKeyboardShortcutsSection::askKey(m_edited, {KeyboardCommands::macroCommand(id), {}, macro->name}, changes, this);
    m_edited.setKeys(changes);
    refreshRowEnds();
    check();
}

void EditMacrosWindow::removeKey(const QString &id)
{
    m_edited.setKeys({{KeyboardCommands::macroCommand(id), {}}});
    refreshRowEnds();
    check();
}

void EditMacrosWindow::queueTakeOver()
{
    if (m_isTakeOverQueued)
        return;
    m_isTakeOverQueued = true;
    QTimer::singleShot(0, this, &EditMacrosWindow::takeOver);
}

void EditMacrosWindow::takeOver()
{
    m_isTakeOverQueued = false;
    if (m_edited.takeOver()) {
        showMacros();
        return;
    }
    refreshRowEnds();
    check();
}

void EditMacrosWindow::removeMacro()
{
    const MacroPage *open = currentPage();
    if (open == nullptr)
        return;
    const Macro *macro = m_edited.find(open->id());
    const QString submenu = macro == nullptr ? QString() : macro->submenu;
    int section = currentSection();
    const bool hadKeyboard = open->deleteButton()->hasFocus();
    m_edited.remove(open->id());
    // The last one of a submenu takes its heading along.
    const QList<Macro> &left = m_edited.all();
    if (!submenu.isEmpty() && std::none_of(left.cbegin(), left.cend(), [&submenu](const Macro &each) { return each.submenu == submenu; })) {
        while (section > 0 && qobject_cast<MacroPage *>(page(section)) != nullptr)
            --section;
    }
    removeSection(section);
    if (const MacroPage *next = currentPage(); hadKeyboard && next != nullptr)
        next->deleteButton()->setFocus();
    check();
}

void EditMacrosWindow::apply()
{
    m_edited.keep();
    check();
}

void EditMacrosWindow::check()
{
    const QString wrong = problem();
    setMessage(wrong, wrong.isEmpty() ? QString() : m_edited.expressionError());
    okButton()->setEnabled(wrong.isEmpty());
    applyButton()->setEnabled(wrong.isEmpty() && hasChanges());
}

QString EditMacrosWindow::problem() const
{
    QStringList names;
    for (const Macro &macro : m_edited.all()) {
        if (macro.name.isEmpty())
            return tr("A macro has no name.");
        if (!EditedMacros::isRecording(macro) && macro.name == Macros::recordingName())
            continue;
        if (names.contains(macro.name))
            return tr("There are two macros with the name \u201c%1\u201d.").arg(macro.name);
        names.append(macro.name);
    }
    if (m_edited.hasRecordingName())
        return tr("The name \u201c%1\u201d is kept for the last recording.").arg(Macros::recordingName());
    return m_edited.expressionError().isEmpty() ? QString() : Finder::wrongExpressionMessage();
}

bool EditMacrosWindow::hasWords(int section, const QString &words) const
{
    const auto *shown = qobject_cast<MacroPage *>(page(section));
    if (shown == nullptr)
        return false;
    // The macro that is being changed stays open, also when it loses the words.
    if (section == currentSection() && focusWidget() != nullptr && shown->isAncestorOf(focusWidget()))
        return true;
    if (keyOf(shown->id()).contains(words, Qt::CaseInsensitive))
        return true;
    const Macro *macro = m_edited.find(shown->id());
    return macro != nullptr && std::any_of(macro->steps.cbegin(), macro->steps.cend(), [this, &words](const MacroStep &step) {
        return m_names.of(step).contains(words, Qt::CaseInsensitive);
    });
}

bool EditMacrosWindow::settleChanges()
{
    if (!hasChanges())
        return true;
    CMessageBox ask(CMessageBox::Question, tr("Unsaved changes"), tr("Save the changes you made in Edit Macros?"), CMessageBox::NoButton, this);
    QPushButton *discard = ask.addButton(tr("Discard"), CMessageBox::ResetRole);  // aligned left
    QPushButton *save = ask.addButton(tr("Save"), CMessageBox::AcceptRole);
    QPushButton *cancel = ask.addButton(CMessageBox::Cancel);
    save->setEnabled(problem().isEmpty());
    ask.setDefaultButton(cancel);
    ask.setEscapeButton(cancel);
    ask.exec();
    if (ask.clickedButton() == save) {
        apply();
        return true;
    }
    if (ask.clickedButton() != discard)
        return false;
    m_edited.revert();
    showMacros();
    return true;
}

void EditMacrosWindow::closeWithoutAsking()
{
    m_asksOnClose = false;
    close();
}

void EditMacrosWindow::closeEvent(QCloseEvent *event)
{
    event->setAccepted(!m_asksOnClose || settleChanges());  // else the window stays open with every change as it was
}

void EditMacrosWindow::keyPressEvent(QKeyEvent *event)
{
    switch (event->key()) {
    case Qt::Key_Escape:
        close();  // a click on Cancel
        return;
    case Qt::Key_Return:
    case Qt::Key_Enter:
        return;  // Enter never presses OK
    default:
        CSectionsWindow::keyPressEvent(event);
    }
}

void EditMacrosWindow::changeEvent(QEvent *event)
{
    CSectionsWindow::changeEvent(event);
    if (event->type() != QEvent::LanguageChange)
        return;
    showTexts();
    // After the menus have taken the new language: the names of the steps come from them.
    QTimer::singleShot(0, this, [this] {
        m_edited.nameRecording();
        showMacros();
    });
}

} // namespace chrono_text
