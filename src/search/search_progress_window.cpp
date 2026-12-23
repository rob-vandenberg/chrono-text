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

#include "search/search_progress_window.h"

#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/scaled_sizes.h"

#include <QGridLayout>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// search_progress_window.cpp 1.2.156

// --- Version history ----------------------------------------------------
// v1.2.156: The shared CDialogBox
// v1.0.133: Uses the Chrono C++ library
// v0.2.74: Replace in Files
// v0.2.73: Initial release

namespace chrono_text {

namespace {

constexpr int textWidth = 420;  // at 100%

void showShortened(QLabel *label, const QString &text)
{
    label->setText(label->fontMetrics().elidedText(text, Qt::ElideMiddle, scaledSize(textWidth)));
}

} // namespace

SearchProgressWindow::SearchProgressWindow(const QString &title, const QString &hitsLabel, QWidget *parent)
    : CDialogBox(title, {}, Type::Generic, Cancel, parent)
    , m_folder(new QLabel)
    , m_file(new QLabel)
    , m_hits(new QLabel)
    , m_bar(new QProgressBar)
{
    setBlocking(false);  // it stands beside the text
    setTextVisible(false);
    auto *grid = new QGridLayout;
    int row = 0;
    for (const auto &[name, value] : {std::pair(tr("Folder:"), m_folder), std::pair(tr("File:"), m_file), std::pair(hitsLabel, m_hits)}) {
        value->setTextFormat(Qt::PlainText);
        setScaledFixedWidth(value, textWidth);
        grid->addWidget(new QLabel(name), row, 0);
        grid->addWidget(value, row++, 1);
    }
    QSizePolicy policy = m_bar->sizePolicy();
    policy.setRetainSizeWhenHidden(true);
    m_bar->setSizePolicy(policy);
    m_bar->hide();
    pushButton(Cancel)->setText(tr("Cancel"));
    auto *part = new QWidget;
    auto *rows = new QVBoxLayout(part);
    rows->setContentsMargins(0, 0, 0, 0);
    rows->addLayout(grid);
    rows->addWidget(m_bar);
    part->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Minimum);  // never smaller than its contents ask for
    setPart(part);
    connect(this, &QDialog::finished, this, &SearchProgressWindow::cancelled);  // by Cancel, Esc or the close button
}

void SearchProgressWindow::showProgress(const QString &folder, const QString &file, const QString &hits, int done, int files)
{
    showShortened(m_folder, folder);
    showShortened(m_file, file);
    m_hits->setText(hits);
    m_bar->setVisible(files > 0);
    if (files > 0) {
        m_bar->setRange(0, files);
        m_bar->setValue(done);
    }
}

} // namespace chrono_text
