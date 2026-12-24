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
#include "documents/file_commands.h"
#include "documents/text_styler.h"
#include "highlights/link_finder.h"
#include "highlights/matching_tags.h"
#include "highlights/same_word.h"
#include "highlights/tag_finder.h"
#include "highlights/text_highlights.h"
#include "highlights/text_links.h"
#include "main_window.h"
#include "menu_table.h"
#include "preferences.h"
#include "search/finder.h"
#include "settings/appearance.h"
#include "settings_pages/highlighting_page.h"
#include "chrono/sections_window/c_settings_window.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QCheckBox>
#include <QLineEdit>
#include <QSettings>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>

// --- Version ------------------------------------------------------------
// test_highlights.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: Windows: a program is known by its extension
// v1.2.172: Also runs on Windows
// v1.0.133: Uses the Chrono C++ library
// v0.2.71: Initial release

using namespace chrono_text;

// What lights up by itself: the same word elsewhere, matching tags and links.
class TestHighlights : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void theSameWordLightsUp();
    void theRulesOfTheSameWord();
    void tagsAreFound_data();
    void tagsAreFound();
    void aTagAndItsPartnerLightUp();
    void addressesAreFound_data();
    void addressesAreFound();
    void theNextTabLightsUpWhenOneCloses();
    void aLinkOpensByADoubleClick();
    void aProgramIsNeverStarted();
    void theSettingsWork();

private:
    void startProgram();
    void endProgram();
    ScintillaEditBase *area() const { return m_window->textArea(); }
    Scintilla::sptr_t ask(unsigned int message, Scintilla::uptr_t first = 0, Scintilla::sptr_t second = 0) const { return area()->send(message, first, second); }
    void write(const QByteArray &text) const { m_window->documentTabs()->current()->setTextFromFile(text); }
    void select(Scintilla::uptr_t start, Scintilla::sptr_t end) const { ask(SCI_SETSEL, start, end); }
    void setRules(const HighlightRules &rules) const { m_window->textHighlights()->setRules(rules); }
    // The parts of the text with this indicator, with a bar between them.
    QByteArray lit(int indicator) const;

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<QSettings> m_settings;
    std::unique_ptr<Appearance> m_appearance;
    std::unique_ptr<MainWindow> m_window;
    std::unique_ptr<Preferences> m_preferences;
};

void TestHighlights::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    setUpApplication();
}

void TestHighlights::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    startProgram();
}

void TestHighlights::cleanup()
{
    endProgram();
    m_folder.reset();
}

void TestHighlights::startProgram()
{
    endProgram();
    m_settings = std::make_unique<QSettings>(m_folder->filePath("settings.conf"), QSettings::IniFormat);
    m_appearance = std::make_unique<Appearance>(*m_settings, Theme::Light);
    m_window = std::make_unique<MainWindow>(m_settings.get(), m_folder->filePath("backup"));
    m_preferences = std::make_unique<Preferences>(*m_window, *m_appearance, *m_settings);
    m_window->show();
    m_window->activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(m_window.get()));
}

void TestHighlights::endProgram()
{
    m_preferences.reset();
    if (m_window != nullptr)
        m_window->close();
    m_window.reset();
    m_appearance.reset();
    m_settings.reset();
}

QByteArray TestHighlights::lit(int indicator) const
{
    QByteArrayList parts;
    const QByteArray text = m_window->documentTabs()->current()->bytes();
    const auto number = static_cast<Scintilla::uptr_t>(indicator);
    for (Scintilla::sptr_t place = 0; place < text.size();) {
        const auto end = ask(SCI_INDICATOREND, number, place);
        if (ask(SCI_INDICATORVALUEAT, number, place) != 0)
            parts << text.mid(place, end - place);
        if (end <= place)
            break;
        place = end;
    }
    return parts.join('|');
}

void TestHighlights::theSameWordLightsUp()
{
    write("one two one Onely ONE\none\n");
    select(0, 3);
    QTRY_COMPARE(lit(SameWord::indicator), QByteArray("one|ONE|one"));  // not the selected one itself
    select(0, 2);  // a part of a word
    QTRY_COMPARE(lit(SameWord::indicator), QByteArray());
    select(4, 7);
    QTRY_COMPARE(lit(SameWord::indicator), QByteArray());  // there is no other
    select(8, 11);
    QTRY_COMPARE(lit(SameWord::indicator), QByteArray("one|ONE|one"));
    ask(SCI_SETEMPTYSELECTION, 5);
    QTRY_COMPARE(lit(SameWord::indicator), QByteArray());
}

void TestHighlights::theRulesOfTheSameWord()
{
    write("one two one Onely ONE\none\n");
    HighlightRules rules;
    rules.sameWordMatchesCase = true;
    setRules(rules);
    select(0, 3);
    QTRY_COMPARE(lit(SameWord::indicator), QByteArray("one|one"));
    rules.sameWordIsWhole = false;
    rules.sameWordMatchesCase = false;
    setRules(rules);
    QTRY_COMPARE(lit(SameWord::indicator), QByteArray("one|One|ONE|one"));
    select(1, 3);  // a part of a word
    QTRY_COMPARE(lit(SameWord::indicator), QByteArray("ne|ne|NE|ne"));
    select(3, 4);  // a space
    QTRY_COMPARE(lit(SameWord::indicator), QByteArray());
    select(0, 24);  // more than a line
    QTest::qWait(200);
    QCOMPARE(lit(SameWord::indicator), QByteArray());
    rules.sameWordIsAsInFind = true;
    setRules(rules);
    SearchOptions find;
    find.matchesCase = true;
    find.isWholeWord = true;
    m_window->finder()->showChoices(find, m_window->finder()->transparency());
    select(0, 3);
    QTRY_COMPARE(lit(SameWord::indicator), QByteArray("one|one"));
    rules.showsSameWord = false;
    setRules(rules);
    QTRY_COMPARE(lit(SameWord::indicator), QByteArray());
}

void TestHighlights::tagsAreFound_data()
{
    QTest::addColumn<QByteArray>("text");  // ^ is the place
    QTest::addColumn<bool>("isXml");
    QTest::addColumn<bool>("looksInZones");
    QTest::addColumn<QByteArray>("tags");
    QTest::addColumn<QByteArray>("attributes");

    const auto add = [](const char *name, const char *text, const char *tags, const char *attributes = "", bool isXml = false, bool looksInZones = false) {
        QTest::newRow(name) << QByteArray(text) << isXml << looksInZones << QByteArray(tags) << QByteArray(attributes);
    };
    add("from the start", "<p><b^>x</b></p>", "<b>|</b>");
    add("from the end", "<p><b>x</^b></p>", "<b>|</b>");
    add("nested", "<d^iv><div>x</div></div><div>", "<div>|</div>");
    add("outside a tag", "<p>a^b</p>", "");
    add("between two tags", "<p>^<b>x</b></p>", "<b>|</b>");
    add("behind a tag", "<p>^x</p>", "<p>|</p>");
    add("attributes", "<a ^href=\"x>y\" id = 'z' on>x</a>", "<a|>|</a>", "href=\"x>y\"|id = 'z'|on");
    add("closes itself", "<x><y^ a='1'/></x>", "<y|/>", "a='1'");
    add("needs no end", "<p><BR^></p>", "<BR>");
    add("needs one in XML", "<p><br^></p>", "", "", true);
    add("capitals in HTML", "<Di^v></dIV>", "<Div>|</dIV>");
    add("capitals in XML", "<Di^v></div>", "", "", true);
    add("never closed", "<ul><li^>a</ul>", "");
    add("one above is never closed", "<u^l><li>a<li>b</ul>", "<ul>|</ul>");
    add("without a start", "<p></^b></p>", "");
    add("a comment between", "<p^><!-- </p> --></p>", "<p>|</p>");
    add("in a comment", "<!-- <b^></b> --><b></b>", "");
    add("in a comment, zones on", "<!-- <b^></b> --><b></b>", "<b>|</b>", "", false, true);
    add("PHP between", "<p^ <?php if ($a > 1) ?> id=\"<?= \"x\" ?>\"><?php echo '</p>'; ?></p>", "<p|>|</p>", "id=\"<?= \"x\" ?>\"");
    add("in PHP, zones on", "<?php echo '<i^>x</i>';", "<i>|</i>", "", false, true);
    add("in ASP", "<% x = \"<i^></i>\" %>", "");
    add("a script between", "<p^><script>if (a<b) '</p>'</script></p>", "<p>|</p>");
    add("the script itself", "<scr^ipt src=x>if (a<b)</script>", "<script|>|</script>", "src=x");
    add("a doctype", "<!DOCTYPE a [<!ENTITY b \"c\">]><a^></a>", "<a>|</a>", "", true);
    add("smaller than", "a < b <p^>c<d</p>", "<p>|</p>");
    add("being typed", "<a href=\"^\n<b></b>", "");
    add("a name that begins the same", "<a^b></a></ab>", "<ab>|</ab>");
}

void TestHighlights::tagsAreFound()
{
    QFETCH(QByteArray, text);
    QFETCH(bool, isXml);
    QFETCH(bool, looksInZones);
    const auto place = text.indexOf('^');
    text.remove(place, 1);
    const tag_finder::Found found = tag_finder::at({text.constData(), static_cast<std::size_t>(text.size())}, place, {.isXml = isXml, .looksInZones = looksInZones},
                                                   QDeadlineTimer(5000));
    const auto joined = [&text](const std::vector<text_search::Range> &ranges) {
        QByteArrayList parts;
        for (const text_search::Range &range : ranges)
            parts << text.mid(range.start, range.end - range.start);
        return parts.join('|');
    };
    QTEST(joined(found.tags), "tags");
    QTEST(joined(found.attributes), "attributes");
}

void TestHighlights::aTagAndItsPartnerLightUp()
{
    write("<div id=\"a\"><p>text</p></div>");
    ask(SCI_GOTOPOS, 2);
    QTest::qWait(200);
    QCOMPARE(lit(MatchingTags::tagIndicator), QByteArray());  // plain text has no tags
    Document *document = m_window->documentTabs()->current();
    document->setLanguage("html");
    QTRY_COMPARE(lit(MatchingTags::tagIndicator), QByteArray("<div|>|</div>"));
    QCOMPARE(lit(MatchingTags::attributeIndicator), QByteArray("id=\"a\""));
    QVERIFY(!document->isUnsaved());
    ask(SCI_GOTOPOS, 13);
    QTRY_COMPARE(lit(MatchingTags::tagIndicator), QByteArray("<p>|</p>"));
    QCOMPARE(lit(MatchingTags::attributeIndicator), QByteArray());
    ask(SCI_GOTOPOS, 17);
    QTRY_COMPARE(lit(MatchingTags::tagIndicator), QByteArray());
    HighlightRules rules;
    rules.showsAttributes = false;
    setRules(rules);
    ask(SCI_GOTOPOS, 2);
    QTRY_COMPARE(lit(MatchingTags::tagIndicator), QByteArray("<div|>|</div>"));
    QCOMPARE(lit(MatchingTags::attributeIndicator), QByteArray());
    rules.showsTags = false;
    setRules(rules);
    QTRY_COMPARE(lit(MatchingTags::tagIndicator), QByteArray());
}

void TestHighlights::addressesAreFound_data()
{
    QTest::addColumn<QByteArray>("text");
    QTest::addColumn<QByteArray>("links");

    const auto add = [](const char *name, const char *text, const char *links) { QTest::newRow(name) << QByteArray(text) << QByteArray(links); };
    add("the usual types", "http://a.b HTTPS://c.d/e?f=g&h#i ftp://j mailto:k@l.m file:///n/o",
        "http://a.b|HTTPS://c.d/e?f=g&h#i|ftp://j|mailto:k@l.m|file:///n/o");
    add("a sentence", "See http://a.b/c. Or https://d.e, or (http://f.g/h)! \"http://i.j\"? 'http://k.l'.",
        "http://a.b/c|https://d.e|http://f.g/h|http://i.j|http://k.l");
    add("brackets of its own", "http://a.b/c_(d) and (http://a.b/c_(d)).", "http://a.b/c_(d)|http://a.b/c_(d)");
    add("in a tag", "<a href=\"http://a.b/c\">http://d.e</a>", "http://a.b/c|http://d.e");
    add("in Markdown", "[x](http://a.b/c) http://d:80/e", "http://a.b/c|http://d:80/e");
    add("not only ASCII", "http://a.b/caf\xc3\xa9 \xe2\x80\x9chttp://c.d\xe2\x80\x9d x", "http://a.b/caf\xc3\xa9|http://c.d");
    add("no address", "http:// http: xhttp://a file: mailto: a:b std::file://", "");
    add("own types", "ssh:host TEL:+123 git+x://y zssh:host ssh: end", "ssh:host|TEL:+123|git+x://y");
}

void TestHighlights::addressesAreFound()
{
    QFETCH(QByteArray, text);
    QByteArrayList parts;
    for (const text_search::Range &link : link_finder::in({text.constData(), static_cast<std::size_t>(text.size())}, link_finder::startsWith("ssh: tel  git+x:// :")))
        parts << text.mid(link.start, link.end - link.start);
    QTEST(parts.join('|'), "links");
}

void TestHighlights::theNextTabLightsUpWhenOneCloses()
{
    const QByteArray text = "<p>http://a.b</p>";
    const auto fill = [&] {
        write(text);
        m_window->documentTabs()->current()->markSaved();
        m_window->documentTabs()->current()->setLanguage("html");
        ask(SCI_GOTOPOS, 1);
    };
    fill();
    m_window->fileCommands()->newFile();
    fill();
    QTRY_COMPARE(lit(MatchingTags::tagIndicator), QByteArray("<p>|</p>"));
    QTRY_COMPARE(lit(TextLinks::lineIndicator), QByteArray("http://a.b"));
    // The same text, with the caret at the same place.
    m_window->actionFor(Command::Close)->trigger();
    QCOMPARE(m_window->documentTabs()->count(), 1);
    QTRY_COMPARE(lit(MatchingTags::tagIndicator), QByteArray("<p>|</p>"));
    QTRY_COMPARE(lit(TextLinks::lineIndicator), QByteArray("http://a.b"));
}

void TestHighlights::aLinkOpensByADoubleClick()
{
    QList<QUrl> opened;
    bool succeeds = true;
    m_window->textHighlights()->links()->setOpener([&](const QUrl &url) {
        opened << url;
        return succeeds;
    });
    write("see http://a.b/c. Or not\n");
    QTRY_COMPARE(lit(TextLinks::lineIndicator), QByteArray("http://a.b/c"));
    QVERIFY(!m_window->documentTabs()->current()->isUnsaved());
    const auto clickAt = [this](Scintilla::sptr_t place) {
        QTest::qWait(QApplication::doubleClickInterval() + 50);
        const QPoint point(static_cast<int>(ask(SCI_POINTXFROMPOSITION, 0, place)) + 2, static_cast<int>(ask(SCI_POINTYFROMPOSITION, 0, place)) + 4);
        QTest::mouseClick(area()->viewport(), Qt::LeftButton, {}, point);
        QTest::mouseDClick(area()->viewport(), Qt::LeftButton, {}, point);
        QCoreApplication::processEvents();
    };
    clickAt(22);
    QCOMPARE(opened, QList<QUrl>());
    clickAt(8);
    QCOMPARE(opened, QList<QUrl>({QUrl("http://a.b/c")}));
    succeeds = false;
    clickAt(8);
    QCOMPARE(m_window->statusBar()->currentMessage(), QString("The link can't be opened: \"http://a.b/c\"."));
    HighlightRules rules;
    rules.showsLinks = false;
    setRules(rules);
    QTRY_COMPARE(lit(TextLinks::lineIndicator), QByteArray());
    opened.clear();
    clickAt(8);
    QCOMPARE(opened, QList<QUrl>());
}

void TestHighlights::aProgramIsNeverStarted()
{
    const auto make = [this](const QString &name, const QByteArray &bytes, bool isExecutable) {
        QFile file(m_folder->filePath(name));
        if (file.open(QIODevice::WriteOnly))
            file.write(bytes);
        file.close();
        if (isExecutable)
            file.setPermissions(file.permissions() | QFileDevice::ExeOwner);
        return QUrl::fromLocalFile(file.fileName());
    };
    const QUrl folder = QUrl::fromLocalFile(QFileInfo(m_folder->path()).absoluteFilePath());
    const QUrl text = make("a b.txt", "text\n", false);
    QCOMPARE(TextLinks::toOpen(text.toString(QUrl::FullyEncoded)), text);
    QCOMPARE(TextLinks::toOpen(folder.toString()), folder);
    const QUrl onWindowsDrive = make("notes.txt", "text\n", true);
    QCOMPARE(TextLinks::toOpen(onWindowsDrive.toString()), onWindowsDrive);
    for (const QUrl &program : {
#ifndef Q_OS_WIN  // a program is known by its extension there
             make("run", "#!/bin/sh\n", true), make("own", "#!/opt/own\n", true), make("data", QByteArray("\x01\x02\x00\x03", 4), true), make("b.desktop", "[Desktop Entry]\n", false),
#endif
             make("a.sh", "#!/bin/sh\n", false), make("c.py", "x = 1\n", false)})
        QCOMPARE(TextLinks::toOpen(program.toString()), folder);
    QVERIFY(!TextLinks::toOpen(QUrl::fromLocalFile(m_folder->filePath("gone")).toString()).isValid());
    QCOMPARE(TextLinks::toOpen("http://a.b/c.sh"), QUrl("http://a.b/c.sh"));
}

void TestHighlights::theSettingsWork()
{
    write("ssh:host http://a.b\n");
    m_preferences->open();
    auto *page = m_preferences->window()->findChild<HighlightingPage *>();
    QVERIFY(page != nullptr);
    QVERIFY(page->sameWordBox()->isChecked() && !page->sameWordCaseBox()->isChecked() && page->sameWordWholeBox()->isChecked() && !page->sameWordAsFindBox()->isChecked());
    QVERIFY(page->tagsBox()->isChecked() && page->attributesBox()->isChecked() && !page->zonesBox()->isChecked());
    QVERIFY(page->linksBox()->isChecked() && page->underlineBox()->isChecked() && !page->boxBox()->isChecked());
    page->extraTypesField()->setText("ssh:");
    QTRY_COMPARE(lit(TextLinks::lineIndicator), QByteArray("ssh:host|http://a.b"));
    QCOMPARE(ask(SCI_INDICGETSTYLE, TextLinks::lineIndicator), INDIC_PLAIN);
    page->underlineBox()->click();
    page->boxBox()->click();
    QTRY_COMPARE(ask(SCI_INDICGETSTYLE, TextLinks::lineIndicator), INDIC_HIDDEN);
    QCOMPARE(ask(SCI_INDICGETHOVERSTYLE, TextLinks::lineIndicator), INDIC_FULLBOX);
    page->sameWordAsFindBox()->click();
    QVERIFY(!page->sameWordCaseBox()->isEnabled() && !page->sameWordWholeBox()->isEnabled() && page->sameWordAsFindBox()->isEnabled());
    page->tagsBox()->click();
    QVERIFY(!page->attributesBox()->isEnabled() && !page->zonesBox()->isEnabled());
    QVERIFY(page->hasChanges());
    page->save();
    const HighlightRules changed = m_window->textHighlights()->rules();
    startProgram();
    QCOMPARE(m_window->textHighlights()->rules(), changed);
    m_preferences->open();
    page = m_preferences->window()->findChild<HighlightingPage *>();
    page->restoreDefaults();
    QCOMPARE(m_window->textHighlights()->rules(), HighlightRules());
    page->revert();
    QCOMPARE(m_window->textHighlights()->rules(), changed);
}

QTEST_MAIN(TestHighlights)
#include "test_highlights.moc"
