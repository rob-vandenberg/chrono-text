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

#include "printing/print_commands.h"
#include "chrono/dialog/c_window_blocker.h"
#include "chrono/dialog/title_bar_buttons.h"

#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/file_commands.h"
#include "documents/questions.h"
#include "files_on_disk/shown_path.h"
#include "view/kept_window_places.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAbstractButton>
#include <QDialogButtonBox>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLineEdit>
#include <QPageLayout>
#include <QPrintDialog>
#include <QPrintEngine>
#include <QPrinter>
#include <QPrinterInfo>
#include <QProgressDialog>
#include <QPushButton>
#include <QRandomGenerator>
#include <QStyle>

#include <algorithm>
#include <filesystem>
#include <utility>

// --- Version ------------------------------------------------------------
// print_commands.cpp 1.3.180

// --- Version history ----------------------------------------------------
// v1.3.180: This kind of window opens at the size and place where it was left
// v1.2.174: Print to file on Windows; paths as Windows writes them
// v1.2.172: Makes and replaces the file with Qt and the standard library
// v1.2.162: A message says Preferences; an icon on Cancel of the progress
// v1.2.159: The progress has no minimize button under KDE on X11 either
// v1.2.156: Our own modal in place of Qt's
// v1.0.139: Localization is called Regional Formats
// v0.2.91: Initial release

namespace chrono_text {

namespace {

bool askPrinter(QWidget *parent, QPrinter &printer, bool hasSelection)
{
    QPrintDialog dialog(&printer, parent);
    dialog.setOption(QAbstractPrintDialog::PrintSelection, hasSelection);
    dialog.setOption(QAbstractPrintDialog::PrintCurrentPage, false);
    // For a file it gives a name only on X11, elsewhere only a folder.
    if (auto *file = dialog.findChild<QLineEdit *>(QStringLiteral("filename")); file != nullptr && file->text().endsWith(QLatin1Char('/'))) {
        const QFileInfo name(printer.docName());
        QString base = name.completeBaseName().isEmpty() ? name.fileName() : name.completeBaseName();
        file->setText(file->text() + base.replace(QLatin1Char('/'), QLatin1Char('_')) + QStringLiteral(".pdf"));
    }
#ifdef Q_OS_WIN
    // It is a window of Windows, which waits for its answer by itself; meanwhile the program is blocked as by any other.
    CWindowBlocker::begin(&dialog);
    return dialog.exec() == QDialog::Accepted;
#else
    // Beside Print and Cancel it has one button, "Options >>".
    if (const auto *buttons = dialog.findChild<QDialogButtonBox *>(); buttons != nullptr) {
        for (QAbstractButton *each : buttons->buttons()) {
            if (buttons->buttonRole(each) != QDialogButtonBox::AcceptRole && buttons->buttonRole(each) != QDialogButtonBox::RejectRole)
                kept_window_places::keepOpened(each, QStringLiteral("print"));
        }
    }
    kept_window_places::keep(&dialog, QStringLiteral("print"));
    kept_window_places::keepFileWindowOf(&dialog, QStringLiteral("print-to-file"));
    return CWindowBlocker::ask(&dialog) == QDialog::Accepted;
#endif
}

std::unique_ptr<QPrinter> usualPrinter()
{
    const QPrinterInfo info = QPrinterInfo::defaultPrinter();
    return info.isNull() ? nullptr : std::make_unique<QPrinter>(info, QPrinter::HighResolution);
}

// Whether the print system leaves out the pages that weren't asked: then all of them have to go there, or the wrong ones are left out.
bool isServerChoosingPages(const QPrinter &printer)
{
    constexpr int systemOptions = 0xfe00;  // the options for the print system, names and values by turns
    const QStringList options = printer.printEngine()->property(static_cast<QPrintEngine::PrintEnginePropertyKey>(systemOptions)).toStringList();
    return options.contains(QLatin1String("page-ranges"));
}

// Makes an empty file with a name of its own in the folder of `path`; empty when that isn't possible. It has the rights of the file that is
// there, or else those of every new file of this user.
QString newFileBeside(const QString &path)
{
    const QFileInfo old(path);
    constexpr int tries = 100;
    for (int number = 0; number < tries; ++number) {
        const QString name = old.dir().filePath(QStringLiteral(".chrono-text-%1.pdf").arg(QRandomGenerator::global()->generate()));
        if (QFile file(name); file.open(QIODevice::WriteOnly | QIODevice::NewOnly)) {
            file.close();
            if (old.exists())
                QFile::setPermissions(name, old.permissions());
            return name;
        }
        if (!QFileInfo::exists(name))
            break;
    }
    return {};
}

// Whether a PDF file was written to its end: a full disk isn't told otherwise.
bool isComplete(const QString &path)
{
    QFile file(path);
    constexpr qint64 tail = 64;
    return file.open(QIODevice::ReadOnly) && file.size() > 0 && file.seek(std::max<qint64>(0, file.size() - tail)) && file.readAll().contains("%%EOF");
}

// Gives a file the name of another, which it replaces.
bool takesPlace(const QString &file, const QString &name)
{
    std::error_code problem;
    std::filesystem::rename(QFileInfo(file).filesystemFilePath(), QFileInfo(name).filesystemFilePath(), problem);
    return !problem;
}

} // namespace

PrintCommands::PrintCommands(const Parts &parts, const PrintSettings &settings)
    : QObject(parts.window)
    , m_parts(parts)
    , m_settings(settings)
    , m_printers{.ask = askPrinter, .usual = usualPrinter}
{
}

bool PrintCommands::run(Command command)
{
    if (command != Command::Print && command != Command::PrintNow)
        return false;
    if (m_parts.tabs->current() != nullptr && !m_isPrinting)
        command == Command::Print ? printAsked() : printNow();
    return true;
}

void PrintCommands::tell(const QString &text, bool isError) const
{
    Question question;
    question.kind = isError ? Question::Kind::Error : Question::Kind::Information;
    question.title = tr("Print");
    question.text = text;
    m_parts.files->askQuestion(question);
}

bool PrintCommands::hasText() const
{
    if (m_parts.tabs->current()->textArea()->send(SCI_GETLENGTH) > 0)
        return true;
    tell(tr("\"%1\" is empty: there is nothing to print.").arg(m_parts.tabs->current()->displayName()), false);
    return false;
}

std::vector<TextPrinter::Range> PrintCommands::selection() const
{
    ScintillaEditBase *area = m_parts.tabs->current()->textArea();
    std::vector<TextPrinter::Range> ranges;
    for (Scintilla::uptr_t index = 0; index < static_cast<Scintilla::uptr_t>(area->send(SCI_GETSELECTIONS)); ++index) {
        const TextPrinter::Range range{area->send(SCI_GETSELECTIONNSTART, index), area->send(SCI_GETSELECTIONNEND, index)};
        if (range.first < range.second)
            ranges.push_back(range);
    }
    std::sort(ranges.begin(), ranges.end());
    return ranges;
}

void PrintCommands::printAsked()
{
    if (!hasText())
        return;
    QPrinter printer(QPrinter::HighResolution);
    printer.setDocName(m_parts.tabs->current()->displayName());
    std::vector<TextPrinter::Range> selected = selection();
    if (!m_printers.ask(m_parts.window, printer, !selected.empty()) || m_parts.tabs->current() == nullptr)
        return;
    if (printer.printRange() != QPrinter::Selection || selected.empty())
        selected = {{0, m_parts.tabs->current()->textArea()->send(SCI_GETLENGTH)}};
    print(printer, std::move(selected));
}

void PrintCommands::printNow()
{
    if (!hasText())
        return;
    const std::unique_ptr<QPrinter> printer = m_printers.usual();
    if (printer == nullptr) {
        tell(tr("This computer has no default printer."), false);
        return;
    }
    std::vector<TextPrinter::Range> selected = selection();
    if (selected.empty())
        selected = {{0, m_parts.tabs->current()->textArea()->send(SCI_GETLENGTH)}};
    print(*printer, std::move(selected));
}

void PrintCommands::print(QPrinter &printer, std::vector<TextPrinter::Range> ranges)
{
    const Document *document = m_parts.tabs->current();
    const QString name = document->displayName();
    printer.setDocName(name);
    printer.setCreator(QStringLiteral("Chrono Text"));
    // Those of the settings go before those of the printer and its window; never less than the printer can.
    QPageLayout layout = printer.pageLayout();
    layout.setUnits(QPageLayout::Millimeter);
    const QMarginsF usual = layout.margins();
    const QMarginsF least = layout.minimumMargins();
    const auto marginOf = [this](std::size_t side, qreal printers, qreal smallest) {
        return std::max(m_settings.margins[side] > 0 ? static_cast<qreal>(m_settings.margins[side]) : printers, smallest);
    };
    const QMarginsF margins(marginOf(0, usual.left(), least.left()), marginOf(1, usual.top(), least.top()), marginOf(2, usual.right(), least.right()),
                            marginOf(3, usual.bottom(), least.bottom()));
    const QSizeF paper = layout.fullRect().size();
    constexpr qreal leastText = 20;  // millimetres
    if (paper.width() - margins.left() - margins.right() < leastText || paper.height() - margins.top() - margins.bottom() < leastText) {
        tell(tr("The margins leave no room for the text. You can change them in Preferences › Printing."), true);
        return;
    }
    printer.setPageMargins(margins, QPageLayout::Millimeter);

    // A file is written beside the one that was asked, and takes its place when it is complete.
    // For "Print to file" Windows asks the name itself, when the printing begins, and gives this one.
    const QString wanted = printer.outputFileName() == QLatin1String("FILE:") ? QString() : printer.outputFileName();
    QString written;
    if (!wanted.isEmpty()) {
        written = newFileBeside(wanted);
        if (written.isEmpty()) {
            tell(tr("\"%1\" can't be written.").arg(shownPath(wanted)), true);
            return;
        }
        printer.setOutputFileName(written);
    }

    QProgressDialog progress(tr("Printing \"%1\"...").arg(name), QString(), 0, TextPrinter::all, m_parts.window);
    progress.setWindowTitle(tr("Print"));
    // Qt gives the button of this dialog no icon.
    auto *cancel = new QPushButton(tr("Cancel"));
    if (cancel->style()->styleHint(QStyle::SH_DialogButtonBox_ButtonsHaveIcons, nullptr, cancel) != 0)
        cancel->setIcon(cancel->style()->standardIcon(QStyle::SP_DialogCancelButton, nullptr, cancel));
    progress.setCancelButton(cancel);
    chrono::leaveOutMinimizeButton(&progress);
    constexpr int delay = 500;  // milliseconds
    progress.setMinimumDuration(delay);
    progress.setAutoClose(false);
    progress.setAutoReset(false);
    const QPageRanges pages = printer.printRange() == QPrinter::PageRange && !isServerChoosingPages(printer) ? printer.pageRanges() : QPageRanges();
    TextPrinter text({.area = document->textArea(),
                      .ranges = std::move(ranges),
                      .settings = m_settings,
                      .variables = {.path = document->isNew() ? name : document->path(), .moment = QDateTime::currentDateTime(), .regionalFormats = m_regionalFormats},
                      .pages = pages},
                     [&progress, isShown = false](int done) mutable {
                         progress.setValue(done);
                         // It shows itself after a while, and blocks from then on. Only a window that is modal for Qt handles its own clicks.
                         if (progress.isVisible()) {
                             if (!std::exchange(isShown, true))
                                 CWindowBlocker::show(&progress);  // with the keyboard, so that Esc stops it
                             QCoreApplication::processEvents();
                         }
                         return !progress.wasCanceled();
                     });
    m_isPrinting = true;
    TextPrinter::Result result = text.print(printer);
    m_isPrinting = false;
    progress.close();
    if (!written.isEmpty()) {
        const bool isPdf = printer.outputFormat() == QPrinter::PdfFormat;
        if (result == TextPrinter::Result::Printed && ((isPdf && !isComplete(written)) || !takesPlace(written, wanted)))
            result = TextPrinter::Result::Failed;
        if (result != TextPrinter::Result::Printed)
            QFile::remove(written);
    }
    if (result == TextPrinter::Result::Failed)
        tell(wanted.isEmpty() ? tr("\"%1\" can't be printed.").arg(name) : tr("\"%1\" can't be written. Perhaps the disk is full.").arg(shownPath(wanted)), true);
    else if (result == TextPrinter::Result::NoSuchPage)
        tell(tr("The text has no such page: it has %1.").arg(text.pageCount()), false);
}

} // namespace chrono_text
