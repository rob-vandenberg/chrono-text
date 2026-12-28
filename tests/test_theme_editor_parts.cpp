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

#include "files_on_disk/shown_path.h"
#include "settings/settings_folder.h"
#include "chrono/dialog/c_window_blocker.h"
#include "chrono/import_export/c_import_export.h"
#include "theme_editor_fixture.h"

#include "import_export/reference_program.h"
#include "theme_editor/existing_theme_dialog.h"
#include "theme_editor/theme_target_dialog.h"
#include "documents/text_font.h"
#include "printing/print_settings.h"

#include "editor_themes/theme_files.h"
#include "editor_themes/theme_json.h"

#include <QDialogButtonBox>
#include <QFileDialog>
#include <QAbstractScrollArea>
#include <QSpinBox>
#include <QScrollBar>

// --- Version ------------------------------------------------------------
// test_theme_editor_parts.cpp 2.0.198

// --- Version history ----------------------------------------------------
// v2.0.198: Compare
// v2.0.196: The Theme Editor asks first for which program a theme is exported
// v2.0.187: One import and one export for every Chrono program
// v1.3.186: Every part of the text area can differ per language
// v1.3.177: The two default themes name Cascadia Mono
// v1.2.174: The first size and the font on Windows
// v1.2.173: No page scrolls sideways at any size
// v1.2.172: Also runs on Windows
// v1.2.166: The sample of all languages keeps its height when a box is ticked too
// v1.2.165: The sample of all languages keeps its height with one value for all styles too
// v1.2.164: The page of all languages needs no scroll bar either
// v1.2.162: No page of a language needs a scroll bar at the first size
// v1.2.161: The first size is 840 x 790
// v1.2.160: Files with clear names and places
// v1.2.156: A theme file is compared without the version of the program that wrote it
// v1.2.155: The themes are JSON files; XML ones are converted when they are imported; two kinds of export; the window for a new theme
// v1.0.149: MS-DOS Style shows its own font grey until it is ticked; its 10 points stay with a font of its own
// v1.0.147: MS-DOS Style's size is a number field; a size no theme has is at most 72 points
// v0.3.132: The Theme Editor starts at 840 x 790; the colors are measured with the page at the top, as it opens; Tab from the sample
// v0.2.123: The new default themes, Chrono Light and Chrono Dark
// v0.2.116: Settings › Theme has the box Only monospaced too
// v0.2.105: Every part that a sample shows is in view at the first width
// v0.2.103: Initial release (before this version in test_theme_editor.cpp)

// The Theme Editor: the parts of a theme with their sample, and the names and files of themes.
namespace {

// A theme of another program, as the program writes it when it is converted.
QByteArray converted(const QByteArray &text)
{
    return theme_json::write(*theme_files::from(text, "Mine.json"));
}

} // namespace

class TestThemeEditorParts : public ThemeEditorFixture
{
    Q_OBJECT

private slots:
    void initTestCase() { setUpProgram(); }
    void init() { start(); }
    void cleanup() { finish(); }

    void aClickChoosesAPart();
    void theArrowKeysChooseAPart();
    void everySampleShowsItsLanguage();
    void everyPartHasItsOwnName();
    void htmlAroundAScript();
    void aStandardColorGoesToEveryLanguage();
    void msDosStyleShowsItsOwnFont();
    void msDosStyleKeepsItsSizeWithAFontOfItsOwn();
    void namesOfTheLanguageMenu();
    void theWindowForANewTheme();
    void aNewThemeHasEveryBoxOff();
    void aNewThemeAsksAboutChanges();
    void aPartThatTheThemeDoesNotHave();
    void theSidebar();
    void theDropdownOfTheParts();
    void aChoiceScrollsTheSample();
    void nothingNeedsAScrollBarAtTheFirstSize();
    void theSampleOfAllLanguagesKeepsItsHeight();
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
    void everyPartCanBeOfOneLanguage();
    void aThemeCanGiveSelectedTextItsColor();
    void theFontOfMsDosStyleComesFromTheProgramsTheme();
    void eachProgramGetsItsFile_data();
    void eachProgramGetsItsFile();
    void cancelInTheExportWritesNothing();
    void deletingATheme();
    void deletingADamagedTheme();
};

void TestThemeEditorParts::aClickChoosesAPart()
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

void TestThemeEditorParts::theArrowKeysChooseAPart()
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

void TestThemeEditorParts::everySampleShowsItsLanguage()
{
    QStringList problems;
    int samples = 0;
    for (const LexerTheme &lexer : m_window->textStyler()->theme().lexers) {
        const QString &language = lexer.name;
        if (!QFile::exists(":/data/samples/" + language + ".txt"))
            continue;  // has no page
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
            const QString name = style_names::ofLanguage(language, style.id);
            if (name.isEmpty() && page()->partList()->findText(style.name) < 0)
                continue;  // no text of the language has it, so it isn't in the list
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
            const auto isInView = [&](const QRect &place) { return place.left() >= 0 && place.right() < sample->viewport()->width(); };
            if (std::none_of(places.begin(), places.end(), isInView))
                problems.append(QString("%1: \"%2\" isn't in view").arg(language, name));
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
                    hasLarge = hasLarge || ((digits == 4 || digits == 5) && sample->send(SCI_POINTXFROMPOSITION, 0, at) < sample->viewport()->width());
                digits = isDigit ? digits + 1 : 0;
            }
        }
        // Those of the registry have 8 digits with base 16; XML has numbers only where it is written wrong.
        if (hasNumbers && !hasLarge && language != "registry" && language != "xml")
            problems.append(language + " has no number of 4 or 5 digits in view");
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

void TestThemeEditorParts::aStandardColorGoesToEveryLanguage()
{
    const auto colorOf = [this](const QString &language, int number) {
        const std::vector<ThemeStyle> &styles = m_window->textStyler()->theme().lexer(language)->styles;
        return *std::find_if(styles.begin(), styles.end(), [number](const ThemeStyle &style) { return style.id == number; })->foreground;
    };
    window()->showLanguage({});
    choose("Documentation comments");
    choose(page()->textColor(), Qt::red);
    QCOMPARE(colorOf("dart", 4), QColor(Qt::red));
    QCOMPARE(colorOf("java", 3), QColor(Qt::red));
    // One language gets its own, and keeps it when the standard color changes.
    window()->showLanguage("dart");
    page()->choose({"dart", 4, {}});
    choose(page()->textColor(), Qt::blue);
    window()->applyButton()->click();
    const LayeredTheme written = *theme_json::read(read(folder() + "themes/chrono-light.json"));
    QCOMPARE(written.languages.size(), std::size_t(1));
    QCOMPARE(written.languages.at("dart").parts.size(), std::size_t(1));
    window()->showLanguage({});
    choose("Documentation comments");
    choose(page()->textColor(), Qt::darkGreen);
    QCOMPARE(colorOf("dart", 4), QColor(Qt::blue));
    QCOMPARE(colorOf("java", 3), QColor(Qt::darkGreen));
}

void TestThemeEditorParts::msDosStyleShowsItsOwnFont()
{
    window()->showLanguage("nfo");
    // Without a font of its own in the theme it shows its own grey, and ticked it starts from it.
    QVERIFY(!page()->fontList()->isHidden() && !page()->fontList()->isEnabled());
    QVERIFY(page()->fontList()->currentText().startsWith("Lucida Console"));
    QCOMPARE(page()->sizeBox()->value(), 10);
    page()->ownFontBox()->click();
    QVERIFY(page()->fontList()->isEnabled());
    QVERIFY(page()->fontList()->currentText().startsWith("Lucida Console"));
    // Its 10 points stay while it has no size of its own, also with a font of its own.
    QVERIFY(!page()->sizeBox()->isEnabled());
    QCOMPARE(page()->sizeBox()->value(), 10);
    QVERIFY(page()->fontList()->findText("Same as normal text") < 0);
}

void TestThemeEditorParts::msDosStyleKeepsItsSizeWithAFontOfItsOwn()
{
    // Normal text at 14 points, decided by the theme.
    write(folder() + "themes/Mine.json", read(":/data/editor-themes/chrono-light.json").replace("\"font\": \"Cascadia Mono\", \"size\": 10", "\"font\": \"Cascadia Mono\", \"size\": 14"));
    reopen();
    edit("Mine.json");
    TextFont decided = m_window->textStyler()->textFont();
    decided.themesDecide = true;
    m_window->textStyler()->setTextFont(decided);
    // The text area shows an MS-DOS file, so its text has MS-DOS Style.
    m_window->documentTabs()->current()->setLanguage("nfo");
    window()->showLanguage("nfo");
    QCOMPARE(page()->sizeBox()->value(), 10);
    QCOMPARE(styled(SCI_STYLEGETSIZE, STYLE_DEFAULT), 10);
    // Ticking a font of its own changes nothing on screen: the text and the grey size stay 10.
    page()->ownFontBox()->click();
    QCOMPARE(page()->sizeBox()->value(), 10);
    QVERIFY(!page()->sizeBox()->isEnabled());
    QCOMPARE(styled(SCI_STYLEGETSIZE, STYLE_DEFAULT), 10);
}

void TestThemeEditorParts::htmlAroundAScript()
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

void TestThemeEditorParts::namesOfTheLanguageMenu()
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

void TestThemeEditorParts::theWindowForANewTheme()
{
    int asked = 0;
    const auto look = [this, &asked](const QString &copied, bool isDark) {
        QTimer::singleShot(0, window(), [&asked, copied, isDark] {
            auto *ask = qobject_cast<ThemeNameDialog *>(CWindowBlocker::current());
            QVERIFY(ask != nullptr);
            ++asked;
            QCOMPARE(ask->windowTitle(), QString("New Theme"));
            QCOMPARE(ask->name(), copied + " 2");
            QCOMPARE(ask->newChoice()->text(), QString("New theme"));
            QCOMPARE(ask->copyChoice()->text(), "A copy of " + copied);
            QVERIFY(ask->newChoice()->isChecked());
            QCOMPARE(ask->isDark(), isDark);
            QVERIFY(ask->darkChoice()->isEnabled() && ask->lightChoice()->isEnabled());
            // Tab goes from the name to the choices, and then to the buttons.
            QVERIFY(QTest::qWaitForWindowActive(ask));
            QVERIFY(ask->field()->hasFocus());
            const auto height = [ask] { return ask->focusWidget()->mapTo(ask, QPoint(0, 0)).y(); };
            for (int steps = 0; steps < 5 && ask->focusWidget() != ask->okButton(); ++steps) {
                const int before = height();
                QTest::keyClick(ask->focusWidget(), Qt::Key_Tab);
                QVERIFY(height() > before);
            }
            QCOMPARE(ask->focusWidget(), ask->okButton());
            // The mode the user chose comes back after a look at the copy, which keeps that of its original.
            (isDark ? ask->lightChoice() : ask->darkChoice())->click();
            ask->copyChoice()->click();
            QVERIFY(ask->isCopy());
            QCOMPARE(ask->isDark(), isDark);
            QVERIFY(!ask->darkChoice()->isEnabled() && !ask->lightChoice()->isEnabled());
            ask->newChoice()->click();
            QVERIFY(!ask->isCopy());
            QCOMPARE(ask->isDark(), !isDark);
            QVERIFY(ask->darkChoice()->isEnabled() && ask->lightChoice()->isEnabled());
            ask->reject();
        });
        window()->newButton()->click();
    };
    look("Chrono Light", false);
    edit("Monokai.json");
    look("Monokai", true);
    QCOMPARE(asked, 2);
    QVERIFY(QDir(folder() + "themes").entryList(QDir::Files).isEmpty());
    // A file that can't be written: the message says nothing of changes, because none are left.
    QVERIFY(QFile::setPermissions(folder() + "themes", QFile::ReadOwner | QFile::ExeOwner));
    if (!QFile(folder() + "themes/probe").open(QIODevice::WriteOnly)) {
        QString told;
        QTimer::singleShot(0, window(), [&] {
            auto *ask = qobject_cast<ThemeNameDialog *>(CWindowBlocker::current());
            QVERIFY(ask != nullptr);
            QTimer::singleShot(0, window(), [&] {
                auto *message = qobject_cast<QDialog *>(CWindowBlocker::current());
                QVERIFY(message != nullptr);
                for (const QLabel *label : message->findChildren<QLabel *>())
                    told += label->text();
                message->reject();
            });
            ask->okButton()->click();
        });
        window()->newButton()->click();
        QVERIFY(told.contains("The theme file can't be written."));
        QVERIFY(!told.contains("Your changes"));
    }
    QFile::setPermissions(folder() + "themes", QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    // The windows for another name have only the name.
    write(folder() + "themes/Mine.json", read(":/data/editor-themes/Monokai.json"));
    reopen();
    edit("Mine.json");
    QTimer::singleShot(0, window(), [&asked] {
        auto *ask = qobject_cast<ThemeNameDialog *>(CWindowBlocker::current());
        QVERIFY(ask != nullptr);
        ++asked;
        QVERIFY(ask->findChildren<QRadioButton *>().isEmpty());
        ask->reject();
    });
    window()->renameButton()->click();
    QCOMPARE(asked, 3);
}

void TestThemeEditorParts::aNewThemeHasEveryBoxOff()
{
    const auto make = [this](const QString &name, bool isDark) {
        QTimer::singleShot(0, window(), [name, isDark] {
            auto *ask = qobject_cast<ThemeNameDialog *>(CWindowBlocker::current());
            QVERIFY(ask != nullptr);
            ask->field()->setText(name);
            (isDark ? ask->darkChoice() : ask->lightChoice())->click();
            ask->okButton()->click();
        });
        window()->newButton()->click();
    };
    const int languages = window()->sectionCount();
    for (const bool isDark : {true, false}) {
        const QString name = isDark ? "Night" : "Day";
        make(name, isDark);
        LayeredTheme empty;
        empty.isDark = isDark;
        const std::optional<LayeredTheme> made = theme_json::read(read(folder() + "themes/" + name + ".json"));
        QVERIFY(made.has_value());
        QVERIFY(*made == empty);
        QVERIFY(window()->edited().layers() == empty);
        QCOMPARE(window()->themeList()->currentText(), name);
        QVERIFY(!window()->newThemeNote()->isHidden());
        QVERIFY(!window()->hasChanges());
        QCOMPARE(window()->sectionCount(), languages);
        const QColor back = *layered_theme::root(isDark).general.at("Default Style").background;
        QCOMPARE(styled(SCI_STYLEGETBACK, STYLE_DEFAULT), back.red() | back.green() << 8 | back.blue() << 16);
    }
    // It is in the list of its own mode.
    m_preferences->open();
    const auto *themes = m_preferences->window()->findChild<ThemeChoicePage *>();
    QVERIFY(themes->darkList()->findText("Night") >= 0 && themes->darkList()->findText("Day") < 0);
    QVERIFY(themes->lightList()->findText("Day") >= 0 && themes->lightList()->findText("Night") < 0);
}

void TestThemeEditorParts::aNewThemeAsksAboutChanges()
{
    const auto make = [this](const QString &button) {
        QTimer::singleShot(0, window(), [this, button] {
            auto *ask = qobject_cast<ThemeNameDialog *>(CWindowBlocker::current());
            QVERIFY(ask != nullptr);
            ask->field()->setText("Empty");
            QTimer::singleShot(0, window(), [button] {
                const QWidget *message = CWindowBlocker::current();
                QVERIFY(message != nullptr);
                QCOMPARE(message->windowTitle(), QString("Unsaved changes"));
                for (QPushButton *each : message->findChildren<QPushButton *>()) {
                    if (each->text().remove('&') == button)
                        each->click();
                }
            });
            ask->okButton()->click();
        });
        window()->newButton()->click();
    };
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    make("Cancel");
    QVERIFY(window()->hasChanges());
    QCOMPARE(window()->edited().name(), QString("chrono-light.json"));
    QVERIFY(!QFileInfo::exists(folder() + "themes/Empty.json"));
    make("Save");
    QCOMPARE(window()->edited().name(), QString("Empty.json"));
    QVERIFY(!window()->hasChanges());
    QCOMPARE(text_themes::load("chrono-light.json").lexer("cpp")->styles[2].foreground, QColor(Qt::red));
}

void TestThemeEditorParts::everyPartHasItsOwnName()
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

void TestThemeEditorParts::aPartThatTheThemeDoesNotHave()
{
    write(folder() + "themes/Mine.json", converted("<x><LexerStyles><LexerType name=\"cpp\" desc=\"C++\" ext=\"\"><WordsStyle name=\"NUMBER\" styleID=\"4\" fgColor=\"FF0000\" "
                                        "bgColor=\"FFFFFF\" fontName=\"\" fontStyle=\"0\" /></LexerType></LexerStyles><GlobalStyles><WidgetStyle name=\"Default Style\" styleID=\"32\" "
                                        "fgColor=\"000000\" bgColor=\"FFFFFF\" fontName=\"Courier New\" fontStyle=\"0\" fontSize=\"10\" /></GlobalStyles></x>"));
    reopen();
    edit("Mine.json");
    press(placeOf("return"));
    QCOMPARE(heading(), keywords);
    // It has the color of the layer above, and can get one of its own.
    QVERIFY(page()->textColor()->isVisibleTo(page()) && !page()->textColor()->isOn());
    QCOMPARE(*page()->textColor()->button()->shown(), *layered_theme::root(false).standard.at(StandardColor::Keywords).text);
    QVERIFY(page()->fontList()->isVisibleTo(page()) && page()->boldBox()->isVisibleTo(page()));
    choose("Numbers");
    QVERIFY(page()->textColor()->isVisibleTo(page()));
    QVERIFY(page()->partNote()->isHidden());
    QCOMPARE(*page()->textColor()->button()->shown(), QColor(Qt::red));
    window()->showLanguage("python");
    choose(keywords);
    QVERIFY(page()->textColor()->isVisibleTo(page()) && !page()->textColor()->isOn());
}

void TestThemeEditorParts::theSidebar()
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

void TestThemeEditorParts::theDropdownOfTheParts()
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

void TestThemeEditorParts::aChoiceScrollsTheSample()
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

void TestThemeEditorParts::nothingNeedsAScrollBarAtTheFirstSize()
{
    #ifdef Q_OS_WIN
    window()->resize(854, 808);
#else
    window()->resize(854, 794);
#endif
    QStringList problems;
    QStringList languages{QString()};  // the empty one is the page of all languages
    for (const LexerTheme &lexer : m_window->textStyler()->theme().lexers) {
        if (QFile::exists(":/data/samples/" + lexer.name + ".txt"))
            languages += lexer.name;
    }
    for (const QString &language : languages) {
        window()->showLanguage(language);
        const auto *area = qobject_cast<QAbstractScrollArea *>(page()->parentWidget()->parentWidget()->parentWidget());
        QVERIFY(area != nullptr);
        QComboBox *parts = page()->partList();
        for (int item = 0; item < parts->count(); ++item) {
            if (!parts->model()->flags(parts->model()->index(item, 0)).testFlag(Qt::ItemIsEnabled))
                continue;
            parts->setCurrentIndex(item);
            emit parts->activated(item);
            QCoreApplication::processEvents();
            if (area->verticalScrollBar()->maximum() > 0 || area->horizontalScrollBar()->maximum() > 0)
                problems += QString("%1, %2: %3 below, %4 at the right").arg(language, parts->currentText()).arg(area->verticalScrollBar()->maximum()).arg(area->horizontalScrollBar()->maximum());
        }
    }
    QVERIFY2(problems.isEmpty(), qPrintable(QString::number(problems.size()) + "\n" + problems.mid(0, 40).join('\n')));
}

void TestThemeEditorParts::theSampleOfAllLanguagesKeepsItsHeight()
{
    window()->resize(854, 794);
    window()->showLanguage({});
    QComboBox *parts = page()->partList();
    const auto choose = [parts](const QString &name) {
        const int item = parts->findText(name, Qt::MatchExactly);
        parts->setCurrentIndex(item);
        emit parts->activated(item);
        QCoreApplication::processEvents();
        return item >= 0;
    };
    const ThemeSample *sample = page()->findChild<ThemeSample *>();
    QVERIFY(choose("Normal text"));
    const int height = sample->height();
    QCheckBox *forAll = page()->allStylesBoxes().front();
    // With one value for all styles a sentence stands at Normal text. The box is ticked and cleared at each of the parts.
    for (const QString &ticksAt : {QString("Comments"), QString("Normal text")}) {
        for (int time = 0; time < 2; ++time) {
            QVERIFY(choose(ticksAt));
            forAll->click();
            QCoreApplication::processEvents();
            QCOMPARE(sample->height(), height);
            for (const QString &name : {QString("Normal text"), QString("Bookmark sign"), QString("Comments")}) {
                QVERIFY2(choose(name), qPrintable(name));
                QVERIFY2(sample->height() == height, qPrintable(ticksAt + ", " + name));
            }
        }
    }
    QVERIFY(!forAll->isChecked());
}

void TestThemeEditorParts::whatComesLaterIsGrey()
{
    window()->showLanguage({});
    QComboBox *parts = page()->partList();
    const auto isEnabled = [parts](const QString &text) {
        return parts->model()->flags(parts->model()->index(parts->findText(text, Qt::MatchExactly), 0)).testFlag(Qt::ItemIsEnabled);
    };
    QCOMPARE(parts->count(), 88);  // with the line, and the 19 standard colors
    QVERIFY(isEnabled("Normal text"));
    for (const char *part : {"Matching braces", "Braces without a match", "Marked search results", "Mark 1", "Mark 2", "Mark 3", "Mark 4", "Mark 5"})
        QVERIFY2(isEnabled(part), part);
    QVERIFY(!isEnabled("Find: message"));
    QVERIFY(isEnabled("Tab color 1"));
    QVERIFY(!isEnabled("Other tabs"));
    // The colors of the part are in view at the first size of the window, which the screen of the test is too low for.
    const QWidget *view = page()->parentWidget()->parentWidget();
    constexpr int firstHeight = 794;
    const int missing = std::max(0, firstHeight - window()->height());
    for (const QCheckBox *box : page()->allStylesBoxes())
        QVERIFY(box->isVisible());
    const QCheckBox *lowest = nullptr;
    for (const QCheckBox *box : page()->findChildren<QCheckBox *>()) {
        if (box->text() == "Underline" && std::find(page()->allStylesBoxes().begin(), page()->allStylesBoxes().end(), box) == page()->allStylesBoxes().end())
            lowest = box;
    }
    QVERIFY(lowest != nullptr && lowest->isVisible());
    // With the page at the top, as the window opens.
    qobject_cast<QAbstractScrollArea *>(view->parentWidget())->verticalScrollBar()->setValue(0);
    QTRY_VERIFY(lowest->mapTo(view, QPoint(0, lowest->height())).y() <= view->height() + missing);
}

void TestThemeEditorParts::leavingTheProgramAsks()
{
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    answer("Cancel", [this] { m_window->close(); });
    QVERIFY(m_window->isVisible());
    QVERIFY(window()->isVisible());
    answer("Save", [this] { m_window->close(); });
    QVERIFY(!m_window->isVisible());
    QCOMPARE(text_themes::load("chrono-light.json").lexer("cpp")->styles[2].foreground, QColor(Qt::red));
}

void TestThemeEditorParts::theFactoryReset()
{
    // The changes to a theme of the user's own are asked about, because that theme stays.
    write(folder() + "themes/Mine.json", read(":/data/editor-themes/chrono-light.json"));
    reopen();
    edit("Mine.json");
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    const QString text = answer("Cancel", [this] { m_preferences->factoryReset(); });
    QVERIFY(text.contains("Mine"));
    QVERIFY(m_window->isVisible());
    QVERIFY(window()->isVisible());
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), red);
}

void TestThemeEditorParts::theFactoryResetNamesTheCopies()
{
    QVERIFY(text_themes::changedShipped().isEmpty());
    write(folder() + "themes/chrono-light.json", "x");
    write(folder() + "themes/Monokai.json", "x");
    write(folder() + "themes/Mine.json", "x");
    write(folder() + "themes/Zenburn.xml", "x");  // of before 1.2.155
    QStringList files = text_themes::changedShipped();
    files.sort();
    QCOMPARE(files, QStringList({settings_folder::folder() + "themes/Monokai.json", settings_folder::folder() + "themes/Zenburn.xml", settings_folder::folder() + "themes/chrono-light.json"}));
    QVERIFY(m_preferences->factoryResetText().contains("your changes to the themes"));
}

void TestThemeEditorParts::selectedTextHasItsColors()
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
    edit("chrono-dark.json");
    QVERIFY(hasLetters());
    page()->textColor()->box()->click();
    QVERIFY(!hasLetters() && window()->hasChanges());
    reopen();
    QVERIFY(hasLetters());
    QVERIFY(m_settings->value("editor/selected-text-own-color").toBool());
    // Nothing is left of it in Preferences: its tick boxes are those of the fonts.
    m_preferences->open();
    QCOMPARE(m_preferences->window()->findChild<ThemeChoicePage *>()->findChildren<QCheckBox *>().size(), 2);
}

void TestThemeEditorParts::theSearchFindsParts()
{
    write(folder() + "themes/Mine.json", converted("<x><LexerStyles><LexerType name=\"python\" desc=\"Python\" ext=\"\"><WordsStyle name=\"NUMBER\" styleID=\"2\" fgColor=\"FF0000\" "
                                        "bgColor=\"FFFFFF\" fontName=\"\" fontStyle=\"0\" /></LexerType></LexerStyles><GlobalStyles><WidgetStyle name=\"Default Style\" styleID=\"32\" "
                                        "fgColor=\"000000\" bgColor=\"FFFFFF\" fontName=\"Courier New\" fontStyle=\"0\" fontSize=\"10\" /></GlobalStyles></x>"));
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
    QVERIFY(found().contains("All languages"));  // the standard colors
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
    // Every theme has every part, whatever its file names.
    window()->searchField()->setText("number");
    QVERIFY(list->count() > 10);
    const QStringList before = found();
    edit("Mine.json");
    QCOMPARE(found(), before);
    window()->showLanguage("python");
    QCOMPARE(heading(), QString("Numbers"));
}

void TestThemeEditorParts::anotherThemeKeepsThePart()
{
    write(folder() + "themes/Mine.json", converted("<x><LexerStyles><LexerType name=\"cpp\" desc=\"C++\" ext=\"\"><WordsStyle name=\"EXTRA\" styleID=\"99\" fgColor=\"FF0000\" "
                                        "bgColor=\"FFFFFF\" fontName=\"\" fontStyle=\"0\" /></LexerType></LexerStyles><GlobalStyles><WidgetStyle name=\"Default Style\" styleID=\"32\" "
                                        "fgColor=\"000000\" bgColor=\"FFFFFF\" fontName=\"Courier New\" fontStyle=\"0\" fontSize=\"10\" /></GlobalStyles></x>"));
    reopen();
    choose("Numbers");
    edit("Monokai.json");
    QCOMPARE(window()->sectionList()->currentItem()->text(), QString("C++"));
    QCOMPARE(heading(), QString("Numbers"));
    // A part that only one theme has.
    edit("Mine.json");
    choose("99");
    edit("Monokai.json");
    QCOMPARE(heading(), QString("Comments"));
}

void TestThemeEditorParts::renaming()
{
    QVERIFY(!window()->renameButton()->isEnabled());  // a shipped theme
    QVERIFY(window()->renameButton()->toolTip().contains("can't be renamed"));
    QVERIFY(window()->deleteButton()->toolTip().contains("can't be deleted"));
    write(folder() + "themes/Mine.json", read(":/data/editor-themes/Monokai.json"));
    write(folder() + "themes/Other.json", read(":/data/editor-themes/Monokai.json"));
    m_settings->setValue("editor/light-mode-colors", "Mine.json");
    m_window->textStyler()->setModeThemes({"Mine.json", "chrono-dark.json"});
    reopen();
    m_preferences->open();
    const auto *themes = m_preferences->window()->findChild<ThemeChoicePage *>();
    edit("Mine.json");
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    const auto problem = [this](const QString &typed) { return name(typed, [this] { window()->renameButton()->click(); }); };
    QCOMPARE(problem("other"), QString("There is already a theme with this name."));
    QCOMPARE(problem("Mine"), QString());  // the name it has
    QVERIFY(QFileInfo::exists(folder() + "themes/Mine.json"));
    QCOMPARE(problem("mine"), QString());
    QVERIFY(QFileInfo::exists(folder() + "themes/mine.json"));
    QCOMPARE(problem("Sea"), QString());
    QVERIFY(QFileInfo::exists(folder() + "themes/Sea.json"));
    QVERIFY(!QFileInfo::exists(folder() + "themes/mine.json"));
    // It stays in use, and the unsaved change stays.
    QCOMPARE(window()->themeList()->currentText(), QString("Sea (in use now)"));
    QCOMPARE(m_window->textStyler()->themeInUse(), QString("Sea.json"));
    QCOMPARE(m_settings->value("editor/light-mode-colors").toString(), QString("Sea.json"));
    QCOMPARE(themes->lightList()->currentText(), QString("Sea"));
    QVERIFY(!themes->hasChanges());
    QVERIFY(window()->hasChanges());
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), red);
    window()->applyButton()->click();
    QVERIFY(!window()->hasChanges());
    QCOMPARE(text_themes::load("Sea.json").lexer("cpp")->styles[2].foreground, QColor(Qt::red));
    QVERIFY(!QFileInfo::exists(folder() + "themes/Mine.json"));
    // The sentence that says where to choose a new theme stays, also when the file can't be renamed.
    name("New", [this] { window()->newButton()->click(); });
    QCOMPARE(problem("Newer"), QString());
    QCOMPARE(window()->themeList()->currentText(), QString("Newer"));
    QVERIFY(!window()->newThemeNote()->isHidden());
    QVERIFY(QFile::remove(folder() + "themes/Newer.json"));
    QString told;
    QTimer::singleShot(0, window(), [&] {
        auto *ask = qobject_cast<ThemeNameDialog *>(CWindowBlocker::current());
        QVERIFY(ask != nullptr);
        ask->field()->setText("Newest");
        QTimer::singleShot(0, window(), [&] {
            auto *message = qobject_cast<QDialog *>(CWindowBlocker::current());
            for (const QLabel *label : message->findChildren<QLabel *>())
                told += label->text();
            message->reject();
        });
        ask->okButton()->click();
    });
    window()->renameButton()->click();
    QVERIFY(told.contains(shownPath(settings_folder::folder() + "themes/Newer.json")));
    QCOMPARE(window()->edited().name(), QString("Newer.json"));
    QVERIFY(!window()->newThemeNote()->isHidden());
}

void TestThemeEditorParts::renamingADamagedTheme()
{
    write(folder() + "themes/Mine.json", "<x");
    reopen();
    edit("Mine.json");
    QCOMPARE(name("Sea", [this] { window()->renameButton()->click(); }), QString());
    QCOMPARE(window()->themeList()->currentText(), QString("Sea"));
    QVERIFY(!page()->damagedNote()->isHidden());
    QVERIFY(page()->damagedNote()->text().contains("Sea.json"));
    QCOMPARE(read(folder() + "themes/Sea.json"), QByteArray("<x"));
}

void TestThemeEditorParts::saveAsNewTheme()
{
    m_preferences->open();
    const auto *themes = m_preferences->window()->findChild<ThemeChoicePage *>();
    QVERIFY(window()->newThemeNote()->isHidden());
    QVERIFY(!window()->deleteButton()->isEnabled());  // a shipped theme
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    QCOMPARE(name("My theme ", [this] { window()->newButton()->click(); }, true), QString());
    // It is the one that is edited now, the tabs show it, and the one it came from is as it was.
    QCOMPARE(window()->themeList()->currentText(), QString("My theme"));
    QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), red);
    QVERIFY(!window()->hasChanges());
    QVERIFY(window()->deleteButton()->isEnabled());
    QCOMPARE(text_themes::load("My theme.json").lexer("cpp")->styles[2].foreground, QColor(Qt::red));
    QCOMPARE(read(folder() + "themes/chrono-light.json"), QByteArray("none"));
    QCOMPARE(m_window->textStyler()->themeInUse(), QString("chrono-light.json"));
    // Where to choose it stands there, and it can be chosen at once.
    QVERIFY(!window()->newThemeNote()->isHidden());
    QVERIFY(window()->newThemeNote()->text().contains("Preferences > Text area > Theme"));
    const int index = themes->lightList()->findText("My theme");
    QVERIFY(index > 0);
    QCOMPARE(themes->lightList()->currentText(), QString("Chrono Light"));
    themes->lightList()->setCurrentIndex(index);
    emit themes->lightList()->activated(index);
    QCOMPARE(m_window->textStyler()->themeInUse(), QString("My theme.json"));
    QCOMPARE(themes->lightList()->currentText(), QString("My theme"));
    QVERIFY(window()->newThemeNote()->isHidden());
    QCOMPARE(window()->themeList()->currentText(), QString("My theme (in use now)"));
}

void TestThemeEditorParts::namesThatCannotBeUsed()
{
    const auto problem = [this](const QString &typed) { return name(typed, [this] { window()->newButton()->click(); }); };
    QCOMPARE(problem("  "), QString("Type a name."));
    QCOMPARE(problem("a/b"), QString("A name can't start with a dot or have a / in it."));
    QCOMPARE(problem(".hidden"), QString("A name can't start with a dot or have a / in it."));
    QCOMPARE(problem(QString(130, QChar(0xE9))), QString("This name is too long."));
    for (const char *taken : {"monokai", "Chrono Light", "chrono-dark", "Classic Dark"})
        QCOMPARE(problem(taken), QString("There is already a theme with this name."));
    QCOMPARE(theme_folder::freeName("Chrono Light"), QString("Chrono Light 2"));
    QVERIFY(QDir(folder() + "themes").entryList(QDir::Files).isEmpty());
    // A folder that can't be written in: nothing is lost.
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    QVERIFY(QFile::setPermissions(folder() + "themes", QFile::ReadOwner | QFile::ExeOwner));
    if (!QFile(folder() + "themes/probe").open(QIODevice::WriteOnly)) {
        QString told;
        QTimer::singleShot(0, window(), [&] {
            auto *ask = qobject_cast<ThemeNameDialog *>(CWindowBlocker::current());
            QVERIFY(ask != nullptr);
            ask->field()->setText("New");
            ask->copyChoice()->click();
            QTimer::singleShot(0, window(), [&] {
                auto *message = qobject_cast<QDialog *>(CWindowBlocker::current());
                for (const QLabel *label : message->findChildren<QLabel *>())
                    told += label->text();
                message->reject();
            });
            ask->okButton()->click();
        });
        window()->newButton()->click();
        QVERIFY(told.contains(folder() + "themes/New.json"));
        QVERIFY(window()->hasChanges());
        QCOMPARE(styled(SCI_STYLEGETFORE, cppWord), red);
    }
    QFile::setPermissions(folder() + "themes", QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
}

void TestThemeEditorParts::importingOneTheme()
{
    const QByteArray text = read(CHRONO_TEXT_OLD_THEMES "/Monokai.xml");
    write(m_folder->filePath("Sea.xml"), text);
    choosesFiles({m_folder->filePath("Sea.xml")});
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    // The changes of the theme that is edited are asked about; Cancel imports nothing.
    answer("Cancel", [this] { window()->importButton()->click(); });
    QVERIFY(window()->hasChanges());
    QVERIFY(!text_themes::names().contains("Sea.json"));
    answer("Discard", [this] { window()->importButton()->click(); });
    // It shows at once, and Apply writes it.
    QCOMPARE(window()->themeList()->currentText(), QString("Sea"));
    QVERIFY(!QFile::exists(folder() + "themes/Sea.json"));
    window()->applyButton()->click();
    QCOMPARE(withoutVersion(read(folder() + "themes/Sea.json")), withoutVersion(read(":/data/editor-themes/Monokai.json")));  // converted
    QCOMPARE(window()->themeList()->currentText(), QString("Sea"));
    QVERIFY(!window()->newThemeNote()->isHidden());
    const QColor back = *text_themes::load("Monokai.json").global("Default Style")->background;
    QCOMPARE(styled(SCI_STYLEGETBACK, STYLE_DEFAULT), back.red() | back.green() << 8 | back.blue() << 16);
    // Cancelled: nothing.
    choosesFiles({});
    window()->importButton()->click();
    QCOMPARE(window()->themeList()->currentText(), QString("Sea"));
}

void TestThemeEditorParts::importingATakenName()
{
    // The name of the theme that is edited, which came with the program.
    const QByteArray text = read(CHRONO_TEXT_OLD_THEMES "/Monokai.xml");
    write(m_folder->filePath("chrono light.xml"), text);
    choosesFiles({m_folder->filePath("chrono light.xml")});
    const QString question = answer("Cancel", [this] { window()->importButton()->click(); });
    QVERIFY(question.contains("There is already a theme with the name \"Chrono Light\"."));
    QCOMPARE(read(folder() + "themes/chrono-light.json"), QByteArray("none"));
    answer("Overwrite", [this] { window()->importButton()->click(); });
    QCOMPARE(read(folder() + "themes/chrono-light.json"), QByteArray("none"));
    window()->applyButton()->click();
    // It is a changed copy, of a light theme.
    const LayeredTheme changes = *theme_json::read(read(folder() + "themes/chrono-light.json"));
    QCOMPARE(changes.changedTheme, QString("chrono-light.json"));
    QVERIFY(changes.standard.empty());
    QCOMPARE(window()->themeList()->currentText(), QString("Chrono Light (in use now)"));
    QVERIFY(window()->newThemeNote()->isHidden());  // it is in use already
    QVERIFY(window()->restoreDefaultsButton()->isEnabled());
    const QColor back = *text_themes::load("Monokai.json").global("Default Style")->background;
    const int shown = back.red() | back.green() << 8 | back.blue() << 16;
    QCOMPARE(styled(SCI_STYLEGETBACK, STYLE_DEFAULT), shown);
    answer("Restore Defaults", [this] { window()->restoreDefaultsButton()->click(); });
    window()->applyButton()->click();
    QCOMPARE(read(folder() + "themes/chrono-light.json"), QByteArray("none"));
    QVERIFY(styled(SCI_STYLEGETBACK, STYLE_DEFAULT) != shown);
    // Another name, for one of the user's own.
    write(folder() + "themes/Sea.json", read(":/data/editor-themes/Monokai.json"));
    write(m_folder->filePath("Sea.xml"), read(CHRONO_TEXT_OLD_THEMES "/Zenburn.xml"));
    choosesFiles({m_folder->filePath("Sea.xml")});
    QTimer::singleShot(0, window(), [] {
        auto *ask = qobject_cast<ExistingThemeDialog *>(CWindowBlocker::current());
        QVERIFY(ask != nullptr);
        QCOMPARE(ask->field()->text(), QString("Sea"));
        QCOMPARE(ask->focusWidget(), ask->field());
        QVERIFY(ask->overwriteButton()->isEnabled() && !ask->renameButton()->isEnabled());
        QTest::keyClick(ask->field(), Qt::Key_Return);  // never overwrites
        QVERIFY(ask->isVisible());
        ask->field()->setText("  ");
        QVERIFY(!ask->overwriteButton()->isEnabled() && !ask->renameButton()->isEnabled());
        ask->field()->setText("monokai");  // one that came with the program
        QVERIFY(ask->overwriteButton()->isEnabled() && !ask->renameButton()->isEnabled());
        ask->field()->setText("a/b");
        ask->renameButton()->click();
        QVERIFY(ask->isVisible() && !ask->problem()->text().isEmpty());
        ask->field()->setText("Sea 2");
        QVERIFY(ask->problem()->text().isEmpty());
        QVERIFY(!ask->overwriteButton()->isEnabled() && ask->renameButton()->isEnabled());
        ask->renameButton()->click();
    });
    window()->importButton()->click();
    window()->applyButton()->click();
    QCOMPARE(withoutVersion(read(folder() + "themes/Sea.json")), withoutVersion(read(":/data/editor-themes/Monokai.json")));
    QCOMPARE(withoutVersion(read(folder() + "themes/Sea 2.json")), withoutVersion(read(":/data/editor-themes/Zenburn.json")));
    QCOMPARE(window()->themeList()->currentText(), QString("Sea 2"));
}

void TestThemeEditorParts::importingSeveral()
{
    for (const char *file : {"One.xml", "Two.xml"})
        write(m_folder->filePath(file), read(CHRONO_TEXT_OLD_THEMES "/Zenburn.xml"));
    write(m_folder->filePath("Three.xml"), "<x/>");
    choosesFiles({m_folder->filePath("One.xml"), m_folder->filePath("Three.xml"), m_folder->filePath("Two.xml")});
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    // The changes are asked about once.
    const QString told = imports({}, {"Save", "OK"});
    QVERIFY(told.contains("This file has nothing that Chrono Text can import, or it is damaged.") && told.contains("Three.xml"));
    QCOMPARE(window()->themeList()->currentText(), QString("Two"));
    QVERIFY(window()->hasChanges() && !QFile::exists(folder() + "themes/One.json"));
    const ModeThemes before = m_window->textStyler()->modeThemes();
    window()->applyButton()->click();
    QVERIFY(!window()->hasChanges() && QFile::exists(folder() + "themes/One.json") && QFile::exists(folder() + "themes/Two.json"));
    QCOMPARE(m_window->textStyler()->modeThemes(), before);
    QCOMPARE(text_themes::load("chrono-light.json").lexer("cpp")->styles[2].foreground, QColor(Qt::red));
    QVERIFY(window()->themeList()->findData("One.json") > 0);
    QVERIFY(window()->themeList()->findData("Two.json") > 0);
    QCOMPARE(window()->themeList()->findData("Three.json"), -1);
}

void TestThemeEditorParts::whatIsNoTheme()
{
    using theme_folder::FileProblem;
    const QByteArray theme = read(CHRONO_TEXT_OLD_THEMES "/Monokai.xml");
    const auto problem = [this](const QByteArray &text) {
        write(m_folder->filePath("file.xml"), text);
        return theme_folder::read(m_folder->filePath("file.xml")).problem;
    };
    QCOMPARE(problem(theme), FileProblem::None);
    QCOMPARE(problem(""), FileProblem::NoTheme);
    QCOMPARE(problem("some text"), FileProblem::NoTheme);
    const QByteArray ours = read(":/data/editor-themes/Monokai.json");
    QCOMPARE(problem(ours), FileProblem::None);
    QCOMPARE(problem(ours.left(ours.size() / 2)), FileProblem::NoTheme);
    QCOMPARE(problem("{\"name\": \"Sea\", \"type\": \"dark\", \"colors\": {\"editor.background\": \"#112233\"}, \"tokenColors\": []}"), FileProblem::NoTheme);  // one of another program
    QCOMPARE(problem(theme.left(theme.size() / 2)), FileProblem::NoTheme);
    QCOMPARE(problem(read(":/data/langs.json")), FileProblem::NoTheme);
    QCOMPARE(problem(QByteArray("\x89PNG\0\0<WordsStyle", 17)), FileProblem::NoTheme);
    QCOMPARE(problem(theme + QByteArray(11 * 1024 * 1024, ' ')), FileProblem::TooLarge);
    QCOMPARE(problem("<!DOCTYPE x [<!ENTITY a \"aaaaaaaaaa\"><!ENTITY b \"&a;&a;&a;&a;&a;&a;&a;&a;&a;&a;\"><!ENTITY c \"&b;&b;&b;&b;&b;&b;&b;&b;&b;&b;\">"
                     "<!ENTITY d \"&c;&c;&c;&c;&c;&c;&c;&c;&c;&c;\">]><x><WidgetStyle name=\"A\">&d;&d;&d;&d;&d;&d;&d;&d;</WidgetStyle></x>"), FileProblem::NoTheme);
    QCOMPARE(theme_folder::read(m_folder->path()).problem, FileProblem::Unreadable);
    QCOMPARE(theme_folder::read(m_folder->filePath("gone.xml")).problem, FileProblem::Unreadable);
}

void TestThemeEditorParts::aThemeFromElsewhereDoesNoHarm()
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
    QCOMPARE(styled(SCI_STYLEGETSIZE, cppWord), PrintSettings::mostSize);
    m_window->grab();
    window()->grab();
}

void TestThemeEditorParts::everyPartCanBeOfOneLanguage()
{
    const QColor green(0, 200, 0);
    const QColor lightRed(255, 220, 220);
    const auto element = [this](int number) { return static_cast<unsigned int>(area()->send(SCI_GETELEMENTCOLOUR, static_cast<Scintilla::uptr_t>(number))) & 0xFFFFFFU; };
    const auto asNumber = [](const QColor &color) { return static_cast<unsigned int>(color.red() | (color.green() << 8) | (color.blue() << 16)); };
    const unsigned int caretBefore = element(SC_ELEMENT_CARET);
    window()->showLanguage("cpp");
    for (const char *part : {"Default Style", "Caret colour", "Selected text colour", "Current line background colour", "Line number margin", "Fold margin", "Links", "Mark Style 1", "Brace highlight style"})
        QVERIFY2(page()->partList()->findText(style_names::ofGlobal(part), Qt::MatchExactly) >= 0, part);
    for (const char *part : {"Tab color 1", "Global override"})
        QVERIFY2(page()->partList()->findText(style_names::ofGlobal(part), Qt::MatchExactly) < 0, part);
    // Off at first, with the color of All languages.
    const ThemePart caret{"cpp", 0, "Caret colour"};
    page()->choose(caret);
    QVERIFY(!page()->textColor()->isOn());
    QCOMPARE(page()->textColor()->note()->text(), QString("From %1 in All languages").arg(style_names::ofGlobal("Caret colour")));
    choose(page()->textColor(), green);
    QCOMPARE(element(SC_ELEMENT_CARET), asNumber(green));
    page()->choose({"cpp", 0, "Default Style"});
    choose(page()->backgroundColor(), lightRed);
    QCOMPARE(styled(SCI_STYLEGETBACK, STYLE_DEFAULT), static_cast<int>(asNumber(lightRed)));
    QCOMPARE(styled(SCI_STYLEGETBACK, cppWord), static_cast<int>(asNumber(lightRed)));
    // The text color of what is selected counts for this language, whatever Preferences says.
    page()->choose({"cpp", 0, "Selected text colour"});
    choose(page()->textColor(), green);
    QCOMPARE(element(SC_ELEMENT_SELECTION_TEXT), asNumber(green));
    QVERIFY(!m_window->textStyler()->look().hasOwnSelectionColor);
    // Another language in the same tab has none of it, and at once.
    m_window->documentTabs()->current()->setLanguage("python");
    QCOMPARE(element(SC_ELEMENT_CARET), caretBefore);
    QVERIFY(styled(SCI_STYLEGETBACK, STYLE_DEFAULT) != static_cast<int>(asNumber(lightRed)));
    m_window->documentTabs()->current()->setLanguage("cpp");
    QCOMPARE(element(SC_ELEMENT_CARET), asNumber(green));
    // The file has it, and gives it back.
    window()->applyButton()->click();
    const LayeredTheme saved = *theme_json::read(read(text_themes::ownFile("chrono-light.json")));
    QCOMPARE(saved.languages.at("cpp").general.at("Caret colour").text, green);
    QCOMPARE(saved.languages.at("cpp").general.at("Default Style").background, lightRed);
    QVERIFY(!saved.languages.contains("python") && !saved.general.contains("Caret colour"));
    // Other programs can't hold it: they get the colors of all languages.
    const LayeredTheme all = window()->edited().layers();
    LayeredTheme without = all;
    without.languages["cpp"].general.clear();
    QCOMPARE(theme_export::text(all), theme_export::text(without));
    page()->choose(caret);
    page()->textColor()->box()->click();
    QCOMPARE(element(SC_ELEMENT_CARET), caretBefore);
}

void TestThemeEditorParts::aThemeCanGiveSelectedTextItsColor()
{
    const auto show = [this](const char *name) {
        window()->themeList()->setCurrentIndex(window()->themeList()->findData(QString(name)));
        emit window()->themeList()->activated(window()->themeList()->currentIndex());
        QCOMPARE(window()->edited().name(), QString(name));
        page()->choose({{}, 0, "Selected text colour"});
    };
    QVERIFY(!m_window->textStyler()->look().hasOwnSelectionColor);
    show("chrono-dark.json");
    QVERIFY(!page()->textColor()->isOn());
    show("chrono-high-contrast.json");
    QVERIFY(page()->textColor()->isOn());
    // Off is a change of this theme alone, and it is kept.
    page()->textColor()->box()->click();
    QVERIFY(!page()->textColor()->isOn() && window()->hasChanges());
    window()->applyButton()->click();
    QCOMPARE(theme_json::read(read(text_themes::ownFile("chrono-high-contrast.json")))->hasSelectionText, std::optional(false));
    QVERIFY(!text_themes::load("chrono-high-contrast.json").hasSelectionText);
    answer("Restore Defaults", [this] { window()->restoreDefaultsButton()->click(); });
    page()->choose({{}, 0, "Selected text colour"});
    QVERIFY(page()->textColor()->isOn());
    window()->applyButton()->click();
    QVERIFY(text_themes::load("chrono-high-contrast.json").hasSelectionText);
}

void TestThemeEditorParts::theFontOfMsDosStyleComesFromTheProgramsTheme()
{
    for (const bool isDark : {true, false}) {
        const PartValues &own = layered_theme::root(isDark).languages.at("nfo").parts.at(STYLE_DEFAULT);
        QCOMPARE(own.font, QString("Lucida Console"));
        QCOMPARE(own.size, 10);
    }
    m_window->documentTabs()->current()->setLanguage("nfo");
    QCOMPARE(styled(SCI_STYLEGETSIZE, STYLE_DEFAULT), 10);
    QByteArray font(64, '\0');
    font.resize(area()->send(SCI_STYLEGETFONT, STYLE_DEFAULT, reinterpret_cast<Scintilla::sptr_t>(font.data())));
    QCOMPARE(QString::fromUtf8(font), availableFont("Lucida Console"));
}

void TestThemeEditorParts::eachProgramGetsItsFile_data()
{
    QTest::addColumn<int>("place");
    QTest::addColumn<QString>("kind");
    QTest::addColumn<QString>("name");
    QTest::addColumn<QString>("start");
    QTest::addColumn<QString>("sentence");
    const QString other = reference_program::name;
    QTest::newRow("Chrono Text") << 0 << "Chrono Text theme (*.json)" << "Chrono Light.json" << "{" << "This file was made by Chrono Text. ";
    QTest::newRow("the reference program") << 1 << other + " theme (*.xml)" << "Chrono Light.xml" << "<?xml" << QString("This is a theme for %1. ").arg(other);
    QTest::newRow("VS Code") << 2 << "VS Code theme (*.json)" << "Chrono Light.json" << "{" << "This is a theme for VS Code. ";
}

// With the keyboard alone in the first window; the import recognizes what comes out.
void TestThemeEditorParts::eachProgramGetsItsFile()
{
    QFETCH(const int, place);
    QFETCH(const QString, kind);
    QFETCH(const QString, name);
    QFETCH(const QString, start);
    QFETCH(const QString, sentence);
    m_settings->setValue("theme-editor/last-used-folder", m_folder->path());
    QStringList titles;
    during({[&](QWidget *asked) {
                titles << asked->windowTitle();
                auto *dialog = qobject_cast<ThemeTargetDialog *>(asked);
                QVERIFY(dialog != nullptr);
                QStringList programs;
                for (const QRadioButton *each : dialog->findChildren<QRadioButton *>())
                    programs << each->text();
                QCOMPARE(programs, QStringList({"Chrono Text", reference_program::name, "VS Code"}));
                QCOMPARE(dialog->findChild<QLabel *>()->text(), QString("Export this theme for:"));
                QCOMPARE(dialog->target(), ThemeTarget::ChronoText);
                dialog->activateWindow();
                QVERIFY(QTest::qWaitForWindowActive(dialog));
                for (int step = 0; step < place; ++step)
                    QTest::keyClick(dialog->focusWidget(), Qt::Key_Down);
                QCOMPARE(static_cast<int>(dialog->target()), place);
                QTest::keyClick(dialog->focusWidget(), Qt::Key_Return);
            },
            [&](QWidget *asked) {
                titles << asked->windowTitle();
                auto *kinds = asked->findChild<QComboBox *>("fileTypeCombo");
                QCOMPARE(kinds->count(), 1);
                QCOMPARE(kinds->itemText(0), kind);
                QCOMPARE(asked->findChild<QLineEdit *>("fileNameEdit")->text(), name);
                asked->findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Save)->click();
            }},
           [this] { window()->exportButton()->click(); });
    QCOMPARE(titles, QStringList({"Export Theme", "Export to..."}));
    const QByteArray written = read(m_folder->filePath(name));
    QVERIFY(written.startsWith(start.toUtf8()));
    QCOMPARE(written.contains("tokenColors"), place == 2);
    choosesFiles({m_folder->filePath(name)});
    QString shown;
    during({[&shown](QWidget *asked) {
               for (const QLabel *label : asked->findChildren<QLabel *>())
                   shown += label->text();
               asked->close();
           }},
           [this] { m_preferences->importExport().importFiles(m_window.get()); });
    QVERIFY2(shown.startsWith(sentence), qPrintable(shown));
}

void TestThemeEditorParts::cancelInTheExportWritesNothing()
{
    m_settings->setValue("theme-editor/last-used-folder", m_folder->path());
    const auto files = [this] { return QDir(m_folder->path()).entryList(QDir::Files); };
    const QStringList before = files();
    const auto cancel = [](QWidget *asked) { QTest::keyClick(asked, Qt::Key_Escape); };
    during({cancel}, [this] { window()->exportButton()->click(); });
    const auto forOthers = [](QWidget *asked) {
        auto *dialog = qobject_cast<ThemeTargetDialog *>(asked);
        dialog->choice(ThemeTarget::ReferenceProgram)->setChecked(true);
        dialog->exportButton()->click();
    };
    during({forOthers, cancel}, [this] { window()->exportButton()->click(); });
    QCOMPARE(files(), before);
    // The first choice is there again.
    during({[](QWidget *asked) {
               QCOMPARE(qobject_cast<ThemeTargetDialog *>(asked)->target(), ThemeTarget::ChronoText);
               asked->close();
           }},
           [this] { window()->exportButton()->click(); });
}

void TestThemeEditorParts::exporting()
{
    const QString file = m_folder->filePath("Out.json");
    choosesFiles({}, file);
    window()->exportButton()->click();
    const QByteArray shipped = read(":/data/editor-themes/chrono-light.json");
    QCOMPARE(withoutVersion(read(file)), withoutVersion(shipped));
    // The other kind has every color, for programs that know no layers.
    window()->setFileDialogs({[](QWidget *) { return std::optional(ThemeTarget::ReferenceProgram); }, [this](QWidget *, const QString &, ThemeTarget) { return m_folder->filePath("Out.xml"); }});
    window()->exportButton()->click();
    QCOMPARE(text_themes::parse(read(m_folder->filePath("Out.xml")))->lexer("cpp")->styles[2].foreground, QColor(Qt::blue));
    choosesFiles({}, file);
    // With what isn't saved yet, which stays so.
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    window()->exportButton()->click();
    QCOMPARE(text_themes::read(file)->lexer("cpp")->styles[2].foreground, QColor(Qt::red));
    QVERIFY(theme_json::read(read(file))->changedTheme.isEmpty());  // complete, for another computer
    QVERIFY(window()->hasChanges());
    QCOMPARE(read(folder() + "themes/chrono-light.json"), QByteArray("none"));
    // Nothing can be written there.
#ifdef Q_OS_WIN
    choosesFiles({}, ":/Out.json");
#else
    choosesFiles({}, "/proc/Out.json");
#endif
    QVERIFY(answer("OK", [this] { window()->exportButton()->click(); }).contains("Out.json"));
}

void TestThemeEditorParts::deletingATheme()
{
    write(folder() + "themes/Mine.json", read(":/data/editor-themes/Monokai.json"));
    write(folder() + "themes/Other.json", read(":/data/editor-themes/Monokai.json"));
    m_settings->setValue("editor/light-mode-colors", "Mine.json");
    m_settings->setValue("editor/dark-mode-colors", "Other.json");
    m_window->textStyler()->setModeThemes({"Mine.json", "Other.json"});
    reopen();
    m_preferences->open();
    const auto *themes = m_preferences->window()->findChild<ThemeChoicePage *>();
    edit("Mine.json");
    choose(keywords);
    choose(page()->textColor(), Qt::red);
    const QString question = answer("Cancel", [this] { window()->deleteButton()->click(); });
    QVERIFY(question.contains("\"Mine\""));
    QVERIFY(question.contains("light mode"));
    QVERIFY(!question.contains("dark mode"));
    QVERIFY(QFileInfo::exists(folder() + "themes/Mine.json"));
    answer("Delete Theme", [this] { window()->deleteButton()->click(); });
    QVERIFY(!QFileInfo::exists(folder() + "themes/Mine.json"));
    QCOMPARE(m_window->textStyler()->modeThemes().light, QString("chrono-light.json"));
    QCOMPARE(m_window->textStyler()->modeThemes().dark, QString("Other.json"));
    QVERIFY(!m_settings->contains("editor/light-mode-colors"));
    QCOMPARE(m_settings->value("editor/dark-mode-colors").toString(), QString("Other.json"));
    QCOMPARE(window()->themeList()->currentText(), QString("Chrono Light (in use now)"));
    QCOMPARE(window()->themeList()->findData("Mine.json"), -1);
    QVERIFY(!window()->hasChanges());
    QCOMPARE(styled(SCI_STYLEGETBACK, STYLE_DEFAULT), 0xFFFFFF);
    // The page Theme, open meanwhile.
    QCOMPARE(themes->lightList()->findText("Mine"), -1);
    QCOMPARE(themes->lightList()->currentText(), QString("Chrono Light"));
    QCOMPARE(themes->darkList()->currentText(), QString("Other"));
    QVERIFY(!themes->hasChanges());
}

void TestThemeEditorParts::deletingADamagedTheme()
{
    write(folder() + "themes/Mine.json", "<x");
    reopen();
    edit("Mine.json");
    QVERIFY(!page()->damagedNote()->isHidden());
    QVERIFY(!window()->newButton()->isEnabled());
    QVERIFY(!window()->exportButton()->isEnabled());
    QVERIFY(window()->importButton()->isEnabled());
    answer("Delete Theme", [this] { window()->deleteButton()->click(); });
    QVERIFY(!QFileInfo::exists(folder() + "themes/Mine.json"));
    QVERIFY(page()->damagedNote()->isHidden());
}

QTEST_MAIN(TestThemeEditorParts)
#include "test_theme_editor_parts.moc"
