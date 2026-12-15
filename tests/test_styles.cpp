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
#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/text_styler.h"
#include "documents/theme_file.h"
#include "main_window.h"
#include "preferences.h"
#include "settings/appearance.h"
#include "settings_pages/color_choice.h"
#include "settings_pages/styles_page.h"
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
#include <QSettings>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include <functional>
#include <memory>

// --- Version ------------------------------------------------------------
// test_styles.cpp 0.1.59

// --- Version history ----------------------------------------------------
// v0.1.59: Edit theme changes the theme in use
// v0.1.58: Initial release

using namespace chrono_text;

// Settings › Text area › Edit theme: the colors and fonts of a theme, in the user's own copy of its file.
class TestStyles : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void onlyTheChangedValuesDiffer();
    void everyShippedThemeCanBeChanged();
    void aFileOfAnyKindKeepsItsText();
    void aChangeShowsAtOnceAndDiscardTakesItBack();
    void theFirstApplyMakesACopy();
    void whatAnotherProgramChangedStays();
    void aFailedWriteLosesNothing();
    void offTakesTheColorOfTheDefaultStyle();
    void aNamedColorCannotBeOff();
    void theColorWindow();
    void theSize();
    void aFontThatIsMissing();
    void thePageFollowsTheThemeInUse();
    void twoThemesThatLookTheSame();
    void restoreDefaults();
    void aThemeOfTheUserHasNoDefault();
    void aDamagedFileIsNotWrittenOver();
    void oneValueForAllStyles();
    void whatComesLaterIsGrey();
    void theLanguageOfTheCurrentTab();
    void theFactoryResetNamesTheCopies();

private:
    StylesPage *page() const { return m_preferences->window()->findChild<StylesPage *>(); }
    CSettingsWindow *window() const { return m_preferences->window(); }
    QString folder() const { return m_folder->filePath("chrono-text/"); }
    QByteArray read(const QString &file) const;
    void write(const QString &file, const QByteArray &bytes) const;
    ScintillaEditBase *area() const { return m_window->documentTabs()->current()->textArea(); }
    int styled(int message, int style) const { return static_cast<int>(area()->send(message, static_cast<Scintilla::uptr_t>(style))); }
    void open();
    void choose(const QString &style) const;
    // Takes a theme into use for light mode.
    void use(const QString &theme) const { m_window->textStyler()->setModeThemes({theme, "DarkModeDefault.xml"}); }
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

void TestStyles::initTestCase()
{
    setUpApplication();
    QApplication::setQuitOnLastWindowClosed(false);
}

void TestStyles::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    qputenv("XDG_CONFIG_HOME", m_folder->path().toUtf8());
    QVERIFY(QDir().mkpath(folder() + "themes"));
    m_settings = std::make_unique<QSettings>(folder() + "settings.conf", QSettings::IniFormat);
    open();
}

void TestStyles::open()
{
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), QString());
    m_preferences = std::make_unique<Preferences>(*m_window, *m_appearance, *m_settings);
    m_window->documentTabs()->current()->setTextFromFile("int a; // b\n");
    m_window->documentTabs()->current()->setLanguage("cpp");
    m_window->show();
    m_preferences->open();
}

void TestStyles::cleanup()
{
    if (window() != nullptr)
        window()->closeWithoutAsking();
    m_preferences.reset();
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
    QFile::setPermissions(folder(), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    m_folder.reset();
}

QByteArray TestStyles::read(const QString &file) const
{
    QFile input(file);
    return input.open(QIODevice::ReadOnly) ? input.readAll() : QByteArray("none");
}

void TestStyles::write(const QString &file, const QByteArray &bytes) const
{
    QFile output(file);
    QVERIFY(output.open(QIODevice::WriteOnly));
    output.write(bytes);
}

void TestStyles::choose(const QString &style) const
{
    const int index = page()->styleList()->findText(style);
    QVERIFY(index >= 0);
    page()->styleList()->setCurrentIndex(index);
    emit page()->styleList()->activated(index);
}

void TestStyles::choose(ColorChoice *choice, const QColor &color) const
{
    QTimer::singleShot(0, choice, [color] {
        auto *dialog = qobject_cast<QColorDialog *>(QApplication::activeModalWidget());
        QVERIFY(dialog != nullptr);
        dialog->setCurrentColor(color);
        dialog->accept();
    });
    choice->button()->click();
}

QString TestStyles::answer(const QString &button, const std::function<void()> &action) const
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

void TestStyles::onlyTheChangedValuesDiffer()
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

void TestStyles::everyShippedThemeCanBeChanged()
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

void TestStyles::aFileOfAnyKindKeepsItsText()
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

void TestStyles::aChangeShowsAtOnceAndDiscardTakesItBack()
{
    const int before = styled(SCI_STYLEGETFORE, cppWord);
    QCOMPARE(page()->languageList()->currentText(), QString("C++"));
    choose("INSTRUCTION WORD");
    QVERIFY(!window()->applyButton()->isEnabled());
    choose(page()->textColor(), Qt::red);
    page()->italicBox()->setChecked(true);
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), red);
    QCOMPARE(styled(SCI_STYLEGETITALIC, cppWord), 1);
    QCOMPARE(styled(SCI_STYLEGETBOLD, cppWord), 1);
    QVERIFY(window()->applyButton()->isEnabled());
    QCOMPARE(read(folder() + "stylers.xml"), QByteArray("none"));
    answer("Discard", [this] { window()->close(); });
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), before);
    QCOMPARE(styled(SCI_STYLEGETITALIC, cppWord), 0);
    QCOMPARE(read(folder() + "stylers.xml"), QByteArray("none"));
}

void TestStyles::theFirstApplyMakesACopy()
{
    const QByteArray shipped = read(":/data/themes/stylers.xml");
    choose("INSTRUCTION WORD");
    choose(page()->textColor(), Qt::red);
    window()->applyButton()->click();
    QVERIFY(!window()->applyButton()->isEnabled());
    const QByteArray own = read(folder() + "stylers.xml");
    QCOMPARE(own.size(), shipped.size());
    QCOMPARE(text_themes::load("stylers.xml").lexer("cpp")->styles[2].foreground, QColor(Qt::red));
    QCOMPARE(page()->styleList()->currentText(), QString("INSTRUCTION WORD"));
    QCOMPARE(page()->textColor()->color(), QColor(Qt::red));
    // Also after the next start.
    cleanup();
    init();
    QCOMPARE(read(":/data/themes/stylers.xml"), shipped);
    write(folder() + "stylers.xml", own);
    m_preferences->window()->closeWithoutAsking();
    m_window.reset();
    m_preferences.release();  // went with its window
    open();
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), red);
}

void TestStyles::whatAnotherProgramChangedStays()
{
    write(folder() + "stylers.xml", read(":/data/themes/stylers.xml"));
    choose("INSTRUCTION WORD");
    choose(page()->textColor(), Qt::red);
    write(folder() + "stylers.xml", read(":/data/themes/stylers.xml").replace("<LexerType name=\"cpp\" desc=\"C++\" ext=\"\">", "<!-- mine --><LexerType name=\"cpp\" desc=\"C++\" ext=\"zz\">"));
    window()->applyButton()->click();
    const QByteArray own = read(folder() + "stylers.xml");
    QVERIFY(own.contains("<!-- mine --><LexerType name=\"cpp\" desc=\"C++\" ext=\"zz\">"));
    QCOMPARE(text_themes::load("stylers.xml").lexer("cpp")->styles[2].foreground, QColor(Qt::red));
}

void TestStyles::aFailedWriteLosesNothing()
{
    const QByteArray before = read(":/data/themes/stylers.xml") + "\n";
    write(folder() + "stylers.xml", before);
    QVERIFY(QFile::setPermissions(folder(), QFile::ReadOwner | QFile::ExeOwner));
    if (QFile(folder() + "probe").open(QIODevice::WriteOnly))
        QSKIP("this user can write everywhere");
    choose("INSTRUCTION WORD");
    choose(page()->textColor(), Qt::red);
    const QString text = answer("OK", [this] { window()->okButton()->click(); });
    QVERIFY(text.contains(folder() + "stylers.xml"));
    QVERIFY(window()->isVisible());
    QVERIFY(window()->applyButton()->isEnabled());
    QCOMPARE(read(folder() + "stylers.xml"), before);
    QCOMPARE(page()->textColor()->color(), QColor(Qt::red));
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), red);
    QVERIFY(QFile::setPermissions(folder(), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
    window()->okButton()->click();
    QVERIFY(window() == nullptr || !window()->isVisible());
    QCOMPARE(text_themes::load("stylers.xml").lexer("cpp")->styles[2].foreground, QColor(Qt::red));
    m_preferences->open();
}

void TestStyles::offTakesTheColorOfTheDefaultStyle()
{
    choose("INSTRUCTION WORD");
    page()->textColor()->box()->click();
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), styled(SCI_STYLEGETFORE, STYLE_DEFAULT));
    QVERIFY(!page()->textColor()->button()->isEnabled());
    page()->textColor()->box()->click();
    QVERIFY(styled(SCI_STYLEGETFORE, cppWord) != styled(SCI_STYLEGETFORE, STYLE_DEFAULT));
    QVERIFY(!page()->hasChanges());
    page()->showLanguage({});
    choose("Default Style");
    QVERIFY(!page()->textColor()->box()->isEnabled());
    QVERIFY(page()->textColor()->button()->isEnabled());
    choose("Caret colour");
    QVERIFY(!page()->textColor()->box()->isEnabled());
    QVERIFY(!page()->backgroundColor()->button()->isEnabled());
    QVERIFY(!page()->fontList()->isEnabled());
    QVERIFY(!page()->boldBox()->isEnabled());
    choose(page()->textColor(), Qt::red);
    QCOMPARE(static_cast<int>(area()->send(SCI_GETELEMENTCOLOUR, SC_ELEMENT_CARET)) & 0xFFFFFF, red);
}

void TestStyles::aNamedColorCannotBeOff()
{
    // Some themes give it a number, which is no style of the text.
    use("DarkModeDefault.xml");
    page()->showLanguage({});
    choose("Caret colour");
    QVERIFY(!page()->textColor()->box()->isEnabled());
    QVERIFY(page()->textColor()->button()->isEnabled());
    choose("Line number margin");
    QVERIFY(page()->textColor()->box()->isEnabled());
}

void TestStyles::theColorWindow()
{
    choose("INSTRUCTION WORD");
    QTimer::singleShot(0, this, [] {
        auto *dialog = qobject_cast<QColorDialog *>(QApplication::activeModalWidget());
        QVERIFY(dialog != nullptr);
        QCOMPARE(dialog->windowTitle(), QString("Text color"));
        QCOMPARE(dialog->currentColor(), QColor(Qt::blue));
        dialog->setCurrentColor(Qt::red);
        dialog->reject();
    });
    page()->textColor()->button()->click();
    QVERIFY(!page()->hasChanges());
}

void TestStyles::theSize()
{
    choose("INSTRUCTION WORD");
    QLineEdit *size = page()->sizeList()->lineEdit();
    QCOMPARE(size->text(), QString("As the default style"));
    size->selectAll();
    QTest::keyClicks(size, "33");
    QCOMPARE(styled(SCI_STYLEGETSIZE, cppWord), 33);
    QTest::keyClicks(size, "3");  // 333 is none: the last one stays
    QCOMPARE(styled(SCI_STYLEGETSIZE, cppWord), 33);
    emit size->editingFinished();
    QCOMPARE(size->text(), QString("33"));
    for (const char *typed : {"12", "13"}) {  // in the list, and not in it
        size->selectAll();
        QTest::keyClicks(size, typed);
        QTest::keyClick(size, Qt::Key_Return);
        QCOMPARE(size->text(), QString(typed));
        QCOMPARE(styled(SCI_STYLEGETSIZE, cppWord), QByteArray(typed).toInt());
        QVERIFY(window()->isVisible());
    }
    page()->sizeList()->setCurrentIndex(0);
    emit page()->sizeList()->activated(0);
    QCOMPARE(styled(SCI_STYLEGETSIZE, cppWord), styled(SCI_STYLEGETSIZE, STYLE_DEFAULT));
    QVERIFY(!page()->hasChanges());
}

void TestStyles::aFontThatIsMissing()
{
    write(folder() + "themes/Mine.xml", read(":/data/themes/stylers.xml").replace("fontName=\"Courier New\"", "fontName=\"No Such Font\""));
    window()->closeWithoutAsking();
    QTRY_VERIFY(window() == nullptr);
    m_preferences->open();
    use("Mine.xml");
    page()->showLanguage({});
    choose("Default Style");
    QCOMPARE(page()->fontList()->currentText(), QString("No Such Font (not on this computer)"));
    QCOMPARE(page()->fontList()->findText("As the default style"), -1);
    page()->boldBox()->click();
    window()->applyButton()->click();
    QVERIFY(read(folder() + "themes/Mine.xml").contains("fontName=\"No Such Font\" fontStyle=\"1\""));
}

void TestStyles::thePageFollowsTheThemeInUse()
{
    QCOMPARE(page()->themeLabel()->text(), QString("You are changing: Default"));
    QVERIFY(page()->notice()->isHidden());
    choose("INSTRUCTION WORD");
    const std::optional<QColor> before = page()->textColor()->color();
    choose(page()->textColor(), Qt::red);
    use("Monokai.xml");
    QCOMPARE(page()->themeLabel()->text(), QString("You are changing: Monokai"));
    QCOMPARE(page()->languageList()->currentText(), QString("C++"));
    QCOMPARE(page()->styleList()->currentText(), QString("INSTRUCTION WORD"));
    QVERIFY(page()->textColor()->color() != QColor(Qt::red));
    QVERIFY(styled(SCI_STYLEGETFORE, cppWord) != red);
    choose(page()->backgroundColor(), Qt::red);
    m_window->textStyler()->showDark(true);
    QCOMPARE(page()->themeLabel()->text(), QString("You are changing: DarkModeDefault"));
    QVERIFY(styled(SCI_STYLEGETBACK, cppWord) != red);
    m_window->textStyler()->showDark(false);
    use("stylers.xml");
    // The changes to both are still there, and are saved together.
    QCOMPARE(page()->textColor()->color(), QColor(Qt::red));
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), red);
    page()->save();
    QVERIFY(!page()->hasChanges());
    QCOMPARE(text_themes::load("stylers.xml").lexer("cpp")->styles[2].foreground, QColor(Qt::red));
    QCOMPARE(text_themes::load("Monokai.xml").lexer("cpp")->styles[2].background, QColor(Qt::red));
    QCOMPARE(read(folder() + "themes/DarkModeDefault.xml"), QByteArray("none"));
    // Discard takes back those of both.
    choose(page()->textColor(), Qt::green);
    use("Monokai.xml");
    choose(page()->backgroundColor(), Qt::green);
    page()->revert();
    QCOMPARE(styled(SCI_STYLEGETBACK, cppWord), red);
    use("stylers.xml");
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), red);
    QVERIFY(before != QColor(Qt::red));
}

void TestStyles::twoThemesThatLookTheSame()
{
    write(folder() + "themes/Twin.xml", read(":/data/themes/stylers.xml"));
    use("Twin.xml");
    QCOMPARE(page()->themeLabel()->text(), QString("You are changing: Twin"));
    QVERIFY(!page()->canRestoreDefaults());
    choose("INSTRUCTION WORD");
    choose(page()->textColor(), Qt::red);
    page()->save();
    QVERIFY(read(folder() + "themes/Twin.xml") != read(":/data/themes/stylers.xml"));
    QCOMPARE(read(folder() + "stylers.xml"), QByteArray("none"));
}

void TestStyles::restoreDefaults()
{
    choose("INSTRUCTION WORD");
    choose(page()->textColor(), Qt::red);
    page()->allStylesBoxes()[4]->setChecked(true);
    window()->applyButton()->click();
    const QByteArray own = read(folder() + "stylers.xml");
    window()->setCurrentSection(4);
    const QString text = answer("Restore Defaults", [this] { window()->restoreDefaultsButton()->click(); });
    QVERIFY(text.contains("Default"));
    QVERIFY(text.contains("keywords and extensions"));
    QVERIFY(styled(SCI_STYLEGETFORE, cppWord) != red);
    QVERIFY(!page()->allStylesBoxes()[4]->isChecked());
    QCOMPARE(read(folder() + "stylers.xml"), own);  // until Apply
    page()->revert();
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), red);
    QVERIFY(page()->allStylesBoxes()[4]->isChecked());
    page()->restoreDefaults();
    window()->applyButton()->click();
    QCOMPARE(read(folder() + "stylers.xml"), QByteArray("none"));
    QVERIFY(styled(SCI_STYLEGETFORE, cppWord) != red);
}

void TestStyles::aThemeOfTheUserHasNoDefault()
{
    write(folder() + "themes/Mine.xml", read(":/data/themes/Monokai.xml"));
    window()->closeWithoutAsking();
    QTRY_VERIFY(window() == nullptr);
    m_preferences->open();
    window()->setCurrentSection(4);
    QVERIFY(window()->restoreDefaultsButton()->isEnabled());
    use("Mine.xml");
    QVERIFY(!window()->restoreDefaultsButton()->isEnabled());
}

void TestStyles::aDamagedFileIsNotWrittenOver()
{
    const QByteArray damaged = read(":/data/themes/stylers.xml").left(90000);
    write(folder() + "stylers.xml", damaged);
    window()->closeWithoutAsking();
    QTRY_VERIFY(window() == nullptr);
    m_preferences->open();
    QCOMPARE(page()->notice()->text(), "This theme file is damaged: " + folder() + "stylers.xml");
    for (QWidget *each : std::initializer_list<QWidget *>{page()->languageList(), page()->styleList(), page()->textColor()->button(), page()->fontList(),
                                                        page()->boldBox(), page()->allStylesBoxes()[0]})
        QVERIFY(!each->isEnabled());
    window()->applyButton()->click();
    QCOMPARE(read(folder() + "stylers.xml"), damaged);
    page()->restoreDefaults();
    QVERIFY(page()->languageList()->isEnabled());
    QCOMPARE(read(folder() + "stylers.xml"), damaged);
    window()->applyButton()->click();
    QCOMPARE(read(folder() + "stylers.xml"), QByteArray("none"));
}

void TestStyles::oneValueForAllStyles()
{
    const int lineNumbers = styled(SCI_STYLEGETFORE, STYLE_LINENUMBER);
    const int numbersSize = styled(SCI_STYLEGETSIZE, STYLE_LINENUMBER);
    page()->showLanguage({});
    choose("Global override");
    choose(page()->backgroundColor(), Qt::red);
    QVERIFY(styled(SCI_STYLEGETBACK, cppWord) != red);  // its tick box is off
    page()->allStylesBoxes()[1]->setChecked(true);
    QCOMPARE(styled(SCI_STYLEGETBACK, cppWord), red);
    QCOMPARE(styled(SCI_STYLEGETBACK, STYLE_DEFAULT), red);
    QTest::keyClicks(page()->sizeList()->lineEdit(), "");
    page()->sizeList()->setCurrentText("22");
    emit page()->sizeList()->lineEdit()->textEdited("22");
    page()->allStylesBoxes()[3]->setChecked(true);
    QCOMPARE(styled(SCI_STYLEGETSIZE, cppWord), 22);
    QCOMPARE(styled(SCI_STYLEGETSIZE, STYLE_DEFAULT), 22);
    QCOMPARE(styled(SCI_STYLEGETFORE, STYLE_LINENUMBER), lineNumbers);
    QCOMPARE(styled(SCI_STYLEGETSIZE, STYLE_LINENUMBER), numbersSize);
    // A color that is off there: every style has that of the default style.
    page()->allStylesBoxes()[0]->setChecked(true);
    const int own = styled(SCI_STYLEGETFORE, cppWord);
    page()->textColor()->box()->click();
    QCOMPARE(styled(SCI_STYLEGETFORE, STYLE_DEFAULT), 0);
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), 0);
    QVERIFY(own != 0);
    window()->applyButton()->click();
    QVERIFY(all_styles::kept(m_settings.get()).hasSize);
    QVERIFY(!all_styles::kept(m_settings.get()).isBold);
    page()->restoreDefaults();
    QVERIFY(styled(SCI_STYLEGETBACK, cppWord) != red);
}

void TestStyles::whatComesLaterIsGrey()
{
    const auto isEnabled = [](const QComboBox *list, const QString &text) {
        return list->model()->flags(list->model()->index(list->findText(text), 0)).testFlag(Qt::ItemIsEnabled);
    };
    QVERIFY(!isEnabled(page()->languageList(), "Search result"));
    QVERIFY(isEnabled(page()->languageList(), "Python"));
    page()->showLanguage({});
    QCOMPARE(page()->styleList()->count(), 53);
    QVERIFY(isEnabled(page()->styleList(), "Default Style"));
    QVERIFY(!isEnabled(page()->styleList(), "Mark Style 1"));
    QVERIFY(!isEnabled(page()->styleList(), "Tab color 1"));
}

void TestStyles::theLanguageOfTheCurrentTab()
{
    window()->closeWithoutAsking();
    QTRY_VERIFY(window() == nullptr);
    m_window->documentTabs()->current()->setLanguage("normal");
    m_preferences->open();
    QCOMPARE(page()->languageList()->currentText(), QString("Global Styles"));
    QCOMPARE(page()->styleList()->currentText(), QString("Default Style"));
}

void TestStyles::theFactoryResetNamesTheCopies()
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

QTEST_MAIN(TestStyles)
#include "test_styles.moc"

