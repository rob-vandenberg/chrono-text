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

#include "settings_pages/indentation_page.h"

#include "documents/languages.h"
#include "documents/text_editing.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/scaled_sizes.h"
#include "settings_pages/language_list.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QEvent>
#include <QListWidget>
#include <QSettings>
#include <QSpinBox>
#include <QVBoxLayout>


// --- Version ------------------------------------------------------------
// indentation_page.cpp 1.3.176

// --- Version history ----------------------------------------------------
// v1.3.176: The list is as wide as the names in it
// v1.0.133: Uses the Chrono C++ library
// v0.3.129: The language list fills the height left on the page, at least 150 px wide
// v0.2.98: The list gets narrower before the page is too wide
// v0.2.77: Several selections, automatic indent, and selecting between two characters
// v0.1.66: Import and Export
// v0.1.43: Initial release

namespace chrono_text {

namespace {

constexpr int listWidth = 230;  // at 100%
constexpr int leastListWidth = 150;
constexpr int besideList = 16;
constexpr int betweenRows = 6;

QString translated(const char *text)
{
    return QCoreApplication::translate("Settings", text);
}

} // namespace

IndentationPage::IndentationPage(TextEditing &editing, QSettings &settings)
    : SettingsPage(QT_TRANSLATE_NOOP("Settings", "Indentation"))
    , m_editing(editing)
    , m_settings(settings)
    , m_saved(editing.indentation())
    , m_languages(new QListWidget)
{
    QVBoxLayout *automatic = group(QT_TRANSLATE_NOOP("Settings", "Automatic indent"));
    m_automatic = choice(automatic, {QT_TRANSLATE_NOOP("Settings", "None"), QT_TRANSLATE_NOOP("Settings", "Basic"), QT_TRANSLATE_NOOP("Settings", "Advanced")}, 2);
    QVBoxLayout *tabs = group(QT_TRANSLATE_NOOP("Indentation", "Tabs"), "Indentation");  // not those of the window, which other languages name otherwise
    m_general = addControls(tabs, Place::Normal);

    QVBoxLayout *perLanguage = group(QT_TRANSLATE_NOOP("Settings", "Per language"));
    auto *both = new QHBoxLayout;
    auto *values = new QVBoxLayout;
    perLanguage->addLayout(both);
    both->addWidget(m_languages);
    both->addLayout(values, 1);
    fitToLanguageNames(m_languages, leastListWidth, listWidth);
    // The list reaches down to the bottom of its group, never shorter than the values beside it.
    letGroupGrow(groupCount() - 1);
    whenScaled(this, [both, values] {
        both->setSpacing(scaledSize(besideList));
        values->setSpacing(scaledSize(betweenRows));
    });
    m_usesGeneral = tick(values, QT_TRANSLATE_NOOP("Settings", "Use the general values"));
    m_ofLanguage = addControls(values, Place::Indented);
    values->addStretch(1);
    for (const LanguageInfo &language : languages::all()) {
        auto *item = new QListWidgetItem(m_languages);
        item->setData(Qt::UserRole, language.name);
    }
    m_languages->setCurrentRow(0);

    use(m_saved);
    for (const QButtonGroup *buttons : {m_automatic, m_general.kind, m_ofLanguage.kind}) {
        connect(buttons, &QButtonGroup::idToggled, this, [this](int, bool isOn) {
            if (isOn)
                take();
        });
    }
    for (const Controls &controls : {m_general, m_ofLanguage}) {
        connect(controls.size, &QSpinBox::valueChanged, this, &IndentationPage::take);
        connect(controls.backspace, &QCheckBox::toggled, this, &IndentationPage::take);
    }
    connect(m_usesGeneral, &QCheckBox::toggled, this, [this](bool usesGeneral) {
        // Its own values start as those of the program for this language, or else as the general ones.
        if (!usesGeneral && !m_isShowing) {
            m_isShowing = true;
            Indentation byDefault = defaultIndentation();
            byDefault.general = m_editing.indentation().general;
            show(m_ofLanguage, byDefault.of(chosenLanguage()));
            m_isShowing = false;
        }
        take();
    });
    connect(m_languages, &QListWidget::currentRowChanged, this, &IndentationPage::showLanguage);
}

bool IndentationPage::hasChanges() const
{
    return m_editing.indentation() != m_saved;
}

void IndentationPage::save()
{
    m_saved = m_editing.indentation();
    keepIndentation(m_settings, m_saved);
}

void IndentationPage::revert()
{
    use(m_saved);
}

void IndentationPage::write(QSettings &settings) const
{
    keepIndentation(settings, m_editing.indentation());
}

void IndentationPage::load(const QSettings &settings)
{
    use(keptIndentation(&settings));
}

void IndentationPage::restoreDefaults()
{
    use(defaultIndentation());
}

void IndentationPage::changeEvent(QEvent *event)
{
    SettingsPage::changeEvent(event);
    if (event->type() == QEvent::LanguageChange)
        nameLanguages();
}

IndentationPage::Controls IndentationPage::addControls(QBoxLayout *group, Place place)
{
    Controls controls{};
    controls.kind = shortChoice(group, QT_TRANSLATE_NOOP("Settings", "Indent with:"), {QT_TRANSLATE_NOOP("Settings", "Tab"), QT_TRANSLATE_NOOP("Settings", "Spaces")}, 0, place);
    controls.size = number(group, QT_TRANSLATE_NOOP("Settings", "Size:"), QT_TRANSLATE_NOOP("Settings", "characters"), Indent::smallest,
                           Indent::largest, Indent().size, place);
    controls.backspace = tick(group, QT_TRANSLATE_NOOP("Settings", "Backspace removes a whole indent"), false, place);
    return controls;
}

void IndentationPage::show(const Controls &controls, const Indent &indent)
{
    controls.kind->button(indent.hasSpaces ? 1 : 0)->setChecked(true);
    controls.size->setValue(indent.size);
    controls.backspace->setChecked(indent.backspaceRemovesIt);
}

Indent IndentationPage::shownBy(const Controls &controls)
{
    return {controls.kind->checkedId() == 1, controls.size->value(), controls.backspace->isChecked()};
}

QString IndentationPage::chosenLanguage() const
{
    return m_languages->currentItem()->data(Qt::UserRole).toString();
}

void IndentationPage::use(const Indentation &indentation)
{
    m_editing.setIndentation(indentation);
    m_isShowing = true;
    m_automatic->button(static_cast<int>(indentation.automatic))->setChecked(true);
    show(m_general, indentation.general);
    m_isShowing = false;
    showLanguage();
    nameLanguages();
    emit changed();
}

void IndentationPage::take()
{
    if (m_isShowing)
        return;
    Indentation indentation = m_editing.indentation();
    indentation.automatic = static_cast<AutomaticIndent>(m_automatic->checkedId());
    indentation.general = shownBy(m_general);
    if (m_usesGeneral->isChecked())
        indentation.own.erase(chosenLanguage());
    else
        indentation.own[chosenLanguage()] = shownBy(m_ofLanguage);
    m_editing.setIndentation(indentation);
    showLanguage();
    nameLanguages();
    emit changed();
}

void IndentationPage::showLanguage()
{
    const Indentation &indentation = m_editing.indentation();
    const bool hasOwn = indentation.own.contains(chosenLanguage());
    m_isShowing = true;
    m_usesGeneral->setChecked(!hasOwn);
    show(m_ofLanguage, indentation.of(chosenLanguage()));
    m_isShowing = false;
    setUsable(m_ofLanguage.kind, hasOwn);
    setUsable(m_ofLanguage.size, hasOwn);
    setUsable(m_ofLanguage.backspace, hasOwn);
}

void IndentationPage::nameLanguages()
{
    const Indentation &indentation = m_editing.indentation();
    for (int row = 0; row < m_languages->count(); ++row) {
        QListWidgetItem *item = m_languages->item(row);
        const QString language = item->data(Qt::UserRole).toString();
        QString name = QCoreApplication::translate("Menu", languages::find(language)->menuText);
        const auto own = indentation.own.find(language);
        if (own != indentation.own.end())
            name = translated(own->second.hasSpaces ? QT_TRANSLATE_NOOP("Settings", "%1 (spaces, %2)") : QT_TRANSLATE_NOOP("Settings", "%1 (tab, %2)"))
                       .arg(name).arg(own->second.size);
        item->setText(name);
    }
}

} // namespace chrono_text
