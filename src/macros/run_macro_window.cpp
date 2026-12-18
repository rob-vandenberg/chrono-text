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

#include "run_macro_window.h"

#include "language_switch.h"
#include "macros.h"
#include "chrono/look/scaled_sizes.h"
#include "chrono_library.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QRadioButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QVBoxLayout>

#include <algorithm>
// --- Version ------------------------------------------------------------
// run_macro_window.cpp 1.0.133

// --- Version history ----------------------------------------------------
// v1.0.133: Uses the Chrono C++ library
// v0.2.109: The name of the last recording stands in one place
// v0.2.107: Initial release

namespace chrono_text {

namespace {

constexpr int listWidth = 280;
constexpr int mostTimes = 9999;

} // namespace

RunMacroWindow::RunMacroWindow(const Macros &macros, QWidget *parent)
    : FixedDialog(parent)
    , m_macros(macros)
    , m_macroLabel(new QLabel)
    , m_macro(new QComboBox)
    , m_byNumber(new QRadioButton)
    , m_times(new QSpinBox)
    , m_timesLabel(new QLabel)
    , m_untilEnd(new QRadioButton)
{
    m_macro->setObjectName(QStringLiteral("macro"));
    m_byNumber->setObjectName(QStringLiteral("byNumber"));
    m_times->setObjectName(QStringLiteral("times"));
    m_untilEnd->setObjectName(QStringLiteral("untilEnd"));
    m_macroLabel->setBuddy(m_macro);
    setScaledFixedWidth(m_macro, listWidth);
    m_times->setRange(1, mostTimes);
    m_byNumber->setChecked(true);

    auto *choice = new QHBoxLayout;
    choice->addWidget(m_macroLabel);
    choice->addWidget(m_macro);
    choice->addStretch(1);
    auto *number = new QHBoxLayout;
    number->addWidget(m_byNumber);
    number->addWidget(m_times);
    number->addWidget(m_timesLabel);
    number->addStretch(1);
    auto *buttons = new QDialogButtonBox;
    m_run = buttons->addButton(QString(), QDialogButtonBox::AcceptRole);
    m_run->setObjectName(QStringLiteral("run"));
    m_run->setDefault(true);
    m_cancel = buttons->addButton(QString(), QDialogButtonBox::RejectRole);
    auto *rows = new QVBoxLayout(this);
    rows->addLayout(choice);
    rows->addLayout(number);
    rows->addWidget(m_untilEnd);
    rows->addWidget(buttons);

    connect(m_times, &QSpinBox::valueChanged, m_byNumber, [this] { m_byNumber->setChecked(true); });
    connect(buttons, &QDialogButtonBox::accepted, this, [this] {
        emit runAsked(m_macro->currentData().toString(), {.times = m_times->value(), .isUntilEnd = m_untilEnd->isChecked()});
    });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(&m_macros, &Macros::changed, this, &RunMacroWindow::showMacros);
    connect(&m_macros, &Macros::recordingChanged, this, &RunMacroWindow::showMacros);
    showTranslated(this, [this] { setTexts(); });
    m_macro->setFocus();
}

void RunMacroWindow::setTexts()
{
    setWindowTitle(tr("Run a Macro Multiple Times"));
    m_macroLabel->setText(tr("&Macro to run:"));
    m_byNumber->setText(tr("Run", "Run 5 times"));
    m_times->setAccessibleName(tr("Number of times"));
    m_timesLabel->setText(tr("times", "Run 5 times"));
    m_untilEnd->setText(tr("Run until the &end of file"));
    m_run->setText(tr("&Run"));
    m_cancel->setText(tr("&Cancel"));
    showMacros();
}

void RunMacroWindow::setRecording(bool isRecording)
{
    m_isRecording = isRecording;
    showMacros();
}

// The chosen one stays chosen as long as it is there.
void RunMacroWindow::showMacros()
{
    const QVariant chosen = m_macro->currentData();
    m_macro->clear();
    if (!m_isRecording && !m_macros.recording().isEmpty())
        m_macro->addItem(Macros::recordingName(), QString());
    for (const Macro &macro : m_macros.all())
        m_macro->addItem(macro.name, macro.id);
    m_macro->setCurrentIndex(chosen.isValid() ? std::max(0, m_macro->findData(chosen)) : 0);
    showUsable();
}

void RunMacroWindow::showUsable()
{
    m_run->setEnabled(!m_isRecording && m_macro->count() > 0);
}

} // namespace chrono_text
