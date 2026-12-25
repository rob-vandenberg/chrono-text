#include "editor_themes/layered_theme.h"
#include "editor_themes/text_theme.h"
#include "editor_themes/theme_json.h"

#include <QDir>
#include <QFile>
#include <QTest>

// --- Version ------------------------------------------------------------
// test_theme_json.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: High-contrast light and dark, borders in themes
// v1.2.160: Files with clear names and places
// v1.2.154: Initial release

using namespace chrono_text;

// The program's own theme files, and the changed copies of the shipped themes.
class TestThemeJson : public QObject
{
    Q_OBJECT

private slots:
    void everythingComesBack();
    void theShippedFilesAreWrittenTheSame();
    void aDamagedFileIsNoTheme();
    void aWrongValueLeavesTheRest();
    void aCopyHoldsOnlyTheChanges();
    void anUpdateReachesTheCopy();
    void aCopyWithoutChangesIsEmpty();

private:
    static LayeredTheme theme();
};

LayeredTheme TestThemeJson::theme()
{
    LayeredTheme theme;
    theme.isDark = true;
    theme.general["Default Style"] = {QColor("#101112"), QColor("#202122"), QColor("#303132"), QString("Noto \"Sans\" Ωmega"), 11, 0, 3, 0};
    theme.general["Caret colour"].text = QColor("#ABCDEF");
    theme.standard[StandardColor::Comments].text = QColor("#00FF00");
    theme.standard[StandardColor::EscapeSequences].background = QColor("#000001");
    LanguageValues &cpp = theme.languages["cpp"];
    cpp.parts[5].style = 1 | 4;
    cpp.parts[16].text = QColor("#FF0000");
    cpp.words["instre1"] = "one <two> \"three\"";
    cpp.extensions = QStringList{"cppx", "inl"};
    theme.languages["not in the table"].parts[200].text = QColor("#123456");
    return theme;
}

void TestThemeJson::everythingComesBack()
{
    const std::optional<LayeredTheme> read = theme_json::read(theme_json::write(theme()));
    QVERIFY(read.has_value());
    QVERIFY(*read == theme());
    // A theme with nothing of its own is a theme too.
    const std::optional<LayeredTheme> empty = theme_json::read(theme_json::write(LayeredTheme()));
    QVERIFY(empty.has_value());
    QVERIFY(*empty == LayeredTheme());
}

void TestThemeJson::theShippedFilesAreWrittenTheSame()
{
    for (const QString &folder : {QString(":/data/editor-themes/"), QString(":/data/root-themes/")}) {
        const QStringList files = QDir(folder).entryList({"*.json"});
        QVERIFY(!files.isEmpty());
        for (const QString &name : files) {
            QFile file(folder + name);
            QVERIFY(file.open(QIODevice::ReadOnly));
            // But for the version that wrote it.
            const auto lines = [](const QByteArray &text) {
                QList<QByteArray> all = text.split('\n');
                all.removeIf([](const QByteArray &line) { return line.contains("\"version\""); });
                return all;
            };
            const QByteArray text = file.readAll();
            const std::optional<LayeredTheme> read = theme_json::read(text);
            QVERIFY2(read.has_value(), qPrintable(name));
            const QList<QByteArray> written = lines(theme_json::write(*read));
            const QList<QByteArray> shipped = lines(text);
            for (qsizetype line = 0; line < std::min(written.size(), shipped.size()); ++line)
                QVERIFY2(written[line] == shipped[line], qPrintable(name + ": " + written[line] + " | " + shipped[line]));
            QCOMPARE(written.size(), shipped.size());
        }
    }
}

void TestThemeJson::aDamagedFileIsNoTheme()
{
    const QByteArray whole = theme_json::write(theme());
    QVERIFY(!theme_json::read(whole.left(whole.size() / 2)));
    QVERIFY(!theme_json::read(QByteArray()));
    QVERIFY(!theme_json::read("<Theme/>"));
    // Another JSON file, as a color theme of another editor.
    QVERIFY(!theme_json::read("{\"type\": \"dark\", \"colors\": {}, \"tokenColors\": []}"));
}

void TestThemeJson::aWrongValueLeavesTheRest()
{
    const std::optional<LayeredTheme> read = theme_json::read(
        "{\"editor-theme\": {\"theme\": \"light\", \"general\": {\"Normal text\": {\"text\": \"red-ish\", \"background\": \"#FFFFFF\", \"size\": \"big\", \"lineSpacing\": 900}}, "
        "\"standard\": 5, \"languages\": {\"cpp\": {\"parts\": {\"five\": {\"text\": \"#000000\"}, \"5\": {\"text\": \"#010203\"}}}}}}");
    QVERIFY(read.has_value());
    LayeredTheme expected;
    expected.general["Default Style"].background = QColor(Qt::white).toRgb();
    expected.languages["cpp"].parts[5].text = QColor(1, 2, 3);
    QVERIFY(*read == expected);
}

void TestThemeJson::aCopyHoldsOnlyTheChanges()
{
    LayeredTheme now = theme();
    now.general["Caret colour"].text = QColor("#000000");       // another color
    now.standard[StandardColor::Comments].text.reset();          // switched off
    now.standard[StandardColor::Comments].background = QColor("#0A0B0C");  // switched on
    now.languages["cpp"].parts.erase(5);
    now.languages["cpp"].words.clear();
    now.languages["cpp"].extensions.reset();
    now.languages["python"].parts[1].text = QColor("#111111");
    now.languages.erase("not in the table");
    const QByteArray text = theme_json::write(layered_theme::changes("Monokai", theme(), now));
    QVERIFY(text.contains("\"changes\": \"Monokai\""));
    QVERIFY(text.contains("\"comments\": {\"text\": null, \"background\": \"#0A0B0C\"}"));
    QVERIFY(!text.contains("Normal text"));  // not changed
    QVERIFY(!text.contains("\"16\""));
    const std::optional<LayeredTheme> copy = theme_json::read(text);
    QVERIFY(copy.has_value());
    QCOMPARE(copy->changedTheme, QString("Monokai"));
    QVERIFY(layered_theme::withChanges(theme(), *copy) == [&now] {
        LayeredTheme expected = now;
        std::erase_if(expected.standard, [](const auto &each) { return each.second.isEmpty(); });
        return expected;
    }());
}

void TestThemeJson::anUpdateReachesTheCopy()
{
    LayeredTheme now = theme();
    now.general["Caret colour"].text = QColor("#000000");
    now.languages["cpp"].parts[16].text.reset();
    const LayeredTheme copy = layered_theme::changes("Monokai", theme(), now);
    // The next version of the program has other colors for everything.
    LayeredTheme update = theme();
    update.general["Caret colour"].text = QColor("#999999");
    update.general["Default Style"].text = QColor("#888888");
    update.standard[StandardColor::Comments].text = QColor("#777777");
    update.languages["cpp"].parts[16].text = QColor("#666666");
    const LayeredTheme result = layered_theme::withChanges(update, copy);
    QCOMPARE(result.general.at("Caret colour").text, std::optional(QColor("#000000")));
    QVERIFY(!result.languages.at("cpp").parts.contains(16));
    QCOMPARE(result.general.at("Default Style").text, std::optional(QColor("#888888")));
    QCOMPARE(result.standard.at(StandardColor::Comments).text, std::optional(QColor("#777777")));
}

void TestThemeJson::aCopyWithoutChangesIsEmpty()
{
    const LayeredTheme copy = layered_theme::changes("Monokai", theme(), theme());
    QVERIFY(copy.general.empty() && copy.standard.empty() && copy.languages.empty());
    QVERIFY(layered_theme::withChanges(theme(), copy) == theme());
}

QTEST_GUILESS_MAIN(TestThemeJson)
#include "test_theme_json.moc"
