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
#include "theme_editor/theme_page.h"

#include "documents/line_spacing.h"
#include "documents/own_parts.h"
#include "documents/part_colors.h"
#include "documents/text_styler.h"
#include "printing/print_settings.h"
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
#include <QSignalBlocker>
#include <QSpinBox>
#include <QVBoxLayout>

#include <algorithm>
#include <tuple>

// --- Version ------------------------------------------------------------
// theme_page.cpp 1.0.149

// --- Version history ----------------------------------------------------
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
    return used.contains(name) || own_parts::find(name) != nullptr || name.startsWith(QLatin1String("Tab color "));
}

// The default theme, which has every style there is.
const TextTheme &everyStyle()
{
    static const TextTheme theme = text_themes::read(text_themes::shippedFile(text_themes::lightDefault)).value_or(TextTheme());
    return theme;
}

// This margin has two backgrounds in the theme file, drawn dot by dot. The user chooses one color for both.
bool isFoldMargin(const ThemePart &part)
{
    return part.language.isEmpty() && part.name == QLatin1String("Fold margin");
}

constexpr int bothColors = part_colors::Text | part_colors::Background;

// The one that is shown: of two different ones the background, unless only the other is in use.
std::optional<QColor> foldMarginColor(const ThemeStyle &style)
{
    const bool usesOther = !style.background && style.foreground;
    return usesOther || !style.writtenBackground ? style.writtenForeground : style.writtenBackground;
}

const char *const lineSpacingLabel = QT_TRANSLATE_NOOP("Settings", "Line spacing:");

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
    connect(m_sample, &ThemeSample::chosen, this, &ThemePage::choose);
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
    m_everywhere = note(look, QT_TRANSLATE_NOOP("Settings", "For all languages"));
    m_note = note(look, "");
    m_foreground = color(look, QT_TRANSLATE_NOOP("Settings", "Text color:"));
    m_background = color(look, QT_TRANSLATE_NOOP("Settings", "Background color:"));
    m_edge = color(look, QT_TRANSLATE_NOOP("Settings", "Edge:"));
    m_inside = color(look, QT_TRANSLATE_NOOP("Settings", "Inside:"));
    m_font = list(look, QT_TRANSLATE_NOOP("Settings", "Font family:"), {}, -1);
    m_ownFont = tickBefore(m_font);
    m_size = number(look, QT_TRANSLATE_NOOP("Settings", "Font size:"), QT_TRANSLATE_NOOP("Settings", "points"), PrintSettings::leastSize,
                    PrintSettings::mostSize, PrintSettings::leastSize);
    m_ownSize = tickBefore(m_size);
    m_lineSpacing = number(look, lineSpacingLabel, nullptr, line_spacing::least, line_spacing::most, line_spacing::least);
    m_lineSpacing->setSingleStep(line_spacing::step);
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
    connect(m_font, &QComboBox::activated, this, [this] {
        change([this](ThemeStyle &style) { style.fontName = m_fonts->chosen(); });
    });
    connect(m_size, &QSpinBox::valueChanged, this, &ThemePage::takeSize);
    // Ticked, a part starts from the value it showed grey, so ticking alone changes nothing on screen; unticked, it has none of its own.
    connect(m_ownFont, &QCheckBox::toggled, this, [this](bool isOn) {
        const QString family = isOn ? m_fonts->chosen() : QString();
        change([&family](ThemeStyle &style) { style.fontName = family; });
    });
    connect(m_ownSize, &QCheckBox::toggled, this, [this](bool isOn) {
        const std::optional<int> size = isOn ? std::optional(m_size->value()) : std::nullopt;
        change([&size](ThemeStyle &style) { style.fontSize = size; });
    });
    connect(m_lineSpacing, &QSpinBox::valueChanged, this, [this](int pixels) {
        change([pixels](ThemeStyle &style) { style.lineSpacing = pixels; });
    });
    connect(m_bold, &QCheckBox::toggled, this, [this](bool isOn) { takeBits(boldBit, isOn); });
    connect(m_italic, &QCheckBox::toggled, this, [this](bool isOn) { takeBits(italicBit, isOn); });
    connect(m_underline, &QCheckBox::toggled, this, [this](bool isOn) { takeBits(underlineBit, isOn); });
    connect(&m_edited.styler(), &TextStyler::lookChanged, this, &ThemePage::showTheme);
    m_part = normalText();
    showTheme();
    choose(firstPart());
}

void ThemePage::followColors(ColorChoice *text, ColorChoice *background)
{
    connect(text, &ColorChoice::changed, this, [this, text] {
        // Every change shows the page again.
        const std::optional<QColor> color = text->color();
        const bool isOn = text->isOn();
        if (m_part == selectedText()) {
            m_edited.setSelectionColor(isOn);
            if (!isOn)
                return;
        }
        change([&](ThemeStyle &changed) {
            changed.writtenForeground = color;
            changed.countedColours = isOn ? changed.countedColours | 1 : changed.countedColours & ~1;
        });
    });
    connect(background, &ColorChoice::changed, this, [this, background] {
        if (isFoldMargin(m_part)) {
            change([background](ThemeStyle &changed) {
                // Two different colors stay until the user chooses another one.
                if (!changed.writtenForeground || !changed.writtenBackground || background->color() != foldMarginColor(changed))
                    changed.writtenForeground = changed.writtenBackground = background->color();
                changed.countedColours = background->isOn() ? changed.countedColours | bothColors : changed.countedColours & ~bothColors;
            });
            return;
        }
        change([background](ThemeStyle &changed) {
            changed.writtenBackground = background->color();
            changed.countedColours = background->isOn() ? changed.countedColours | 2 : changed.countedColours & ~2;
        });
    });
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
    std::vector<Listed> all{{normalText(), normalText().name}};
    if (m_language.isEmpty()) {
        for (const ThemeStyle &style : everyStyle().globals) {
            if (style.name != normalText().name)
                all.push_back({{{}, 0, style.name}, style.name});
        }
        for (const own_parts::Part &part : own_parts::all()) {
            const auto before = std::find_if(all.begin(), all.end(), [&part](const Listed &one) { return one.fileName == part.after; });
            all.insert(before == all.end() ? before : before + 1, {{{}, 0, part.name}, part.name});
        }
        return all;
    }
    // Also what the theme that is edited has more.
    for (const TextTheme *theme : {&everyStyle(), &m_edited.theme()}) {
        const LexerTheme *lexer = theme->lexer(m_language);
        if (lexer == nullptr)
            continue;
        for (const ThemeStyle &style : lexer->styles) {
            // The program has no use for the selected line of some themes.
            constexpr int selectedResult = 5;
            if (m_language == result_look::language && style.id == selectedResult)
                continue;
            const ThemePart part{m_language, style.id, {}};
            if (std::none_of(all.begin(), all.end(), [&part](const Listed &one) { return one.part == part; }))
                all.push_back({part, style.name});
        }
    }
    // What every sample shows besides the text.
    for (const ThemePart &part : m_sample->parts()) {
        if (part.language.isEmpty() && part != normalText())
            all.push_back({part, part.name});
    }
    return all;
}

QString ThemePage::shownName(const Listed &one) const
{
    if (one.part.language.isEmpty())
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
        if (!one.part.language.isEmpty() && !m_sample->placesOf(one.part).empty())
            return one.part;
    }
    const auto comment = std::find_if(m_listed.begin(), m_listed.end(), [](const Listed &one) { return one.fileName.contains(QLatin1String("COMMENT")); });
    if (comment != m_listed.end())
        return comment->part;
    return m_listed.size() > 1 ? m_listed[1].part : normalText();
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
        if (one.part.language.isEmpty() && !isUsed(one.part.name))
            m_parts->setItemData(item, 0, Qt::UserRole - 1);  // grey: the flags of the item, as QComboBox keeps them
        isListed[index] = true;
    };
    for (const ThemePart &part : m_sample->parts()) {
        const auto found = std::find_if(m_listed.begin(), m_listed.end(), [&part](const Listed &one) { return one.part == part; });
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
        if (!one.part.language.isEmpty())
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
    // With the values for all styles in it, as the tabs show it.
    const TextTheme &theme = m_edited.styler().theme();
    const LexerTheme *lexer = theme.lexer(m_part.language);
    const ThemeStyle *inUse = m_part.language.isEmpty() ? theme.global(m_part.name) : nullptr;
    if (lexer != nullptr) {
        const auto found = std::find_if(lexer->styles.begin(), lexer->styles.end(), [this](const ThemeStyle &one) { return one.id == m_part.style; });
        inUse = found == lexer->styles.end() ? nullptr : &*found;
    }
    const AllStyles &all = m_edited.allStyles();
    const auto show = [&](std::initializer_list<ColorChoice *> choices, part_colors::Kind kind, bool isSame) {
        const bool isText = kind == part_colors::Text;
        const bool isBoth = !isText && isFoldMargin(m_part);
        const std::optional<QColor> written = isBoth ? foldMarginColor(style) : isText ? style.writtenForeground : style.writtenBackground;
        const bool isLeftOut = isText && m_part == selectedText() && !m_edited.hasSelectionColor();
        const bool isOn = written.has_value() && (style.countedColours & (isBoth ? bothColors : kind)) != 0 && !isLeftOut;
        std::optional<QColor> without = inUse == nullptr || isOn || isLeftOut ? std::nullopt : isText ? inUse->foreground : inUse->background;
        if (!without && isUsable)
            without = colorWithout(theme, m_part, kind);
        for (ColorChoice *each : choices) {
            each->show(written, isOn, m_part != normalText(), without, isText ? theme.normalText() : theme.normalBackground());
            setUsable(each, isUsable && !(canBeSame && isSame));
        }
    };
    show({m_foreground, m_edge}, part_colors::Text, all.hasForeground);
    show({m_background, m_inside}, part_colors::Background, all.hasBackground);
}

void ThemePage::showPart()
{
    const ThemeStyle *found = m_edited.isDamaged() ? nullptr : m_edited.style(m_part);
    const bool isOurs = m_part.language.isEmpty() && own_parts::find(m_part.name) != nullptr;
    const ThemeStyle style = withFont(m_part.language, found == nullptr ? ThemeStyle() : *found);
    const bool isNormalText = m_part == normalText();
    const bool isOfLanguage = !m_part.language.isEmpty();
    m_sample->choose(m_part);
    const auto place = std::find_if(m_listed.begin(), m_listed.end(), [this](const Listed &one) { return one.part == m_part; });
    m_parts->setCurrentIndex(place == m_listed.end() ? -1 : m_parts->findData(static_cast<uint>(place - m_listed.begin()), partRole));
    // What has one value for all styles can't be changed for one of them.
    const AllStyles &all = m_edited.allStyles();
    const bool canBeSame = isOfLanguage || isNormalText;
    const auto isOwn = [canBeSame](bool isSame) { return !(canBeSame && isSame); };
    showColors(style, (found != nullptr || isOurs) && !m_edited.isDamaged(), canBeSame);
    showRows(style);
    showFont(style, isNormalText);
    // Settings › Text area › Theme can give every part its own font, size and line spacing.
    const bool themesDecide = m_edited.styler().textFont().themesDecide;
    setUsable(m_font, style.hasFont && isOwn(all.hasFont) && themesDecide);
    setUsable(m_size, style.hasFont && isOwn(all.hasSize) && themesDecide);
    setUsable(m_lineSpacing, found != nullptr && themesDecide);
    setUsable(m_bold, style.hasFont && isOwn(all.isBold));
    setUsable(m_italic, style.hasFont && isOwn(all.isItalic));
    setUsable(m_underline, style.hasFont && isOwn(all.isUnderlined));
    showNotes(found != nullptr || isOurs, canBeSame && all != AllStyles());
}

void ThemePage::showRows(const ThemeStyle &style)
{
    const LexerTheme *lexer = everyStyle().lexer(m_part.language);
    const std::vector<ThemeStyle> &styles = lexer == nullptr ? everyStyle().globals : lexer->styles;
    const auto found = std::find_if(styles.begin(), styles.end(), [this](const ThemeStyle &one) {
        return m_part.language.isEmpty() ? one.name == m_part.name : one.id == m_part.style;
    });
    const ThemeStyle *usual = found == styles.end() ? nullptr : &*found;
    const ThemeStyle *rows = m_edited.isDamaged() && usual != nullptr ? usual : &style;
    const bool isSign = m_part.language.isEmpty() && m_part.name == own_parts::bookmarkSign;
    // Also a color that this theme doesn't have, when the part can have one.
    const own_parts::Part *ours = m_part.language.isEmpty() ? own_parts::find(m_part.name) : nullptr;
    const bool isThere = m_edited.isDamaged() || m_edited.style(m_part) != nullptr;
    const auto can = [&](std::optional<QColor> ThemeStyle::*written) { return isThere && ((rows->*written).has_value() || (usual != nullptr && (usual->*written).has_value())); };
    setShown(m_foreground, (ours != nullptr || can(&ThemeStyle::writtenForeground)) && !isSign && !isFoldMargin(m_part));
    setShown(m_background, (ours != nullptr ? ours->hasBackground : can(&ThemeStyle::writtenBackground)) && !isSign);
    setShown(m_edge, isSign);
    setShown(m_inside, isSign);
    for (QWidget *each : std::initializer_list<QWidget *>{m_font, m_size, m_bold, m_italic, m_underline})
        setShown(each, rows->hasFont || style.hasFont);
    setShown(m_lineSpacing, m_language.isEmpty() && m_part == normalText());
}

void ThemePage::showNotes(bool hasStyle, bool isSameForAll)
{
    const bool isDamaged = m_edited.isDamaged();
    m_damaged->setText(isDamaged ? QCoreApplication::translate("ThemeEditor", "This theme file is damaged: %1").arg(text_themes::ownFile(m_edited.name())) : QString());
    m_damaged->setVisible(isDamaged);
    m_everywhere->setVisible(m_part.language.isEmpty() && !m_language.isEmpty());
    QString text;
    if (!hasStyle && !isDamaged)
        text = QCoreApplication::translate("ThemeEditor", "This theme has no style of its own for this part.");
    else if (hasStyle && isSameForAll)
        text = QCoreApplication::translate("ThemeEditor", "What is grey is the same for all styles, see \"All languages\".");
    m_note->setText(text);
    m_note->setVisible(!text.isEmpty());
}

void ThemePage::showFont(const ThemeStyle &style, bool isNormalText)
{
    // Where the theme has none, normal text has those of Settings; while Settings decides, every part shows those in use.
    const TextFont &settings = m_edited.styler().textFont();
    const bool fromSettings = !settings.themesDecide;
    // A part without a font or size of its own has those of normal text as the tabs show it; MS-DOS Style has its own.
    const ThemeStyle *inUse = m_edited.isDamaged() ? nullptr : m_edited.style(normalText());
    // As the theme file has it: an empty value is none of its own.
    const ThemeStyle *written = m_edited.isDamaged() ? nullptr : m_edited.style(m_part);
    // The rule of the text itself, so the grey value is what the part really has (MS-DOS Style's own size only while it has no font of its own).
    const ThemeStyle unset = withFont(m_part.language, written == nullptr ? ThemeStyle() : *written);
    const QString normalFamily = !unset.fontName.isEmpty() ? unset.fontName : inUse != nullptr && !inUse->fontName.isEmpty() ? inUse->fontName : availableFont(settings.family);
    const int normalSize = unset.fontSize.value_or(0) > 0 ? *unset.fontSize : inUse != nullptr && inUse->fontSize.value_or(0) > 0 ? *inUse->fontSize : settings.size;
    const bool hasOwnFamily = written != nullptr && !written->fontName.isEmpty();
    const bool hasOwnSize = written != nullptr && written->fontSize.value_or(0) > 0;
    QString family = hasOwnFamily ? written->fontName : normalFamily;
    int size = hasOwnSize ? *written->fontSize : normalSize;
    if (isNormalText) {
        family = style.fontName.isEmpty() ? availableFont(settings.family) : style.fontName;
        size = style.fontSize.value_or(0) > 0 ? *style.fontSize : settings.size;
    }
    if (fromSettings) {
        family = availableFont(settings.family);
        size = settings.size;
    }
    m_fonts->show(family);
    {
        // Only what differs is set: setting the field again rewrites its text, and would undo a size being typed.
        const QSignalBlocker quiet(m_size);
        if (const int shown = std::clamp(size, PrintSettings::leastSize, PrintSettings::mostSize); m_size->value() != shown)
            m_size->setValue(shown);
    }
    // Normal text has no tick boxes, as its colors: its font and size are always its own.
    for (const auto &[box, field, isOwn] : {std::tuple<QCheckBox *, QWidget *, bool>(m_ownFont, m_font, hasOwnFamily), std::tuple<QCheckBox *, QWidget *, bool>(m_ownSize, m_size, hasOwnSize)}) {
        const QSignalBlocker quiet(box);
        box->setChecked(isNormalText || isOwn);
        box->setVisible(!isNormalText);
        field->setEnabled(isNormalText || isOwn);
    }
    if (const int pixels = fromSettings ? settings.lineSpacing : style.lineSpacing.value_or(settings.lineSpacing); isNormalText && m_lineSpacing->value() != pixels) {
        const QSignalBlocker quiet(m_lineSpacing);
        m_lineSpacing->setValue(pixels);
    }
    const ThemeStyle *base = m_edited.style(normalText());
    const int bits = style.fontStyle.value_or(base == nullptr ? 0 : base->fontStyle.value_or(0));
    for (const auto &[box, bit] : {std::pair(m_bold, boldBit), std::pair(m_italic, italicBit), std::pair(m_underline, underlineBit)}) {
        const QSignalBlocker quiet(box);
        box->setChecked(style.hasFont && (bits & bit) != 0);
    }
}

void ThemePage::change(const std::function<void(ThemeStyle &)> &one)
{
    m_edited.change(m_part, one);
}

void ThemePage::takeSize(int shown)
{
    const std::optional<int> size = shown;
    const ThemeStyle *style = m_edited.style(m_part);
    if (style != nullptr && style->fontSize != size)
        change([&](ThemeStyle &changed) { changed.fontSize = size; });
}

void ThemePage::takeBits(int bit, bool isOn)
{
    const ThemeStyle *base = m_edited.style(normalText());
    const int before = base == nullptr ? 0 : base->fontStyle.value_or(0);
    change([&](ThemeStyle &style) {
        const int bits = style.fontStyle.value_or(before);
        style.fontStyle = isOn ? bits | bit : bits & ~bit;
    });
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
