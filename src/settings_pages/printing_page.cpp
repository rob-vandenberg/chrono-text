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

#include "settings_pages/printing_page.h"

#include "printing/print_commands.h"
#include "printing/print_variables.h"
#include "settings/installed_fonts.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QEvent>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QVBoxLayout>

#include <algorithm>

// --- Version ------------------------------------------------------------
// printing_page.cpp 0.2.114

// --- Version history ----------------------------------------------------
// v0.2.114: Fonts that were installed while the program runs
// v0.2.91: Printing works
// v0.1.56: Initial release

namespace chrono_text {

PrintingPage::PrintingPage(PrintCommands &printing, QSettings &settings)
    : SettingsPage(QT_TRANSLATE_NOOP("Settings", "Printing"), {QStringLiteral("Print")})
    , m_printing(printing)
    , m_settings(settings)
    , m_saved(printing.settings())
{
    QVBoxLayout *pages = group(QT_TRANSLATE_NOOP("Settings", "Pages"));
    m_lineNumbers = tick(pages, QT_TRANSLATE_NOOP("Settings", "Print line numbers"));
    m_formFeed = tick(pages, QT_TRANSLATE_NOOP("Settings", "A form feed starts a new page"));
    QVBoxLayout *colors = group(QT_TRANSLATE_NOOP("Settings", "Colors"));
    m_colors = choice(colors, {QT_TRANSLATE_NOOP("Settings", "As on screen"), QT_TRANSLATE_NOOP("Settings", "Inverted"), QT_TRANSLATE_NOOP("Settings", "Black on white"),
                               QT_TRANSLATE_NOOP("Settings", "No background color")}, 3);
    QVBoxLayout *margins = group(QT_TRANSLATE_NOOP("Settings", "Margins"));
    constexpr std::array sides{QT_TRANSLATE_NOOP("Settings", "Left:"), QT_TRANSLATE_NOOP("Settings", "Top:"), QT_TRANSLATE_NOOP("Settings", "Right:"),
                               QT_TRANSLATE_NOOP("Settings", "Bottom:")};
    for (std::size_t side = 0; side < sides.size(); ++side)
        m_margins[side] = number(margins, sides[side], QT_TRANSLATE_NOOP("Settings", "mm"), 0, PrintSettings::mostMargin, 0);
    note(margins, QT_TRANSLATE_NOOP("Settings", "0 is the margin of the printer."));
    m_header = addLine(QT_TRANSLATE_NOOP("Settings", "Header"));
    m_footer = addLine(QT_TRANSLATE_NOOP("Settings", "Footer"));
    QVBoxLayout *variables = group(QT_TRANSLATE_NOOP("Settings", "Variables for the header and the footer"));
    m_variable = list(variables, QT_TRANSLATE_NOOP("Settings", "Variable:"),
                      {QT_TRANSLATE_NOOP("Settings", "Full file name path"), QT_TRANSLATE_NOOP("Settings", "File name"),
                       QT_TRANSLATE_NOOP("Settings", "File directory"), QT_TRANSLATE_NOOP("Settings", "Page"),
                       QT_TRANSLATE_NOOP("Settings", "Short date format"), QT_TRANSLATE_NOOP("Settings", "Long date format"),
                       QT_TRANSLATE_NOOP("Settings", "Time")}, 0);
    m_insert = buttonBehind(m_variable, QT_TRANSLATE_NOOP("Settings", "Insert"));
    m_lastField = m_header.texts[0];

    use(m_saved);
    connect(m_insert, &QPushButton::clicked, this, &PrintingPage::insertVariable);
    connect(m_colors, &QButtonGroup::idToggled, this, [this](int, bool isOn) {
        if (isOn)
            take();
    });
    for (const QCheckBox *box : {m_lineNumbers, m_formFeed, m_header.bold, m_header.italic, m_footer.bold, m_footer.italic})
        connect(box, &QCheckBox::toggled, this, &PrintingPage::take);
    for (const QSpinBox *box : {m_margins[0], m_margins[1], m_margins[2], m_margins[3], m_header.size, m_footer.size})
        connect(box, &QSpinBox::valueChanged, this, &PrintingPage::take);
    for (const LineFields &line : {m_header, m_footer}) {
        connect(line.font, &QComboBox::currentTextChanged, this, &PrintingPage::take);
        for (const QLineEdit *field : line.texts)
            connect(field, &QLineEdit::textChanged, this, &PrintingPage::take);
    }
}

PrintingPage::LineFields PrintingPage::addLine(const char *heading)
{
    constexpr int width = 300;
    QVBoxLayout *line = group(heading);
    LineFields fields{};
    constexpr std::array parts{QT_TRANSLATE_NOOP("Settings", "Left:"), QT_TRANSLATE_NOOP("Settings", "Middle:"), QT_TRANSLATE_NOOP("Settings", "Right:")};
    for (std::size_t part = 0; part < parts.size(); ++part) {
        fields.texts[part] = field(line, parts[part], Place::Normal, width);
        fields.texts[part]->installEventFilter(this);
    }
    fields.font = list(line, QT_TRANSLATE_NOOP("Settings", "Font:"), {}, -1);
    fillFonts(fields.font);
    connect(&InstalledFonts::instance(), &InstalledFonts::changed, fields.font, [list = fields.font] { fillFonts(list); });
    fields.size = number(line, QT_TRANSLATE_NOOP("Settings", "Size:"), QT_TRANSLATE_NOOP("Settings", "points"), PrintSettings::leastSize, PrintSettings::mostSize,
                         PrintSettings::Line().size);
    fields.bold = tick(line, QT_TRANSLATE_NOOP("Settings", "Bold"));
    fields.italic = tick(line, QT_TRANSLATE_NOOP("Settings", "Italic"));
    return fields;
}

void PrintingPage::fillFonts(QComboBox *list)
{
    const QSignalBlocker quiet(list);
    const QString chosen = list->currentText();
    list->clear();
    list->addItems(InstalledFonts::instance().families());
    if (!chosen.isEmpty() && list->findText(chosen) < 0)
        list->addItem(chosen);
    list->setCurrentIndex(list->findText(chosen));
}

bool PrintingPage::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::FocusIn) {
        if (auto *field = qobject_cast<QLineEdit *>(watched); field != nullptr)
            m_lastField = field;
    }
    return SettingsPage::eventFilter(watched, event);
}

void PrintingPage::insertVariable()
{
    m_lastField->insert(printVariableNames[static_cast<std::size_t>(std::max(0, m_variable->currentIndex()))]);
    m_lastField->setFocus();
}

void PrintingPage::showSettings(const PrintSettings &printing)
{
    m_lineNumbers->setChecked(printing.hasLineNumbers);
    m_formFeed->setChecked(printing.formFeedStartsPage);
    m_colors->button(static_cast<int>(printing.colors))->setChecked(true);
    for (std::size_t side = 0; side < m_margins.size(); ++side)
        m_margins[side]->setValue(printing.margins[side]);
    const auto showLine = [](const LineFields &fields, const PrintSettings::Line &line) {
        for (std::size_t part = 0; part < fields.texts.size(); ++part)
            fields.texts[part]->setText(line.texts[part]);
        // A font that isn't on this computer keeps its name.
        if (fields.font->findText(line.font) < 0)
            fields.font->addItem(line.font);
        fields.font->setCurrentText(line.font);
        fields.size->setValue(line.size);
        fields.bold->setChecked(line.isBold);
        fields.italic->setChecked(line.isItalic);
    };
    showLine(m_header, printing.header);
    showLine(m_footer, printing.footer);
}

PrintSettings PrintingPage::read() const
{
    PrintSettings printing;
    printing.hasLineNumbers = m_lineNumbers->isChecked();
    printing.formFeedStartsPage = m_formFeed->isChecked();
    printing.colors = static_cast<PrintSettings::Colors>(m_colors->checkedId());
    for (std::size_t side = 0; side < m_margins.size(); ++side)
        printing.margins[side] = m_margins[side]->value();
    const auto readLine = [](const LineFields &fields) {
        PrintSettings::Line line;
        for (std::size_t part = 0; part < fields.texts.size(); ++part)
            line.texts[part] = fields.texts[part]->text();
        line.font = fields.font->currentText();
        line.size = fields.size->value();
        line.isBold = fields.bold->isChecked();
        line.isItalic = fields.italic->isChecked();
        return line;
    };
    printing.header = readLine(m_header);
    printing.footer = readLine(m_footer);
    return printing;
}

bool PrintingPage::hasChanges() const
{
    return read() != m_saved;
}

void PrintingPage::save()
{
    m_saved = read();
    keepPrintSettings(m_settings, m_saved);
}

void PrintingPage::revert()
{
    use(m_saved);
}

void PrintingPage::restoreDefaults()
{
    use({});
}

void PrintingPage::write(QSettings &settings) const
{
    keepPrintSettings(settings, m_printing.settings());
}

void PrintingPage::load(const QSettings &settings)
{
    use(keptPrintSettings(&settings));
}

void PrintingPage::use(const PrintSettings &printing)
{
    m_isShowing = true;
    showSettings(printing);
    m_isShowing = false;
    take();
}

void PrintingPage::take()
{
    if (m_isShowing)
        return;
    m_printing.setSettings(read());
    emit changed();
}

} // namespace chrono_text
