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

#include "import_export/color_choices.h"

#include "chrono/look/theme.h"
#include "documents/file_window_choices.h"
#include "editor_themes/theme_json.h"
#include "editor_themes/vs_code_editor_colors.h"
#include "editor_themes/vs_code_ui_colors.h"
#include "settings_pages/custom_colors_part.h"
#include "settings_pages/theme_choice_page.h"
#include "settings_pages/themes_part.h"

#include <QCheckBox>
#include <QCoreApplication>
#include <QFile>
#include <QFileDialog>
#include <QDir>
#include <QFileInfo>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>

// --- Version ------------------------------------------------------------
// color_choices.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: Initial release

namespace chrono_text {

namespace {

constexpr qint64 largestFile = 10 * 1024 * 1024;  // as every theme

} // namespace

ColorTicks::ColorTicks(QWidget *parent)
    : QWidget(parent)
    , m_editorColors(new QCheckBox(QCoreApplication::translate("Import", "Editor colors")))
    , m_uiColors(new QCheckBox(QCoreApplication::translate("Import", "UI colors")))
{
    auto *column = new QVBoxLayout(this);
    column->setContentsMargins(0, 0, 0, 0);
    for (QCheckBox *box : {m_editorColors, m_uiColors}) {
        box->setChecked(true);
        column->addWidget(box);
    }
    showFor({});
}

ColorChoices ColorTicks::choices() const
{
    return {m_editorColors->isChecked(), m_uiColors->isChecked()};
}

void ColorTicks::showFor(const std::vector<const VsCodeTheme *> &chosen)
{
    m_editorColors->setEnabled(std::any_of(chosen.begin(), chosen.end(), [](const VsCodeTheme *each) { return vs_code_editor_colors::areIn(*each); }));
    m_uiColors->setEnabled(std::any_of(chosen.begin(), chosen.end(), [](const VsCodeTheme *each) { return vs_code_ui_colors::areIn(*each); }));
}

void addColorChoices(QFileDialog &dialog, ColorChoices &choices)
{
    choices = {};
    auto *editorColors = new QCheckBox(QCoreApplication::translate("Import", "Editor colors"), &dialog);
    auto *uiColors = new QCheckBox(QCoreApplication::translate("Import", "UI colors"), &dialog);
    editorColors->setObjectName(QStringLiteral("editorColors"));
    uiColors->setObjectName(QStringLiteral("uiColors"));
    for (const auto &[box, choice] : {std::pair(editorColors, &ColorChoices::editorColors), std::pair(uiColors, &ColorChoices::uiColors)}) {
        box->setChecked(true);
        addChoice(dialog, box);
        QObject::connect(box, &QCheckBox::toggled, &dialog, [&choices, choice](bool isOn) { choices.*choice = isOn; });
    }
    const auto show = [&dialog, editorColors, uiColors] {
        bool hasEditorColors = false;
        bool hasUiColors = false;
        for (const QString &path : dialog.selectedFiles()) {
            if (const std::optional<VsCodeTheme> theme = vsCodeThemeIn(path)) {
                hasEditorColors = hasEditorColors || vs_code_editor_colors::areIn(*theme);
                hasUiColors = hasUiColors || vs_code_ui_colors::areIn(*theme);
            }
        }
        editorColors->setEnabled(hasEditorColors);
        uiColors->setEnabled(hasUiColors);
    };
    show();
    // Qt tells it before the window itself knows which files are chosen.
    QObject::connect(&dialog, &QFileDialog::currentChanged, &dialog, [&dialog, show] { QTimer::singleShot(0, &dialog, show); });
}

std::optional<VsCodeTheme> vsCodeThemeIn(const QString &path)
{
    QFile file(path);
    if (!QFileInfo(path).isFile() || !file.open(QIODevice::ReadOnly) || file.size() > largestFile)
        return std::nullopt;
    // The files that it includes, when they lie beside it.
    return vs_code_theme::read(file.readAll(), [folder = QFileInfo(path).absoluteDir()](const QString &included) {
        const QString name = QFileInfo(included).fileName();
        QFile other(folder.filePath(name));
        if (QDir::cleanPath(included) != name || !QFileInfo(other).isFile() || other.size() > largestFile || !other.open(QIODevice::ReadOnly))
            return QByteArray();
        return other.readAll();
    });
}

void ImportedColors::add(const VsCodeTheme &theme, const QString &file, ColorChoices choices)
{
    if (choices.editorColors && vs_code_editor_colors::areIn(theme))
        editorThemes.emplace_back(file, vs_code_editor_colors::from(theme));
    if (choices.uiColors && vs_code_ui_colors::areIn(theme))
        uiColors = vs_code_ui_colors::from(theme);
}

void ImportedColors::addTo(QVariantMap &settings) const
{
    for (const auto &[file, theme] : editorThemes) {
        settings.insert(ThemesPart::settingsKey(file), ThemesPart::settingsText(theme_json::write(theme)));
        settings.insert(themeKeyOf(theme.isDark ? TextMode::Dark : TextMode::Light), file);
    }
    if (uiColors) {
        settings.insert(CustomColorsPart::key, CustomColorsPart::isNew);
        settings.insert(QStringLiteral("appearance/theme"), chrono::themeName(chrono::Theme::Custom));
    }
}

} // namespace chrono_text
