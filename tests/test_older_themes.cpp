#include "user_folders.h"
#include "editor_themes/layered_theme.h"
#include "editor_themes/older_themes.h"
#include "editor_themes/text_theme.h"
#include "editor_themes/theme_files.h"
#include "editor_themes/theme_json.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <memory>

// --- Version ------------------------------------------------------------
// test_older_themes.cpp 1.2.174

// --- Version history ----------------------------------------------------
// v1.2.174: The default themes have no font on Windows
// v1.2.172: Also runs on Windows
// v1.2.164: Only the older files of Chrono Light are read; an unchanged copy has a test of its own
// v1.2.160: Files with clear names and places
// v1.2.155: Initial release

using namespace chrono_text;

// The themes of before 1.2.155 in the user's themes folder, at the first start of a version that has its own kind of theme files.
class TestOlderThemes : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void everyThemeIsConvertedOnce();
    void anUnchangedCopyNeedsNoFile();
    void aThemeOfThatNameStays();
    void aDamagedFileIsToldOnce();
    void whatCantBeWrittenIsTriedAgain();
    void withoutAThemesFolder();

private:
    static QByteArray read(const QString &file);
    static QByteArray shipped(const QString &name) { return read(QStringLiteral(CHRONO_TEXT_OLD_THEMES "/") + name); }
    // The light theme as it came with the program. On Windows it has no font of its own (theme_files).
    static QByteArray asShipped()
    {
        QByteArray text = shipped("chrono-light.xml");
#ifdef Q_OS_WIN
        const qsizetype from = text.indexOf("fontName=", text.indexOf("name=\"Default Style\""));
        text.replace(from, text.indexOf("fontStyle=", from) - from, "fontName=\"\" ");
#endif
        return text;
    }
    QString folder() const { return m_folder->filePath(CONFIG_ROOT "chrono-text/themes/"); }
    void write(const QString &name, const QByteArray &text) const;

    std::unique_ptr<QTemporaryDir> m_folder;
};

void TestOlderThemes::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    useConfigFolder(m_folder->path());
    QVERIFY(QDir().mkpath(folder()));
}

void TestOlderThemes::cleanup()
{
    QFile::setPermissions(folder(), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    m_folder.reset();
}

QByteArray TestOlderThemes::read(const QString &file)
{
    QFile input(file);
    return input.open(QIODevice::ReadOnly) ? input.readAll() : QByteArray("none");
}

void TestOlderThemes::write(const QString &name, const QByteArray &text) const
{
    QFile output(folder() + name);
    QVERIFY(output.open(QIODevice::WriteOnly));
    output.write(text);
}

void TestOlderThemes::everyThemeIsConvertedOnce()
{
    const QByteArray mine = asShipped();
    const QByteArray changed = asShipped().replace("fgColor=\"008000\"", "fgColor=\"123456\"");
    write("Mine.xml", mine);
    write("chrono-light.xml", changed);
    QCOMPARE(older_themes::convert(), QStringList());
    // The older files stay as they are.
    QCOMPARE(read(folder() + "Mine.xml"), mine);
    QCOMPARE(read(folder() + "chrono-light.xml"), changed);
    QCOMPARE(*theme_files::read(folder() + "Mine.json"), *theme_files::shipped("chrono-light.json"));
    // One with the name of a shipped theme is a changed copy.
    const std::optional<LayeredTheme> copy = theme_json::read(read(folder() + "chrono-light.json"));
    QVERIFY(copy.has_value());
    QCOMPARE(copy->changedTheme, QString("chrono-light.json"));
    const std::vector<ThemeStyle> styles = text_themes::load("chrono-light.json").lexer("cpp")->styles;
    constexpr int comment = 1;
    QCOMPARE(std::find_if(styles.begin(), styles.end(), [](const ThemeStyle &style) { return style.id == comment; })->foreground, std::optional(QColor(0x12, 0x34, 0x56)));
    QVERIFY(text_themes::names().contains("Mine.json"));
    QCOMPARE(text_themes::names().filter(".xml"), QStringList());
    // Deleted later, by the user or by Delete All Settings, they don't come back.
    QVERIFY(QFile::remove(folder() + "Mine.json") && QFile::remove(folder() + "chrono-light.json"));
    QCOMPARE(older_themes::convert(), QStringList());
    QCOMPARE(read(folder() + "Mine.json"), QByteArray("none"));
    QCOMPARE(read(folder() + "chrono-light.json"), QByteArray("none"));
    // One that comes later is converted.
    write("Later.xml", mine);
    QCOMPARE(older_themes::convert(), QStringList());
    QVERIFY(QFile::exists(folder() + "Later.json"));
}

void TestOlderThemes::anUnchangedCopyNeedsNoFile()
{
    write("chrono-light.xml", asShipped());  // as it came with the program
    QCOMPARE(older_themes::convert(), QStringList());
    QCOMPARE(read(folder() + "chrono-light.json"), QByteArray("none"));
}

void TestOlderThemes::aThemeOfThatNameStays()
{
    const QByteArray own = theme_json::write(*theme_files::shipped("Obsidian.json"));
    write("Mine.json", own);
    write("Mine.xml", shipped("chrono-light.xml"));
    QCOMPARE(older_themes::convert(), QStringList());
    QCOMPARE(read(folder() + "Mine.json"), own);
}

void TestOlderThemes::aDamagedFileIsToldOnce()
{
    write("Broken.xml", shipped("chrono-light.xml").left(5000));
    write("Mine.xml", shipped("chrono-light.xml"));
    QCOMPARE(older_themes::convert(), QStringList("Broken.xml"));
    QVERIFY(QFile::exists(folder() + "Mine.json"));
    QVERIFY(!QFile::exists(folder() + "Broken.json"));
    QCOMPARE(older_themes::convert(), QStringList());
}

void TestOlderThemes::whatCantBeWrittenIsTriedAgain()
{
    write("Mine.xml", shipped("chrono-light.xml"));
    QVERIFY(QFile::setPermissions(folder(), QFile::ReadOwner | QFile::ExeOwner));
    if (QFile(folder() + "probe").open(QIODevice::WriteOnly))
        QSKIP("this user can write everywhere");
    QCOMPARE(older_themes::convert(), QStringList("Mine.xml"));
    QVERIFY(QFile::setPermissions(folder(), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
    QCOMPARE(older_themes::convert(), QStringList());
    QVERIFY(QFile::exists(folder() + "Mine.json"));
}

void TestOlderThemes::withoutAThemesFolder()
{
    QVERIFY(QDir(folder()).removeRecursively());
    QCOMPARE(older_themes::convert(), QStringList());
    QVERIFY(!QDir(folder()).exists());
}

QTEST_MAIN(TestOlderThemes)
#include "test_older_themes.moc"
