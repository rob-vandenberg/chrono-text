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

#include "theme_editor/c_theme_editor.h"

#include "c_message_box.h"
#include "documents/text_styler.h"
#include "settings/scaled_sizes.h"
#include "shared/sections_window/c_window_look.h"
#include "theme_editor/theme_page.h"

#include <QCloseEvent>
#include <QComboBox>
#include <QKeyEvent>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include <algorithm>

// --- Version ------------------------------------------------------------
// c_theme_editor.cpp 0.1.60

// --- Version history ----------------------------------------------------
// v0.1.60: Initial release

namespace chrono_text {

namespace {

constexpr QSize firstSize(900, 820);
constexpr QSize smallestSize(760, 480);
constexpr int shownItems = 20;  // before the list needs a scroll bar
constexpr int widestThemeList = 260;

} // namespace

CThemeEditor::CThemeEditor(TextStyler &styler, QSettings &settings, QWidget *parent)
    : CSectionsWindow(&settings, QStringLiteral("theme-editor/place"), firstSize, smallestSize, parent)
    , m_edited(styler, settings, nullptr)
    , m_label(new QLabel)
    , m_themes(new QComboBox)
    , m_restoreDefaults(new QPushButton)
    , m_save(new QPushButton)
    , m_cancel(new QPushButton)
{
    enableSearch(true);
    aboveList()->addWidget(m_label);
    aboveList()->addWidget(m_themes);
    m_label->setBuddy(m_themes);
    m_themes->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    m_themes->setMaxVisibleItems(shownItems);
    setScaledMaximumWidth(m_themes, widestThemeList);
    for (const QString &name : text_themes::names())
        m_themes->addItem(QString(), name);
    // Enter never presses a button here.
    for (QPushButton *button : {m_restoreDefaults, m_save, m_cancel})
        button->setAutoDefault(false);
    pageButtons()->addWidget(m_restoreDefaults);
    rightButtons()->addWidget(m_save);
    rightButtons()->addWidget(m_cancel);
    addLanguages();
    showTexts();
    showIcons();
    showButtons();
    showPage();
    connect(this, &CSectionsWindow::currentSectionChanged, this, &CThemeEditor::showPage);
    connect(&m_edited, &EditedTheme::changed, this, [this] {
        showPage();
        showButtons();
    });
    connect(&styler, &TextStyler::themeInUseChanged, this, &CThemeEditor::showThemes);
    connect(m_themes, &QComboBox::activated, this, &CThemeEditor::openTheme);
    connect(m_restoreDefaults, &QPushButton::clicked, this, &CThemeEditor::restoreDefaults);
    connect(m_save, &QPushButton::clicked, this, &CThemeEditor::save);
    connect(m_cancel, &QPushButton::clicked, this, &QWidget::close);
}

void CThemeEditor::addLanguages()
{
    // A page is built when it is opened for the first time.
    const auto add = [this](const QString &shown, const QString &name) {
        auto *page = new QWidget;
        auto *inside = new QVBoxLayout(page);
        inside->setContentsMargins(0, 0, 0, 0);
        m_languages.append(name);
        addSection(shown, page);
    };
    add(QString(), QString());
    std::vector<std::pair<QString, QString>> all;
    const TextTheme every = text_themes::read(text_themes::shippedFile(text_themes::lightDefault)).value_or(TextTheme());
    for (const LexerTheme &lexer : every.lexers) {
        // The search result comes with Find in Files.
        if (!lexer.styles.empty() && lexer.name != QLatin1String("searchResult"))
            all.emplace_back(lexer.description.isEmpty() ? lexer.name : lexer.description, lexer.name);
    }
    std::sort(all.begin(), all.end(), [](const auto &one, const auto &other) { return one.first.compare(other.first, Qt::CaseInsensitive) < 0; });
    for (const auto &[shown, name] : all)
        add(shown, name);
}

void CThemeEditor::showLanguage(const QString &name)
{
    setCurrentSection(std::max(0, static_cast<int>(m_languages.indexOf(name))));
}

ThemePage *CThemeEditor::currentPage()
{
    const int section = currentSection();
    if (section < 0)
        return nullptr;
    QWidget *place = page(section);
    if (auto *built = place->findChild<ThemePage *>(); built != nullptr)
        return built;
    auto *built = new ThemePage(m_edited, m_languages[section]);
    place->layout()->addWidget(built);
    connect(built, &ThemePage::listOpened, this, [this](bool isOpen) { m_isListOpen = isOpen; });
    return built;
}

void CThemeEditor::showPage()
{
    ThemePage *current = currentPage();
    if (current == nullptr)
        return;
    current->openList(m_isListOpen);
    current->showTheme();
}

void CThemeEditor::openTheme(int index)
{
    const QString name = m_themes->itemData(index).toString();
    if (name == m_edited.name())
        return;
    if (settleChanges())
        m_edited.open(name);
    showThemes();
}

bool CThemeEditor::save()
{
    const QStringList failed = m_edited.save();
    if (failed.isEmpty())
        return true;
    CMessageBox message(CMessageBox::Critical, tr("Theme Editor"),
                        tr("The theme file can't be written. Your changes are still in the window.\n\n%1").arg(failed.join(QLatin1Char('\n'))),
                        CMessageBox::Ok, this);
    message.exec();
    return false;
}

bool CThemeEditor::settleChanges()
{
    if (!hasChanges())
        return true;
    CMessageBox ask(CMessageBox::Question, tr("Unsaved changes"),
                    tr("Save the changes you made to the theme \"%1\"?").arg(text_themes::shownName(m_edited.name())), CMessageBox::NoButton, this);
    QPushButton *discard = ask.addButton(tr("Discard"), CMessageBox::ResetRole);  // aligned left
    QPushButton *keep = ask.addButton(tr("Save"), CMessageBox::AcceptRole);
    QPushButton *cancel = ask.addButton(CMessageBox::Cancel);
    ask.setDefaultButton(cancel);
    ask.setEscapeButton(cancel);
    ask.exec();
    if (ask.clickedButton() == keep)
        return save();
    if (ask.clickedButton() != discard)
        return false;
    m_edited.revert();
    return true;
}

void CThemeEditor::restoreDefaults()
{
    CMessageBox ask(CMessageBox::NoIcon, tr("Restore defaults"),
                    tr("Restore the theme \"%1\"? All your changes to it go: its colors, fonts, own keywords and extensions.")
                        .arg(text_themes::shownName(m_edited.name())),
                    CMessageBox::NoButton, this);
    QPushButton *restore = ask.addButton(tr("Restore Defaults"), CMessageBox::ResetRole);
    QPushButton *cancel = ask.addButton(CMessageBox::Cancel);
    ask.setDefaultButton(cancel);
    ask.setEscapeButton(cancel);
    ask.exec();
    if (ask.clickedButton() == restore)
        m_edited.restore();
}

void CThemeEditor::closeWithoutAsking()
{
    m_asksOnClose = false;
    m_edited.revert();
    close();
}

void CThemeEditor::closeEvent(QCloseEvent *event)
{
    if (m_asksOnClose && !settleChanges()) {
        event->ignore();
        return;
    }
    m_edited.close();
    event->accept();
}

void CThemeEditor::keyPressEvent(QKeyEvent *event)
{
    switch (event->key()) {
    case Qt::Key_Escape:
        close();  // a click on Cancel
        return;
    case Qt::Key_Return:
    case Qt::Key_Enter:
        return;
    default:
        CSectionsWindow::keyPressEvent(event);
    }
}

void CThemeEditor::changeEvent(QEvent *event)
{
    CSectionsWindow::changeEvent(event);
    if (event->type() == QEvent::LanguageChange)
        showTexts();
    else if (event->type() == QEvent::PaletteChange)
        showIcons();
}

void CThemeEditor::showTexts()
{
    setWindowTitle(tr("Chrono Text - Theme Editor"));
    m_label->setText(tr("Theme to edit:"));
    m_restoreDefaults->setText(tr("Restore Defaults"));
    m_save->setText(tr("Save"));
    m_cancel->setText(tr("Cancel"));
    setSectionName(0, tr("All languages"));
    showThemes();
}

void CThemeEditor::showThemes()
{
    const QSignalBlocker quiet(m_themes);
    for (int index = 0; index < m_themes->count(); ++index) {
        const QString name = m_themes->itemData(index).toString();
        const QString shown = text_themes::shownName(name);
        m_themes->setItemText(index, name == m_edited.styler().themeInUse() ? tr("%1 (in use now)").arg(shown) : shown);
    }
    m_themes->setCurrentIndex(m_themes->findData(m_edited.name()));
}

void CThemeEditor::showButtons()
{
    m_save->setEnabled(hasChanges());
    m_restoreDefaults->setEnabled(m_edited.canBeRestored());
}

void CThemeEditor::showIcons()
{
    m_save->setIcon(CWindowLook::icon(QStringLiteral("ok")));
    m_cancel->setIcon(CWindowLook::icon(QStringLiteral("cancel")));
}

} // namespace chrono_text
