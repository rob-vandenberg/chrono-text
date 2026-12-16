#include "documents/document.h"
#include "documents/document_tabs.h"
#include "documents/encoding_detection.h"
#include "documents/encoding_menu.h"
#include "documents/encodings.h"
#include "documents/file_commands.h"
#include "main_window.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

#include <QAction>
#include <QCloseEvent>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include <deque>
#include <memory>

// --- Version ------------------------------------------------------------
// test_encodings.cpp 0.2.78

// --- Version history ----------------------------------------------------
// v0.2.78: The last letter of every character set
// v0.0.17: A second new tab keeps the first from being replaced
// v0.0.14: Initial release

using namespace chrono_text;

namespace {

void writeFile(const QString &path, const QByteArray &bytes)
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(bytes);
}

QByteArray fileBytes(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return file.readAll();
}

void type(Document *document, const char *text)
{
    document->textArea()->send(SCI_ADDTEXT, qstrlen(text), reinterpret_cast<Scintilla::sptr_t>(text));
}

// Russian text in Windows-1251, long enough for the character set to be recognised.
QByteArray russianIn1251()
{
    const QString text = QString::fromUtf8("Съешь же ещё этих мягких французских булок, да выпей чаю. "
                                           "Широкая электрификация южных губерний даст мощный толчок подъёму сельского хозяйства. ");
    return encodings::fromUtf8(text.repeated(4).toUtf8(), QStringLiteral("Windows-1251"));
}

} // namespace

class TestEncodings : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void cleanup();

    void aByteOrderMarkDecides();
    void aDeclarationDecides();
    void plainAsciiAndEmptyFilesAreUtf8();
    void validUtf8IsUtf8AndOtherBytesAreReadAsTheyWere();
    void utf16WithoutAMarkIsRecognised();
    void aCharacterSetIsRecognised();
    void aCharacterTheEncodingCannotHoldBecomesAQuestionMark();
    void theLastLetterIsRead();
    void oem720HasItsOwnTable();
    void aFileIsSavedInTheEncodingItWasReadIn();
    void switchingBetweenUnicodeFormsChangesOnlyTheSave();
    void switchingBetweenAnsiAndUtf8ReadsTheBytesTheOtherWay();
    void aCharacterSetReadsTheFileAgainAfterAsking();
    void losingTheUndoHistoryIsAskedFirst();
    void convertToKeepsTheCharacters();
    void theRadioMarkFollowsTheCurrentTab();
    void aKeptTabKeepsItsEncoding();
    void aByteTheSetDoesNotDefineIsWrittenBackUnchanged();
    void ansiAndUtf16KeepTheCharacters();
    void aChosenEncodingSurvivesReloadAndRestart();

private:
    QString path(const QString &name) const { return m_folder->filePath(name); }
    Document *current() const { return m_window->documentTabs()->current(); }
    FileCommands *files() const { return m_window->fileCommands(); }
    EncodingMenu *menu() const { return m_window->encodingMenuItems(); }

    std::unique_ptr<QTemporaryDir> m_folder;
    std::unique_ptr<MainWindow> m_window;
    std::deque<Answer> m_next;
    std::vector<Question> m_asked;
};

void TestEncodings::init()
{
    m_folder = std::make_unique<QTemporaryDir>();
    m_window = std::make_unique<MainWindow>();
    m_next.clear();
    m_asked.clear();
    files()->setAsker([this](QWidget *, const Question &question) {
        m_asked.push_back(question);
        if (m_next.empty())
            return question.answers.front();
        const Answer answer = m_next.front();
        m_next.pop_front();
        return answer;
    });
}

void TestEncodings::cleanup()
{
    m_window.reset();
    m_folder.reset();
}

void TestEncodings::aByteOrderMarkDecides()
{
    QCOMPARE(detectEncoding(QByteArray("\xEF\xBB\xBFhi", 5)), encodings::utf8Bom);
    QCOMPARE(detectEncoding(QByteArray("\xFE\xFF\0h", 4)), encodings::utf16BeBom);
    const DecodedFile little = decodeFile(QByteArray("\xFF\xFEh\0i\0", 6));
    QCOMPARE(little.encoding, encodings::utf16LeBom);
    QCOMPARE(little.text, QByteArray("hi"));  // the mark is not part of the text
}

void TestEncodings::aDeclarationDecides()
{
    QCOMPARE(detectEncoding("<?xml version=\"1.0\" encoding=\"windows-1251\"?>\n<a>\xE0</a>"), QString("Windows-1251"));
    QCOMPARE(detectEncoding("<html><head><meta charset=\"ISO-8859-2\"></head><body>\xB1</body></html>"), QString("ISO 8859-2"));
}

void TestEncodings::plainAsciiAndEmptyFilesAreUtf8()
{
    QCOMPARE(detectEncoding("plain text\n"), encodings::utf8);
    QCOMPARE(detectEncoding(QByteArray()), encodings::utf8);
}

void TestEncodings::validUtf8IsUtf8AndOtherBytesAreReadAsTheyWere()
{
    QCOMPARE(detectEncoding(QString::fromUtf8("café crème brûlée à côté de la fenêtre").toUtf8()), encodings::utf8);
    const QByteArray western = encodings::fromUtf8(QString::fromUtf8("café crème brûlée à côté de la fenêtre, déjà vu").toUtf8(), encodings::ansi);
    const DecodedFile decoded = decodeFile(western);
    QVERIFY(decoded.encoding != encodings::utf8);
    QCOMPARE(QString::fromUtf8(decoded.text), QString::fromUtf8("café crème brûlée à côté de la fenêtre, déjà vu"));
}

void TestEncodings::utf16WithoutAMarkIsRecognised()
{
    const DecodedFile decoded = decodeFile(QByteArray("h\0e\0l\0l\0o\0", 10));
    QCOMPARE(decoded.encoding, encodings::utf16Le);
    QCOMPARE(decoded.text, QByteArray("hello"));
}

void TestEncodings::aCharacterSetIsRecognised()
{
    const DecodedFile decoded = decodeFile(russianIn1251());
    QCOMPARE(decoded.encoding, QString("Windows-1251"));
    QVERIFY(QString::fromUtf8(decoded.text).startsWith(QString::fromUtf8("Съешь же ещё")));
}

void TestEncodings::aCharacterTheEncodingCannotHoldBecomesAQuestionMark()
{
    QCOMPARE(encodings::fromUtf8(QString::fromUtf8("a€b").toUtf8(), QStringLiteral("ISO 8859-1")), QByteArray("a?b"));
    QCOMPARE(encodings::fromUtf8(QString::fromUtf8("a€b").toUtf8(), encodings::ansi), QByteArray("a\x80" "b"));
}

void TestEncodings::theLastLetterIsRead()
{
    for (const QString &encoding : encodings::characterSets()) {
        for (const QByteArray &text : {QByteArray("A"), QByteArray("aE"), QByteArray("one\ntwO")}) {
            QCOMPARE(encodings::toUtf8(text, encoding), text);
            QCOMPARE(encodings::fromUtf8(text, encoding), text);
        }
    }
    // Windows-1258 has no 0xD2; the letter before it keeps its place.
    QCOMPARE(encodings::fromUtf8(encodings::toUtf8("A\xD2" "A", "Windows-1258"), "Windows-1258"), QByteArray("A\xD2" "A"));
}

void TestEncodings::oem720HasItsOwnTable()
{
    const QString arabic = QString::fromUtf8("ال");  // alef, lam
    const QByteArray bytes = encodings::fromUtf8(arabic.toUtf8(), QStringLiteral("OEM 720"));
    QCOMPARE(bytes, QByteArray("\x9F\xE9"));  // as Python's cp720 codec gives them
    QCOMPARE(QString::fromUtf8(encodings::toUtf8(bytes, QStringLiteral("OEM 720"))), arabic);
}

void TestEncodings::aFileIsSavedInTheEncodingItWasReadIn()
{
    writeFile(path("wide.txt"), QByteArray("\xFF\xFEh\0i\0", 6));
    Document *document = files()->openPath(path("wide.txt"));
    QCOMPARE(document->encoding(), encodings::utf16LeBom);
    document->textArea()->send(SCI_DOCUMENTEND);
    type(document, "!");
    QVERIFY(files()->save(document));
    QCOMPARE(fileBytes(path("wide.txt")), QByteArray("\xFF\xFEh\0i\0!\0", 8));
    QCOMPARE(files()->newFile()->encoding(), encodings::utf8);
}

void TestEncodings::switchingBetweenUnicodeFormsChangesOnlyTheSave()
{
    writeFile(path("a.txt"), "abc");
    Document *document = files()->openPath(path("a.txt"));
    menu()->chooseAction(encodings::utf8Bom)->trigger();
    QCOMPARE(document->encoding(), encodings::utf8Bom);
    QCOMPARE(document->bytes(), QByteArray("abc"));
    QVERIFY(document->isUnsaved());
    QVERIFY(files()->save(document));
    QCOMPARE(fileBytes(path("a.txt")), QByteArray("\xEF\xBB\xBF" "abc"));
}

void TestEncodings::switchingBetweenAnsiAndUtf8ReadsTheBytesTheOtherWay()
{
    writeFile(path("a.txt"), QString::fromUtf8("é").toUtf8());
    Document *document = files()->openPath(path("a.txt"));
    QCOMPARE(document->encoding(), encodings::utf8);
    menu()->chooseAction(encodings::ansi)->trigger();
    QCOMPARE(QString::fromUtf8(document->bytes()), QString::fromUtf8("Ã©"));
    QVERIFY(!document->isUnsaved());  // the bytes on disk are the same
    menu()->chooseAction(encodings::utf8)->trigger();
    QCOMPARE(QString::fromUtf8(document->bytes()), QString::fromUtf8("é"));
}

void TestEncodings::aCharacterSetReadsTheFileAgainAfterAsking()
{
    writeFile(path("ru.txt"), "\xD0\xA0");  // valid UTF-8 ("Р"), and in Windows-1251 "Р" with a no-break space
    Document *document = files()->openPath(path("ru.txt"));
    QCOMPARE(document->encoding(), encodings::utf8);
    type(document, "x");
    m_next = {Answer::No};
    menu()->chooseAction(QStringLiteral("Windows-1251"))->trigger();
    QCOMPARE(m_asked.size(), std::size_t(1));
    QCOMPARE(m_asked.back().title, QString("Save Current Modification"));
    QVERIFY(document->encoding() != QString("Windows-1251"));
    QVERIFY(!menu()->chooseAction(QStringLiteral("Windows-1251"))->isChecked());
    document->textArea()->send(SCI_UNDO);
    QVERIFY(!document->isUnsaved());
    m_next = {Answer::Yes};
    menu()->chooseAction(QStringLiteral("Windows-1251"))->trigger();
    QCOMPARE(document->encoding(), QString("Windows-1251"));
    QCOMPARE(QString::fromUtf8(document->bytes()), QString::fromUtf8("Р\u00A0"));
    QVERIFY(!document->isUnsaved());
}

void TestEncodings::losingTheUndoHistoryIsAskedFirst()
{
    writeFile(path("a.txt"), "abc");
    Document *document = files()->openPath(path("a.txt"));
    type(document, "x");
    QVERIFY(files()->save(document));
    m_next = {Answer::No};
    menu()->chooseAction(QStringLiteral("ISO 8859-5"))->trigger();
    QCOMPARE(m_asked.size(), std::size_t(1));
    QCOMPARE(m_asked.back().title, QString("Lose Undo Ability Warning"));
    QCOMPARE(document->encoding(), encodings::utf8);
}

void TestEncodings::convertToKeepsTheCharacters()
{
    writeFile(path("a.txt"), QString::fromUtf8("é").toUtf8());
    Document *document = files()->openPath(path("a.txt"));
    menu()->convertAction(encodings::ansi)->trigger();
    QCOMPARE(QString::fromUtf8(document->bytes()), QString::fromUtf8("é"));
    QVERIFY(document->isUnsaved());
    QVERIFY(files()->save(document));
    QCOMPARE(fileBytes(path("a.txt")), QByteArray("\xE9"));
}

void TestEncodings::theRadioMarkFollowsTheCurrentTab()
{
    writeFile(path("bom.txt"), "\xEF\xBB\xBFx");
    files()->newFile();  // two new tabs: the opened file replaces neither
    Document *withBom = files()->openPath(path("bom.txt"));
    QVERIFY(menu()->chooseAction(encodings::utf8Bom)->isChecked());
    m_window->documentTabs()->setCurrent(m_window->documentTabs()->documents()[0]);
    QVERIFY(menu()->chooseAction(encodings::utf8)->isChecked());
    QVERIFY(!menu()->chooseAction(encodings::utf8Bom)->isChecked());
    m_window->documentTabs()->setCurrent(withBom);
    QVERIFY(menu()->chooseAction(encodings::utf8Bom)->isChecked());
}

void TestEncodings::aKeptTabKeepsItsEncoding()
{
    const QString backup = path("backup");
    {
        MainWindow first(nullptr, backup);
        Document *document = first.documentTabs()->current();
        type(document, "abc");
        first.encodingMenuItems()->chooseAction(encodings::utf16BeBom)->trigger();
        QCloseEvent event;
        QCoreApplication::sendEvent(&first, &event);
        QVERIFY(event.isAccepted());
    }
    MainWindow second(nullptr, backup);
    QCOMPARE(second.documentTabs()->current()->encoding(), encodings::utf16BeBom);
    QCOMPARE(second.documentTabs()->current()->bytes(), QByteArray("abc"));
}

void TestEncodings::aByteTheSetDoesNotDefineIsWrittenBackUnchanged()
{
    const QByteArray bytes("a\x81" "b\x8D", 4);  // 0x81 and 0x8D are not in Windows-1252
    QCOMPARE(encodings::fromUtf8(encodings::toUtf8(bytes, encodings::ansi), encodings::ansi), bytes);
    // "Ё" in UTF-8 is D0 81: shown as ANSI and back as UTF-8 it is "Ё" again.
    writeFile(path("yo.txt"), QString::fromUtf8("Ёлка").toUtf8());
    Document *document = files()->openPath(path("yo.txt"));
    menu()->chooseAction(encodings::ansi)->trigger();
    menu()->chooseAction(encodings::utf8)->trigger();
    QCOMPARE(QString::fromUtf8(document->bytes()), QString::fromUtf8("Ёлка"));
}

void TestEncodings::ansiAndUtf16KeepTheCharacters()
{
    writeFile(path("a.txt"), QString::fromUtf8("é").toUtf8());
    Document *document = files()->openPath(path("a.txt"));
    menu()->convertAction(encodings::ansi)->trigger();
    menu()->chooseAction(encodings::utf16LeBom)->trigger();
    QCOMPARE(QString::fromUtf8(document->bytes()), QString::fromUtf8("é"));
    QVERIFY(files()->save(document));
    QCOMPARE(fileBytes(path("a.txt")), QByteArray("\xFF\xFE\xE9\0", 4));
}

void TestEncodings::aChosenEncodingSurvivesReloadAndRestart()
{
    const QString backup = path("backup");
    writeFile(path("ru.txt"), "\xD0\xA0");  // read as UTF-8 at first
    {
        MainWindow first(nullptr, backup);
        first.fileCommands()->setAsker([](QWidget *, const Question &question) { return question.answers.front(); });
        Document *document = first.fileCommands()->openPath(path("ru.txt"));
        first.encodingMenuItems()->chooseAction(QStringLiteral("Windows-1251"))->trigger();
        QCOMPARE(document->encoding(), QString("Windows-1251"));
        first.fileCommands()->reloadFromDisk(document);
        QCOMPARE(document->encoding(), QString("Windows-1251"));
        QCOMPARE(QString::fromUtf8(document->bytes()), QString::fromUtf8("Р "));
        QCloseEvent event;
        QCoreApplication::sendEvent(&first, &event);
    }
    MainWindow second(nullptr, backup);
    Document *kept = second.documentTabs()->documents().back();
    QCOMPARE(kept->encoding(), QString("Windows-1251"));
    QCOMPARE(QString::fromUtf8(kept->bytes()), QString::fromUtf8("Р "));
}

QTEST_MAIN(TestEncodings)
#include "test_encodings.moc"
