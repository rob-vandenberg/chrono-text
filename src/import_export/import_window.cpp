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

#include "documents/text_theme.h"
#include "import_export/part_tick.h"
#include "chrono/look/scaled_sizes.h"
#include "chrono_library.h"
#include "chrono/sections_window/c_window_look.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QFileInfo>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QVBoxLayout>

#include <algorithm>

// --- Version ------------------------------------------------------------
// import_window.cpp 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.2.97: Initial release

namespace chrono_text {

namespace {

constexpr int windowWidth = 460;
constexpr int mostHeight = 360;  // of the list; a longer one gets a scroll bar
constexpr int betweenParts = 8;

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

QString noteOf(const ImportedPart &part)
{
    const QString file = QFileInfo(part.path).fileName();
    if (part.kind != ImportedPart::Kind::Theme || !QFileInfo::exists(text_themes::ownFile(part.theme)))
        return file;
    const QString replaces = QFileInfo::exists(text_themes::shippedFile(part.theme)) ? ImportWindow::tr("Replaces your changes to this theme.")
                                                                                   : ImportWindow::tr("Replaces your own theme with this name.");
    return file + QLatin1Char('\n') + replaces;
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
    : FixedDialog(parent)
    , m_files(std::move(files))
{
    setWindowTitle(tr("Import"));
    auto *content = new QWidget;
    auto *list = new QVBoxLayout(content);
    list->setContentsMargins(0, 0, 0, 0);
    QStringList problems;
    for (const ImportedFile &file : m_files) {
        for (const ImportedPart &part : file.parts)
            m_parts.push_back(&part);
        if (const QString problem = problemOf(file); !problem.isEmpty())
            problems.append(QStringLiteral("%1: %2").arg(QFileInfo(file.path).fileName(), problem));
    }
    if (!m_parts.empty())
        list->addWidget(new QLabel(tr("Choose what you want to import.")));
    for (const ImportedPart *part : m_parts) {
        auto *tick = new PartTick(nameOf(*part), noteOf(*part));
        m_ticks.push_back(tick);
        list->addWidget(tick);
    }
    if (!problems.isEmpty()) {
        m_problems = new QLabel(tr("Can't be imported:") + QLatin1Char('\n') + problems.join(QLatin1Char('\n')));
        m_problems->setTextFormat(Qt::PlainText);
        m_problems->setWordWrap(true);
        if (!m_parts.empty())
            addScaledSpacing(list, betweenParts);
        list->addWidget(m_problems);
    }
    list->addStretch();

    auto *area = new QScrollArea;
    area->setFrameShape(QFrame::NoFrame);
    area->setWidgetResizable(true);
    area->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    area->setWidget(content);
    const int width = CWindowLook::scaledSize(windowWidth);
    const int needed = content->heightForWidth(width - area->verticalScrollBar()->sizeHint().width());
    area->setFixedSize(width, std::min(needed, CWindowLook::scaledSize(mostHeight)));
    auto *column = new QVBoxLayout(this);
    column->addWidget(area);

    auto *buttons = new QDialogButtonBox;
    m_import = buttons->addButton(tr("Import"), QDialogButtonBox::AcceptRole);
    m_import->setIcon(CWindowLook::icon(QStringLiteral("ok")));
    m_import->setDefault(true);
    m_cancel = buttons->addButton(tr("Cancel"), QDialogButtonBox::RejectRole);
    m_cancel->setIcon(CWindowLook::icon(QStringLiteral("cancel")));
    addScaledSpacing(column, betweenParts);
    column->addWidget(buttons);

    tickNewest();
    for (std::size_t part = 0; part < m_ticks.size(); ++part) {
        connect(m_ticks[part]->box(), &QCheckBox::toggled, this, [this, part](bool isTicked) {
            if (isTicked)
                untickOthers(part);
            showImport();
        });
    }
    showImport();
    connect(buttons, &QDialogButtonBox::rejected, this, &ImportWindow::reject);
    connect(buttons, &QDialogButtonBox::accepted, this, [this] {
        std::vector<const ImportedPart *> chosen;
        for (std::size_t part = 0; part < m_parts.size(); ++part) {
            if (m_ticks[part]->box()->isChecked())
                chosen.push_back(m_parts[part]);
        }
        if (!m_importer || m_importer(chosen))
            accept();
    });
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
    m_import->setEnabled(std::any_of(m_ticks.begin(), m_ticks.end(), [](const PartTick *tick) { return tick->box()->isChecked(); }));
}

} // namespace chrono_text
