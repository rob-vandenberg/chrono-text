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

#include "compare/compare_run.h"

#include "chrono/dialog/c_dialog_box.h"
#include "chrono/look/scaled_sizes.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"

#include <QCoreApplication>
#include <QLabel>
#include <QProgressBar>
#include <QThread>
#include <QTimer>
#include <QVBoxLayout>

#include <memory>

// --- Version ------------------------------------------------------------
// compare_run.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Initial release

namespace chrono_text {

namespace {

constexpr int silent = 400;     // milliseconds without a window
constexpr int step = 50;        // and between two looks at how far it is
constexpr int textWidth = 420;  // at 100%

class ProgressWindow : public CDialogBox
{
public:
    ProgressWindow(const std::array<QString, 2> &names, CompareProgress &progress, const QThread &thread, QWidget *window)
        : CDialogBox(QCoreApplication::translate("Compare", "Compare"), {}, Type::Generic, Cancel, window)
    {
        setObjectName(QStringLiteral("compare-progress"));
        setTextVisible(false);
        auto *label = new QLabel;
        label->setTextFormat(Qt::PlainText);
        setScaledFixedWidth(label, textWidth);
        const auto shortened = [label](const QString &name) { return label->fontMetrics().elidedText(name, Qt::ElideMiddle, scaledSize(textWidth) / 3); };
        label->setText(QCoreApplication::translate("Compare", "Comparing \"%1\" vs. \"%2\"...").arg(shortened(names[0]), shortened(names[1])));
        auto *bar = new QProgressBar;
        constexpr int whole = 100;
        bar->setRange(0, whole);
        auto *part = new QWidget;
        auto *rows = new QVBoxLayout(part);
        rows->setContentsMargins(0, 0, 0, 0);
        rows->addWidget(label);
        rows->addWidget(bar);
        part->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Minimum);
        setPart(part);
        auto *timer = new QTimer(this);
        connect(timer, &QTimer::timeout, this, [this, bar, &progress, &thread] {
            bar->setValue(progress.percent);
            if (thread.isFinished())
                accept();
        });
        timer->start(step);
    }
};

} // namespace

std::optional<ComparedLines> runCompare(const std::array<QByteArray, 2> &texts, const CompareTicks &ticks, const std::array<QString, 2> &names, QWidget *window)
{
    CompareProgress progress;
    std::optional<ComparedLines> result;
    const std::unique_ptr<QThread> thread(QThread::create([&] { result = compareTexts({QByteArrayView(texts[0]), QByteArrayView(texts[1])}, ticks, progress); }));
    constexpr uint stack = 8 * 1024 * 1024;  // as much as the program itself has
    thread->setStackSize(stack);
    thread->start();
    if (!thread->wait(silent)) {
        ProgressWindow progressWindow(names, progress, *thread, window);
        progressWindow.exec();
        if (!thread->isFinished())
            progress.isCancelled = true;
    }
    thread->wait();
    return progress.isCancelled ? std::nullopt : std::move(result);
}

} // namespace chrono_text
