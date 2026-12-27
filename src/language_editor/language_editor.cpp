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


#include "language_editor/language_editor.h"

#include "language_switch.h"
#include "chrono/dialog/c_dialog_box.h"
#include "chrono/dialog/c_save_file_dialog.h"
#include "chrono/look/scaled_sizes.h"
#include "chrono_library.h"
#include "editor_themes/theme_folder.h"
#include "language_editor/language_name_dialog.h"
#include "language_editor/language_style_dialog.h"
#include "language_editor/language_tabs.h"
#include "user_languages/language_key.h"
#include "user_languages/user_language_commands.h"
#include "user_languages/user_languages.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>
#include <QSignalBlocker>
#include <QSlider>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// language_editor.cpp 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Initial release

namespace chrono_text {

namespace {

constexpr int listWidth = 200;
constexpr int sliderWidth = 120;
constexpr int least = 20;  // of 255
constexpr int most = 200;
constexpr int first = 150;
constexpr int full = 255;
constexpr int shownItems = 20;

const QString folderKey = QStringLiteral("user-languages/last-used-folder");

// A Wayland desktop gives a program no way to make its window see-through.
bool canBeSeeThrough()
{
    return !QGuiApplication::platformName().startsWith(QLatin1String("wayland"));
}

} // namespace

LanguageEditor::LanguageEditor(UserLanguageCommands &commands, const TextStyler &styler, QSettings &settings, QWidget *parent)
    : QWidget(parent)
    , m_commands(commands)
    , m_styler(styler)
    , m_settings(settings)
    , m_key(user_language_key::scratch)
    , m_listLabel(new QLabel)
    , m_list(new QComboBox)
    , m_create(new QPushButton)
    , m_saveAs(new QPushButton)
    , m_rename(new QPushButton)
    , m_remove(new QPushButton)
    , m_import(new QPushButton)
    , m_export(new QPushButton)
    , m_dock(new QPushButton)
    , m_ignoresCase(new QCheckBox)
    , m_extensionsLabel(new QLabel)
    , m_extensions(new QLineEdit)
    , m_transparency(new QCheckBox)
    , m_opacity(new QSlider(Qt::Horizontal))
    , m_tabs(new LanguageTabs)
{
    auto *rows = new QVBoxLayout(this);
    rows->setContentsMargins(0, 0, 0, 0);
    addHead(rows);
    rows->addWidget(m_tabs, 1);
    showTranslated(this, [this] {
        showTexts();
        showList();
    });
    setDocked(false);
    connect(m_list, &QComboBox::activated, this, [this](int item) { choose(m_list->itemData(item).toString()); });
    connect(m_ignoresCase, &QCheckBox::toggled, this, [this](bool isOn) { change([isOn](UserLanguage &language) { language.ignoresCase = isOn; }); });
    connect(m_extensions, &QLineEdit::textEdited, this, [this](const QString &text) { change([&text](UserLanguage &language) { language.extensions = text; }); });
    connect(m_transparency, &QCheckBox::toggled, this, [this](bool isOn) {
        m_opacity->setEnabled(isOn);
        emit opacityChanged();
    });
    connect(m_opacity, &QSlider::valueChanged, this, &LanguageEditor::opacityChanged);
    connect(m_create, &QPushButton::clicked, this, &LanguageEditor::create);
    connect(m_saveAs, &QPushButton::clicked, this, &LanguageEditor::saveAs);
    connect(m_rename, &QPushButton::clicked, this, &LanguageEditor::rename);
    connect(m_remove, &QPushButton::clicked, this, &LanguageEditor::remove);
    connect(m_import, &QPushButton::clicked, this, &LanguageEditor::importAsked);
    connect(m_export, &QPushButton::clicked, this, &LanguageEditor::exportLanguage);
    connect(m_dock, &QPushButton::clicked, this, &LanguageEditor::dockAsked);
    connect(m_tabs, &LanguageTabs::changed, this, &LanguageEditor::change);
    connect(m_tabs, &LanguageTabs::styleAsked, this, &LanguageEditor::openStyler);
    connect(&UserLanguages::instance(), &UserLanguages::listChanged, this, [this] {
        // An import can replace the language that shows, and another one can have gone.
        if (UserLanguages::instance().find(m_key) == nullptr)
            m_key = user_language_key::scratch;
        showList();
        showLanguage();
    });
    // An import with the same name.
    connect(&UserLanguages::instance(), &UserLanguages::changed, this, [this](const QString &key) {
        if (key == m_key && !m_isChanging)
            showLanguage();
    });
    showLanguage();
}

void LanguageEditor::addHead(QVBoxLayout *rows)
{
    const auto addRow = [rows](const QList<QWidget *> &widgets) {
        auto *row = new QHBoxLayout;
        for (QWidget *each : widgets)
            row->addWidget(each);
        row->addStretch(1);
        rows->addLayout(row);
    };
    m_listLabel->setBuddy(m_list);
    m_list->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_list->setMaxVisibleItems(shownItems);
    setScaledFixedWidth(m_list, listWidth);
    m_extensionsLabel->setBuddy(m_extensions);
    setScaledFixedWidth(m_extensions, listWidth);
    m_opacity->setRange(least, most);
    m_opacity->setValue(first);
    m_opacity->setEnabled(false);
    setScaledFixedWidth(m_opacity, sliderWidth);
    for (QPushButton *button : {m_create, m_saveAs, m_rename, m_remove, m_import, m_export, m_dock})
        button->setAutoDefault(false);  // Enter never presses a button here
    addRow({m_listLabel, m_list, m_extensionsLabel, m_extensions, m_ignoresCase});
    addRow({m_create, m_saveAs, m_rename, m_remove, m_import, m_export, m_dock});
    addRow({m_transparency, m_opacity});
}

void LanguageEditor::showTexts()
{
    m_listLabel->setText(tr("User language:"));
    m_create->setText(tr("Create new..."));
    m_saveAs->setText(tr("Save as..."));
    m_rename->setText(tr("Rename"));
    m_remove->setText(tr("Remove"));
    m_import->setText(tr("Import..."));
    m_export->setText(tr("Export..."));
    m_dock->setText(m_isDocked ? tr("Undock") : tr("Dock"));
    m_ignoresCase->setText(tr("Ignore case"));
    m_extensionsLabel->setText(tr("Ext.:"));
    m_extensions->setAccessibleName(tr("Extensions"));
    m_transparency->setText(tr("Transparency"));
    m_opacity->setAccessibleName(tr("Transparency"));
}

void LanguageEditor::showList()
{
    const QSignalBlocker quiet(m_list);
    m_list->clear();
    m_list->addItem(tr("User Defined Language"), user_language_key::scratch);
    for (const QString &name : UserLanguages::instance().names())
        m_list->addItem(name, user_language_key::of(name));
    m_list->setCurrentIndex(std::max(0, m_list->findData(m_key)));
}

void LanguageEditor::showLanguage()
{
    const UserLanguage *language = UserLanguages::instance().find(m_key);
    if (language == nullptr)
        return;
    const bool hasName = m_key != user_language_key::scratch;
    for (QWidget *each : std::initializer_list<QWidget *>{m_extensionsLabel, m_extensions, m_rename, m_remove})
        each->setVisible(hasName);
    const QSignalBlocker quiet(m_ignoresCase);
    m_ignoresCase->setChecked(language->ignoresCase);
    m_extensions->setText(language->extensions);
    m_tabs->show(*language);
}

void LanguageEditor::choose(const QString &key)
{
    if (key != m_key && UserLanguages::instance().find(key) != nullptr) {
        save();
        m_key = key;
        showLanguage();
    }
    m_list->setCurrentIndex(std::max(0, m_list->findData(m_key)));
}

bool LanguageEditor::save()
{
    if (m_key == user_language_key::scratch || m_commands.save(user_language_key::nameIn(m_key)))
        return true;
    UserLanguageCommands::tellUnwritten(window());
    return false;
}

void LanguageEditor::change(const LanguageChange &change)
{
    UserLanguages &languages = UserLanguages::instance();
    const UserLanguage *known = languages.find(m_key);
    if (known == nullptr)
        return;
    UserLanguage language = *known;
    change(language);
    m_isChanging = true;
    languages.change(m_key, language);
    m_isChanging = false;
}

void LanguageEditor::create()
{
    copy(user_language_key::scratch, tr("Create New Language..."));
}

void LanguageEditor::saveAs()
{
    copy(m_key, m_key == user_language_key::scratch ? tr("Create New Language...") : tr("Save Current Language Name As..."));
}

void LanguageEditor::copy(const QString &key, const QString &title)
{
    const QString name = LanguageNameDialog::ask(title, {}, window());
    if (name.isEmpty())
        return;
    if (!m_commands.copy(key, name)) {
        UserLanguageCommands::tellUnwritten(window());
        return;
    }
    choose(user_language_key::of(name));
    m_commands.tellUnwrittenThemes(window());
}

void LanguageEditor::rename()
{
    const QString before = user_language_key::nameIn(m_key);
    const QString name = LanguageNameDialog::ask(tr("Rename Current Language Name"), before, window());
    if (name.isEmpty())
        return;
    if (!m_commands.rename(before, name)) {
        UserLanguageCommands::tellUnwritten(window());
        return;
    }
    m_key = user_language_key::of(name);
    showList();
    showLanguage();
    m_commands.tellUnwrittenThemes(window());
}

void LanguageEditor::remove()
{
    if (CDialogBox::ask(tr("Remove the current language"), tr("Are you sure?"), CDialogBox::Type::Confirmation, {CDialogBox::Yes, CDialogBox::No}, window(), CDialogBox::No)
        != CDialogBox::Yes)
        return;
    // The one before it is chosen then.
    const QString next = m_list->itemData(std::max(0, m_list->currentIndex() - 1)).toString();
    if (!m_commands.remove(user_language_key::nameIn(m_key))) {
        UserLanguageCommands::tellUnwritten(window());
        return;
    }
    m_key = next;
    showList();
    showLanguage();
    m_commands.tellUnwrittenThemes(window());
}

void LanguageEditor::exportLanguage()
{
    if (m_key == user_language_key::scratch) {
        CDialogBox::ask(tr("Export"), tr("Before exporting, save your language definition by clicking \"Save as...\""), CDialogBox::Type::Information, CDialogBox::Ok, window());
        return;
    }
    const QString name = user_language_key::nameIn(m_key);
    const QString kept = m_settings.value(folderKey).toString();
    const QString folder = kept.isEmpty() || !QFileInfo(kept).isDir() ? QDir::homePath() : kept;
    CSaveFileDialog dialog(window(), tr("Export to..."));
    dialog.setNameFilter(tr("User Defined Language (*.xml)"));
    dialog.setDefaultSuffix(QStringLiteral("xml"));
    dialog.setDirectory(folder);
    dialog.selectFile(UserLanguages::fileNameOf(name));
    if (dialog.exec() != QDialog::Accepted || dialog.selectedFiles().isEmpty())
        return;
    const QString path = dialog.selectedFiles().constFirst();
    m_settings.setValue(folderKey, QFileInfo(path).absolutePath());
    if (!theme_folder::write(path, m_commands.fileOf(name)))
        UserLanguageCommands::tellUnwritten(path, window());
}

void LanguageEditor::openStyler(int part, const QString &name)
{
    LanguageStyleDialog(m_key, part, name, m_commands.themes(), m_styler, m_settings, window()).exec();
}

void LanguageEditor::setDocked(bool isDocked)
{
    m_isDocked = isDocked;
    m_dock->setText(isDocked ? tr("Undock") : tr("Dock"));
    const bool hasTransparency = !isDocked && canBeSeeThrough();
    m_transparency->setVisible(hasTransparency);
    m_opacity->setVisible(hasTransparency);
}

int LanguageEditor::opacity() const
{
    return m_transparency->isChecked() && canBeSeeThrough() ? m_opacity->value() : full;
}

} // namespace chrono_text
