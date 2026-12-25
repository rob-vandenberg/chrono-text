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

#include "import_export/import_window.h"

#include "chrono/dialog/c_wrapped_label.h"
#include "chrono/look/program_scale.h"
#include "editor_themes/text_theme.h"
#include "import_export/fitting_list.h"
#include "import_export/color_choices.h"
#include "import_export/part_tick.h"
#include "chrono/look/scaled_sizes.h"
#include "chrono_library.h"
#include "chrono/sections_window/c_window_look.h"

#include <QCheckBox>
#include <QFileInfo>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include <algorithm>

// --- Version ------------------------------------------------------------
// import_window.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: VS Code themes can be imported and exported; a theme whose name exists is overwritten or renamed
// v1.2.162: Its buttons have the icons of the library
// v1.2.160: Files with clear names and places
// v1.2.156: On the shared CDialogWindow; only the list of the parts scrolls
// v1.0.133: Uses the Chrono C++ library
// v0.2.97: Initial release

namespace chrono_text {

namespace {

constexpr int windowWidth = 460;
constexpr int mostHeight = 320;  // of the list; a longer one gets a scroll bar
constexpr int leastWidth = 240;
constexpr int betweenParts = 8;
constexpr int mostProblems = 4;  // files named that can't be imported
constexpr int growing = 1000;  // the list takes the room of a higher window first, as far as it needs it

QString nameOf(const ImportedPart &part)
{
    switch (part.kind) {
    case ImportedPart::Kind::Settings:
        return ImportWindow::tr("Settings");
    case ImportedPart::Kind::Shortcuts:
        return ImportWindow::tr("Keyboard shortcuts");
    case ImportedPart::Kind::Theme:
        break;
    }
    return ImportWindow::tr("Theme \"%1\"").arg(text_themes::shownName(part.theme));
}

QString problemOf(const ImportedFile &file)
{
    switch (file.problem) {
    case ImportedFile::Problem::None:
        break;
    case ImportedFile::Problem::Unreadable:
        return ImportWindow::tr("can't be read");
    case ImportedFile::Problem::Nothing:
        return ImportWindow::tr("has nothing that Chrono Text can import, or is damaged");
    case ImportedFile::Problem::OtherProgram:
        return ImportWindow::tr("has the settings of %1").arg(file.program);
    case ImportedFile::Problem::ThemeName:
        return ImportWindow::tr("is a theme, but its name can't be the name of a theme");
    }
    return {};
}

bool isSame(const ImportedPart &a, const ImportedPart &b)
{
    return a.kind == b.kind && a.theme == b.theme;
}

} // namespace

ImportWindow::ImportWindow(std::vector<ImportedFile> files, QWidget *parent)
    : CDialogWindow(parent)
    , m_files(std::move(files))
{
    setWindowTitle(tr("Import"));
    setBlocking(true);
    auto *column = new QVBoxLayout;
    QStringList problems;
    for (const ImportedFile &file : m_files) {
        for (const ImportedPart &part : file.parts)
            m_parts.push_back(&part);
        if (const QString problem = problemOf(file); !problem.isEmpty())
            problems.append(QStringLiteral("%1: %2").arg(QFileInfo(file.path).fileName(), problem));
    }
    if (!m_parts.empty()) {
        column->addWidget(new CWrappedLabel(tr("Choose what you want to import.")));
        auto *content = new QWidget;
        auto *list = new QVBoxLayout(content);
        list->setContentsMargins(0, 0, 0, 0);
        for (const ImportedPart *part : m_parts) {
            auto *tick = new PartTick(nameOf(*part), QFileInfo(part->path).fileName());
            m_ticks.push_back(tick);
            list->addWidget(tick);
        }
        // Only the parts scroll, and only when there are many; what is said above and below them is always whole.
        auto *area = new FittingList(content, leastWidth, mostHeight);
        column->addWidget(area, growing);
        addScaledSpacing(column, betweenParts);
        m_colors = new ColorTicks;
        column->addWidget(m_colors);
    }
    if (!problems.isEmpty()) {
        // A whole folder can be chosen, and the window has to fit on the screen.
        if (const qsizetype more = problems.size() - mostProblems; more > 0)
            problems = problems.mid(0, mostProblems) << tr("and %1 more").arg(more);
        m_problems = new CWrappedLabel(tr("Can't be imported:") + QLatin1Char('\n') + problems.join(QLatin1Char('\n')));
        m_problems->setTextFormat(Qt::PlainText);
        if (!m_parts.empty())
            addScaledSpacing(column, betweenParts);
        column->addWidget(m_problems);
    }
    column->addStretch(1);

    setContents(column, {Button(Ok, tr("Import")), Button(Cancel, tr("Cancel"))});
    setFirstSize(QSize(windowWidth, 0));
    m_import = pushButton(defaultButton());
    m_cancel = pushButton(escapeButton());

    tickNewest();
    for (std::size_t part = 0; part < m_ticks.size(); ++part) {
        connect(m_ticks[part]->box(), &QCheckBox::toggled, this, [this, part](bool isTicked) {
            if (isTicked)
                untickOthers(part);
            showImport();
        });
    }
    if (m_colors != nullptr) {
        for (QCheckBox *box : {m_colors->editorColors(), m_colors->uiColors()})
            connect(box, &QCheckBox::toggled, this, &ImportWindow::showImport);
    }
    showImport();
}

void ImportWindow::accept()
{
    std::vector<const ImportedPart *> chosen;
    for (std::size_t part = 0; part < m_parts.size(); ++part) {
        if (m_ticks[part]->box()->isChecked())
            chosen.push_back(m_parts[part]);
    }
    if (!m_importer || m_importer(chosen))
        CDialogWindow::accept();
}

void ImportWindow::tickNewest()
{
    for (std::size_t part = 0; part < m_parts.size(); ++part) {
        bool isNewest = true;
        for (std::size_t other = 0; other < m_parts.size(); ++other) {
            if (other == part || !isSame(*m_parts[other], *m_parts[part]))
                continue;
            const QDateTime &mine = m_parts[part]->created;
            const QDateTime &theirs = m_parts[other]->created;
            // One that doesn't say when it was made is older than one that does; of two that are as old, the first counts.
            const bool isOlder = theirs.isValid() && (!mine.isValid() || mine < theirs);
            const bool isAsOld = mine.isValid() == theirs.isValid() && (!mine.isValid() || mine == theirs);
            if (isOlder || (isAsOld && other < part))
                isNewest = false;
        }
        m_ticks[part]->box()->setChecked(isNewest);
    }
}

void ImportWindow::untickOthers(std::size_t part)
{
    for (std::size_t other = 0; other < m_parts.size(); ++other) {
        if (other != part && isSame(*m_parts[other], *m_parts[part]))
            m_ticks[other]->box()->setChecked(false);
    }
}

void ImportWindow::showImport()
{
    bool hasSomething = false;
    std::vector<const VsCodeTheme *> themes;
    for (std::size_t part = 0; part < m_parts.size(); ++part) {
        if (!m_ticks[part]->box()->isChecked())
            continue;
        if (m_parts[part]->colors)
            themes.push_back(&*m_parts[part]->colors);
        else
            hasSomething = true;
    }
    if (m_colors != nullptr) {
        m_colors->showFor(themes);
        for (const QCheckBox *box : {m_colors->editorColors(), m_colors->uiColors()})
            hasSomething = hasSomething || (box->isEnabled() && box->isChecked());
    }
    m_import->setEnabled(hasSomething);
}

} // namespace chrono_text
