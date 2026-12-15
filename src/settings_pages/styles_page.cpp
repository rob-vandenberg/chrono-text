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

#include "settings_pages/styles_page.h"

#include "c_message_box.h"
#include "documents/text_styler.h"
#include "settings/scaled_sizes.h"
#include "settings_pages/color_choice.h"

#include <Scintilla.h>

#include <QCheckBox>
#include <QComboBox>
#include <QEvent>
#include <QFontDatabase>
#include <QLabel>
#include <QLineEdit>
#include <QSignalBlocker>
#include <QStandardItemModel>
#include <QVBoxLayout>

#include <algorithm>

// --- Version ------------------------------------------------------------
// styles_page.cpp 0.1.58

// --- Version history ----------------------------------------------------
// v0.1.58: Colors and fonts can be changed
// v0.1.57: Initial release

namespace chrono_text {

namespace {

constexpr int listWidth = 300;
constexpr int shownItems = 20;  // before a list needs a scroll bar
constexpr int smallestSize = 1;
constexpr int largestSize = 99;
constexpr int boldBit = 1;
constexpr int italicBit = 2;
constexpr int underlineBit = 4;
constexpr int bothColors = 3;
constexpr int globalStyles = -1;  // in the place of a language
const QString defaultName = QStringLiteral("Default Style");
const QString searchResult = QStringLiteral("searchResult");

// The global styles that the program uses; the others come with later steps.
bool isUsed(const QString &name)
{
    static const QStringList used{defaultName, QStringLiteral("Current line background colour"), QStringLiteral("Selected text colour"),
        QStringLiteral("Multi-selected text color"), QStringLiteral("Caret colour"), QStringLiteral("Multi-edit carets color"), QStringLiteral("Edge colour"),
        QStringLiteral("Line number margin"), QStringLiteral("Find matches highlight all"), all_styles::overrideName};
    return used.contains(name);
}

void enableItem(QComboBox *list, int index, bool isEnabled)
{
    if (QStandardItem *item = static_cast<QStandardItemModel *>(list->model())->item(index); item != nullptr)
        item->setEnabled(isEnabled);
}

QString asDefault()
{
    return QCoreApplication::translate("Settings", "As the default style");
}

} // namespace

StylesPage::StylesPage(TextStyler &styler, QSettings &settings)
    : SettingsPage(QT_TRANSLATE_NOOP("Settings", "Styles"), {QStringLiteral("Style Configurator")})
    , m_styler(styler)
    , m_settings(settings)
    , m_changes(styler)
    , m_savedAll(styler.allStyles())
{
    constexpr int wide = 300;
    QVBoxLayout *style = group(QT_TRANSLATE_NOOP("Settings", "Style"));
    m_themes = list(style, QT_TRANSLATE_NOOP("Settings", "Theme:"), {}, -1);
    m_notice = note(style, "");
    m_languages = list(style, QT_TRANSLATE_NOOP("Settings", "Language:"), {}, -1);
    m_styles = list(style, QT_TRANSLATE_NOOP("Settings", "Style:"), {}, -1);
    m_foreground = color(style, QT_TRANSLATE_NOOP("Settings", "Text color:"));
    m_background = color(style, QT_TRANSLATE_NOOP("Settings", "Background color:"));
    m_backgroundNote = note(style, QT_TRANSLATE_NOOP("Settings", "Styles with a background color of their own keep it. \"One value for all styles\" changes them all."));
    m_font = list(style, QT_TRANSLATE_NOOP("Settings", "Font:"), {}, -1);
    m_size = list(style, QT_TRANSLATE_NOOP("Settings", "Size:"), {}, -1, QT_TRANSLATE_NOOP("Settings", "points"));
    m_bold = tick(style, QT_TRANSLATE_NOOP("Settings", "Bold"));
    m_italic = tick(style, QT_TRANSLATE_NOOP("Settings", "Italic"));
    m_underline = tick(style, QT_TRANSLATE_NOOP("Settings", "Underline"));
    for (QComboBox *each : {m_themes, m_languages, m_styles, m_font}) {
        setScaledFixedWidth(each, listWidth);
        each->setMaxVisibleItems(shownItems);
    }
    m_size->setEditable(true);
    m_size->setInsertPolicy(QComboBox::NoInsert);
    m_size->setCompleter(nullptr);
    QVBoxLayout *all = group(QT_TRANSLATE_NOOP("Settings", "One value for all styles"));
    note(all, QT_TRANSLATE_NOOP("Settings", "The values are those of the style \"Global override\", under \"Global Styles\"."));
    for (const char *part : {QT_TRANSLATE_NOOP("Settings", "Text color"), QT_TRANSLATE_NOOP("Settings", "Background color"), QT_TRANSLATE_NOOP("Settings", "Font"),
                             QT_TRANSLATE_NOOP("Settings", "Size"), QT_TRANSLATE_NOOP("Settings", "Bold"), QT_TRANSLATE_NOOP("Settings", "Italic"),
                             QT_TRANSLATE_NOOP("Settings", "Underline")})
        m_all.push_back(tick(all, part));
    QVBoxLayout *extra = group(QT_TRANSLATE_NOOP("Settings", "Extra for the language"));
    field(extra, QT_TRANSLATE_NOOP("Settings", "Extensions:"), Place::Normal, wide);
    field(extra, QT_TRANSLATE_NOOP("Settings", "Keywords:"), Place::Normal, wide);
    comesLater(extra);

    for (const QString &name : text_themes::names())
        m_themes->addItem(text_themes::shownName(name), name);
    m_themes->setCurrentIndex(m_themes->findData(m_styler.themeInUse()));
    fillLanguages();
    showLanguage(m_styler.currentLanguage());
    showAll();

    connect(m_themes, &QComboBox::activated, this, [this] {
        showAgain();
        emit changed();  // Restore Defaults is that of this theme
    });
    connect(m_languages, &QComboBox::activated, this, &StylesPage::fillStyles);
    connect(m_styles, &QComboBox::activated, this, &StylesPage::showStyle);
    connect(m_foreground, &ColorChoice::changed, this, [this] {
        change([this](ThemeStyle &changed) {
            changed.writtenForeground = m_foreground->color();
            changed.countedColours = m_foreground->isOn() ? changed.countedColours | 1 : changed.countedColours & ~1;
        });
    });
    connect(m_background, &ColorChoice::changed, this, [this] {
        change([this](ThemeStyle &changed) {
            changed.writtenBackground = m_background->color();
            changed.countedColours = m_background->isOn() ? changed.countedColours | 2 : changed.countedColours & ~2;
        });
    });
    connect(m_font, &QComboBox::activated, this, &StylesPage::takeFont);
    connect(m_size, &QComboBox::activated, this, [this](int index) { takeSize(m_size->itemText(index)); });
    connect(m_size->lineEdit(), &QLineEdit::textEdited, this, &StylesPage::takeSize);
    // Something that is no size is not taken: the size in use comes back.
    connect(m_size->lineEdit(), &QLineEdit::editingFinished, this, &StylesPage::showStyle);
    connect(m_bold, &QCheckBox::toggled, this, [this](bool isOn) { takeBits(boldBit, isOn); });
    connect(m_italic, &QCheckBox::toggled, this, [this](bool isOn) { takeBits(italicBit, isOn); });
    connect(m_underline, &QCheckBox::toggled, this, [this](bool isOn) { takeBits(underlineBit, isOn); });
    for (QCheckBox *box : m_all)
        connect(box, &QCheckBox::toggled, this, &StylesPage::takeAll);
    connect(&m_styler, &TextStyler::themeChanged, this, &StylesPage::showNotice);
}

QString StylesPage::themeName() const
{
    return m_themes->currentData().toString();
}

const std::vector<ThemeStyle> &StylesPage::styles()
{
    const int language = m_languages->currentData().toInt();
    return language == globalStyles ? theme().globals : theme().lexers[static_cast<std::size_t>(language)].styles;
}

void StylesPage::fillLanguages()
{
    m_languages->clear();
    m_languages->addItem(QCoreApplication::translate("Settings", "Global Styles"), globalStyles);
    const std::vector<LexerTheme> &lexers = theme().lexers;
    for (std::size_t index = 0; index < lexers.size(); ++index) {
        if (lexers[index].styles.empty())
            continue;
        m_languages->addItem(lexers[index].description.isEmpty() ? lexers[index].name : lexers[index].description, static_cast<int>(index));
        m_languages->setItemData(m_languages->count() - 1, lexers[index].name, Qt::UserRole + 1);
        if (lexers[index].name == searchResult)  // comes with Find in Files
            enableItem(m_languages, m_languages->count() - 1, false);
    }
    fillStyles();
}

void StylesPage::fillStyles()
{
    m_styles->clear();
    const bool isGlobal = m_languages->currentData().toInt() == globalStyles;
    for (const ThemeStyle &style : styles()) {
        m_styles->addItem(style.name);
        if (isGlobal && !isUsed(style.name))
            enableItem(m_styles, m_styles->count() - 1, false);
    }
    showStyle();
    showNotice();
}

void StylesPage::showLanguage(const QString &name)
{
    m_languages->setCurrentIndex(std::max(0, name.isEmpty() ? 0 : m_languages->findData(name, Qt::UserRole + 1)));
    fillStyles();
}

void StylesPage::showAgain()
{
    const QString language = m_languages->currentData(Qt::UserRole + 1).toString();
    const QString style = m_styles->currentText();
    fillLanguages();
    showLanguage(language);
    m_styles->setCurrentIndex(std::max(0, m_styles->findText(style, Qt::MatchExactly | Qt::MatchCaseSensitive)));
    showStyle();
}

void StylesPage::showStyle()
{
    const bool isDamaged = m_changes.isDamaged(themeName());
    const auto index = static_cast<std::size_t>(std::max(0, m_styles->currentIndex()));
    const ThemeStyle style = isDamaged || index >= styles().size() ? ThemeStyle() : styles()[index];
    const bool isGlobal = m_languages->currentData().toInt() == globalStyles;
    const bool isDefault = isGlobal && style.name == defaultName;
    // Only a style of the text falls back to the default style; the caret and the other named colors don't.
    const bool isTextStyle = !isGlobal || (style.id > STYLE_DEFAULT && style.id <= STYLE_LASTPREDEFINED);
    const bool canBeOff = isTextStyle || style.name == all_styles::overrideName;
    for (QWidget *each : std::initializer_list<QWidget *>{m_languages, m_styles})
        setUsable(each, !isDamaged);
    setUsable(m_foreground, style.writtenForeground.has_value());
    setUsable(m_background, style.writtenBackground.has_value());
    m_foreground->show(style.writtenForeground, (style.countedColours & 1) != 0, canBeOff);
    m_background->show(style.writtenBackground, (style.countedColours & 2) != 0, canBeOff);
    m_backgroundNote->setVisible(isDefault);
    showFont(style, isDefault);
    for (QCheckBox *box : m_all)
        box->setEnabled(!isDamaged);
}

void StylesPage::showFont(const ThemeStyle &style, bool isDefault)
{
    const ThemeStyle *base = theme().global(defaultName);
    const QSignalBlocker quietFont(m_font);
    const QSignalBlocker quietSize(m_size);
    static const QStringList families = QFontDatabase::families();
    m_font->clear();
    if (!isDefault)
        m_font->addItem(asDefault(), QString());
    for (const QString &family : families)
        m_font->addItem(family, family);
    int font = m_font->findData(isDefault && style.fontName.isEmpty() ? availableFont({}) : style.fontName, Qt::UserRole, Qt::MatchFixedString);
    if (font < 0) {
        font = isDefault ? 0 : 1;
        m_font->insertItem(font, QCoreApplication::translate("Settings", "%1 (not on this computer)").arg(style.fontName), style.fontName);
    }
    m_font->setCurrentIndex(font);
    m_size->clear();
    if (!isDefault)
        m_size->addItem(asDefault());
    for (const int size : {5, 6, 7, 8, 9, 10, 11, 12, 14, 16, 18, 20, 22, 24, 26, 28})
        m_size->addItem(QString::number(size));
    constexpr int usualSize = 10;
    const int size = style.fontSize.value_or(0);
    m_size->setCurrentText(size > 0 ? QString::number(size) : isDefault ? QString::number(usualSize) : asDefault());
    const int bits = style.fontStyle.value_or(base == nullptr ? 0 : base->fontStyle.value_or(0));
    for (const auto &[box, bit] : {std::pair(m_bold, boldBit), std::pair(m_italic, italicBit), std::pair(m_underline, underlineBit)}) {
        const QSignalBlocker quiet(box);
        box->setChecked(style.hasFont && (bits & bit) != 0);
        setUsable(box, style.hasFont);
    }
    setUsable(m_font, style.hasFont);
    setUsable(m_size, style.hasFont);
}

void StylesPage::showNotice()
{
    const QString name = themeName();
    QString text;
    if (m_changes.isDamaged(name))
        text = QCoreApplication::translate("Settings", "This theme file is damaged: %1").arg(text_themes::ownFile(name));
    else if (name != m_styler.themeInUse())
        text = QCoreApplication::translate("Settings", "This theme isn't in use now.");
    m_notice->setText(text);
    m_notice->setVisible(!text.isEmpty());
}

void StylesPage::change(const std::function<void(ThemeStyle &)> &one)
{
    TextTheme changedTheme = theme();
    const int language = m_languages->currentData().toInt();
    std::vector<ThemeStyle> &all = language == globalStyles ? changedTheme.globals : changedTheme.lexers[static_cast<std::size_t>(language)].styles;
    ThemeStyle &style = all[static_cast<std::size_t>(m_styles->currentIndex())];
    one(style);
    style.countColours();
    m_changes.change(themeName(), changedTheme);
    emit changed();
}

void StylesPage::takeFont()
{
    change([this](ThemeStyle &style) { style.fontName = m_font->currentData().toString(); });
}

void StylesPage::takeSize(const QString &typed)
{
    bool isNumber = false;
    const int size = typed.trimmed().toInt(&isNumber);
    if (isNumber ? size < smallestSize || size > largestSize : typed != asDefault())
        return;
    change([&](ThemeStyle &style) { style.fontSize = isNumber ? std::optional<int>(size) : std::nullopt; });
}

void StylesPage::takeBits(int bit, bool isOn)
{
    const ThemeStyle *base = theme().global(defaultName);
    const int before = base == nullptr ? 0 : base->fontStyle.value_or(0);
    change([&](ThemeStyle &style) {
        const int bits = style.fontStyle.value_or(before);
        style.fontStyle = isOn ? bits | bit : bits & ~bit;
    });
}

void StylesPage::showAll()
{
    const AllStyles &all = m_styler.allStyles();
    std::size_t index = 0;
    for (const bool isOn : {all.hasForeground, all.hasBackground, all.hasFont, all.hasSize, all.isBold, all.isItalic, all.isUnderlined}) {
        const QSignalBlocker quiet(m_all[index]);
        m_all[index++]->setChecked(isOn);
    }
}

void StylesPage::takeAll()
{
    const auto isOn = [this](std::size_t index) { return m_all[index]->isChecked(); };
    m_styler.setAllStyles({isOn(0), isOn(1), isOn(2), isOn(3), isOn(4), isOn(5), isOn(6)});
    emit changed();
}

bool StylesPage::hasChanges() const
{
    return m_changes.hasChanges() || m_styler.allStyles() != m_savedAll;
}

void StylesPage::save()
{
    m_savedAll = m_styler.allStyles();
    all_styles::keep(m_settings, m_savedAll);
    if (!m_changes.hasChanges())
        return;
    const QStringList failed = m_changes.save();
    showAgain();
    if (failed.isEmpty())
        return;
    CMessageBox message(CMessageBox::Critical, QCoreApplication::translate("Settings", "Styles"),
                        QCoreApplication::translate("Settings", "The theme file can't be written. Your changes are still on the page.\n\n%1").arg(failed.join(QLatin1Char('\n'))),
                        CMessageBox::Ok, window());
    message.exec();
}

void StylesPage::revert()
{
    m_changes.revert();
    m_styler.setAllStyles(m_savedAll);
    showAll();
    showAgain();
}

void StylesPage::restoreDefaults()
{
    m_changes.restore(themeName());
    m_styler.setAllStyles({});
    showAll();
    showAgain();
    emit changed();
}

bool StylesPage::canRestoreDefaults() const
{
    return ThemeChanges::hasDefault(themeName());
}

QString StylesPage::restoreDefaultsText() const
{
    return QCoreApplication::translate("Settings", "Restore the theme \"%1\"? All your changes to it go: its colors, fonts, own keywords and extensions. "
                                                   "The tick boxes of \"One value for all styles\" go off.").arg(m_themes->currentText());
}

void StylesPage::changeEvent(QEvent *event)
{
    SettingsPage::changeEvent(event);
    if (event->type() != QEvent::LanguageChange)
        return;
    for (int index = 0; index < m_themes->count(); ++index)
        m_themes->setItemText(index, text_themes::shownName(m_themes->itemData(index).toString()));
    m_languages->setItemText(0, QCoreApplication::translate("Settings", "Global Styles"));
    showStyle();
    showNotice();
}

} // namespace chrono_text
