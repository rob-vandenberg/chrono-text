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

#include "search_results/result_look.h"
#include "files_on_disk/shown_path.h"
#include "theme_editor/theme_page.h"

#include "documents/line_spacing.h"
#include "editor_themes/own_parts.h"
#include "editor_themes/part_colors.h"
#include "editor_themes/standard_colors.h"
#include "documents/text_styler.h"
#include "editor_themes/theme_parts.h"
#include "printing/print_settings.h"
#include "search_results/result_look.h"
#include "settings/installed_fonts.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/scaled_sizes.h"
#include "settings_pages/font_family_list.h"
#include "settings_pages/color_choice.h"
#include "theme_editor/style_names.h"
#include "theme_editor/theme_sample.h"

#include <Scintilla.h>

#include <QCheckBox>
#include <QComboBox>
#include <QEvent>
#include <QLabel>
#include <QLayout>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QVBoxLayout>

#include <algorithm>
#include <tuple>

// --- Version ------------------------------------------------------------
// theme_page.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v1.3.186: Every part of the text area can differ per language; borders
// v1.3.179: Tick boxes for the font, size and line spacing of normal text
// v1.2.174: Paths are shown as Windows writes them
// v1.2.166: The sample of all languages keeps its height when a box is ticked too
// v1.2.165: The sample of all languages keeps its height with one value for all styles too
// v1.2.164: The page of all languages needs no scroll bar; no color stands in the code
// v1.2.162: Where a color comes from stands to the right of it
// v1.2.160: Files with clear names and places
// v1.2.155: The standard colors, a tick box at every color, and where a color comes from
// v1.0.149: Font family and Font size, each with a tick box; unticked they show those of normal text
// v1.0.148: Line spacing, 0 to 20 without a unit, in place of Line height
// v1.0.147: Size is a number field of 4 to 72 points, applied at once; its lowest step is "Same as normal text"
// v1.0.133: Uses the Chrono C++ library
// v0.2.116: The list of fonts is a FontFamilyList, with Only monospaced
// v0.2.115: The list of sizes is a FontSizeList; Font, Size and Line height are grey while Settings decides, and show its values where the theme has none or while it decides
// v0.2.114: The height of the lines; the keys and the wheel walk through the list of sizes; fonts that were installed while the program runs
// v0.2.105: One color for the margin of the signs to fold
// v0.2.101: A tick box for every color; a color that is off shows what is there without it
// v0.2.100: The sample gets the look of Settings too
// v0.2.99: The parts that only our themes have
// v0.2.98: Braces and the marks can be changed
// v0.2.84: Document map is used
// v0.2.82: The five tab colors
// v0.2.80: The styles of folding, indent guides and symbols
// v0.2.72: The list of search results
// v0.2.71: The same word elsewhere, matching tags and links
// v0.2.70: Bookmarks and changed lines
// v0.2.69: The tick boxes of all styles in two columns
// v0.1.68: A dropdown of the parts in place of the list of More...
// v0.1.65: MS-DOS Style shows its own font; the sentence stands in the frame of the sample
// v0.1.62: Finds a part by its name
// v0.1.61: The text color of selected text follows its setting
// v0.1.60: A page of the Theme Editor, with a sample
// v0.1.59: Edit theme: it changes the theme in use
// v0.1.58: Colors and fonts can be changed
// v0.1.57: Initial release

namespace chrono_text {

namespace {

constexpr int partRole = Qt::UserRole + 1;  // the place of the part in the order of the theme file
constexpr int betweenColumns = 24;
constexpr int betweenBoxes = 6;
constexpr int shownItems = 20;  // before a list needs a scroll bar
constexpr int boldBit = 1;
constexpr int italicBit = 2;
constexpr int underlineBit = 4;

// The global styles that the program uses; the others come with later steps.
bool isUsed(const QString &name)
{
    static const QStringList used{normalText().name, QStringLiteral("Current line background colour"), QStringLiteral("Selected text colour"),
        QStringLiteral("Multi-selected text color"), QStringLiteral("Caret colour"), QStringLiteral("Multi-edit carets color"), QStringLiteral("Edge colour"),
        QStringLiteral("Line number margin"), QStringLiteral("Bookmark margin"), QStringLiteral("Change History margin"),
        QStringLiteral("Change History modified"), QStringLiteral("Change History revert modified"), QStringLiteral("Change History revert origin"),
        QStringLiteral("Change History saved"), QStringLiteral("Find matches highlight all"), QStringLiteral("Smart Highlighting"),
        QStringLiteral("Tags match highlighting"), QStringLiteral("Tags attribute"), QStringLiteral("URL hovered"), QStringLiteral("Fold"), QStringLiteral("Fold active"),
        QStringLiteral("Fold margin"), QStringLiteral("Indent guideline style"), QStringLiteral("White space symbol"), QStringLiteral("EOL custom color"),
        QStringLiteral("Non-printing characters custom color"), QStringLiteral("Document map"), QStringLiteral("Brace highlight style"),
        QStringLiteral("Bad brace colour"), QStringLiteral("Find Mark Style"), QStringLiteral("Mark Style 1"), QStringLiteral("Mark Style 2"),
        QStringLiteral("Mark Style 3"), QStringLiteral("Mark Style 4"), QStringLiteral("Mark Style 5"), all_styles::overrideName};
    return used.contains(name) || own_parts::find(name) != nullptr || standard_colors::named(name) != StandardColor::None || name.startsWith(QLatin1String("Tab color "));
}

// Some themes name parts that no text of the language has.
bool isUsed(const QString &language, int number)
{
    const theme_parts::Language *known = theme_parts::language(language);
    return known == nullptr || known->part(number) == nullptr || !style_names::ofLanguage(language, number).isEmpty();
}

// The colors that a part can have, whether a theme has them or not.
int colorsOf(const ThemePart &part)
{
    if (!part.isGlobal()) {
        const theme_parts::Language *language = theme_parts::language(part.language);
        const theme_parts::Part *known = language == nullptr ? nullptr : language->part(part.style);
        return known == nullptr ? theme_parts::bothColors : known->colors;
    }
    if (const own_parts::Part *ours = own_parts::find(part.name))
        return !ours->hasText ? static_cast<int>(part_colors::Background) : ours->hasBackground ? theme_parts::bothColors : part_colors::Text;
    const theme_parts::General *known = theme_parts::general(part.name);
    return known == nullptr ? theme_parts::bothColors : known->colors;
}

// This margin has two backgrounds in the theme file, drawn dot by dot. The user chooses one color for both.
bool isFoldMargin(const ThemePart &part)
{
    return part.isGlobal() && part.name == QLatin1String("Fold margin");
}

bool canHaveBorder(const ThemePart &part)
{
    const theme_parts::General *known = part.isGlobal() ? theme_parts::general(part.name) : nullptr;
    return known != nullptr && known->hasBorder;
}

std::vector<part_colors::Kind> backgroundsOf(const ThemePart &part)
{
    return isFoldMargin(part) ? std::vector{part_colors::Text, part_colors::Background} : std::vector{part_colors::Background};
}

const char *const lineSpacingLabel = QT_TRANSLATE_NOOP("Settings", "Line spacing:");

// The global styles that have a place in the program, in the order of the list.
QStringList globalParts()
{
    QStringList names{normalText().name};
    for (const theme_parts::General &part : theme_parts::general()) {
        // The values for all styles have no place at the root, where off means normal text.
        const bool hasPlace = part.name == all_styles::overrideName || layered_theme::root(false).general.contains(part.name);
        if (part.name != normalText().name && own_parts::find(part.name) == nullptr && hasPlace)
            names.append(part.name);
    }
    for (const own_parts::Part &part : own_parts::all()) {
        const qsizetype before = names.indexOf(part.after);
        names.insert(before < 0 ? names.size() : before + 1, part.name);
    }
    return names;
}

} // namespace

ThemePage::ThemePage(EditedTheme &edited, const QString &language)
    : SettingsPage("")
    , m_edited(edited)
    , m_language(language)
{
    QVBoxLayout *choice = addGroup(QString());
    hideGroupHeading(0);
    note(choice, QT_TRANSLATE_NOOP("Settings", "Click on what you want to change"));
    m_damaged = note(choice, "");
    m_sample = new ThemeSample(m_language);
    choice->addWidget(m_sample);
    // The sample knows the parts of all languages; here they are those of this one.
    connect(m_sample, &ThemeSample::chosen, this, [this](const ThemePart &part) { choose(here(part)); });
    m_sample->keepRoomFor([this] { return heightOfMissingRows(); });
    QVBoxLayout *look = addGroup(QString());
    m_parts = new QComboBox;
    m_parts->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    m_parts->setMaxVisibleItems(shownItems);
    guardFromWheel(m_parts);
    replaceGroupHeading(1, m_parts);
    connect(m_parts, &QComboBox::activated, this, [this](int item) {
        const ThemePart part = m_listed[m_parts->itemData(item, partRole).toUInt()].part;
        choose(part);
        m_sample->bringIntoView(part);
    });
    m_note = note(look, "");
    m_foreground = color(look, QT_TRANSLATE_NOOP("Settings", "Text color:"));
    m_background = color(look, QT_TRANSLATE_NOOP("Settings", "Background color:"));
    m_border = color(look, QT_TRANSLATE_NOOP("Settings", "Border color:"));
    m_edge = color(look, QT_TRANSLATE_NOOP("Settings", "Edge:"));
    m_inside = color(look, QT_TRANSLATE_NOOP("Settings", "Inside:"));
    m_font = list(look, QT_TRANSLATE_NOOP("Settings", "Font family:"), {}, -1);
    m_ownFont = tickBefore(m_font);
    m_size = number(look, QT_TRANSLATE_NOOP("Settings", "Font size:"), QT_TRANSLATE_NOOP("Settings", "points"), PrintSettings::leastSize,
                    PrintSettings::mostSize, PrintSettings::leastSize);
    m_ownSize = tickBefore(m_size);
    m_lineSpacing = number(look, lineSpacingLabel, nullptr, line_spacing::least, line_spacing::most, line_spacing::least);
    m_lineSpacing->setSingleStep(line_spacing::step);
    m_ownLineSpacing = tickBefore(m_lineSpacing);
    m_bold = tick(look, QT_TRANSLATE_NOOP("Settings", "Bold"));
    m_italic = tick(look, QT_TRANSLATE_NOOP("Settings", "Italic"));
    m_underline = tick(look, QT_TRANSLATE_NOOP("Settings", "Underline"));
    m_font->setMaxVisibleItems(shownItems);
    m_onlyMonospaced = tickBeside(m_font, QT_TRANSLATE_NOOP("Settings", "Only monospaced"), true);
    m_fonts = new FontFamilyList(m_font, m_onlyMonospaced, m_edited.settings());
    if (m_language.isEmpty())
        addAllStyles();

    followColors(m_foreground, m_background);
    followColors(m_edge, m_inside);
    connect(m_border, &ColorChoice::changed, this, [this] { takeColor({part_colors::Border}, m_border->isOn(), m_border->color().value_or(m_edited.theme().normalText())); });
    connect(m_font, &QComboBox::activated, this, [this] {
        change([this](PartValues &part) { part.font = m_fonts->chosen(); });
    });
    connect(m_size, &QSpinBox::valueChanged, this, &ThemePage::takeSize);
    // Ticked, a part starts from the value it showed grey, so ticking alone changes nothing on screen; unticked, it has none of its own, and normal text
    // has those of Preferences.
    connect(m_ownFont, &QCheckBox::toggled, this, [this](bool isOn) {
        const std::optional<QString> family = isOn ? std::optional(m_fonts->chosen()) : std::nullopt;
        change([&family](PartValues &part) { part.font = family; });
    });
    connect(m_ownSize, &QCheckBox::toggled, this, [this](bool isOn) {
        const std::optional<int> size = isOn ? std::optional(m_size->value()) : std::nullopt;
        change([&size](PartValues &part) { part.size = size; });
    });
    connect(m_lineSpacing, &QSpinBox::valueChanged, this, [this](int pixels) {
        change([pixels](PartValues &part) { part.lineSpacing = pixels; });
    });
    connect(m_ownLineSpacing, &QCheckBox::toggled, this, [this](bool isOn) {
        const std::optional<int> pixels = isOn ? std::optional(m_lineSpacing->value()) : std::nullopt;
        change([&pixels](PartValues &part) { part.lineSpacing = pixels; });
    });
    connect(m_bold, &QCheckBox::toggled, this, [this](bool isOn) { takeBits(boldBit, isOn); });
    connect(m_italic, &QCheckBox::toggled, this, [this](bool isOn) { takeBits(italicBit, isOn); });
    connect(m_underline, &QCheckBox::toggled, this, [this](bool isOn) { takeBits(underlineBit, isOn); });
    connect(&m_edited.styler(), &TextStyler::lookChanged, this, &ThemePage::showTheme);
    m_part = normalText(m_language);
    showTheme();
    choose(firstPart());
}

ThemePart ThemePage::here(const ThemePart &part) const
{
    return part.isGlobal() ? part.in(m_language) : part;
}

void ThemePage::followColors(ColorChoice *text, ColorChoice *background)
{
    connect(text, &ColorChoice::changed, this, [this, text] {
        // Every change shows the page again.
        const QColor color = text->color().value_or(m_edited.theme().normalText());
        if (m_part != selectedText()) {
            takeColor({part_colors::Text}, text->isOn(), color);
            return;
        }
        // Its tick box says whether selected text has the color of the theme, in every theme.
        const bool isOn = text->isOn();
        const ThemeStyle *style = m_edited.style(m_part);
        const bool isOther = isOn && (style == nullptr || style->foreground != color);
        m_edited.setSelectionColor(isOn);
        if (isOther)
            m_edited.setColor(m_part, part_colors::Text, color);
    });
    connect(background, &ColorChoice::changed, this, [this, background] {
        takeColor(backgroundsOf(m_part), background->isOn(), background->color().value_or(m_edited.theme().normalBackground()));
    });
}

void ThemePage::takeColor(const std::vector<part_colors::Kind> &kinds, bool isOn, const QColor &color)
{
    const bool wasOn = std::any_of(kinds.begin(), kinds.end(), [this](part_colors::Kind kind) { return m_edited.hasOwnColor(m_part, kind); });
    if (!isOn) {
        m_edited.switchOff(m_part, kinds);
    } else if (!wasOn) {
        m_edited.switchOn(m_part, kinds, color);
    } else {
        change([&](PartValues &part) {
            for (const part_colors::Kind kind : kinds)
                (kind == part_colors::Text ? part.text : kind == part_colors::Border ? part.border : part.background) = color;
        });
    }
}

void ThemePage::addAllStyles()
{
    QVBoxLayout *all = group(QT_TRANSLATE_NOOP("Settings", "One value for all styles"));
    note(all, QT_TRANSLATE_NOOP("Settings", "The values are those of \"One value for all styles\" in the list of parts above."));
    // Two columns, so that all of them are in view at the first size of the window.
    auto *columns = new QHBoxLayout;
    auto *left = new QVBoxLayout;
    auto *right = new QVBoxLayout;
    columns->addLayout(left);
    columns->addLayout(right);
    columns->addStretch(1);
    setScaledSpacing(columns, betweenColumns);
    for (QVBoxLayout *column : {left, right})
        setScaledSpacing(column, betweenBoxes);
    all->addLayout(columns);
    constexpr std::size_t inTheFirst = 4;
    for (const char *part : {QT_TRANSLATE_NOOP("Settings", "Text color"), QT_TRANSLATE_NOOP("Settings", "Background color"), QT_TRANSLATE_NOOP("Settings", "Font"),
                             QT_TRANSLATE_NOOP("Settings", "Size"), QT_TRANSLATE_NOOP("Settings", "Bold"), QT_TRANSLATE_NOOP("Settings", "Italic"),
                             QT_TRANSLATE_NOOP("Settings", "Underline")})
        m_all.push_back(tick(m_all.size() < inTheFirst ? left : right, part));
    for (QVBoxLayout *column : {left, right})
        column->addStretch(1);
    for (QCheckBox *box : m_all)
        connect(box, &QCheckBox::toggled, this, &ThemePage::takeAll);
}

std::vector<ThemePage::Listed> ThemePage::listed() const
{
    std::vector<Listed> all{{normalText(m_language), normalText().name}};
    if (m_language.isEmpty()) {
        for (const StandardColor color : standard_colors::all())
            all.push_back({{{}, 0, standard_colors::nameOf(color)}, standard_colors::nameOf(color)});
        for (const QString &name : globalParts()) {
            if (name != normalText().name)
                all.push_back({{{}, 0, name}, name});
        }
        return all;
    }
    if (const LexerTheme *lexer = m_edited.theme().lexer(m_language)) {
        for (const ThemeStyle &style : lexer->styles) {
            if (!isUsed(m_language, style.id))
                continue;
            const ThemePart part{m_language, style.id, {}};
            if (std::none_of(all.begin(), all.end(), [&part](const Listed &one) { return one.part == part; }))
                all.push_back({part, style.name});
        }
    }
    // The parts of the whole text area that this language can have for itself. The list of search results has only what its sample shows.
    const std::vector<ThemePart> inSample = m_sample->parts();
    for (const QString &name : globalParts()) {
        const ThemePart part{{}, 0, name};
        const bool hasPlace = m_language != result_look::language || std::find(inSample.begin(), inSample.end(), part) != inSample.end();
        if (name != normalText().name && canBeOfOneLanguage(name) && isUsed(name) && hasPlace)
            all.push_back({here(part), name});
    }
    return all;
}

QString ThemePage::shownName(const Listed &one) const
{
    if (one.part.isGlobal())
        return style_names::ofGlobal(one.part.name);
    const QString plain = style_names::ofLanguage(one.part.language, one.part.style);
    return plain.isEmpty() ? one.fileName : plain;
}

QString ThemePage::shownName() const
{
    const auto found = std::find_if(m_listed.begin(), m_listed.end(), [this](const Listed &one) { return one.part == m_part; });
    return shownName(found == m_listed.end() ? Listed{m_part, m_part.name} : *found);
}

ThemePart ThemePage::firstPart() const
{
    if (m_language.isEmpty())
        return normalText();
    // In the sample, the first comment there is.
    for (const Listed &one : m_listed) {
        if (one.fileName.contains(QLatin1String("COMMENT")) && !m_sample->placesOf(one.part).empty())
            return one.part;
    }
    for (const Listed &one : m_listed) {
        if (!one.part.isGlobal() && !m_sample->placesOf(one.part).empty())
            return one.part;
    }
    const auto comment = std::find_if(m_listed.begin(), m_listed.end(), [](const Listed &one) { return one.fileName.contains(QLatin1String("COMMENT")); });
    if (comment != m_listed.end())
        return comment->part;
    return m_listed.size() > 1 ? m_listed[1].part : normalText(m_language);
}

void ThemePage::fillList()
{
    const QSignalBlocker quiet(m_parts);
    m_parts->clear();
    std::vector<bool> isListed(m_listed.size());
    const auto add = [&](std::size_t index) {
        const Listed &one = m_listed[index];
        const int item = m_parts->count();
        m_parts->addItem(shownName(one));
        m_parts->setItemData(item, static_cast<uint>(index), partRole);
        m_parts->setItemData(item, one.fileName, Qt::ToolTipRole);
        if (one.part.isGlobal() && !isUsed(one.part.name))
            m_parts->setItemData(item, 0, Qt::UserRole - 1);  // grey: the flags of the item, as QComboBox keeps them
        isListed[index] = true;
    };
    for (const ThemePart &part : m_sample->parts()) {
        const auto found = std::find_if(m_listed.begin(), m_listed.end(), [&](const Listed &one) { return one.part == here(part); });
        if (found != m_listed.end())
            add(static_cast<std::size_t>(found - m_listed.begin()));
    }
    const int shown = m_parts->count();
    for (std::size_t index = 0; index < m_listed.size(); ++index) {
        if (!isListed[index])
            add(index);
    }
    if (shown > 0 && shown < m_parts->count())
        m_parts->insertSeparator(shown);
}

void ThemePage::showTheme()
{
    std::vector<Listed> now = listed();
    std::vector<int> styles;
    for (const Listed &one : now) {
        if (!one.part.isGlobal())
            styles.push_back(one.part.style);
    }
    m_sample->show(m_edited.styler(), styles);
    if (now != m_listed) {
        m_listed = std::move(now);
        fillList();
    }
    // A part that only another theme has.
    if (std::none_of(m_listed.begin(), m_listed.end(), [this](const Listed &one) { return one.part == m_part; }))
        m_part = firstPart();
    showPart();
    showAll();
}

std::optional<ThemePart> ThemePage::find(EditedTheme &edited, const QString &language, const QString &words)
{
    if (edited.isDamaged())
        return std::nullopt;
    const TextTheme &theme = edited.theme();
    const LexerTheme *lexer = language.isEmpty() ? nullptr : theme.lexer(language);
    if (!language.isEmpty() && lexer == nullptr)
        return std::nullopt;
    std::optional<ThemePart> found;
    std::vector<ThemeStyle> styles = lexer == nullptr ? theme.globals : lexer->styles;
    if (lexer == nullptr) {
        for (const own_parts::Part &part : own_parts::all()) {
            if (theme.global(part.name) == nullptr) {
                styles.emplace_back();
                styles.back().name = part.name;
            }
        }
    }
    for (const ThemeStyle &style : styles) {
        if (lexer == nullptr && !isUsed(style.name))
            continue;  // a later step
        if (lexer != nullptr && !isUsed(language, style.id))
            continue;
        const ThemePart part = lexer == nullptr ? ThemePart{{}, 0, style.name} : ThemePart{language, style.id, {}};
        for (const QString &name : {lexer == nullptr ? style_names::ofGlobal(style.name) : style_names::ofLanguage(language, style.id), style.name}) {
            if (name.compare(words, Qt::CaseInsensitive) == 0)
                return part;
            if (!found && name.contains(words, Qt::CaseInsensitive))
                found = part;
        }
    }
    // The line spacing is no part, but a setting of normal text alone.
    if (!found && lexer == nullptr && QCoreApplication::translate("Settings", lineSpacingLabel).contains(words, Qt::CaseInsensitive))
        return normalText();
    return found;
}

void ThemePage::choose(const ThemePart &part)
{
    m_part = part;
    showPart();
}

void ThemePage::showColors(const ThemeStyle &style, bool isUsable, bool canBeSame)
{
    const AllStyles &all = m_edited.allStyles();
    const PartValues own = m_edited.own(m_part);
    const auto show = [&](std::initializer_list<ColorChoice *> choices, part_colors::Kind kind, bool isSame) {
        const bool isText = kind == part_colors::Text;
        // Of two different ones the background is shown, unless only the other is on.
        const std::optional<QColor> written = isText || (isFoldMargin(m_part) && !own.background) ? own.text : own.background;
        // The one color that Settings can switch off: what the theme has is there when it is switched on.
        const bool isOfSettings = isText && m_part == selectedText();
        const bool isOn = isOfSettings ? m_edited.hasSelectionColor() : written.has_value();
        std::optional<QColor> without;
        if (isUsable && !isOn && !isOfSettings) {
            // The value for all styles, as the tabs show it.
            const TextTheme &shown = m_edited.styler().theme(m_language);
            if (const ThemeStyle *same = canBeSame && isSame ? shown.global(all_styles::overrideName) : nullptr)
                without = isText ? same->foreground.value_or(shown.normalText()) : same->background.value_or(shown.normalBackground());
            else
                without = m_edited.colorAbove(m_part, kind);
        }
        for (ColorChoice *each : choices) {
            each->show(isOfSettings ? style.foreground : written, isOn, true, without, isText ? m_edited.theme().normalText() : m_edited.theme().normalBackground());
            setUsable(each, isUsable && !(canBeSame && isSame));
        }
    };
    show({m_foreground, m_edge}, part_colors::Text, all.hasForeground);
    show({m_background, m_inside}, part_colors::Background, all.hasBackground);
}

void ThemePage::showBorder()
{
    const std::optional<QColor> own = m_edited.own(m_part).border;
    m_border->show(own, own.has_value(), true, own ? std::nullopt : m_edited.colorAbove(m_part, part_colors::Border), m_edited.theme().normalText());
    setUsable(m_border, !m_edited.isDamaged());
}

void ThemePage::showSource()
{
    // A frame that nothing above gives isn't there, so it comes from nowhere.
    const bool isFromAbove = !m_part.language.isEmpty() && !m_edited.isDamaged() && canHaveBorder(m_part) && m_edited.colorAbove(m_part, part_colors::Border);
    m_border->setNote(isFromAbove ? sourceOf(&PartValues::border) : QString());
    const AllStyles &all = m_edited.allStyles();
    for (const auto &[choice, kind, member, isSame] : {std::tuple(m_foreground, part_colors::Text, &PartValues::text, all.hasForeground),
                                                       std::tuple(m_background, part_colors::Background, &PartValues::background, all.hasBackground)}) {
        const bool isOfSelection = kind == part_colors::Text && m_part == selectedText().in(m_language);
        const bool hasSource = !m_part.language.isEmpty() && !isOfSelection && !m_edited.isDamaged() && !isSame && (colorsOf(m_part) & kind) != 0;
        choice->setNote(hasSource ? sourceOf(member) : QString());
    }
}

QString ThemePage::sourceOf(std::optional<QColor> PartValues::*color) const
{
    if (m_part.isGlobal()) {
        if ((m_edited.own(m_part).*color).has_value())
            return {};
        return (m_edited.own(m_part.in({})).*color).has_value() ? QCoreApplication::translate("ThemeEditor", "From %1 in All languages").arg(shownName())
                                                                : QCoreApplication::translate("ThemeEditor", "From the standard colors of Chrono Text");
    }
    const theme_parts::Language *language = theme_parts::language(m_part.language);
    const theme_parts::Part *part = language == nullptr ? nullptr : language->part(m_part.style);
    switch (layered_theme::sourceOf(m_edited.layers(), m_part.language, m_part.style, color)) {
    case layered_theme::Source::Itself:
        break;
    case layered_theme::Source::StandardColor:
        return QCoreApplication::translate("ThemeEditor", "From %1 in All languages").arg(style_names::ofGlobal(standard_colors::nameOf(part == nullptr ? StandardColor::None : part->standard)));
    case layered_theme::Source::NormalTextOfLanguage:
        return QCoreApplication::translate("ThemeEditor", "From %1").arg(style_names::ofGlobal(normalText().name));
    case layered_theme::Source::NormalText:
        return QCoreApplication::translate("ThemeEditor", "From %1 in All languages").arg(style_names::ofGlobal(normalText().name));
    case layered_theme::Source::Program:
        return QCoreApplication::translate("ThemeEditor", "From the standard colors of Chrono Text");
    }
    return {};
}

void ThemePage::showPart()
{
    const ThemeStyle *found = m_edited.isDamaged() ? nullptr : m_edited.style(m_part);
    const ThemeStyle style = found == nullptr ? ThemeStyle() : *found;
    const bool isNormalText = m_part == normalText(m_language);
    const bool isOfLanguage = !m_part.isGlobal();
    m_sample->choose(m_part);
    const auto place = std::find_if(m_listed.begin(), m_listed.end(), [this](const Listed &one) { return one.part == m_part; });
    m_parts->setCurrentIndex(place == m_listed.end() ? -1 : m_parts->findData(static_cast<uint>(place - m_listed.begin()), partRole));
    // What has one value for all styles can't be changed for one of them.
    const AllStyles &all = m_edited.allStyles();
    const bool canBeSame = isOfLanguage || isNormalText;
    const auto isOwn = [canBeSame](bool isSame) { return !(canBeSame && isSame); };
    showColors(style, !m_edited.isDamaged(), canBeSame);
    showBorder();
    showSource();
    showRows();
    showFont(style);
    // Preferences › Text area › Theme can give every part its own font, size and line spacing.
    const bool themesDecide = m_edited.styler().textFont().themesDecide;
    setUsable(m_font, style.hasFont && isOwn(all.hasFont) && themesDecide);
    setUsable(m_size, style.hasFont && isOwn(all.hasSize) && themesDecide);
    setUsable(m_lineSpacing, found != nullptr && themesDecide);
    setUsable(m_bold, style.hasFont && isOwn(all.isBold));
    setUsable(m_italic, style.hasFont && isOwn(all.isItalic));
    setUsable(m_underline, style.hasFont && isOwn(all.isUnderlined));
    showNotes(canBeSame && all != AllStyles());
}

void ThemePage::showRows()
{
    const bool isSign = m_part.isGlobal() && m_part.name == own_parts::bookmarkSign;
    const int colors = colorsOf(m_part);
    setShown(m_foreground, (colors & part_colors::Text) != 0 && !isSign && !isFoldMargin(m_part));
    setShown(m_background, (colors & part_colors::Background) != 0 && !isSign);
    setShown(m_border, canHaveBorder(m_part));
    setShown(m_edge, isSign);
    setShown(m_inside, isSign);
    const ThemeStyle *style = m_edited.style(m_part);
    for (QWidget *each : std::initializer_list<QWidget *>{m_font, m_size, m_bold, m_italic, m_underline})
        setShown(each, style != nullptr && style->hasFont);
    setShown(m_lineSpacing, m_language.isEmpty() && m_part == normalText());
}

// How much higher the page is while Normal text is chosen, the part with the most rows. The sample leaves that room free, so that it keeps its height
// whichever part is chosen.
int ThemePage::heightOfMissingRows() const
{
    int height = 0;
    const auto add = [&height](const QWidget *control, int times) {
        const QWidget *row = control->parentWidget();
        height += times * (row->sizeHint().height() + row->parentWidget()->layout()->spacing());
    };
    for (const QWidget *each : std::initializer_list<const QWidget *>{m_foreground, m_background, m_font, m_size, m_lineSpacing, m_bold, m_italic, m_underline}) {
        if (each->parentWidget()->isHidden())
            add(each, 1);
    }
    for (const QWidget *each : {m_border, m_edge, m_inside}) {
        if (!each->parentWidget()->isHidden())
            add(each, -1);
    }
    // The sentence that stands at Normal text while something has one value for all styles: its room is always free, so a tick changes nothing either.
    if (m_note->isHidden())
        height += m_note->heightForWidth(m_sample->width()) + m_note->parentWidget()->layout()->spacing();
    return height;
}

void ThemePage::showNotes(bool isSameForAll)
{
    const bool isDamaged = m_edited.isDamaged();
    m_damaged->setText(isDamaged ? QCoreApplication::translate("ThemeEditor", "This theme file is damaged: %1").arg(shownPath(text_themes::ownFile(m_edited.name()))) : QString());
    m_damaged->setVisible(isDamaged);
    m_note->setText(QCoreApplication::translate("ThemeEditor", "What is grey is the same for all styles, see \"All languages\"."));
    m_note->setVisible(isSameForAll && !isDamaged);
}

void ThemePage::showFont(const ThemeStyle &style)
{
    // Where the theme has none, normal text has those of Settings; while Settings decides, every part shows those in use.
    const TextFont &settings = m_edited.styler().textFont();
    const bool fromSettings = !settings.themesDecide;
    // A part without a font or size of its own has those of normal text as the tabs show it; MS-DOS Style has its own.
    const ThemeStyle *inUse = m_edited.isDamaged() ? nullptr : m_edited.style(normalText(m_language));
    const PartValues own = m_edited.isDamaged() ? PartValues() : m_edited.own(m_part);
    const ThemeStyle *complete = m_edited.isDamaged() ? nullptr : m_edited.style(m_part);
    const ThemeStyle unset = complete == nullptr ? ThemeStyle() : *complete;
    const QString normalFamily = !unset.fontName.isEmpty() ? unset.fontName : inUse != nullptr && !inUse->fontName.isEmpty() ? inUse->fontName : availableFont(settings.family);
    const int normalSize = unset.fontSize.value_or(0) > 0 ? *unset.fontSize : inUse != nullptr && inUse->fontSize.value_or(0) > 0 ? *inUse->fontSize : settings.size;
    const QString family = fromSettings ? availableFont(settings.family) : own.font.value_or(normalFamily);
    const int size = fromSettings ? settings.size : own.size.value_or(normalSize);
    m_fonts->show(family);
    {
        // Only what differs is set: setting the field again rewrites its text, and would undo a size being typed.
        const QSignalBlocker quiet(m_size);
        if (const int shown = std::clamp(size, PrintSettings::leastSize, PrintSettings::mostSize); m_size->value() != shown)
            m_size->setValue(shown);
    }
    for (const auto &[box, field, isOwn] : {std::tuple<QCheckBox *, QWidget *, bool>(m_ownFont, m_font, own.font.has_value()),
                                            std::tuple<QCheckBox *, QWidget *, bool>(m_ownSize, m_size, own.size.has_value()),
                                            std::tuple<QCheckBox *, QWidget *, bool>(m_ownLineSpacing, m_lineSpacing, own.lineSpacing.has_value())}) {
        const QSignalBlocker quiet(box);
        box->setChecked(isOwn);
        field->setEnabled(isOwn);
    }
    if (const int pixels = fromSettings ? settings.lineSpacing : own.lineSpacing.value_or(settings.lineSpacing); m_lineSpacing->value() != pixels) {
        const QSignalBlocker quiet(m_lineSpacing);
        m_lineSpacing->setValue(pixels);
    }
    const ThemeStyle *base = m_edited.style(normalText(m_language));
    const int bits = style.fontStyle.value_or(base == nullptr ? 0 : base->fontStyle.value_or(0));
    for (const auto &[box, bit] : {std::pair(m_bold, boldBit), std::pair(m_italic, italicBit), std::pair(m_underline, underlineBit)}) {
        const QSignalBlocker quiet(box);
        box->setChecked(style.hasFont && (bits & bit) != 0);
    }
}

void ThemePage::change(const std::function<void(PartValues &)> &one)
{
    m_edited.change(m_part, one);
}

void ThemePage::takeSize(int shown)
{
    const std::optional<int> size = shown;
    if (m_edited.own(m_part).size != size)
        change([&size](PartValues &part) { part.size = size; });
}

void ThemePage::takeBits(int bit, bool isOn)
{
    const ThemeStyle *base = m_edited.style(normalText(m_language));
    const ThemeStyle *style = m_edited.style(m_part);
    const int before = base == nullptr ? 0 : base->fontStyle.value_or(0);
    const int bits = style == nullptr ? before : style->fontStyle.value_or(before);
    change([&](PartValues &part) { part.style = isOn ? bits | bit : bits & ~bit; });
}

void ThemePage::showAll()
{
    const AllStyles &all = m_edited.allStyles();
    const std::vector<bool> values{all.hasForeground, all.hasBackground, all.hasFont, all.hasSize, all.isBold, all.isItalic, all.isUnderlined};
    for (std::size_t index = 0; index < m_all.size(); ++index) {
        const QSignalBlocker quiet(m_all[index]);
        m_all[index]->setChecked(values[index]);
        m_all[index]->setEnabled(!m_edited.isDamaged());
    }
}

void ThemePage::takeAll()
{
    const auto isOn = [this](std::size_t index) { return m_all[index]->isChecked(); };
    m_edited.setAllStyles({isOn(0), isOn(1), isOn(2), isOn(3), isOn(4), isOn(5), isOn(6)});
}

void ThemePage::changeEvent(QEvent *event)
{
    SettingsPage::changeEvent(event);
    // Some parts have the colors of the window.
    if (event->type() == QEvent::PaletteChange && !m_listed.empty())  // not before it is complete
        showPart();
    if (event->type() != QEvent::LanguageChange)
        return;
    fillList();
    showPart();
}

} // namespace chrono_text
