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

#include "import_export/export_window.h"
#include "chrono/dialog/c_window_blocker.h"

#include "chrono/dialog/c_dialog_box.h"
#include "chrono/dialog/c_wrapped_label.h"
#include "chrono/dialog/c_dialog_box.h"
#include "files_on_disk/shown_path.h"
#include "import_export/part_tick.h"
#include "view/kept_window_places.h"
#include "chrono/look/scaled_sizes.h"
#include "chrono_library.h"
#include "chrono/sections_window/c_settings_file.h"
#include "chrono/sections_window/c_window_look.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

#include <algorithm>

// --- Version ------------------------------------------------------------
// export_window.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: VS Code themes can be imported and exported
// v1.3.180: This kind of window opens at the size and place where it was left
// v1.2.174: Paths are shown as Windows writes them
// v1.2.162: Its buttons have the icons of the library
// v1.2.156: On the shared CDialogWindow
// v1.0.133: Uses the Chrono C++ library
// v0.2.97: Initial release

namespace chrono_text {

namespace {

constexpr int windowWidth = 460;
constexpr int listHeight = 110;  // of the names of the files at least; more get a scroll bar
constexpr int betweenParts = 8;
constexpr int underTick = 24;    // where the text of a tick box starts
constexpr int mostNames = 15;    // in the question about files that are there already

} // namespace

ExportWindow::ExportWindow(const Texts &texts, std::vector<ExportPart> parts, const QString &folder, QWidget *parent)
    : CDialogWindow(parent)
    , m_parts(std::move(parts))
    , m_chooseFolder([](QWidget *owner, const QString &from) {
        QFileDialog dialog(owner, tr("Folder"), from);
        dialog.setOption(QFileDialog::DontUseNativeDialog);
        dialog.setOption(QFileDialog::ShowDirsOnly);
        dialog.setFileMode(QFileDialog::Directory);
        kept_window_places::keep(&dialog, QStringLiteral("export-folder"));
        return CWindowBlocker::ask(&dialog) == QDialog::Accepted ? dialog.selectedFiles().value(0) : QString();
    })
    , m_folder(new QLineEdit(QDir::toNativeSeparators(folder)))
    , m_browse(new QPushButton(tr("Browse...")))
    , m_files(new QLabel)
{
    setWindowTitle(texts.title);
    setBlocking(true);
    auto *column = new QVBoxLayout;
    column->addWidget(new CWrappedLabel(texts.sentence));
    addScaledSpacing(column, betweenParts);
    for (const ExportPart &part : m_parts) {
        auto *tick = new PartTick(part.name, part.note);
        tick->box()->setChecked(!part.files.empty());
        tick->setEnabled(!part.files.empty());
        connect(tick->box(), &QCheckBox::toggled, this, &ExportWindow::showFiles);
        m_ticks.push_back(tick);
        column->addWidget(tick);
        m_kinds.push_back(nullptr);
        if (part.kinds.empty())
            continue;
        auto *list = new QComboBox;
        list->setSizeAdjustPolicy(QComboBox::AdjustToContents);
        list->setAccessibleName(part.name);
        for (const ExportPart::Kind &kind : part.kinds)
            list->addItem(kind.name);
        list->setEnabled(tick->box()->isChecked());
        connect(tick->box(), &QCheckBox::toggled, list, &QWidget::setEnabled);
        connect(list, &QComboBox::currentIndexChanged, this, &ExportWindow::showFiles);
        auto *indented = new QHBoxLayout;
        addScaledSpacing(indented, underTick);
        indented->addWidget(list, 0, Qt::AlignLeft);
        indented->addStretch(1);
        column->addLayout(indented);
        m_kinds.back() = list;
    }
    addScaledSpacing(column, betweenParts);
    auto *label = new QLabel(tr("Folder:"));
    label->setBuddy(m_folder);
    auto *row = new QHBoxLayout;
    row->addWidget(label);
    row->addWidget(m_folder, 1);
    row->addWidget(m_browse);
    column->addLayout(row);
    addScaledSpacing(column, betweenParts);
    column->addWidget(new QLabel(tr("These files will be written:")));
    m_files->setTextFormat(Qt::PlainText);
    m_files->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    m_files->setMargin(betweenParts / 2);
    auto *list = new QScrollArea;
    list->setWidgetResizable(true);
    list->setWidget(m_files);
    setScaledMinimumHeight(list, listHeight);
    column->addWidget(list, 1);

    setContents(column, {Button(Ok, tr("Export")), Button(Cancel, tr("Cancel"))});
    setFirstSize(QSize(windowWidth, 0));
    m_export = pushButton(defaultButton());
    m_cancel = pushButton(escapeButton());
    m_browse->setAutoDefault(false);

    connect(m_folder, &QLineEdit::textChanged, this, &ExportWindow::showFiles);
    connect(m_browse, &QPushButton::clicked, this, [this] {
        if (const QString chosenFolder = m_chooseFolder(this, ExportWindow::folder()); !chosenFolder.isEmpty())
            m_folder->setText(QDir::toNativeSeparators(chosenFolder));
    });
    showFiles();
}

QString ExportWindow::folder() const
{
    const QString typed = QDir::fromNativeSeparators(m_folder->text().trimmed());
    return typed.isEmpty() ? typed : QDir::cleanPath(typed);
}

std::vector<const ExportedFile *> ExportWindow::chosen() const
{
    std::vector<const ExportedFile *> files;
    for (std::size_t part = 0; part < m_parts.size(); ++part) {
        if (!m_ticks[part]->box()->isChecked())
            continue;
        const QComboBox *kinds = m_kinds[part];
        for (const ExportedFile &file : kinds == nullptr ? m_parts[part].files : m_parts[part].kinds[static_cast<std::size_t>(kinds->currentIndex())].files)
            files.push_back(&file);
    }
    return files;
}

QStringList ExportWindow::fileNames() const
{
    QStringList names;
    for (const ExportedFile *file : chosen())
        names.append(file->name);
    return names;
}

void ExportWindow::showFiles()
{
    const QStringList names = fileNames();
    m_files->setText(names.join(QLatin1Char('\n')));
    m_export->setEnabled(!names.isEmpty() && QDir::isAbsolutePath(folder()) && QFileInfo(folder()).isDir());
}

bool ExportWindow::mayReplace(const std::vector<const ExportedFile *> &files)
{
    QStringList there;
    for (const ExportedFile *file : files) {
        if (QFileInfo::exists(QDir(folder()).filePath(file->name)))
            there.append(file->name);
    }
    if (there.isEmpty())
        return true;
    QStringList shown = there.mid(0, mostNames);
    if (there.size() > mostNames)
        shown.append(tr("and %1 more").arg(there.size() - mostNames));
    const Button replace(tr("Replace"));
    CDialogBox ask(windowTitle(), tr("These files are there already. Replace them?\n\n%1").arg(shown.join(QLatin1Char('\n'))), CDialogBox::Type::Confirmation, {{replace}, {Cancel}}, this);
    ask.setTextFormat(Qt::PlainText);
    ask.setDefaultButton(Cancel);
    return ask.ask() == replace;
}

void ExportWindow::accept()
{
    const std::vector<const ExportedFile *> files = chosen();
    if (!mayReplace(files))
        return;
    QStringList failed;
    for (const ExportedFile *file : files) {
        const QString path = QDir(folder()).filePath(file->name);
        if (const QString reason = CSettingsFile::write(path, file->text); !reason.isEmpty())
            failed.append(QStringLiteral("%1: %2").arg(shownPath(path), reason));
    }
    if (failed.isEmpty()) {
        CDialogWindow::accept();
        return;
    }
    CDialogBox message(windowTitle(), tr("These files can't be written.\n\n%1").arg(failed.mid(0, mostNames).join(QLatin1Char('\n'))), CDialogBox::Type::Critical, Ok, this);
    message.setTextFormat(Qt::PlainText);
    message.ask();
}

} // namespace chrono_text
