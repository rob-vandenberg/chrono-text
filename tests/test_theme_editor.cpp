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

#include "application_setup.h"
#include "completion/auto_completion.h"
#include "completion/completion_list.h"
#include "completion/parameter_box.h"
#include "documents/derived_styles.h"
#include "documents/file_commands.h"
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/own_parts.h"
#include "documents/text_styler.h"
#include "documents/theme_file.h"
#include "documents/theme_folder.h"
#include "highlights/text_links.h"
#include "main_window.h"
#include "marks/mark_commands.h"
#include "marks/text_marks.h"
#include "preferences.h"
#include "settings/appearance.h"
#include "settings_pages/color_choice.h"
#include "settings_pages/colors_page.h"
#include "theme_editor/c_theme_editor.h"
#include "theme_editor/style_names.h"
#include "theme_editor/theme_name_dialog.h"
#include "theme_editor/theme_page.h"
#include "theme_editor/theme_sample.h"
#include "shared/sections_window/c_search_field.h"
#include "shared/sections_window/c_settings_window.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollBar>
#include <QListView>
#include <QListWidget>
#include <QSettings>
#include <QTemporaryDir>
#include <QToolButton>
#include <QTimer>
#include <QToolTip>
#include <QtTest>

#include <functional>
#include <memory>

// --- Version ------------------------------------------------------------
// test_theme_editor.cpp 0.2.102

// --- Version history ----------------------------------------------------
// v0.2.102: Tab goes from the search field to the dropdown of the themes
// v0.2.101: A tick box for every color
// v0.2.100: The sample of the Theme Editor has margins
// v0.2.99: The parts that only our themes have
// v0.2.98: Braces and the marks can be changed
// v0.2.82: The tab colors work
// v0.2.72: The list of search results
// v0.2.69: What every sample has comes behind the parts of the language
// v0.1.68: The dropdown of the parts; larger numbers in the samples
// v0.1.65: Markdown, Dart, Zig and F#
// v0.1.64: Samples and plain names for all languages
// v0.1.63: OK, Apply and Cancel, as in the Settings window
// v0.1.62: The theme at the top right, with New, Rename and Delete; the search finds the names of parts
// v0.1.61: The user's own themes
// v0.1.60: The Theme Editor (before this version test_styles.cpp)
// v0.1.59: Edit theme changes the theme in use
// v0.1.58: Initial release

using namespace chrono_text;

// The Theme Editor: the colors and fonts of a theme, live in the tabs, in the user's own copy of its file.
class TestThemeEditor : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void onlyTheChangedValuesDiffer();
    void everyShippedThemeCanBeChanged();
    void aFileOfAnyKindKeepsItsText();
    void aChangeShowsAtOnceAndCancelTakesItBack();
    void savingMakesACopy();
    void whatAnotherProgramChangedStays();
    void aFailedWriteLosesNothing();
    void okAndApply();
    void offTakesTheColorOfNormalText();
    void ourOwnPartsKeepTheirLook();
    void ourOwnPartsShowAtOnce();
    void ourOwnPartsInTheFile();
    void bracesAndMarksShowAtOnce();
    void everyColorHasABox();
    void aColorThatIsOffShowsWhatIsThere();
    void theColorWindow();
    void aTypedSizeCountsWhenItIsComplete();
    void aFontThatIsMissing();
    void theTabsShowTheEditedTheme();
    void anotherThemeToEdit();
    void restoreDefaults();
    void aThemeOfTheUserHasNoDefault();
    void aDamagedFileIsNotWrittenOver();
    void oneValueForAllStyles();
    void theColorsOfNormalTextTakeOthersAlong();
    void aClickChoosesAPart();
    void theArrowKeysChooseAPart();
    void everySampleShowsItsLanguage();
    void everyPartHasItsOwnName();
    void htmlAroundAScript();
    void aDerivedLanguageComesIntoTheFileWhenItChanges();
    void msDosStyleShowsItsOwnFont();
    void namesOfTheLanguageMenu();
    void aNewThemeSaysWhatItCopies();
    void aPartThatTheThemeDoesNotHave();
    void theSidebar();
    void theDropdownOfTheParts();
    void aChoiceScrollsTheSample();
    void whatComesLaterIsGrey();
    void leavingTheProgramAsks();
    void theFactoryReset();
    void theFactoryResetNamesTheCopies();
    void selectedTextHasItsColors();
    void theSearchFindsParts();
    void anotherThemeKeepsThePart();
    void renaming();
    void renamingADamagedTheme();
    void saveAsNewTheme();
    void namesThatCannotBeUsed();
    void importingOneTheme();
    void importingATakenName();
    void importingSeveral();
    void whatIsNoTheme();
    void aThemeFromElsewhereDoesNoHarm();
    void exporting();
    void deletingATheme();
    void deletingADamagedTheme();

private:
    CThemeEditor *window() const { return m_preferences->themeEditor(); }
    ThemePage *page() const { return window()->currentPage(); }
    QString folder() const { return m_folder->filePath("chrono-text/"); }
    QByteArray read(const QString &file) const;
    void write(const QString &file, const QByteArray &bytes) const;
    ScintillaEditBase *area() const { return m_window->documentTabs()->current()->textArea(); }
    int styled(int message, int style) const { return static_cast<int>(area()->send(message, static_cast<Scintilla::uptr_t>(style))); }
    void open();
    // Chooses a part in the list, by its plain name.
    void choose(const QString &part) const;
    void press(const QPoint &place) const;
    // The middle of the first place of a word in the sample.
    QPoint placeOf(const QByteArray &word) const;
    QString heading() const { return page()->partList()->currentText(); }
    void reopen();
    // What the window that asks for files gives.
    void choosesFiles(const QStringList &imports, const QString &exported = {}) const;
    // Types a name in the window that asks for one and presses its button; gives the sentence there when it stays, and closes it.
    QString name(const QString &typed, const std::function<void()> &action) const;
    // Chooses the theme to edit.
    void edit(const QString &theme) const;
    void choose(ColorChoice *choice, const QColor &color) const;
    // Presses a button of the message that comes, and gives its text.
    QString answer(const QString &button, const std::function<void()> &action) const;

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
    std::unique_ptr<Preferences> m_preferences;
};

constexpr int red = 0x0000FF;  // as Scintilla has it
constexpr int cppWord = 5;     // SCE_C_WORD

void TestThemeEditor::initTestCase()
{
    setUpApplication();
    QApplication::setQuitOnLastWindowClosed(false);
}

void TestThemeEditor::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    qputenv("XDG_CONFIG_HOME", m_folder->path().toUtf8());
    QVERIFY(QDir().mkpath(folder() + "themes"));
    m_settings = std::make_unique<QSettings>(folder() + "settings.conf", QSettings::IniFormat);
    open();
}

void TestThemeEditor::open()
{
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), QString());
    m_preferences = std::make_unique<Preferences>(*m_window, *m_appearance, *m_settings);
    m_window->documentTabs()->current()->setTextFromFile("int a; // b\n");
    m_window->documentTabs()->current()->setLanguage("cpp");
    m_window->show();
    m_preferences->openThemeEditor();
}

void TestThemeEditor::cleanup()
{
    if (window() != nullptr)
        window()->closeWithoutAsking();
    if (m_preferences->window() != nullptr)
        m_preferences->window()->closeWithoutAsking();
    m_preferences.reset();
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    QFile::setPermissions(folder(), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    m_folder.reset();
}

QByteArray TestThemeEditor::read(const QString &file) const
{
    QFile input(file);
    return input.open(QIODevice::ReadOnly) ? input.readAll() : QByteArray("none");
}

void TestThemeEditor::write(const QString &file, const QByteArray &bytes) const
{
    QFile output(file);
    QVERIFY(output.open(QIODevice::WriteOnly));
    output.write(bytes);
}

void TestThemeEditor::choose(const QString &part) const
{
    QComboBox *parts = page()->partList();
    const int item = parts->findText(part, Qt::MatchExactly | Qt::MatchCaseSensitive);
    QVERIFY2(item >= 0, qPrintable(part));
    parts->setCurrentIndex(item);
    emit parts->activated(item);
}

void TestThemeEditor::edit(const QString &theme) const
{
    const int index = window()->themeList()->findData(theme);
    QVERIFY(index >= 0);
    window()->themeList()->setCurrentIndex(index);
    emit window()->themeList()->activated(index);
}

void TestThemeEditor::press(const QPoint &place) const
{
    QTest::mouseClick(page()->sample()->textArea()->viewport(), Qt::LeftButton, {}, place);
}

QPoint TestThemeEditor::placeOf(const QByteArray &word) const
{
    ScintillaEditBase *sample = page()->sample()->textArea();
    QByteArray text(static_cast<qsizetype>(sample->send(SCI_GETLENGTH)) + 1, '\0');
    sample->send(SCI_GETTEXT, static_cast<Scintilla::uptr_t>(text.size()), reinterpret_cast<Scintilla::sptr_t>(text.data()));
    const auto first = text.indexOf(word);
    const auto x = [sample](qsizetype position) { return static_cast<int>(sample->send(SCI_POINTXFROMPOSITION, 0, position)); };
    const auto y = static_cast<int>(sample->send(SCI_POINTYFROMPOSITION, 0, first));
    return first < 0 ? QPoint(-1, -1) : QPoint((x(first) + x(first + word.size())) / 2, y + static_cast<int>(sample->send(SCI_TEXTHEIGHT, 0)) / 2);
}

void TestThemeEditor::choosesFiles(const QStringList &imports, const QString &exported) const
{
    window()->setFileDialogs({[imports](QWidget *, const QString &) { return imports; }, [exported](QWidget *, const QString &) { return exported; }});
}

QString TestThemeEditor::name(const QString &typed, const std::function<void()> &action) const
{
    QString sentence;
    QTimer::singleShot(0, window(), [&] {
        auto *ask = qobject_cast<ThemeNameDialog *>(QApplication::activeModalWidget());
        QVERIFY(ask != nullptr);
        ask->field()->setText(typed);
        ask->okButton()->click();
        sentence = ask->isVisible() ? ask->problem()->text() : QString();
        if (ask->isVisible())
            ask->reject();
    });
    action();
    return sentence;
}

void TestThemeEditor::reopen()
{
    window()->closeWithoutAsking();
    QTRY_VERIFY(window() == nullptr);
    m_preferences->openThemeEditor();
}

void TestThemeEditor::choose(ColorChoice *choice, const QColor &color) const
{
    QTimer::singleShot(0, choice, [color] {
        auto *dialog = qobject_cast<QColorDialog *>(QApplication::activeModalWidget());
        QVERIFY(dialog != nullptr);
        dialog->setCurrentColor(color);
        dialog->accept();
    });
    choice->button()->click();
}

QString TestThemeEditor::answer(const QString &button, const std::function<void()> &action) const
{
    QString text;
    QTimer::singleShot(0, window(), [&] {
        QWidget *message = QApplication::activeModalWidget();
        QVERIFY(message != nullptr);
        for (const QLabel *label : message->findChildren<QLabel *>())
            text += label->text() + '\n';
        for (QPushButton *each : message->findChildren<QPushButton *>()) {
            if (each->text().remove('&') == button) {
                each->click();
                return;
            }
        }
        QFAIL("no such button");
    });
    action();
    return text;
}

void TestThemeEditor::onlyTheChangedValuesDiffer()
{
    const QByteArray before = read(":/data/themes/stylers.xml");
    const TextTheme from = *text_themes::parse(before);
    TextTheme to = from;
    ThemeStyle &word = to.lexers[12].styles[2];
    QCOMPARE(to.lexers[12].name, QString("cpp"));
    QCOMPARE(word.name, QString("INSTRUCTION WORD"));
    word.writtenForeground = QColor(0xFF, 0, 0);
    word.countedColours = 1;
    word.fontName = QString::fromUtf8("Größe & <x>");
    word.fontSize = 14;
    word.countColours();
    derived_styles::follow(to, from, QStringLiteral("cpp"));
    const std::optional<QByteArray> after = theme_file::changed(before, from, to);
    QVERIFY(after.has_value());
    QCOMPARE(*text_themes::parse(*after), to);
    const QList<QByteArray> oldLines = before.split('\n');
    const QList<QByteArray> newLines = after->split('\n');
    QCOMPARE(newLines.size(), oldLines.size());
    QByteArray changed;
    for (qsizetype line = 0; line < oldLines.size(); ++line) {
        if (oldLines[line] != newLines[line])
            changed += newLines[line];
    }
    QCOMPARE(changed.trimmed(), QByteArray("<WordsStyle name=\"INSTRUCTION WORD\" styleID=\"5\" fgColor=\"FF0000\" bgColor=\"FFFFFF\" "
                                           "fontName=\"Gr&#246;&#223;e &#38; &#60;x&#62;\" fontStyle=\"1\" fontSize=\"14\" keywordClass=\"instre1\" colorStyle=\"1\" />"));
    QCOMPARE(*theme_file::changed(*after, to, from), QByteArray(*after).replace("FF0000\" bgColor=\"FFFFFF\" fontName=\"Gr&#246;&#223;e &#38; &#60;x&#62;\" fontStyle=\"1\" fontSize=\"14\" keywordClass=\"instre1\" colorStyle=\"1\"",
                                                                              "0000FF\" bgColor=\"FFFFFF\" fontName=\"\" fontStyle=\"1\" fontSize=\"\" keywordClass=\"instre1\" colorStyle=\"3\""));
}

void TestThemeEditor::everyShippedThemeCanBeChanged()
{
    for (const QString &name : text_themes::names()) {
        const QByteArray before = read(text_themes::shippedFile(name));
        const TextTheme from = *text_themes::parse(before);
        QCOMPARE(*theme_file::changed(before, from, from), before);
        // Every style of it at once.
        TextTheme to = from;
        for (ThemeStyle &style : to.globals)
            style.fontSize = 77;
        for (LexerTheme &lexer : to.lexers) {
            for (ThemeStyle &style : lexer.styles)
                style.fontSize = 77;
        }
        const std::optional<QByteArray> after = theme_file::changed(before, from, to);
        QVERIFY2(after.has_value(), qPrintable(name));
        QCOMPARE(*text_themes::parse(*after), to);
    }
}

void TestThemeEditor::aFileOfAnyKindKeepsItsText()
{
    const QByteArray text = "<?xml version='1.0'?>\r\n<!-- <WidgetStyle name=\"A\" styleID=\"0\" fgColor=\"111111\"/> -->\n<x><GlobalStyles>"
                            "<WidgetStyle own='1>2' styleID = '0'\n\tname='A' fgColor='111111'></WidgetStyle></GlobalStyles></x>\n\n";
    const TextTheme from = *text_themes::parse(text);
    TextTheme to = from;
    to.globals[0].writtenForeground = QColor(0xAB, 0xCD, 0xEF);
    to.globals[0].fontSize = 9;
    QCOMPARE(*theme_file::changed(text, from, to), QByteArray(text).replace("'111111'", "'ABCDEF' fontSize=\"9\""));
    QVERIFY(!theme_file::changed("<x/>", from, to).has_value());
}

const QString keywords = QStringLiteral("Keywords");

void TestThemeEditor::aChangeShowsAtOnceAndCancelTakesItBack()
{
    const int before = styled(SCI_STYLEGETFORE, cppWord);
    choose(keywords);
    QVERIFY(!window()->applyButton()->isEnabled());
    choose(page()->textColor(), Qt::red);
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), red);
    QCOMPARE(static_cast<int>(page()->sample()->textArea()->send(SCI_STYLEGETFORE, cppWord)), red);
    QVERIFY(window()->applyButton()->isEnabled());
    // Cancel asks; its own Cancel changes nothing.
    const QString text = answer("Cancel", [this] { window()->cancelButton()->click(); });
    QVERIFY(text.contains("Default"));
    QVERIFY(window()->isVisible());
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), red);
    // What was saved stays.
    window()->applyButton()->click();
    QVERIFY(!window()->applyButton()->isEnabled());
    choose(page()->textColor(), Qt::green);
    page()->boldBox()->click();
    answer("Discard", [this] { QTest::keyClick(window(), Qt::Key_Escape); });
    QTRY_VERIFY(window() == nullptr);
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), red);
    QVERIFY(red != before);
    QVERIFY(!m_window->textStyler()->isEditing());
    // Without changes it only closes.
    m_preferences->openThemeEditor();
    window()->cancelButton()->click();
    QTRY_VERIFY(window() == nullptr);
}

void TestThemeEditor::ourOwnPartsKeepTheirLook()
{
    window()->showLanguage({});
    const QPalette colors = QGuiApplication::palette();
    struct Look {
        const char *part;
        QColor text;
        std::optional<QColor> background;
    };
    const TextTheme theme = text_themes::load("stylers.xml");
    const std::vector<Look> looks{
        {"Bookmark sign", QColor(0x1F, 0x5F, 0x9F), QColor(0x4A, 0x90, 0xD9)},
        {"Arrows at hidden lines", theme.textOf("Fold"), {}},
        {"Line below folded lines", theme.normalText(), {}},
        {"Links", theme.normalText(), {}},
        {"Auto-Completion list", colors.color(QPalette::Text), colors.color(QPalette::Base)},
        {"Auto-Completion list: chosen line", colors.color(QPalette::HighlightedText), colors.color(QPalette::Highlight)},
        {"Parameter box", colors.color(QPalette::WindowText), colors.color(QPalette::Window)},
        {"Parameter box: current parameter", colors.color(QPalette::WindowText), {}},
        {"Text typed with an input method", QColor(Qt::blue), {}},
    };
    for (const Look &look : looks) {
        choose(look.part);
        const bool isSign = QString(look.part) == "Bookmark sign";
        ColorChoice *text = isSign ? page()->edgeColor() : page()->textColor();
        ColorChoice *background = isSign ? page()->insideColor() : page()->backgroundColor();
        QVERIFY2(text->button()->shown() == look.text, look.part);
        QVERIFY2(text->isVisibleTo(page()) && !text->isOn(), look.part);
        QVERIFY2(background->isVisibleTo(page()) == look.background.has_value(), look.part);
        if (look.background)
            QVERIFY2(background->button()->shown() == *look.background && !background->isOn(), look.part);
        for (const QWidget *each : std::initializer_list<QWidget *>{isSign ? page()->textColor() : page()->edgeColor(), page()->fontList(), page()->sizeList(), page()->boldBox(), page()->partNote()})
            QVERIFY2(!each->isVisibleTo(page()), look.part);
    }
    QVERIFY(!window()->hasChanges());
}

void TestThemeEditor::ourOwnPartsShowAtOnce()
{
    window()->showLanguage({});
    const auto take = [this](const QString &part, ColorChoice *choice, const QColor &color) {
        choose(part);
        choice->box()->click();
        choose(choice, color);
    };
    m_window->documentTabs()->current()->setTextFromFile("http://a.b/c\n");
    m_window->actionFor(Command::CloneToOtherView)->trigger();  // both areas
    take("Line below folded lines", page()->textColor(), Qt::red);
    QCOMPARE(static_cast<int>(area()->send(SCI_GETELEMENTCOLOUR, SC_ELEMENT_FOLD_LINE)) & 0xFFFFFF, red);
    for (const int each : {0, 1})
        QCOMPARE(static_cast<int>(m_window->documentTabs()->textAreaIn(each)->send(SCI_GETELEMENTCOLOUR, SC_ELEMENT_FOLD_LINE)) & 0xFFFFFF, red);
    take("Text typed with an input method", page()->textColor(), Qt::red);
    for (int indicator = INDICATOR_IME; indicator <= INDICATOR_IME_MAX; ++indicator)
        QCOMPARE(styled(SCI_INDICGETFORE, indicator), red);
    QCOMPARE(styled(SCI_INDICGETSTYLE, TextLinks::letterIndicator), INDIC_HIDDEN);
    take("Links", page()->textColor(), Qt::red);
    QTRY_COMPARE(styled(SCI_INDICGETFORE, TextLinks::lineIndicator), red);
    QCOMPARE(styled(SCI_INDICGETSTYLE, TextLinks::letterIndicator), INDIC_TEXTFORE);
    QCOMPARE(styled(SCI_INDICGETFORE, TextLinks::letterIndicator), red);
    page()->textColor()->box()->click();
    QTRY_COMPARE(styled(SCI_INDICGETSTYLE, TextLinks::letterIndicator), INDIC_HIDDEN);
    take("Auto-Completion list", page()->backgroundColor(), Qt::red);
    take("Auto-Completion list: chosen line", page()->textColor(), Qt::green);
    const QWidget *list = m_window->autoCompletion()->list()->findChild<QListView *>();
    QCOMPARE(list->palette().color(QPalette::Base), QColor(Qt::red));
    QCOMPARE(list->palette().color(QPalette::HighlightedText), QColor(Qt::green));
    QCOMPARE(list->palette().color(QPalette::Text), QGuiApplication::palette().color(QPalette::Text));
    take("Parameter box", page()->backgroundColor(), Qt::red);
    QCOMPARE(m_window->autoCompletion()->box()->palette().color(QPalette::Window), QColor(Qt::red));
    QCOMPARE(m_window->autoCompletion()->box()->palette().color(QPalette::WindowText), QGuiApplication::palette().color(QPalette::WindowText));
}

void TestThemeEditor::ourOwnPartsInTheFile()
{
    const QByteArray shipped = read(":/data/themes/stylers.xml");
    window()->showLanguage({});
    choose("Bookmark sign");
    page()->edgeColor()->box()->click();
    QVERIFY(window()->hasChanges());
    page()->edgeColor()->box()->click();
    QVERIFY(!window()->hasChanges());  // the part is gone again
    page()->edgeColor()->box()->click();
    choose(page()->edgeColor(), Qt::red);
    window()->applyButton()->click();
    const QByteArray own = read(folder() + "stylers.xml");
    // One line more, and all others as they were.
    QByteArray line;
    QList<QByteArray> lines = own.split('\n');
    for (qsizetype index = 0; index < lines.size(); ++index) {
        if (lines[index].contains("Bookmark sign"))
            line = lines.takeAt(index--);
    }
    QCOMPARE(lines.join('\n'), shipped);
    QVERIFY2(line.contains("<WidgetStyle name=\"Bookmark sign\" styleID=\"0\" fgColor=\"FF0000\""), line.constData());
    QVERIFY2(!line.contains("bgColor"), line.constData());  // only what the user chose
    const TextTheme saved = text_themes::load("stylers.xml");
    QCOMPARE(own_parts::text(saved, own_parts::bookmarkSign), QColor(Qt::red));
    QCOMPARE(own_parts::background(saved, own_parts::bookmarkSign), QColor(0x4A, 0x90, 0xD9));
    QCOMPARE(own_parts::text(saved, own_parts::hiddenArrows), saved.textOf("Fold"));
    // A saved one switched off looks as before it was there.
    page()->edgeColor()->box()->click();
    QCOMPARE(page()->edgeColor()->color(), QColor(Qt::red));
    QCOMPARE(*page()->edgeColor()->button()->shown(), QColor(0x1F, 0x5F, 0x9F));
    window()->applyButton()->click();
    QCOMPARE(own_parts::text(text_themes::load("stylers.xml"), own_parts::bookmarkSign), QColor(0x1F, 0x5F, 0x9F));
    QVERIFY(!window()->hasChanges());
}

void TestThemeEditor::savingMakesACopy()
{
    const QByteArray shipped = read(":/data/themes/stylers.xml");
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    window()->applyButton()->click();
    const QByteArray own = read(folder() + "stylers.xml");
    QCOMPARE(own.size(), shipped.size());
    QCOMPARE(text_themes::load("stylers.xml").lexer("cpp")->styles[2].foreground, QColor(Qt::red));
    QCOMPARE(heading(), keywords);
    QCOMPARE(page()->textColor()->color(), QColor(Qt::red));
    // Also after the next start.
    cleanup();
    init();
    write(folder() + "stylers.xml", own);
    window()->closeWithoutAsking();
    m_window.reset();
    m_preferences.release();  // went with its window
    open();
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), red);
}

void TestThemeEditor::whatAnotherProgramChangedStays()
{
    write(folder() + "stylers.xml", read(":/data/themes/stylers.xml"));
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    write(folder() + "stylers.xml", read(":/data/themes/stylers.xml").replace("<LexerType name=\"cpp\" desc=\"C++\" ext=\"\">", "<!-- mine --><LexerType name=\"cpp\" desc=\"C++\" ext=\"zz\">"));
    window()->applyButton()->click();
    const QByteArray own = read(folder() + "stylers.xml");
    QVERIFY(own.contains("<!-- mine --><LexerType name=\"cpp\" desc=\"C++\" ext=\"zz\">"));
    QCOMPARE(text_themes::load("stylers.xml").lexer("cpp")->styles[2].foreground, QColor(Qt::red));
}

void TestThemeEditor::aFailedWriteLosesNothing()
{
    const QByteArray before = read(":/data/themes/stylers.xml") + "\n";
    write(folder() + "stylers.xml", before);
    QVERIFY(QFile::setPermissions(folder(), QFile::ReadOwner | QFile::ExeOwner));
    if (QFile(folder() + "probe").open(QIODevice::WriteOnly))
        QSKIP("this user can write everywhere");
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    m_window->textStyler()->setAllStyles({.isItalic = true});
    const QString text = answer("OK", [this] { window()->applyButton()->click(); });
    QVERIFY(text.contains(folder() + "stylers.xml"));
    QVERIFY(!all_styles::kept(m_settings.get()).isItalic);
    QVERIFY(window()->applyButton()->isEnabled());
    QCOMPARE(read(folder() + "stylers.xml"), before);
    QCOMPARE(page()->textColor()->color(), QColor(Qt::red));
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), red);
    QVERIFY(QFile::setPermissions(folder(), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
    answer("Save", [this] { window()->close(); });
    QTRY_VERIFY(window() == nullptr);
    QVERIFY(all_styles::kept(m_settings.get()).isItalic);
    QCOMPARE(text_themes::load("stylers.xml").lexer("cpp")->styles[2].foreground, QColor(Qt::red));
}

void TestThemeEditor::okAndApply()
{
    QCOMPARE(window()->okButton()->text(), QString("OK"));
    QCOMPARE(window()->applyButton()->text(), QString("Apply"));
    QVERIFY(!window()->okButton()->isDefault());
    // Without changes OK only closes.
    window()->okButton()->click();
    QTRY_VERIFY(window() == nullptr);
    QCOMPARE(read(folder() + "stylers.xml"), QByteArray("none"));
    m_preferences->openThemeEditor();
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    window()->applyButton()->click();
    QVERIFY(window()->isVisible());
    QCOMPARE(text_themes::load("stylers.xml").lexer("cpp")->styles[2].foreground, QColor(Qt::red));
    choose(page()->textColor(), Qt::blue);
    // A file that can't be written: the window stays, with the changes.
    const auto locked = QFile::ReadOwner | QFile::ExeOwner;
    QVERIFY(QFile::setPermissions(folder(), locked));
    if (!QFile(folder() + "probe").open(QIODevice::WriteOnly)) {
        answer("OK", [this] { window()->okButton()->click(); });
        QVERIFY(window()->isVisible());
        QVERIFY(window()->hasChanges());
    }
    QVERIFY(QFile::setPermissions(folder(), locked | QFile::WriteOwner));
    window()->okButton()->click();
    QTRY_VERIFY(window() == nullptr);
    QCOMPARE(text_themes::load("stylers.xml").lexer("cpp")->styles[2].foreground, QColor(Qt::blue));
}

void TestThemeEditor::offTakesTheColorOfNormalText()
{
    choose(keywords);
    page()->textColor()->box()->click();
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), styled(SCI_STYLEGETFORE, STYLE_DEFAULT));
    QVERIFY(!page()->textColor()->button()->isEnabled());
    page()->textColor()->box()->click();
    QVERIFY(styled(SCI_STYLEGETFORE, cppWord) != styled(SCI_STYLEGETFORE, STYLE_DEFAULT));
    QVERIFY(!window()->hasChanges());
    choose("Normal text");
    QVERIFY(page()->textColor()->box()->isHidden());  // always on
    QVERIFY(page()->textColor()->button()->isEnabled());
    window()->showLanguage({});
    choose("Caret");
    QVERIFY(page()->textColor()->button()->isVisibleTo(page()));
    // It has no other color and no font.
    for (const QWidget *each : std::initializer_list<QWidget *>{page()->backgroundColor(), page()->fontList(), page()->sizeList(), page()->boldBox()})
        QVERIFY(!each->isVisibleTo(page()));
    choose(page()->textColor(), Qt::red);
    QCOMPARE(static_cast<int>(area()->send(SCI_GETELEMENTCOLOUR, SC_ELEMENT_CARET)) & 0xFFFFFF, red);
}

// In the tab that is open already, marked before its color changes.
void TestThemeEditor::bracesAndMarksShowAtOnce()
{
    window()->showLanguage({});
    choose("Matching braces");
    choose(page()->textColor(), Qt::red);
    QCOMPARE(styled(SCI_STYLEGETFORE, STYLE_BRACELIGHT), red);
    choose("Braces without a match");
    choose(page()->backgroundColor(), Qt::red);
    QCOMPARE(styled(SCI_STYLEGETBACK, STYLE_BRACEBAD), red);
    page()->backgroundColor()->box()->click();
    QCOMPARE(styled(SCI_STYLEGETBACK, STYLE_BRACEBAD), styled(SCI_STYLEGETBACK, STYLE_DEFAULT));

    ScintillaEditBase *text = area();
    text->send(SCI_SETTEXT, 0, reinterpret_cast<Scintilla::sptr_t>("one two three four five six"));
    const text_marks::Palette before = m_window->markCommands()->palette();
    for (int kind = 1; kind <= text_marks::kinds; ++kind)
        text_marks::add(text, kind, {4 * (kind - 1), 4 * (kind - 1) + 3}, before);
    const std::vector<std::pair<int, const char *>> parts{{1, "Mark 1"}, {2, "Mark 2"}, {3, "Mark 3"}, {4, "Mark 4"}, {5, "Mark 5"}, {text_marks::ofFind, "Marked search results"}};
    int green = 100;
    for (const auto &[kind, part] : parts) {
        choose(part);
        const QColor color(200, ++green, 30);
        choose(page()->backgroundColor(), color);
        const text_marks::Shown shown = text_marks::shownAt(text, 4 * (kind - 1) + 1);
        QVERIFY2(shown.color == (color.red() | (color.green() << 8) | (color.blue() << 16)), part);
    }
}

void TestThemeEditor::everyColorHasABox()
{
    window()->showLanguage({});
    for (int item = 0; item < page()->partList()->count(); ++item) {
        const QString part = page()->partList()->itemText(item);
        if (!page()->partList()->itemData(item).isValid())
            continue;
        choose(part);
        for (ColorChoice *each : {page()->textColor(), page()->backgroundColor(), page()->edgeColor(), page()->insideColor()}) {
            if (each->isVisibleTo(page()))
                QVERIFY2(each->box()->isHidden() == (heading() == "Normal text"), qPrintable(part));
        }
    }
}

void TestThemeEditor::aColorThatIsOffShowsWhatIsThere()
{
    window()->showLanguage({});
    choose("Margin of the bookmarks");
    ColorChoice *background = page()->backgroundColor();
    const QColor own = *background->button()->shown();
    const auto canvas = [this] { return *text_themes::load("stylers.xml").global("Default Style")->writtenBackground; };
    background->box()->click();
    QVERIFY(!background->button()->isEnabled());
    QCOMPARE(*background->button()->shown(), canvas());
    QCOMPARE(background->button()->text(), canvas().name().toUpper());
    QCOMPARE(styled(SCI_GETMARGINBACKN, 1), styled(SCI_STYLEGETBACK, STYLE_DEFAULT));
    // What is behind it changes.
    choose("Normal text");
    choose(background, Qt::red);
    choose("Margin of the bookmarks");
    QCOMPARE(*background->button()->shown(), QColor(Qt::red));
    QCOMPARE(styled(SCI_GETMARGINBACKN, 1), red);
    // The color of its own stayed in the file.
    window()->applyButton()->click();
    const ThemeStyle saved = *text_themes::load("stylers.xml").global("Bookmark margin");
    QCOMPARE(*saved.writtenBackground, own);
    QVERIFY(!saved.background.has_value());
    reopen();
    choose("Margin of the bookmarks");
    QVERIFY(!page()->backgroundColor()->isOn());
    page()->backgroundColor()->box()->click();
    QCOMPARE(*page()->backgroundColor()->button()->shown(), own);
}

void TestThemeEditor::theColorWindow()
{
    choose(keywords);
    QTimer::singleShot(0, this, [] {
        auto *dialog = qobject_cast<QColorDialog *>(QApplication::activeModalWidget());
        QVERIFY(dialog != nullptr);
        QCOMPARE(dialog->windowTitle(), QString("Text color"));
        QCOMPARE(dialog->currentColor(), QColor(Qt::blue));
        dialog->setCurrentColor(Qt::red);
        dialog->reject();
    });
    page()->textColor()->button()->click();
    QVERIFY(!window()->hasChanges());
}

void TestThemeEditor::aTypedSizeCountsWhenItIsComplete()
{
    choose(keywords);
    QLineEdit *size = page()->sizeList()->lineEdit();
    QCOMPARE(size->text(), QString("Same as normal text"));
    const int before = styled(SCI_STYLEGETSIZE, cppWord);
    size->selectAll();
    QTest::keyClicks(size, "3");
    QCOMPARE(styled(SCI_STYLEGETSIZE, cppWord), before);
    QTest::keyClicks(size, "3");
    QTRY_COMPARE(styled(SCI_STYLEGETSIZE, cppWord), 33);
    for (const char *typed : {"12", "13"}) {  // in the list, and not in it
        size->selectAll();
        QTest::keyClicks(size, typed);
        QTest::keyClick(size, Qt::Key_Return);
        QCOMPARE(size->text(), QString(typed));
        QCOMPARE(styled(SCI_STYLEGETSIZE, cppWord), QByteArray(typed).toInt());
        QVERIFY(window()->isVisible());
    }
    size->selectAll();
    QTest::keyClicks(size, "133");
    QTest::keyClick(size, Qt::Key_Return);  // is none: the last one comes back
    QCOMPARE(size->text(), QString("13"));
    // Typed, and at once another part: it is of the part before.
    size->selectAll();
    QTest::keyClicks(size, "21");
    choose("Numbers");
    QCOMPARE(styled(SCI_STYLEGETSIZE, cppWord), 21);
    QCOMPARE(size->text(), QString("Same as normal text"));
    choose(keywords);
    page()->sizeList()->setCurrentIndex(0);
    emit page()->sizeList()->activated(0);
    QCOMPARE(styled(SCI_STYLEGETSIZE, cppWord), styled(SCI_STYLEGETSIZE, STYLE_DEFAULT));
    QVERIFY(!window()->hasChanges());
}

void TestThemeEditor::aFontThatIsMissing()
{
    write(folder() + "themes/Mine.xml", read(":/data/themes/stylers.xml").replace("fontName=\"Courier New\"", "fontName=\"No Such Font\""));
    reopen();
    edit("Mine.xml");
    choose("Normal text");
    QCOMPARE(page()->fontList()->currentText(), QString("No Such Font (not on this computer)"));
    QCOMPARE(page()->fontList()->findText("Same as normal text"), -1);
    page()->boldBox()->click();
    window()->applyButton()->click();
    QVERIFY(read(folder() + "themes/Mine.xml").contains("fontName=\"No Such Font\" fontStyle=\"1\""));
}

void TestThemeEditor::theTabsShowTheEditedTheme()
{
    const int inUse = styled(SCI_STYLEGETBACK, STYLE_DEFAULT);
    QCOMPARE(window()->themeList()->currentText(), QString("Default (in use now)"));
    edit("Monokai.xml");
    const int edited = styled(SCI_STYLEGETBACK, STYLE_DEFAULT);
    QVERIFY(edited != inUse);
    QCOMPARE(m_window->textStyler()->themeInUse(), QString("stylers.xml"));
    // Another theme in use, and dark: the tabs go on with the one that is edited, and the page Theme says so.
    m_preferences->open();
    const auto *themes = m_preferences->window()->findChild<ColorsPage *>();
    QVERIFY(!themes->editorNote()->isHidden());
    m_window->textStyler()->setModeThemes({"Zenburn.xml", "Bespin.xml"});
    QCOMPARE(styled(SCI_STYLEGETBACK, STYLE_DEFAULT), edited);
    QCOMPARE(window()->themeList()->itemText(window()->themeList()->findData("Zenburn.xml")), QString("Zenburn (in use now)"));
    QCOMPARE(window()->themeList()->currentText(), QString("Monokai"));
    m_window->textStyler()->showDark(true);
    QCOMPARE(styled(SCI_STYLEGETBACK, STYLE_DEFAULT), edited);
    window()->close();
    QTRY_VERIFY(window() == nullptr);
    QVERIFY(themes->editorNote()->isHidden());
    const QColor bespin = *text_themes::load("Bespin.xml").global("Default Style")->background;
    QCOMPARE(styled(SCI_STYLEGETBACK, STYLE_DEFAULT), bespin.red() | bespin.green() << 8 | bespin.blue() << 16);
}

void TestThemeEditor::anotherThemeToEdit()
{
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    answer("Cancel", [this] { edit("Monokai.xml"); });
    QCOMPARE(window()->themeList()->currentText(), QString("Default (in use now)"));
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), red);
    answer("Discard", [this] { edit("Monokai.xml"); });
    QCOMPARE(window()->themeList()->currentText(), QString("Monokai"));
    QCOMPARE(heading(), keywords);  // the same part, of this theme
    QVERIFY(page()->textColor()->color() != QColor(Qt::red));
    QCOMPARE(read(folder() + "stylers.xml"), QByteArray("none"));
    choose(page()->textColor(), Qt::red);
    answer("Save", [this] { edit("stylers.xml"); });
    QCOMPARE(text_themes::load("Monokai.xml").lexer("cpp")->styles[2].foreground, QColor(Qt::red));
    QVERIFY(styled(SCI_STYLEGETFORE, cppWord) != red);
    QVERIFY(!window()->hasChanges());
}

void TestThemeEditor::restoreDefaults()
{
    QVERIFY(!window()->restoreDefaultsButton()->isEnabled());
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    QVERIFY(window()->restoreDefaultsButton()->isEnabled());
    window()->applyButton()->click();
    const QByteArray own = read(folder() + "stylers.xml");
    const QString text = answer("Restore Defaults", [this] { window()->restoreDefaultsButton()->click(); });
    QVERIFY(text.contains("Default"));
    QVERIFY(text.contains("keywords and extensions"));
    QVERIFY(styled(SCI_STYLEGETFORE, cppWord) != red);
    QVERIFY(!window()->restoreDefaultsButton()->isEnabled());
    QCOMPARE(read(folder() + "stylers.xml"), own);  // until Save
    answer("Discard", [this] { window()->close(); });
    QTRY_VERIFY(window() == nullptr);
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), red);
    m_preferences->openThemeEditor();
    answer("Restore Defaults", [this] { window()->restoreDefaultsButton()->click(); });
    window()->applyButton()->click();
    QCOMPARE(read(folder() + "stylers.xml"), QByteArray("none"));
    QVERIFY(styled(SCI_STYLEGETFORE, cppWord) != red);
}

void TestThemeEditor::aThemeOfTheUserHasNoDefault()
{
    write(folder() + "themes/Mine.xml", read(":/data/themes/Monokai.xml"));
    reopen();
    edit("Mine.xml");
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    QVERIFY(!window()->restoreDefaultsButton()->isEnabled());
    window()->applyButton()->click();
    QVERIFY(read(folder() + "themes/Mine.xml") != read(":/data/themes/Monokai.xml"));
}

void TestThemeEditor::aDamagedFileIsNotWrittenOver()
{
    const QByteArray damaged = read(":/data/themes/stylers.xml").left(90000);
    write(folder() + "stylers.xml", damaged);
    reopen();
    QVERIFY(!page()->damagedNote()->isHidden());
    QCOMPARE(page()->damagedNote()->text(), "This theme file is damaged: " + folder() + "stylers.xml");
    for (const QWidget *each : std::initializer_list<QWidget *>{page()->textColor()->button(), page()->backgroundColor()->button(), page()->fontList(),
                                                              page()->sizeList(), page()->boldBox(), window()->applyButton()})
        QVERIFY(!each->isEnabled());
    QVERIFY(page()->fontList()->isVisibleTo(page()));
    QVERIFY(page()->textColor()->isVisibleTo(page()));
    window()->showLanguage({});
    QVERIFY(!page()->allStylesBoxes()[0]->isEnabled());
    answer("Restore Defaults", [this] { window()->restoreDefaultsButton()->click(); });
    QVERIFY(page()->damagedNote()->isHidden());
    QVERIFY(page()->fontList()->isEnabled());
    QCOMPARE(read(folder() + "stylers.xml"), damaged);
    window()->applyButton()->click();
    QCOMPARE(read(folder() + "stylers.xml"), QByteArray("none"));
}

void TestThemeEditor::oneValueForAllStyles()
{
    const int lineNumbers = styled(SCI_STYLEGETFORE, STYLE_LINENUMBER);
    const int numbersSize = styled(SCI_STYLEGETSIZE, STYLE_LINENUMBER);
    window()->showLanguage({});
    choose("One value for all styles");
    choose(page()->backgroundColor(), Qt::red);
    QVERIFY(styled(SCI_STYLEGETBACK, cppWord) != red);  // its tick box is off
    page()->allStylesBoxes()[1]->setChecked(true);
    QCOMPARE(styled(SCI_STYLEGETBACK, cppWord), red);
    QCOMPARE(styled(SCI_STYLEGETBACK, STYLE_DEFAULT), red);
    QVERIFY(page()->backgroundColor()->button()->isEnabled());  // its own value can be changed
    page()->sizeList()->setCurrentText("22");
    emit page()->sizeList()->activated(0);
    page()->allStylesBoxes()[3]->setChecked(true);
    QCOMPARE(styled(SCI_STYLEGETSIZE, cppWord), 22);
    QCOMPARE(styled(SCI_STYLEGETFORE, STYLE_LINENUMBER), lineNumbers);
    QCOMPARE(styled(SCI_STYLEGETSIZE, STYLE_LINENUMBER), numbersSize);
    // On the page of a language these are grey, and it says why.
    window()->showLanguage("cpp");
    choose(keywords);
    QVERIFY(!page()->backgroundColor()->button()->isEnabled());
    QVERIFY(!page()->sizeList()->isEnabled());
    QVERIFY(page()->textColor()->button()->isEnabled());
    QCOMPARE(page()->partNote()->text(), QString("What is grey is the same for all styles, see \"All languages\"."));
    QVERIFY(!page()->partNote()->isHidden());
    QVERIFY(!all_styles::kept(m_settings.get()).hasSize);
    window()->applyButton()->click();
    QVERIFY(all_styles::kept(m_settings.get()).hasSize);
    QVERIFY(!all_styles::kept(m_settings.get()).isBold);
    // Cancel takes a tick box back too.
    window()->showLanguage({});
    page()->allStylesBoxes()[3]->setChecked(false);
    answer("Discard", [this] { window()->close(); });
    QCOMPARE(styled(SCI_STYLEGETSIZE, cppWord), 22);
}

void TestThemeEditor::theColorsOfNormalTextTakeOthersAlong()
{
    const auto back = [this](int style) { return styled(SCI_STYLEGETBACK, style); };
    constexpr int number = 4;
    constexpr int preprocessor = 9;
    constexpr int yellow = 0x00FFFF;
    constexpr int white = 0xFFFFFF;
    QCOMPARE(back(STYLE_DEFAULT), white);
    QCOMPARE(back(preprocessor), white);
    const int lineNumbers = back(STYLE_LINENUMBER);
    choose("Numbers");
    choose(page()->backgroundColor(), Qt::yellow);
    choose("Normal text");
    choose(page()->backgroundColor(), Qt::yellow);
    QCOMPARE(back(cppWord), yellow);
    QCOMPARE(back(preprocessor), yellow);
    QCOMPARE(back(STYLE_LINENUMBER), lineNumbers);
    // One that gets its own color, and back: the others as they were, the two with their own color too.
    choose(keywords);
    choose(page()->backgroundColor(), Qt::red);
    choose("Normal text");
    choose(page()->backgroundColor(), Qt::white);
    QCOMPARE(back(preprocessor), white);
    QCOMPARE(back(cppWord), red);
    QCOMPARE(back(number), white);  // was white at the start, and yellow as the normal text just now
    // The styles of every language.
    window()->showLanguage("python");
    choose("Normal text");
    choose(page()->backgroundColor(), Qt::yellow);
    window()->applyButton()->click();
    QCOMPARE(text_themes::load("stylers.xml").lexer("html")->styles[0].background, QColor(Qt::yellow));
    // From here a style with another color keeps it.
    QCOMPARE(text_themes::load("stylers.xml").lexer("cpp")->styles[2].background, QColor(Qt::red));
}

void TestThemeEditor::aClickChoosesAPart()
{
    ScintillaEditBase *sample = page()->sample()->textArea();
    QTRY_VERIFY(sample->width() > 300);
    QCOMPARE(heading(), QString("Comments"));
    press(placeOf("return"));
    QCOMPARE(heading(), keywords);
    press(placeOf("too many points"));
    QCOMPARE(heading(), QString("Comments after //"));
    press(placeOf("starts at"));
    QCOMPARE(heading(), QString("Selected text"));
    press(QPoint(3, 40));
    QCOMPARE(heading(), QString("Line numbers"));
    press(QPoint(sample->viewport()->width() - 10, 5));
    QCOMPARE(heading(), QString("Normal text"));
    press(QPoint(sample->viewport()->width() - 10, sample->viewport()->height() - 3));
    QCOMPARE(heading(), QString("Normal text"));
    // The line with the caret: its empty part, and the caret itself.
    const QRect line = page()->sample()->placesOf({{}, 0, "Current line background colour"}).front();
    press(QPoint(line.right() - 10, line.center().y()));
    QCOMPARE(heading(), QString("Line with the caret"));
    const QRect caret = page()->sample()->placesOf({{}, 0, "Caret colour"}).front();
    press(caret.center());
    QCOMPARE(heading(), QString("Caret"));
    // Nothing in the sample can be changed.
    const auto length = sample->send(SCI_GETLENGTH);
    QTest::keyClicks(sample, "abc");
    QTest::keyClick(sample, Qt::Key_Delete);
    QCOMPARE(sample->send(SCI_GETLENGTH), length);
}

void TestThemeEditor::theArrowKeysChooseAPart()
{
    ScintillaEditBase *sample = page()->sample()->textArea();
    sample->setFocus();
    press(placeOf("return"));
    QCOMPARE(heading(), keywords);
    QTest::keyClick(sample, Qt::Key_Up);
    QCOMPARE(heading(), QString("Names"));  // points
    QTest::keyClick(sample, Qt::Key_End);
    QTest::keyClick(sample, Qt::Key_Left);
    QCOMPARE(heading(), QString("Signs and operators"));
    for (int step = 0; step < 30; ++step)
        QTest::keyClick(sample, Qt::Key_Up);
    QTest::keyClick(sample, Qt::Key_Home);
    QCOMPARE(heading(), QString("Documentation comments"));
    // The selected words stay selected, and Tab goes on.
    QVERIFY(sample->send(SCI_GETSELECTIONNSTART, 0) != sample->send(SCI_GETSELECTIONNEND, 0));
    QTest::keyClick(sample, Qt::Key_Tab);
    QVERIFY(!sample->hasFocus());
}

void TestThemeEditor::everySampleShowsItsLanguage()
{
    QStringList problems;
    int samples = 0;
    for (const LexerTheme &lexer : m_window->textStyler()->theme().lexers) {
        const QString &language = lexer.name;
        ++samples;
        window()->showLanguage(language);
        QVERIFY2(page()->sample() != nullptr, qPrintable(language));
        ScintillaEditBase *sample = page()->sample()->textArea();
        // Everything fits without scrolling down.
        QTRY_VERIFY(sample->viewport()->height() >= sample->send(SCI_GETLINECOUNT) * sample->send(SCI_TEXTHEIGHT, 0));
        // Every part has a plain name of its own, and a click on one that is seen chooses it.
        QStringList shown;
        QStringList hidden;
        for (const ThemeStyle &style : lexer.styles) {
            const ThemePart part{language, style.id, {}};
            if (language == "searchResult" && style.id == 5)
                continue;  // the selected line: the program has no use for it
            const QString name = style_names::ofLanguage(language, style.id);
            if (name.isEmpty() || shown.contains(name) || hidden.contains(name))
                problems.append(QString("%1: %2 is named \"%3\"").arg(language, style.name, name));
            const std::vector<QRect> places = page()->sample()->placesOf(part);
            (places.empty() ? hidden : shown).append(name);
            if (places.empty())
                continue;
            // Somewhere it is in view and isn't selected, and the caret isn't there.
            QPoint free(-1, -1);
            constexpr int inside = 5;
            for (const QRect &place : places) {
                for (const int x : {place.center().x(), place.left() + inside, place.right() - inside}) {
                    const QPoint point(x, place.center().y());
                    if (free.x() < 0 && sample->viewport()->rect().contains(point) && page()->sample()->partAt(point) == part)
                        free = point;
                }
            }
            if (free.x() < 0) {
                problems.append(QString("%1: no place to click on \"%2\"").arg(language, name));
                continue;
            }
            QTest::mouseClick(sample->viewport(), Qt::LeftButton, {}, free);
            if (heading() != name)
                problems.append(QString("%1: a click on \"%2\" chooses \"%3\"").arg(language, name, heading()));
        }
        // Numbers show how their digits stand next to each other.
        bool hasNumbers = false;
        bool hasLarge = false;
        for (const ThemeStyle &style : lexer.styles) {
            if (style_names::ofLanguage(language, style.id) != "Numbers")
                continue;
            hasNumbers = true;
            int digits = 0;
            for (Scintilla::sptr_t at = 0; at <= sample->send(SCI_GETLENGTH); ++at) {
                const auto place = static_cast<Scintilla::uptr_t>(at);
                const auto character = static_cast<char>(sample->send(SCI_GETCHARAT, place));
                const bool isDigit = character >= '0' && character <= '9' && sample->send(SCI_GETSTYLEINDEXAT, place) == style.id;
                if (!isDigit)
                    hasLarge = hasLarge || digits == 4 || digits == 5;
                digits = isDigit ? digits + 1 : 0;
            }
        }
        // Those of the registry have 8 digits with base 16; XML has numbers only where it is written wrong.
        if (hasNumbers && !hasLarge && language != "registry" && language != "xml")
            problems.append(language + " has no number of 4 or 5 digits");
        qInfo("%s: shown: %s; not shown: %s", qPrintable(language), qPrintable(shown.join(", ")), qPrintable(hidden.join(", ")));
        if (shown.isEmpty())
            problems.append(language + " shows nothing");
        // The marks in the file are gone, and the selected words are those between them.
        const QString file = QString::fromUtf8(read(":/data/samples/" + language + ".txt"));
        QByteArray selected(static_cast<qsizetype>(sample->send(SCI_GETSELECTIONNEND, 0) - sample->send(SCI_GETSELECTIONNSTART, 0)), '\0');
        for (qsizetype at = 0; at < selected.size(); ++at)
            selected[at] = static_cast<char>(sample->send(SCI_GETCHARAT, static_cast<Scintilla::uptr_t>(sample->send(SCI_GETSELECTIONNSTART, 0) + at)));
        QCOMPARE(QString::fromUtf8(selected), file.section(QChar(0x27E6), 1).section(QChar(0x27E7), 0, 0));
    }
    QCOMPARE(QDir(":/data/samples").entryList().size(), samples + 1);  // and plain text
    QVERIFY2(problems.isEmpty(), qPrintable(problems.join('\n')));
}

void TestThemeEditor::aDerivedLanguageComesIntoTheFileWhenItChanges()
{
    const QString file = folder() + "stylers.xml";
    const QByteArray shipped = read(":/data/themes/stylers.xml");
    const auto colorOf = [this](const QString &language, int style) { return m_window->textStyler()->theme().lexer(language)->styles[static_cast<std::size_t>(style)].foreground; };
    // It follows the language it comes from.
    window()->showLanguage("cpp");
    page()->choose({"cpp", 1, {}});
    choose(page()->textColor(), Qt::red);
    QCOMPARE(colorOf("dart", 3), QColor(Qt::red));
    QCOMPARE(colorOf("zig", 1), QColor(0, 0x80, 0));  // C++ comments after // are another part
    window()->applyButton()->click();
    QVERIFY(!read(file).contains("\"dart\""));
    // Its own change comes into the file, with the whole language.
    window()->showLanguage("dart");
    page()->choose({"dart", 3, {}});
    choose(page()->textColor(), Qt::blue);
    window()->applyButton()->click();
    const QByteArray written = read(file);
    QVERIFY(written.contains("<LexerType name=\"dart\" desc=\"Dart\" ext=\"\">"));
    QVERIFY(!written.contains("\"zig\""));
    QCOMPARE(written.count("<LexerType "), shipped.count("<LexerType ") + 1);
    QCOMPARE(text_themes::load("stylers.xml").lexer("dart")->styles[3].foreground, QColor(Qt::blue));
    // From now on it is the user's own.
    window()->showLanguage("cpp");
    page()->choose({"cpp", 1, {}});
    choose(page()->textColor(), Qt::darkGreen);
    QCOMPARE(colorOf("dart", 3), QColor(Qt::blue));
}

void TestThemeEditor::msDosStyleShowsItsOwnFont()
{
    window()->showLanguage("nfo");
    QVERIFY(!page()->fontList()->isHidden() && page()->fontList()->isEnabled());
    QVERIFY(page()->fontList()->currentText().startsWith("Lucida Console"));
    QCOMPARE(page()->sizeList()->currentText(), QString("10"));
    QVERIFY(page()->fontList()->findText("Same as normal text") < 0);
}

void TestThemeEditor::htmlAroundAScript()
{
    window()->showLanguage("javascript");
    const QString before = heading();
    ScintillaEditBase *sample = page()->sample()->textArea();
    QTRY_VERIFY(sample->viewport()->height() > 200);
    const QPoint title = placeOf("title");
    QCOMPARE(page()->sample()->partAt(title).language, QString("html"));
    QTest::mouseClick(sample->viewport(), Qt::LeftButton, {}, title);
    QCOMPARE(heading(), before);  // it chooses nothing
    QHelpEvent help(QEvent::ToolTip, title, sample->viewport()->mapToGlobal(title));
    QApplication::sendEvent(sample->viewport(), &help);
    QCOMPARE(QToolTip::text(), QString("This belongs to HTML"));
    QToolTip::hideText();
    // A change shows in a tab with HTML.
    const QString path = folder() + "page.html";
    write(path, "<script>while(1);</script>");
    Document *document = m_window->fileCommands()->openPath(path);
    QTest::mouseClick(sample->viewport(), Qt::LeftButton, {}, placeOf("function"));
    QCOMPARE(heading(), QString("Keywords"));
    choose(page()->textColor(), Qt::red);
    document->textArea()->send(SCI_COLOURISE, 0, -1);
    const auto style = document->textArea()->send(SCI_GETSTYLEINDEXAT, 8);
    QCOMPARE(static_cast<int>(document->textArea()->send(SCI_STYLEGETFORE, static_cast<Scintilla::uptr_t>(style))), 0xFF);
}

void TestThemeEditor::namesOfTheLanguageMenu()
{
    const QListWidget *list = window()->sectionList();
    const auto isThere = [list](const QString &name) { return !list->findItems(name, Qt::MatchExactly).isEmpty(); };
    for (const char *name : {"Diff", "Ada", "Shell", "Visual Basic", "MS-DOS Style", "JavaScript (embedded)"})
        QVERIFY2(isThere(name), name);
    QVERIFY(!isThere("diff file"));
    // The search also finds the name in the theme file.
    for (const auto &[words, name] : {std::pair("diff file", "Diff"), std::pair("bash", "Shell"), std::pair("shell", "Shell"), std::pair("dos style", "MS-DOS Style")}) {
        window()->searchField()->setText(words);
        QVERIFY2(isThere(name), words);
    }
}

void TestThemeEditor::aNewThemeSaysWhatItCopies()
{
    QStringList sentences;
    QTimer::singleShot(0, this, [&sentences] {
        auto *ask = qobject_cast<ThemeNameDialog *>(QApplication::activeModalWidget());
        for (const QLabel *label : ask->findChildren<QLabel *>())
            sentences.append(label->text());
        ask->reject();
    });
    window()->newButton()->click();
    QVERIFY2(sentences.contains("Starts as a copy of Default."), qPrintable(sentences.join('|')));
}

void TestThemeEditor::everyPartHasItsOwnName()
{
    for (int section = 0; section < window()->sectionCount(); ++section) {
        window()->setCurrentSection(section);
        QSet<QString> names;
        for (int row = 0; row < page()->partList()->count(); ++row) {
            if (page()->partList()->itemData(row, Qt::AccessibleDescriptionRole).toString() == "separator")
                continue;
            const QString name = page()->partList()->itemText(row);
            QVERIFY(!name.isEmpty());
            QVERIFY2(!names.contains(name), qPrintable(window()->sectionList()->item(section)->text() + ": " + name));
            names.insert(name);
            if (page()->sample() != nullptr)
                QVERIFY2(name != name.toUpper(), qPrintable(window()->sectionList()->item(section)->text() + ": " + name));
        }
    }
}

void TestThemeEditor::aPartThatTheThemeDoesNotHave()
{
    write(folder() + "themes/Mine.xml", "<x><LexerStyles><LexerType name=\"cpp\" desc=\"C++\" ext=\"\"><WordsStyle name=\"NUMBER\" styleID=\"4\" fgColor=\"FF0000\" "
                                        "bgColor=\"FFFFFF\" fontName=\"\" fontStyle=\"0\" /></LexerType></LexerStyles><GlobalStyles><WidgetStyle name=\"Default Style\" styleID=\"32\" "
                                        "fgColor=\"000000\" bgColor=\"FFFFFF\" fontName=\"Courier New\" fontStyle=\"0\" fontSize=\"10\" /></GlobalStyles></x>");
    reopen();
    edit("Mine.xml");
    press(placeOf("return"));
    QCOMPARE(heading(), keywords);
    QCOMPARE(page()->partNote()->text(), QString("This theme has no style of its own for this part."));
    QVERIFY(!page()->textColor()->isVisibleTo(page()));
    QVERIFY(!page()->backgroundColor()->isVisibleTo(page()));
    QVERIFY(!page()->fontList()->isVisibleTo(page()));
    QVERIFY(!page()->boldBox()->isVisibleTo(page()));
    choose("Numbers");
    QVERIFY(page()->textColor()->isVisibleTo(page()));
    QVERIFY(page()->partNote()->isHidden());
    QVERIFY(page()->textColor()->button()->isEnabled());
    window()->showLanguage("python");
    choose(keywords);
    QVERIFY(!page()->textColor()->isVisibleTo(page()));
}

void TestThemeEditor::theSidebar()
{
    QListWidget *list = window()->sectionList();
    QCOMPARE(list->currentItem()->text(), QString("C++"));
    QCOMPARE(list->item(0)->text(), QString("All languages"));
    QStringList names;
    for (int row = 1; row < list->count(); ++row)
        names.append(list->item(row)->text());
    QStringList sorted = names;
    std::sort(sorted.begin(), sorted.end(), [](const QString &a, const QString &b) { return a.compare(b, Qt::CaseInsensitive) < 0; });
    QCOMPARE(names, sorted);
    QVERIFY(names.contains("Python"));
    QVERIFY(!names.contains("Search result"));
    window()->searchField()->setText("pyth");
    QCOMPARE(list->item(0)->text(), QString("Python"));
    QCOMPARE(list->currentItem()->text(), QString("Python"));
    QCOMPARE(heading(), QString("Comments"));
    window()->searchField()->clear();
    QCOMPARE(list->currentItem()->text(), QString("Python"));
    // Right of it the theme to edit, level with it; it stays when the page scrolls. Tab goes there from the search field.
    const auto middle = [this](const QWidget *each) { return each->mapTo(window(), each->rect().center()); };
    QVERIFY(std::abs(middle(window()->themeList()).y() - middle(window()->searchField()).y()) <= 1);
    QVERIFY(middle(window()->themeList()).x() > window()->searchField()->geometry().right());
    QVERIFY(middle(window()->newButton()).x() > middle(window()->themeList()).x());
    QVERIFY(middle(window()->renameButton()).x() > middle(window()->newButton()).x());
    QVERIFY(middle(window()->deleteButton()).x() > middle(window()->renameButton()).x());
    QVERIFY(!page()->isAncestorOf(window()->themeList()));
    window()->searchField()->setFocus();
    QTest::keyClick(window()->searchField(), Qt::Key_Tab);
    QCOMPARE(window()->focusWidget(), window()->themeList());
    // A change in one language stays when another one is opened.
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    window()->showLanguage("cpp");
    QVERIFY(window()->hasChanges());
    window()->showLanguage("python");
    QCOMPARE(page()->textColor()->color(), QColor(Qt::red));
    // No language: the page of all.
    window()->closeWithoutAsking();
    QTRY_VERIFY(window() == nullptr);
    m_window->documentTabs()->current()->setLanguage("normal");
    m_preferences->openThemeEditor();
    list = window()->sectionList();
    QCOMPARE(list->currentItem()->text(), QString("All languages"));
    QCOMPARE(heading(), QString("Normal text"));
}

void TestThemeEditor::theDropdownOfTheParts()
{
    const auto lists = [this] {
        QStringList shown;
        QStringList others;
        bool isAfterLine = false;
        for (int item = 0; item < page()->partList()->count(); ++item) {
            if (page()->partList()->itemData(item, Qt::AccessibleDescriptionRole).toString() == "separator")
                isAfterLine = true;
            else
                (isAfterLine ? others : shown).append(page()->partList()->itemText(item));
        }
        return std::pair(shown, others);
    };
    window()->showLanguage("python");
    const auto [shown, others] = lists();
    // In the order of their first place in the sample; what every sample has comes last.
    QCOMPARE(shown.mid(0, 3), QStringList({"Comments", "Normal text", "Keywords"}));
    const QStringList last{"Numbers", "Line numbers", "Selected text", "Line with the caret", "Caret"};
    for (int each = 1; each < last.size(); ++each)
        QVERIFY2(shown.indexOf(last[each - 1]) < shown.indexOf(last[each]), qPrintable(last[each]));
    QVERIFY(shown.indexOf("Decorators") < shown.indexOf("Names of functions"));
    QVERIFY(shown.contains("Line numbers") && shown.contains("Selected text") && shown.contains("Caret") && shown.contains("Numbers"));
    QVERIFY(!others.isEmpty());
    for (const QString &name : others)
        QVERIFY(!shown.contains(name));
    // The dropdown and the sample follow each other; the name in the theme file is the hint.
    QTRY_VERIFY(page()->sample()->textArea()->width() > 300);
    press(placeOf("return"));
    QCOMPARE(heading(), QString("Keywords"));
    QCOMPARE(page()->partList()->currentData(Qt::ToolTipRole).toString(), QString("KEYWORDS"));
    choose("Numbers");
    QVERIFY(!page()->sample()->placesOf(page()->part()).empty());
    choose(others.last());
    QVERIFY(page()->sample()->placesOf(page()->part()).empty());
    QCOMPARE(heading(), others.last());
    // The keyboard, from the sample on.
    window()->activateWindow();
    page()->sample()->textArea()->setFocus();
    QTest::keyClick(page()->sample()->textArea(), Qt::Key_Tab);
    QCOMPARE(QApplication::focusWidget(), page()->partList());
    QTest::keyClick(page()->partList(), Qt::Key_Home);
    QCOMPARE(heading(), shown.first());
    // The wheel changes it only while it has the focus.
    page()->sample()->textArea()->setFocus();
    const QPointF middle = page()->partList()->rect().center();
    QWheelEvent wheel(middle, page()->partList()->mapToGlobal(middle), {}, {0, -120}, Qt::NoButton, {}, Qt::NoScrollPhase, false);
    QApplication::sendEvent(page()->partList(), &wheel);
    QCOMPARE(heading(), shown.first());
}

void TestThemeEditor::aChoiceScrollsTheSample()
{
    window()->showLanguage("python");
    window()->resize(window()->minimumSize());
    QCoreApplication::processEvents();
    ThemeSample *sample = page()->sample();
    const QWidget *text = sample->textArea()->viewport();
    QScrollBar *bar = sample->textArea()->horizontalScrollBar();
    sample->setFixedWidth(220);  // narrower than its lines
    QCoreApplication::processEvents();
    QVERIFY(bar->maximum() > 0);
    const auto first = [&] { return sample->placesOf(page()->part()).front(); };
    for (const int from : {bar->maximum(), 0}) {
        for (const char *part : {"Keywords", "Numbers", "Caret"}) {
            bar->setValue(from);
            choose(part);
            QVERIFY2(first().left() >= 0 && first().left() < text->width(), part);
            const QPoint inWindow = text->mapTo(window(), first().center());
            const QWidget *view = page()->parentWidget()->parentWidget();
            QVERIFY2(view->rect().contains(view->mapFrom(window(), inWindow)), part);
        }
    }
}

void TestThemeEditor::whatComesLaterIsGrey()
{
    window()->showLanguage({});
    QComboBox *parts = page()->partList();
    const auto isEnabled = [parts](const QString &text) {
        return parts->model()->flags(parts->model()->index(parts->findText(text, Qt::MatchExactly), 0)).testFlag(Qt::ItemIsEnabled);
    };
    QCOMPARE(parts->count(), 63);  // with the line
    QVERIFY(isEnabled("Normal text"));
    for (const char *part : {"Matching braces", "Braces without a match", "Marked search results", "Mark 1", "Mark 2", "Mark 3", "Mark 4", "Mark 5"})
        QVERIFY2(isEnabled(part), part);
    QVERIFY(!isEnabled("Find: message"));
    QVERIFY(isEnabled("Tab color 1"));
    QVERIFY(!isEnabled("Other tabs"));
    // The colors of the part are in view at the first size of the window, which the screen of the test is too low for.
    const QWidget *view = page()->parentWidget()->parentWidget();
    constexpr int firstHeight = 820;
    const int missing = std::max(0, firstHeight - window()->height());
    for (const QCheckBox *box : page()->allStylesBoxes())
        QVERIFY(box->isVisible());
    const QCheckBox *lowest = nullptr;
    for (const QCheckBox *box : page()->findChildren<QCheckBox *>()) {
        if (box->text() == "Underline" && std::find(page()->allStylesBoxes().begin(), page()->allStylesBoxes().end(), box) == page()->allStylesBoxes().end())
            lowest = box;
    }
    QVERIFY(lowest != nullptr && lowest->isVisible());
    QTRY_VERIFY(lowest->mapTo(view, QPoint(0, lowest->height())).y() <= view->height() + missing);
}

void TestThemeEditor::leavingTheProgramAsks()
{
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    answer("Cancel", [this] { m_window->close(); });
    QVERIFY(m_window->isVisible());
    QVERIFY(window()->isVisible());
    answer("Save", [this] { m_window->close(); });
    QVERIFY(!m_window->isVisible());
    QCOMPARE(text_themes::load("stylers.xml").lexer("cpp")->styles[2].foreground, QColor(Qt::red));
}

void TestThemeEditor::theFactoryReset()
{
    // The changes to a theme of the user's own are asked about, because that theme stays.
    write(folder() + "themes/Mine.xml", read(":/data/themes/stylers.xml"));
    reopen();
    edit("Mine.xml");
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    const QString text = answer("Cancel", [this] { m_preferences->factoryReset(); });
    QVERIFY(text.contains("Mine"));
    QVERIFY(m_window->isVisible());
    QVERIFY(window()->isVisible());
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), red);
}

void TestThemeEditor::theFactoryResetNamesTheCopies()
{
    QVERIFY(text_themes::changedShipped().isEmpty());
    write(folder() + "stylers.xml", "x");
    write(folder() + "themes/Monokai.xml", "x");
    write(folder() + "themes/Mine.xml", "x");
    QStringList files = text_themes::changedShipped();
    files.sort();
    QCOMPARE(files, QStringList({folder() + "stylers.xml", folder() + "themes/Monokai.xml"}));
    QVERIFY(m_preferences->factoryResetText().contains("your changes to the themes"));
}

void TestThemeEditor::selectedTextHasItsColors()
{
    window()->showLanguage({});
    choose(style_names::ofGlobal("Selected text colour"));
    const auto isGiven = [](const ScintillaEditBase *area, int element, const QColor &color) {
        return (area->send(SCI_GETELEMENTCOLOUR, static_cast<Scintilla::uptr_t>(element)) & 0xFFFFFF) == (color.red() | color.green() << 8 | color.blue() << 16);
    };
    const ScintillaEditBase *sample = page()->sample()->textArea();
    const ScintillaEditBase *tab = m_window->documentTabs()->current()->textArea();
    const auto hasLetters = [tab] { return tab->send(SCI_GETELEMENTISSET, SC_ELEMENT_SELECTION_SECONDARY_TEXT) != 0; };
    // Also when text was selected in another window later.
    choose(page()->backgroundColor(), Qt::red);
    for (const ScintillaEditBase *area : {sample, tab})
        QVERIFY(isGiven(area, SC_ELEMENT_SELECTION_SECONDARY_BACK, Qt::red));
    // Without its box the letters keep their own colors, which isn't one color.
    QVERIFY(!page()->textColor()->isOn() && !page()->textColor()->button()->isEnabled());
    QVERIFY(page()->textColor()->button()->text().isEmpty());
    QVERIFY(page()->textColor()->box()->isEnabled());
    QVERIFY(page()->partNote()->isHidden());
    page()->textColor()->box()->click();
    QVERIFY(hasLetters() && page()->textColor()->button()->isEnabled());
    choose(page()->textColor(), Qt::blue);
    for (const ScintillaEditBase *area : {sample, tab})
        QVERIFY(isGiven(area, SC_ELEMENT_SELECTION_SECONDARY_TEXT, Qt::blue));
    window()->applyButton()->click();
    QVERIFY(!window()->hasChanges());
    // The choice is that of the program: another theme keeps it, and Cancel takes a new one back.
    edit("DarkModeDefault.xml");
    QVERIFY(hasLetters());
    page()->textColor()->box()->click();
    QVERIFY(!hasLetters() && window()->hasChanges());
    reopen();
    QVERIFY(hasLetters());
    QVERIFY(m_settings->value("editor/selected-text-own-color").toBool());
    // Nothing is left of it in Preferences.
    m_preferences->open();
    QVERIFY(m_preferences->window()->findChild<ColorsPage *>()->findChildren<QCheckBox *>().isEmpty());
}

void TestThemeEditor::theSearchFindsParts()
{
    write(folder() + "themes/Mine.xml", "<x><LexerStyles><LexerType name=\"python\" desc=\"Python\" ext=\"\"><WordsStyle name=\"NUMBER\" styleID=\"2\" fgColor=\"FF0000\" "
                                        "bgColor=\"FFFFFF\" fontName=\"\" fontStyle=\"0\" /></LexerType></LexerStyles><GlobalStyles><WidgetStyle name=\"Default Style\" styleID=\"32\" "
                                        "fgColor=\"000000\" bgColor=\"FFFFFF\" fontName=\"Courier New\" fontStyle=\"0\" fontSize=\"10\" /></GlobalStyles></x>");
    reopen();
    const QListWidget *list = window()->sectionList();
    const auto found = [list] {
        QStringList names;
        for (int row = 0; row < list->count(); ++row)
            names.append(list->item(row)->text());
        return names;
    };
    // A plain name, and the name in the theme file.
    window()->searchField()->setText("comment");
    QVERIFY(found().contains("C++"));
    QVERIFY(found().contains("Ada"));
    QVERIFY(!found().contains("All languages"));
    window()->searchField()->setText("preprocessor");
    QVERIFY(found().contains("C++"));
    QVERIFY(!found().contains("Python"));
    window()->showLanguage("cpp");
    QVERIFY(heading().contains("preprocessor", Qt::CaseInsensitive)
            || page()->partList()->currentData(Qt::ToolTipRole).toString().contains("preprocessor", Qt::CaseInsensitive));
    // Also when the language stays the same.
    window()->searchField()->setText("number");
    window()->showLanguage("cpp");
    QCOMPARE(heading(), QString("Numbers"));
    window()->searchField()->setText("instruction word");
    window()->showLanguage("cpp");
    QCOMPARE(heading(), keywords);
    // All languages has parts too, but not those of later steps. Words of the sample are not found.
    window()->searchField()->setText("caret");
    QCOMPARE(found().first(), QString("All languages"));
    QVERIFY(heading().contains("caret", Qt::CaseInsensitive));
    for (const char *part : {"Matching braces", "Braces without a match", "Marked search results", "Mark 1", "Mark 2", "Mark 3", "Mark 4", "Mark 5"}) {
        window()->searchField()->setText(part);
        QCOMPARE(found(), QStringList("All languages"));
        QCOMPARE(heading(), QString(part));
    }
    window()->searchField()->setText("Find: message");
    QCOMPARE(list->count(), 0);
    window()->searchField()->setText("too many points");
    QCOMPARE(list->count(), 0);
    // A language with the words in its own name goes first, and opens with its comments.
    window()->searchField()->setText("python");
    QCOMPARE(found().first(), QString("Python"));
    QCOMPARE(heading(), QString("Comments"));
    // Another theme has other parts.
    window()->searchField()->setText("number");
    QVERIFY(list->count() > 10);
    edit("Mine.xml");
    QTRY_COMPARE(found(), QStringList({"Dart", "F#", "Markdown", "Python", "Zig"}));  // the theme gives four languages their parts itself
    window()->showLanguage("python");
    QCOMPARE(heading(), QString("Numbers"));
}

void TestThemeEditor::anotherThemeKeepsThePart()
{
    write(folder() + "themes/Mine.xml", "<x><LexerStyles><LexerType name=\"cpp\" desc=\"C++\" ext=\"\"><WordsStyle name=\"EXTRA\" styleID=\"99\" fgColor=\"FF0000\" "
                                        "bgColor=\"FFFFFF\" fontName=\"\" fontStyle=\"0\" /></LexerType></LexerStyles><GlobalStyles><WidgetStyle name=\"Default Style\" styleID=\"32\" "
                                        "fgColor=\"000000\" bgColor=\"FFFFFF\" fontName=\"Courier New\" fontStyle=\"0\" fontSize=\"10\" /></GlobalStyles></x>");
    reopen();
    choose("Numbers");
    edit("Monokai.xml");
    QCOMPARE(window()->sectionList()->currentItem()->text(), QString("C++"));
    QCOMPARE(heading(), QString("Numbers"));
    // A part that only one theme has.
    edit("Mine.xml");
    choose("EXTRA");
    edit("Monokai.xml");
    QCOMPARE(heading(), QString("Comments"));
}

void TestThemeEditor::renaming()
{
    QVERIFY(!window()->renameButton()->isEnabled());  // a shipped theme
    QVERIFY(window()->renameButton()->toolTip().contains("can't be renamed"));
    QVERIFY(window()->deleteButton()->toolTip().contains("can't be deleted"));
    write(folder() + "themes/Mine.xml", read(":/data/themes/Monokai.xml"));
    write(folder() + "themes/Other.xml", read(":/data/themes/Monokai.xml"));
    m_settings->setValue("editor/light-mode-colors", "Mine.xml");
    m_window->textStyler()->setModeThemes({"Mine.xml", "DarkModeDefault.xml"});
    reopen();
    m_preferences->open();
    const auto *themes = m_preferences->window()->findChild<ColorsPage *>();
    edit("Mine.xml");
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    const auto problem = [this](const QString &typed) { return name(typed, [this] { window()->renameButton()->click(); }); };
    QCOMPARE(problem("other"), QString("There is already a theme with this name."));
    QCOMPARE(problem("Mine"), QString());  // the name it has
    QVERIFY(QFileInfo::exists(folder() + "themes/Mine.xml"));
    QCOMPARE(problem("mine"), QString());
    QVERIFY(QFileInfo::exists(folder() + "themes/mine.xml"));
    QCOMPARE(problem("Sea"), QString());
    QVERIFY(QFileInfo::exists(folder() + "themes/Sea.xml"));
    QVERIFY(!QFileInfo::exists(folder() + "themes/mine.xml"));
    // It stays in use, and the unsaved change stays.
    QCOMPARE(window()->themeList()->currentText(), QString("Sea (in use now)"));
    QCOMPARE(m_window->textStyler()->themeInUse(), QString("Sea.xml"));
    QCOMPARE(m_settings->value("editor/light-mode-colors").toString(), QString("Sea.xml"));
    QCOMPARE(themes->lightList()->currentText(), QString("Sea"));
    QVERIFY(!themes->hasChanges());
    QVERIFY(window()->hasChanges());
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), red);
    window()->applyButton()->click();
    QVERIFY(!window()->hasChanges());
    QCOMPARE(text_themes::load("Sea.xml").lexer("cpp")->styles[2].foreground, QColor(Qt::red));
    QVERIFY(!QFileInfo::exists(folder() + "themes/Mine.xml"));
    // The sentence that says where to choose a new theme stays, also when the file can't be renamed.
    name("New", [this] { window()->newButton()->click(); });
    QCOMPARE(problem("Newer"), QString());
    QCOMPARE(window()->themeList()->currentText(), QString("Newer"));
    QVERIFY(!window()->newThemeNote()->isHidden());
    QVERIFY(QFile::remove(folder() + "themes/Newer.xml"));
    QString told;
    QTimer::singleShot(0, window(), [&] {
        auto *ask = qobject_cast<ThemeNameDialog *>(QApplication::activeModalWidget());
        QVERIFY(ask != nullptr);
        ask->field()->setText("Newest");
        QTimer::singleShot(0, window(), [&] {
            auto *message = qobject_cast<QDialog *>(QApplication::activeModalWidget());
            for (const QLabel *label : message->findChildren<QLabel *>())
                told += label->text();
            message->reject();
        });
        ask->okButton()->click();
    });
    window()->renameButton()->click();
    QVERIFY(told.contains(folder() + "themes/Newer.xml"));
    QCOMPARE(window()->edited().name(), QString("Newer.xml"));
    QVERIFY(!window()->newThemeNote()->isHidden());
}

void TestThemeEditor::renamingADamagedTheme()
{
    write(folder() + "themes/Mine.xml", "<x");
    reopen();
    edit("Mine.xml");
    QCOMPARE(name("Sea", [this] { window()->renameButton()->click(); }), QString());
    QCOMPARE(window()->themeList()->currentText(), QString("Sea"));
    QVERIFY(!page()->damagedNote()->isHidden());
    QVERIFY(page()->damagedNote()->text().contains("Sea.xml"));
    QCOMPARE(read(folder() + "themes/Sea.xml"), QByteArray("<x"));
}

void TestThemeEditor::saveAsNewTheme()
{
    m_preferences->open();
    const auto *themes = m_preferences->window()->findChild<ColorsPage *>();
    QVERIFY(window()->newThemeNote()->isHidden());
    QVERIFY(!window()->deleteButton()->isEnabled());  // a shipped theme
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    QCOMPARE(name("My theme ", [this] { window()->newButton()->click(); }), QString());
    // It is the one that is edited now, the tabs show it, and the one it came from is as it was.
    QCOMPARE(window()->themeList()->currentText(), QString("My theme"));
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), red);
    QVERIFY(!window()->hasChanges());
    QVERIFY(window()->deleteButton()->isEnabled());
    QCOMPARE(text_themes::load("My theme.xml").lexer("cpp")->styles[2].foreground, QColor(Qt::red));
    QCOMPARE(read(folder() + "stylers.xml"), QByteArray("none"));
    QCOMPARE(m_window->textStyler()->themeInUse(), QString("stylers.xml"));
    // Where to choose it stands there, and it can be chosen at once.
    QVERIFY(!window()->newThemeNote()->isHidden());
    QVERIFY(window()->newThemeNote()->text().contains("Preferences > Text area > Theme"));
    const int index = themes->lightList()->findText("My theme");
    QVERIFY(index > 0);
    QCOMPARE(themes->lightList()->currentText(), QString("Default"));
    themes->lightList()->setCurrentIndex(index);
    emit themes->lightList()->activated(index);
    QCOMPARE(m_window->textStyler()->themeInUse(), QString("My theme.xml"));
    QCOMPARE(themes->lightList()->currentText(), QString("My theme"));
    QVERIFY(window()->newThemeNote()->isHidden());
    QCOMPARE(window()->themeList()->currentText(), QString("My theme (in use now)"));
}

void TestThemeEditor::namesThatCannotBeUsed()
{
    const auto problem = [this](const QString &typed) { return name(typed, [this] { window()->newButton()->click(); }); };
    QCOMPARE(problem("  "), QString("Type a name."));
    QCOMPARE(problem("a/b"), QString("A name can't start with a dot or have a / in it."));
    QCOMPARE(problem(".hidden"), QString("A name can't start with a dot or have a / in it."));
    QCOMPARE(problem(QString(130, QChar(0xE9))), QString("This name is too long."));
    for (const char *taken : {"monokai", "Default", "stylers"})
        QCOMPARE(problem(taken), QString("There is already a theme with this name."));
    QCOMPARE(theme_folder::freeName("Default"), QString("Default 2"));
    QVERIFY(QDir(folder() + "themes").entryList(QDir::Files).isEmpty());
    // A folder that can't be written in: nothing is lost.
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    QVERIFY(QFile::setPermissions(folder() + "themes", QFile::ReadOwner | QFile::ExeOwner));
    if (!QFile(folder() + "themes/probe").open(QIODevice::WriteOnly)) {
        QString told;
        QTimer::singleShot(0, window(), [&] {
            auto *ask = qobject_cast<ThemeNameDialog *>(QApplication::activeModalWidget());
            QVERIFY(ask != nullptr);
            ask->field()->setText("New");
            QTimer::singleShot(0, window(), [&] {
                auto *message = qobject_cast<QDialog *>(QApplication::activeModalWidget());
                for (const QLabel *label : message->findChildren<QLabel *>())
                    told += label->text();
                message->reject();
            });
            ask->okButton()->click();
        });
        window()->newButton()->click();
        QVERIFY(told.contains(folder() + "themes/New.xml"));
        QVERIFY(window()->hasChanges());
        QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), red);
    }
    QFile::setPermissions(folder() + "themes", QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
}

void TestThemeEditor::importingOneTheme()
{
    const QByteArray text = read(":/data/themes/Monokai.xml");
    write(m_folder->filePath("Sea.xml"), text);
    choosesFiles({m_folder->filePath("Sea.xml")});
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    // The changes of the theme that is edited are asked about; Cancel imports nothing.
    answer("Cancel", [this] { window()->importButton()->click(); });
    QVERIFY(window()->hasChanges());
    QVERIFY(!text_themes::names().contains("Sea.xml"));
    answer("Discard", [this] { window()->importButton()->click(); });
    QCOMPARE(read(folder() + "themes/Sea.xml"), text);
    QCOMPARE(window()->themeList()->currentText(), QString("Sea"));
    QVERIFY(!window()->newThemeNote()->isHidden());
    const QColor back = *text_themes::load("Monokai.xml").global("Default Style")->background;
    QCOMPARE(styled(SCI_STYLEGETBACK, STYLE_DEFAULT), back.red() | back.green() << 8 | back.blue() << 16);
    // Cancelled: nothing.
    choosesFiles({});
    window()->importButton()->click();
    QCOMPARE(window()->themeList()->currentText(), QString("Sea"));
}

void TestThemeEditor::importingATakenName()
{
    // The name of the theme that is edited, which came with the program.
    const QByteArray text = read(":/data/themes/Monokai.xml");
    write(m_folder->filePath("default.xml"), text);
    choosesFiles({m_folder->filePath("default.xml")});
    const QString question = answer("Cancel", [this] { window()->importButton()->click(); });
    QVERIFY(question.contains("\"Default\""));
    QVERIFY(question.contains("Restore Defaults"));
    QVERIFY(question.contains("Delete All Settings"));
    QCOMPARE(read(folder() + "stylers.xml"), QByteArray("none"));
    answer("Replace", [this] { window()->importButton()->click(); });
    QCOMPARE(read(folder() + "stylers.xml"), text);
    QCOMPARE(window()->themeList()->currentText(), QString("Default (in use now)"));
    QVERIFY(window()->newThemeNote()->isHidden());  // it is in use already
    QVERIFY(window()->restoreDefaultsButton()->isEnabled());
    const QColor back = *text_themes::load("Monokai.xml").global("Default Style")->background;
    const int shown = back.red() | back.green() << 8 | back.blue() << 16;
    QCOMPARE(styled(SCI_STYLEGETBACK, STYLE_DEFAULT), shown);
    answer("Restore Defaults", [this] { window()->restoreDefaultsButton()->click(); });
    window()->applyButton()->click();
    QCOMPARE(read(folder() + "stylers.xml"), QByteArray("none"));
    QVERIFY(styled(SCI_STYLEGETBACK, STYLE_DEFAULT) != shown);
    // Another name, for one of the user's own.
    write(folder() + "themes/Sea.xml", text);
    write(m_folder->filePath("Sea.xml"), read(":/data/themes/Zenburn.xml"));
    choosesFiles({m_folder->filePath("Sea.xml")});
    QTimer::singleShot(0, window(), [this] {
        QWidget *message = QApplication::activeModalWidget();
        QVERIFY(message != nullptr);
        QTimer::singleShot(0, window(), [] {
            auto *ask = qobject_cast<ThemeNameDialog *>(QApplication::activeModalWidget());
            QVERIFY(ask != nullptr);
            QCOMPARE(ask->name(), QString("Sea 2"));
            ask->okButton()->click();
        });
        for (QPushButton *each : message->findChildren<QPushButton *>()) {
            if (each->text().remove('&') == "Other Name...")
                each->click();
        }
    });
    window()->importButton()->click();
    QCOMPARE(read(folder() + "themes/Sea.xml"), text);
    QCOMPARE(read(folder() + "themes/Sea 2.xml"), read(":/data/themes/Zenburn.xml"));
    QCOMPARE(window()->themeList()->currentText(), QString("Sea 2"));
}

void TestThemeEditor::importingSeveral()
{
    for (const char *file : {"One.xml", "Two.xml"})
        write(m_folder->filePath(file), read(":/data/themes/Zenburn.xml"));
    write(m_folder->filePath("Three.xml"), "<x/>");
    choosesFiles({m_folder->filePath("One.xml"), m_folder->filePath("Three.xml"), m_folder->filePath("Two.xml")});
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    const QString told = answer("OK", [this] { window()->importButton()->click(); });
    QVERIFY(told.contains("Three.xml: is no theme"));
    QVERIFY(!told.contains("One.xml"));
    // The edited theme stays, with its changes.
    QCOMPARE(window()->themeList()->currentText(), QString("Default (in use now)"));
    QVERIFY(window()->hasChanges());
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), red);
    QVERIFY(window()->themeList()->findData("One.xml") > 0);
    QVERIFY(window()->themeList()->findData("Two.xml") > 0);
    QCOMPARE(window()->themeList()->findData("Three.xml"), -1);
}

void TestThemeEditor::whatIsNoTheme()
{
    using theme_folder::FileProblem;
    const QByteArray theme = read(":/data/themes/Monokai.xml");
    const auto problem = [this](const QByteArray &text) {
        write(m_folder->filePath("file.xml"), text);
        return theme_folder::read(m_folder->filePath("file.xml")).problem;
    };
    QCOMPARE(problem(theme), FileProblem::None);
    QCOMPARE(problem(""), FileProblem::NoTheme);
    QCOMPARE(problem("some text"), FileProblem::NoTheme);
    QCOMPARE(problem(theme.left(theme.size() / 2)), FileProblem::NoTheme);
    QCOMPARE(problem(read(":/data/langs.xml")), FileProblem::NoTheme);
    QCOMPARE(problem(QByteArray("\x89PNG\0\0<WordsStyle", 17)), FileProblem::NoTheme);
    QCOMPARE(problem(theme + QByteArray(11 * 1024 * 1024, ' ')), FileProblem::TooLarge);
    QCOMPARE(problem("<!DOCTYPE x [<!ENTITY a \"aaaaaaaaaa\"><!ENTITY b \"&a;&a;&a;&a;&a;&a;&a;&a;&a;&a;\"><!ENTITY c \"&b;&b;&b;&b;&b;&b;&b;&b;&b;&b;\">"
                     "<!ENTITY d \"&c;&c;&c;&c;&c;&c;&c;&c;&c;&c;\">]><x><WidgetStyle name=\"A\">&d;&d;&d;&d;&d;&d;&d;&d;</WidgetStyle></x>"), FileProblem::NoTheme);
    QCOMPARE(theme_folder::read(m_folder->path()).problem, FileProblem::Unreadable);
    QCOMPARE(theme_folder::read(m_folder->filePath("gone.xml")).problem, FileProblem::Unreadable);
}

void TestThemeEditor::aThemeFromElsewhereDoesNoHarm()
{
    // Numbers of styles and sizes no theme has.
    write(m_folder->filePath("Odd.xml"), "<x><LexerStyles><LexerType name=\"cpp\" desc=\"C++\" ext=\"\"><WordsStyle name=\"A\" styleID=\"2000000000\" fgColor=\"FF0000\" "
                                         "bgColor=\"FFFFFF\" fontName=\"\" /><WordsStyle name=\"B\" styleID=\"-5\" fgColor=\"FF0000\" bgColor=\"FFFFFF\" fontName=\"\" />"
                                         "<WordsStyle name=\"C\" styleID=\"5\" fgColor=\"FF0000\" bgColor=\"FFFFFF\" fontName=\"\" fontSize=\"2000000000\" /></LexerType></LexerStyles>"
                                         "<GlobalStyles><WidgetStyle name=\"Default Style\" styleID=\"32\" fgColor=\"000000\" bgColor=\"FFFFFF\" fontName=\"\" /></GlobalStyles></x>");
    choosesFiles({m_folder->filePath("Odd.xml")});
    window()->importButton()->click();
    QCOMPARE(window()->themeList()->currentText(), QString("Odd"));
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), red);
    QCOMPARE(styled(SCI_STYLEGETSIZE, cppWord), 99);
    m_window->grab();
    window()->grab();
}

void TestThemeEditor::exporting()
{
    const QString file = m_folder->filePath("Out.xml");
    choosesFiles({}, file);
    window()->exportButton()->click();
    QCOMPARE(read(file), read(":/data/themes/stylers.xml"));
    // With what isn't saved yet, which stays so.
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    window()->exportButton()->click();
    QCOMPARE(text_themes::read(file)->lexer("cpp")->styles[2].foreground, QColor(Qt::red));
    QVERIFY(window()->hasChanges());
    QCOMPARE(read(folder() + "stylers.xml"), QByteArray("none"));
    choosesFiles({}, "/proc/Out.xml");
    QVERIFY(answer("OK", [this] { window()->exportButton()->click(); }).contains("/proc/Out.xml"));
}

void TestThemeEditor::deletingATheme()
{
    write(folder() + "themes/Mine.xml", read(":/data/themes/Monokai.xml"));
    write(folder() + "themes/Other.xml", read(":/data/themes/Monokai.xml"));
    m_settings->setValue("editor/light-mode-colors", "Mine.xml");
    m_settings->setValue("editor/dark-mode-colors", "Other.xml");
    m_window->textStyler()->setModeThemes({"Mine.xml", "Other.xml"});
    reopen();
    m_preferences->open();
    const auto *themes = m_preferences->window()->findChild<ColorsPage *>();
    edit("Mine.xml");
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    const QString question = answer("Cancel", [this] { window()->deleteButton()->click(); });
    QVERIFY(question.contains("\"Mine\""));
    QVERIFY(question.contains("light mode"));
    QVERIFY(!question.contains("dark mode"));
    QVERIFY(QFileInfo::exists(folder() + "themes/Mine.xml"));
    answer("Delete Theme", [this] { window()->deleteButton()->click(); });
    QVERIFY(!QFileInfo::exists(folder() + "themes/Mine.xml"));
    QCOMPARE(m_window->textStyler()->modeThemes().light, QString("stylers.xml"));
    QCOMPARE(m_window->textStyler()->modeThemes().dark, QString("Other.xml"));
    QVERIFY(!m_settings->contains("editor/light-mode-colors"));
    QCOMPARE(m_settings->value("editor/dark-mode-colors").toString(), QString("Other.xml"));
    QCOMPARE(window()->themeList()->currentText(), QString("Default (in use now)"));
    QCOMPARE(window()->themeList()->findData("Mine.xml"), -1);
    QVERIFY(!window()->hasChanges());
    QCOMPARE(styled(SCI_STYLEGETBACK, STYLE_DEFAULT), 0xFFFFFF);
    // The page Theme, open meanwhile.
    QCOMPARE(themes->lightList()->findText("Mine"), -1);
    QCOMPARE(themes->lightList()->currentText(), QString("Default"));
    QCOMPARE(themes->darkList()->currentText(), QString("Other"));
    QVERIFY(!themes->hasChanges());
}

void TestThemeEditor::deletingADamagedTheme()
{
    write(folder() + "themes/Mine.xml", "<x");
    reopen();
    edit("Mine.xml");
    QVERIFY(!page()->damagedNote()->isHidden());
    QVERIFY(!window()->newButton()->isEnabled());
    QVERIFY(!window()->exportButton()->isEnabled());
    QVERIFY(window()->importButton()->isEnabled());
    answer("Delete Theme", [this] { window()->deleteButton()->click(); });
    QVERIFY(!QFileInfo::exists(folder() + "themes/Mine.xml"));
    QVERIFY(page()->damagedNote()->isHidden());
}

QTEST_MAIN(TestThemeEditor)
#include "test_theme_editor.moc"

