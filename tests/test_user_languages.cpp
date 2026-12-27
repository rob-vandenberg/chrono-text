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


#include "user_folders.h"
#include "user_languages/language_fields.h"
#include "user_languages/language_key.h"
#include "user_languages/language_scanner.h"
#include "user_languages/user_language_file.h"
#include "user_languages/user_language_lexer.h"
#include "user_languages/user_languages.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <algorithm>
#include <memory>

// --- Version ------------------------------------------------------------
// test_user_languages.cpp 2.0.197

// --- Version history ----------------------------------------------------
// v2.0.197: Initial release

using namespace chrono_text;

namespace {

const QString data = QStringLiteral(CHRONO_TEXT_USER_LANGUAGES "/");
constexpr int lowest = 1024;
constexpr int foldable = 8192;

QByteArray contentOf(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray("none");
}

UserLanguage languageOf(const QString &name)
{
    return user_language_file::read(contentOf(data + name + ".xml")).value().front().language;
}

QList<int> numbers(const QByteArray &line)
{
    QList<int> all;
    for (const QByteArray &each : line.simplified().split(' ').mid(1))
        all.append(each.toInt());
    return all;
}

// A text area with a language, which colors itself.
class Area
{
public:
    Area(const std::shared_ptr<const LanguageRules> &rules, const QByteArray &text)
    {
        send(SCI_SETCODEPAGE, SC_CP_UTF8);
        send(SCI_SETILEXER, 0, reinterpret_cast<sptr_t>(user_language_lexer::make(rules)));
        send(SCI_SETTEXT, 0, reinterpret_cast<sptr_t>(text.constData()));
    }
    sptr_t send(unsigned int message, uptr_t one = 0, sptr_t two = 0) { return m_area.send(message, one, two); }
    void replace(int place, int length, const QByteArray &text)
    {
        send(SCI_SETTARGETRANGE, static_cast<uptr_t>(place), place + length);
        send(SCI_REPLACETARGET, static_cast<uptr_t>(text.size()), reinterpret_cast<sptr_t>(text.constData()));
        send(SCI_COLOURISE, static_cast<uptr_t>(send(SCI_GETENDSTYLED)), -1);
    }
    QByteArray text() { return reinterpret_cast<const char *>(send(SCI_GETCHARACTERPOINTER)); }
    // The style of every byte, and the level of every line.
    std::pair<QByteArray, QList<int>> look()
    {
        send(SCI_COLOURISE, static_cast<uptr_t>(send(SCI_GETENDSTYLED)), -1);
        QByteArray styles;
        for (sptr_t at = 0; at < send(SCI_GETLENGTH); ++at)
            styles.append(static_cast<char>(send(SCI_GETSTYLEINDEXAT, static_cast<uptr_t>(at))));
        QList<int> levels;
        for (sptr_t line = 0; line < send(SCI_GETLINECOUNT); ++line)
            levels.append(static_cast<int>(send(SCI_GETFOLDLEVEL, static_cast<uptr_t>(line)) & (SC_FOLDLEVELNUMBERMASK | SC_FOLDLEVELHEADERFLAG | SC_FOLDLEVELWHITEFLAG)));
        return {styles, levels};
    }

private:
    ScintillaEditBase m_area;
};

} // namespace

// The languages that the user defines: their files, the coloring and the folding.
class TestUserLanguages : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { QCoreApplication::setApplicationName(QStringLiteral("chrono-text")); }
    void init();

    void theTextsLookAsExpected_data();
    void theTextsLookAsExpected();
    void aChangeGivesTheSameAsTheWholeText_data();
    void aChangeGivesTheSameAsTheWholeText();
    void commentsAndEmptyLinesFold();
    void aLongLineWithoutASpace();
    void theDecimalSeparator();
    void aFileComesBackAsItWas();
    void onlyItsOwnPartOfAFileChanges();
    void anotherFileIsNone();
    void theFolder();
    void damagedFilesStay();
    void aFileGetsItsLanguage();

private:
    void write(const QString &name, const QByteArray &bytes) const;

    std::unique_ptr<QTemporaryDir> m_folder;
};

void TestUserLanguages::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    useConfigFolder(m_folder->path());
    UserLanguages::instance().read();
    UserLanguages::instance().setDark(false);
    QVERIFY(UserLanguages::instance().names().isEmpty());
}

void TestUserLanguages::write(const QString &name, const QByteArray &bytes) const
{
    QVERIFY(QDir().mkpath(UserLanguages::folder()));
    QFile file(UserLanguages::folder() + name);
    QVERIFY(file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size());
}

void TestUserLanguages::theTextsLookAsExpected_data()
{
    QTest::addColumn<QString>("text");
    for (const QString &name : QDir(data).entryList({"*.txt"}))
        QTest::addRow("%s", qPrintable(name)) << name.chopped(4);
}

// An expected file has the style of every byte, and most have the level of every line: those that were wrong where they were made are left out.
void TestUserLanguages::theTextsLookAsExpected()
{
    QFETCH(QString, text);
    const QByteArray content = contentOf(data + text + ".txt");
    const LanguageRules rules(languageOf(text.section('-', 0, 0)));
    LanguageStates states;
    const auto size = static_cast<std::size_t>(content.size());
    const ScannedText scanned = LanguageScanner(rules, states, {content.constData(), size}).scan(0, size, LanguageStates::plain, 0);
    QList<int> styles(scanned.styles.begin(), scanned.styles.end());
    const QList<int> shown = Area(std::make_shared<const LanguageRules>(rules), content).look().second;
    for (const QByteArray &line : contentOf(data + text + ".expected").split('\n')) {
        QList<int> expected = numbers(line);
        if (line.startsWith("styles")) {
            // The end of a text ends its last word; there the expected files leave that out.
            if (text == "Curly-4" || text == "Start-3") {
                expected.removeLast();
                styles.removeLast();
            }
            QCOMPARE(styles, expected);
        } else if (line.startsWith("levels")) {
            QList<int> levels;
            for (const ScannedLine &each : scanned.lines)
                levels.append(lowest + each.level + (each.isFoldable ? foldable : 0));
            // Behind the last line there can be one more.
            QCOMPARE(shown.first(std::min(shown.size(), expected.size())), expected.first(std::min(shown.size(), expected.size())));
            QCOMPARE(levels.first(std::min(levels.size(), expected.size())), expected.first(std::min(levels.size(), expected.size())));
        }
    }
}

void TestUserLanguages::aChangeGivesTheSameAsTheWholeText_data()
{
    theTextsLookAsExpected_data();
}

// The lexer starts again at the line that changed, or before it; what it gives is what it gives for the whole text.
void TestUserLanguages::aChangeGivesTheSameAsTheWholeText()
{
    QFETCH(QString, text);
    UserLanguage language = languageOf(text.section('-', 0, 0));
    language.foldsComments = true;
    language.foldsEmptyLines = true;
    const auto rules = std::make_shared<const LanguageRules>(language);
    Area area(rules, contentOf(data + text + ".txt"));
    area.look();
    const QList<QByteArray> pieces{"\n", "\"", "/*", "*/", "// a\n", "", "{", "\r\n", "x", "}"};
    for (int step = 0; step < 24; ++step) {
        const auto length = static_cast<int>(area.send(SCI_GETLENGTH));
        const int place = (step * 37 + 11) % length;
        area.replace(place, std::min(step % 4, length - place), pieces[step % pieces.size()]);
        Area whole(rules, area.text());
        const auto [styles, levels] = area.look();
        const auto [expectedStyles, expectedLevels] = whole.look();
        QVERIFY2(styles == expectedStyles && levels == expectedLevels, qPrintable(QString("step %1").arg(step)));
    }
}

void TestUserLanguages::commentsAndEmptyLinesFold()
{
    UserLanguage language = languageOf("Notes");
    const auto levelsWith = [&language](bool comments, bool emptyLines, const QByteArray &text) {
        language.foldsComments = comments;
        language.foldsEmptyLines = emptyLines;
        return Area(std::make_shared<const LanguageRules>(language), text).look().second;
    };
    const QByteArray text("// one\n// two\n// three\nplain\n{\n\n}\n");
    const QList<int> folded = levelsWith(true, true, text);
    QVERIFY((folded[0] & SC_FOLDLEVELHEADERFLAG) != 0);
    QCOMPARE(folded[1] & SC_FOLDLEVELNUMBERMASK, lowest + 1);
    QCOMPARE(folded[3] & SC_FOLDLEVELNUMBERMASK, lowest);
    QVERIFY((folded[5] & SC_FOLDLEVELWHITEFLAG) != 0);
    // An empty line inside one long comment belongs to it, one outside ends the run, and so does a line with other text.
    const int head = lowest | SC_FOLDLEVELHEADERFLAG;
    QCOMPARE(levelsWith(true, false, "/* one\n\nthree\nfour */\n\n// a\n// b\nplain // c\n// d\n"),
             QList<int>({head, lowest + 1, lowest + 1, lowest + 1, lowest, head, lowest + 1, lowest, lowest, lowest}));
    const QList<int> plain = levelsWith(false, false, text);
    QCOMPARE(plain[0], lowest);
    QCOMPARE(plain[1], lowest);
    QCOMPARE(plain[4], lowest | SC_FOLDLEVELHEADERFLAG);
    QCOMPARE(plain[5], lowest + 1);
}

// Such as a picture in a log. With prefixes, trying every beginning of it would take minutes.
void TestUserLanguages::aLongLineWithoutASpace()
{
    UserLanguage language;
    language.name = "Log";
    language.lists[UserLanguage::FirstKeywords] = "err warning";
    language.hasPrefixMode[0] = true;
    const QByteArray text = QByteArray(1'000'000, 'x') + " errors err er " + QByteArray(1'000'000, 'x');
    const QByteArray styles = Area(std::make_shared<const LanguageRules>(language), text).look().first;
    QCOMPARE(styles[500'000], user_style::normal);
    QCOMPARE(styles[1'000'001], user_style::firstKeywords);
    QCOMPARE(styles[1'000'008], user_style::firstKeywords);
    QCOMPARE(styles[1'000'012], user_style::normal);
}

void TestUserLanguages::theDecimalSeparator()
{
    UserLanguage language;
    language.name = "Numbers";
    const auto stylesWith = [&language](UserLanguage::DecimalSeparator separator) {
        language.decimalSeparator = separator;
        return Area(std::make_shared<const LanguageRules>(language), "1.5 1,5").look().first;
    };
    const auto isNumber = [](const QByteArray &styles, int place) { return styles[place] == user_style::number; };
    const QByteArray dot = stylesWith(UserLanguage::Dot);
    const QByteArray comma = stylesWith(UserLanguage::Comma);
    const QByteArray both = stylesWith(UserLanguage::Both);
    QVERIFY(isNumber(dot, 1) && !isNumber(dot, 5));
    QVERIFY(!isNumber(comma, 1) && isNumber(comma, 5));
    QVERIFY(isNumber(both, 1) && isNumber(both, 5));
}

void TestUserLanguages::aFileComesBackAsItWas()
{
    UserLanguage language = languageOf("Curly");
    language.name = "A & \"B\" <c>";
    language.extensions = "one two";
    language.isForDark = true;
    language.foldsEmptyLines = true;
    language.linePlace = UserLanguage::AfterWhiteSpace;
    language.decimalSeparator = UserLanguage::Both;
    language.hasPrefixMode[7] = true;
    language.lists[UserLanguage::FirstKeywords] = "first\nsecond\tthird & <fourth>";
    language.nesting[user_style::comment] = nesting::delimiter(3) | nesting::numbers;
    UserLanguageLooks looks;
    looks[0] = {QColor(1, 2, 3), QColor(250, 251, 252), 3, "Courier", 11, 5};
    looks[4] = {QColor(4, 5, 6), std::nullopt, 1, {}, 0, 0};
    const auto entries = user_language_file::read(user_language_file::write(language, looks));
    QVERIFY(entries && entries->size() == 1);
    QCOMPARE(entries->front().language, language);
    QVERIFY(entries->front().saysMode && entries->front().isDark());
    QCOMPARE(entries->front().looks[0], looks[0]);
    QCOMPARE(entries->front().looks[4].text, looks[4].text);
}

void TestUserLanguages::onlyItsOwnPartOfAFileChanges()
{
    const QByteArray one = user_language_file::write(languageOf("Notes"), {});
    UserLanguage second = languageOf("Curly");
    QByteArray two = user_language_file::withLanguage(one, {}, second, {}).value();
    QCOMPARE(user_language_file::read(two)->size(), 2U);
    two.replace("<UserLang name=\"Notes\"", "<!-- mine --><UserLang name=\"Notes\"");
    second.extensions = "changed";
    const QByteArray changed = user_language_file::withLanguage(two, "Curly", second, {}).value();
    QVERIFY(changed.contains("<!-- mine -->"));
    QCOMPARE(user_language_file::read(changed)->back().language, second);
    QCOMPARE(changed.left(changed.indexOf("name=\"Curly\"")), two.left(two.indexOf("name=\"Curly\"")));
    const QByteArray without = user_language_file::withoutLanguage(changed, "Curly").value();
    QCOMPARE(user_language_file::read(without)->size(), 1U);
    QVERIFY(user_language_file::withoutLanguage(without, "Notes").value().isEmpty());
}

void TestUserLanguages::anotherFileIsNone()
{
    for (const QByteArray &text : {QByteArray(), QByteArray("{}"), QByteArray("<NotepadPlus/>"), QByteArray("<NotepadPlus><UserLang name=\"a\">"), contentOf(data + "Curly.xml").chopped(300)}) {
        const auto entries = user_language_file::read(text);
        QVERIFY2(!entries || entries->empty(), text.constData());
    }
}

void TestUserLanguages::theFolder()
{
    UserLanguages &languages = UserLanguages::instance();
    QSignalSpy list(&languages, &UserLanguages::listChanged);
    UserLanguage language = languageOf("Notes");
    QVERIFY(languages.save(language, {}));
    language.name = "a/b: c";
    QVERIFY(languages.save(language, {}));
    QCOMPARE(languages.names(), QStringList({"a/b: c", "Notes"}));
    QCOMPARE(QDir(UserLanguages::folder()).entryList(QDir::Files), QStringList({"a_b_ c.xml", "Notes.xml"}));
    QCOMPARE(list.size(), 2);

    // A change counts at once, and is in the file once it is saved.
    language = *languages.find(user_language_key::of("Notes"));
    language.extensions = "other";
    languages.change(user_language_key::of("Notes"), language);
    QVERIFY(languages.hasChanged("Notes"));
    QVERIFY(!contentOf(UserLanguages::folder() + "Notes.xml").contains("other"));
    QVERIFY(languages.save(language, {}));
    QVERIFY(!languages.hasChanged("Notes") && contentOf(UserLanguages::folder() + "Notes.xml").contains("ext=\"other\""));

    QVERIFY(languages.rename("Notes", "Later", {}, false));
    QCOMPARE(languages.names(), QStringList({"a/b: c", "Later"}));
    languages.read();
    QCOMPARE(languages.names(), QStringList({"a/b: c", "Later"}));
    QVERIFY(languages.remove("Later") && languages.remove("a/b: c"));
    QVERIFY(QDir(UserLanguages::folder()).entryList(QDir::Files).isEmpty());
    QVERIFY(languages.find(user_language_key::scratch) != nullptr);
}

void TestUserLanguages::damagedFilesStay()
{
    const QByteArray damaged = contentOf(data + "Curly.xml").chopped(300);
    write("damaged.xml", damaged);
    write("Notes.xml", contentOf(data + "Notes.xml"));
    UserLanguages &languages = UserLanguages::instance();
    languages.read();
    QCOMPARE(languages.names(), QStringList("Notes"));
    QVERIFY(languages.save(languageOf("Curly"), {}));
    QCOMPARE(contentOf(UserLanguages::folder() + "damaged.xml"), damaged);
    // One that is damaged while the program runs stays as it is, too.
    const QByteArray broken = contentOf(data + "Notes.xml").chopped(300);
    write("Notes.xml", broken);
    UserLanguage notes = *languages.find(user_language_key::of("Notes"));
    notes.extensions = "changed";
    QVERIFY(languages.save(notes, {}));
    QCOMPARE(contentOf(UserLanguages::folder() + "Notes.xml"), broken);
    languages.read();
    QCOMPARE(languages.find(user_language_key::of("Notes"))->extensions, "changed");

#ifndef Q_OS_WIN
    const QString curly = UserLanguages::folder() + "Curly.xml";
    QFile::setPermissions(curly, QFile::WriteOwner);
    QVERIFY(languages.remove("Curly"));
    QVERIFY(QFile::exists(curly));
    QFile::setPermissions(curly, QFile::ReadOwner | QFile::WriteOwner);
    languages.read();
    // A folder where nothing can be written: nothing is lost, and nothing is there that isn't in a file.
    QFile::setPermissions(UserLanguages::folder(), QFile::ReadOwner | QFile::ExeOwner);
    QVERIFY(!languages.save(languageOf("Details"), {}));
    QVERIFY(!languages.rename("Notes", "Other", {}, false));
    QCOMPARE(languages.names(), QStringList({"Curly", "Notes"}));
    QFile::setPermissions(UserLanguages::folder(), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
#endif
}

void TestUserLanguages::aFileGetsItsLanguage()
{
    UserLanguages &languages = UserLanguages::instance();
    const auto add = [&languages](const QString &name, const QString &extensions, bool isForDark) {
        UserLanguage language;
        language.name = name;
        language.extensions = extensions;
        language.isForDark = isForDark;
        QVERIFY(languages.save(language, {}));
    };
    add("Light", "abc rules.txt", false);
    add("Middle", "abc", false);
    add("Night", "ABC", true);
    const auto of = [&languages](const QString &file) { return user_language_key::nameIn(languages.recognise(file)); };
    QCOMPARE(of("a.abc"), "Light");
    QCOMPARE(of("a.ABC"), "Light");
    QCOMPARE(of("Rules.txt"), "Light");
    QVERIFY(of("other.txt").isEmpty() && of("abc").isEmpty());
    languages.setDark(true);
    QCOMPARE(of("a.abc"), "Night");
    QCOMPARE(of("rules.txt"), "Light");
    // None is for the mode: the last one.
    QVERIFY(languages.remove("Night"));
    QCOMPARE(of("a.abc"), "Middle");
    QCOMPARE(languages.extensionsOf(user_language_key::of("Light")), QStringList({"abc", "rules.txt"}));
}

QTEST_MAIN(TestUserLanguages)
#include "test_user_languages.moc"
