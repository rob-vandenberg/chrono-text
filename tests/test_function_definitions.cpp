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

#include "documents/languages.h"
#include "function_list/function_definition.h"
#include "function_list/function_finder.h"

#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QTest>

#include <atomic>

// --- Version ------------------------------------------------------------
// test_function_definitions.cpp 0.2.86

// --- Version history ----------------------------------------------------
// v0.2.86: Initial release

using namespace chrono_text;

// The definition files of Function List: how they are read, and what each of them finds in a small text of its language.
class TestFunctionDefinitions : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }
    void cleanup() { QDir(FunctionDefinition::ownFolder()).removeRecursively(); }

    void everyDefinition_data();
    void everyDefinition();
    void everyFileHasItsSample();
    void lineBreaksInAttributes();
    void damagedFiles();
    void ownFilesGoFirst();
    void commentsAreLeftOut();
    void classesInClasses();
    void whereTheNamesAre();
    void itStops();

private:
    // "Class.function" for each, in the order of the text.
    static QString found(const FunctionDefinition &definition, const QByteArray &text);
    static FunctionDefinition shipped(const QString &name);
    static void writeOwn(const QString &name, const QByteArray &text);
};

QString TestFunctionDefinitions::found(const FunctionDefinition &definition, const QByteArray &text)
{
    const FunctionFinder finder(definition);
    if (!finder.isValid())
        return QStringLiteral("a wrong expression");
    QStringList all;
    for (const FoundFunction &each : finder.find(text, QDeadlineTimer(10'000)))
        all += each.className.isEmpty() ? each.name : each.className + u'.' + each.name;
    return all.join(QStringLiteral(" | "));
}

FunctionDefinition TestFunctionDefinitions::shipped(const QString &name)
{
    QFile file(QStringLiteral(":/data/functionList/%1.xml").arg(name));
    if (!file.open(QIODevice::ReadOnly))
        qFatal("%s", qPrintable(name));
    const auto definition = FunctionDefinition::read(file.readAll());
    if (!definition.has_value())
        qFatal("%s is damaged", qPrintable(name));
    return *definition;
}

void TestFunctionDefinitions::writeOwn(const QString &name, const QByteArray &text)
{
    QDir().mkpath(FunctionDefinition::ownFolder());
    QFile file(FunctionDefinition::ownFolder() + name);
    if (!file.open(QIODevice::WriteOnly))
        qFatal("%s", qPrintable(name));
    file.write(text);
}

void TestFunctionDefinitions::everyDefinition_data()
{
    QTest::addColumn<QByteArray>("text");
    QTest::addColumn<QString>("functions");
    QTest::newRow("ada") << QByteArray(
        "-- function Not_This return Integer is\n"
        "function Speed (Gear : Integer) return Integer is\n"
        "begin\n"
        "   return Gear;\n"
        "end Speed;\n"
        "procedure Start is\n"
        "begin\n"
        "   null;\n"
        "end Start;\n")
        << QString("Speed (Gear : Integer) | Start");
    QTest::newRow("asm") << QByteArray(
        "; nothing:\n"
        "start:\n"
        "    mov ax, 1\n"
        "loop_one:\n"
        "    jmp loop_one\n")
        << QString("start | loop_one");
    QTest::newRow("autoit") << QByteArray(
        "; Func NotThis()\n"
        "Func Speed($gear)\n"
        "    Return $gear\n"
        "EndFunc\n"
        "Func Start()\n"
        "EndFunc\n")
        << QString("Speed | Start");
    QTest::newRow("baanc") << QByteArray(
        "declaration:\n"
        "\ttable ttccom001\n"
        "\n"
        "functions:\n"
        "\n"
        "function extern long speed(long gear)\n"
        "{\n"
        "\treturn(gear)\n"
        "}\n"
        "\n"
        "function start()\n"
        "{\n"
        "}\n")
        << QString("declaration: | functions:.speed | functions:.start");
    QTest::newRow("bash") << QByteArray(
        "# not_this() {\n"
        "speed() {\n"
        "    echo \"$1\"\n"
        "}\n"
        "function start {\n"
        "    speed 2\n"
        "}\n")
        << QString("speed | start");
    QTest::newRow("batch") << QByteArray(
        "@echo off\n"
        "REM :nothing\n"
        ":start\n"
        "echo one\n"
        "goto end\n"
        ":end\n")
        << QString("start | end");
    QTest::newRow("c") << QByteArray(
        "#include <stdio.h>\n"
        "/* int notThis(void) { } */\n"
        "int speed(int gear)\n"
        "{\n"
        "    if (gear > 1) {\n"
        "        return 2;\n"
        "    }\n"
        "    return gear;\n"
        "}\n"
        "static void start(void) {\n"
        "}\n")
        << QString("speed(int gear) | start(void)");
    QTest::newRow("cobol") << QByteArray(
        "       IDENTIFICATION DIVISION.\n"
        "       PROCEDURE DIVISION.\n"
        "       MAIN-PART SECTION.\n"
        "           DISPLAY \"X\".\n"
        "       LAST-PART SECTION.\n"
        "           STOP RUN.\n")
        << QString("MAIN-PART SECTION | LAST-PART SECTION");
    QTest::newRow("cobol-free") << QByteArray(
        "IDENTIFICATION DIVISION.\n"
        "PROCEDURE DIVISION.\n"
        "main-part SECTION.\n"
        "    DISPLAY \"x\".\n"
        "last-part SECTION.\n"
        "    STOP RUN.\n")
        << QString("main-part SECTION | last-part SECTION");
    QTest::newRow("cpp") << QByteArray(
        "// int notThis() {}\n"
        "class Engine\n"
        "{\n"
        "public:\n"
        "    int speed(int gear) const\n"
        "    {\n"
        "        // }\n"
        "        return gear;\n"
        "    }\n"
        "    void start() {\n"
        "    }\n"
        "};\n"
        "\n"
        "int Wheel::turns(int way)\n"
        "{\n"
        "    return way;\n"
        "}\n"
        "\n"
        "int main()\n"
        "{\n"
        "    return 0;\n"
        "}\n")
        << QString("Engine.speed | Engine.start | Wheel.turns | main");
    QTest::newRow("cs") << QByteArray(
        "namespace Engines\n"
        "{\n"
        "    public class Engine\n"
        "    {\n"
        "        public int Speed(int gear)\n"
        "        {\n"
        "            return gear;\n"
        "        }\n"
        "        private static void Start()\n"
        "        {\n"
        "        }\n"
        "    }\n"
        "}\n")
        << QString("Engine.Speed | Engine.Start");
    QTest::newRow("css") << QByteArray(
        "body {\n"
        "    color: red;\n"
        "}\n"
        ".wheel, #engine {\n"
        "    color: blue;\n"
        "}\n")
        << QString("body | .wheel, #engine");
    QTest::newRow("d") << QByteArray(
        "module engine;\n"
        "int speed(int gear)\n"
        "{\n"
        "    return gear;\n"
        "}\n"
        "class Wheel\n"
        "{\n"
        "    void turn()\n"
        "    {\n"
        "    }\n"
        "}\n")
        << QString("speed | Wheel.turn");
    QTest::newRow("fortran") << QByteArray(
        "! function notthis\n"
        "program engine\n"
        "end program\n"
        "integer function speed(gear)\n"
        "end function speed\n"
        "pure function half(gear)\n"
        "end function half\n"
        "subroutine start()\n"
        "end subroutine start\n")
        << QString("half | start");
    QTest::newRow("fortran77") << QByteArray(
        "C     function notthis\n"
        "      PROGRAM ENGINE\n"
        "      END\n"
        "      FUNCTION SPEED(GEAR)\n"
        "      END\n"
        "      SUBROUTINE START\n"
        "      END\n")
        << QString("SPEED | START");
    QTest::newRow("gdscript") << QByteArray(
        "extends Node\n"
        "# func not_this():\n"
        "func speed(gear):\n"
        "\treturn gear\n"
        "\n"
        "class Wheel:\n"
        "\tfunc turn():\n"
        "\t\tpass\n"
        "\n"
        "func start():\n"
        "\tpass\n")
        << QString("speed(gear) | Wheel.turn() | start()");
    QTest::newRow("haskell") << QByteArray(
        "module Engine where\n"
        "-- notThis :: Int\n"
        "speed :: Int -> Int\n"
        "speed gear = gear * 2\n"
        "\n"
        "start :: IO ()\n"
        "start = return ()\n")
        << QString("speed | start");
    QTest::newRow("hollywood") << QByteArray(
        "Function p_Speed(gear)\n"
        "    Return(gear)\n"
        "EndFunction\n"
        "\n"
        "Function p_Start()\n"
        "EndFunction\n")
        << QString("p_Speed | p_Start");
    QTest::newRow("ini") << QByteArray(
        "; [nothing]\n"
        "[Engine]\n"
        "gears=5\n"
        "[Wheels]\n"
        "count=4\n")
        << QString("Engine | Wheels");
    QTest::newRow("inno") << QByteArray(
        "[Setup]\n"
        "AppName=Engine\n"
        "\n"
        "[Code]\n"
        "function Speed(Gear: Integer): Integer;\n"
        "begin\n"
        "  Result := Gear;\n"
        "end;\n"
        "\n"
        "procedure Start();\n"
        "begin\n"
        "end;\n")
        << QString("Setup | Code.Speed");
    QTest::newRow("java") << QByteArray(
        "package engines;\n"
        "public class Engine {\n"
        "    public int speed(int gear) {\n"
        "        return gear;\n"
        "    }\n"
        "    private static void start() {\n"
        "    }\n"
        "}\n")
        << QString("Engine.speed | Engine.start");
    QTest::newRow("javascript.js") << QByteArray(
        "// function notThis() {}\n"
        "function speed(gear) {\n"
        "    return gear;\n"
        "}\n"
        "class Wheel {\n"
        "    turn() {\n"
        "        return 1;\n"
        "    }\n"
        "}\n"
        "const start = function() {\n"
        "};\n")
        << QString("speed | Wheel.turn | start");
    QTest::newRow("krl") << QByteArray(
        "; DEF notThis()\n"
        "DEF Start()\n"
        "END\n"
        "DEFFCT INT Speed(gear:IN)\n"
        "RETURN gear\n"
        "ENDFCT\n")
        << QString("Start | Speed");
    QTest::newRow("latex") << QByteArray(
        "% \\section{nothing}\n"
        "\\documentclass{article}\n"
        "\\begin{document}\n"
        "\\section{Engine}\n"
        "text\n"
        "\\subsection{Gears}\n"
        "\\end{document}\n")
        << QString("\\begin{document} | \\section{Engine} | \\subsection{Gears}");
    QTest::newRow("lua") << QByteArray(
        "-- function notThis()\n"
        "function speed(gear)\n"
        "    return gear\n"
        "end\n"
        "local function start()\n"
        "end\n")
        << QString("speed | start");
    QTest::newRow("makefile") << QByteArray(
        "# nothing:\n"
        "all: engine\n"
        "\techo all\n"
        "engine:\n"
        "\techo engine\n")
        << QString("all | engine");
    QTest::newRow("nim") << QByteArray(
        "# proc notThis() =\n"
        "proc speed(gear: int): int =\n"
        "  gear * 2\n"
        "\n"
        "proc start() =\n"
        "  discard\n")
        << QString("speed(gear: int): int | start()");
    QTest::newRow("nsis") << QByteArray(
        "; Section Nothing\n"
        "Section \"Engine\"\n"
        "  SetOutPath $INSTDIR\n"
        "SectionEnd\n"
        "\n"
        "Function start\n"
        "  Return\n"
        "FunctionEnd\n")
        << QString("\"Engine\" | start");
    QTest::newRow("pascal") << QByteArray(
        "unit Engine;\n"
        "interface\n"
        "implementation\n"
        "{ function NotThis: Integer; }\n"
        "function Speed(Gear: Integer): Integer;\n"
        "begin\n"
        "  Result := Gear;\n"
        "end;\n"
        "\n"
        "procedure Start;\n"
        "begin\n"
        "end;\n"
        "\n"
        "procedure TWheel.Turn;\n"
        "begin\n"
        "end;\n"
        "end.\n")
        << QString("Speed | Start | TWheel.Turn");
    QTest::newRow("perl") << QByteArray(
        "# sub not_this {\n"
        "package Engine;\n"
        "sub speed {\n"
        "    return $_[0];\n"
        "}\n"
        "sub start {\n"
        "}\n")
        << QString("Engine.speed | Engine.start");
    QTest::newRow("php") << QByteArray(
        "<?php\n"
        "// function notThis() {}\n"
        "function speed($gear) {\n"
        "    return \"}\" . $gear;\n"
        "}\n"
        "class Wheel {\n"
        "    public function turn() {\n"
        "        return 1;\n"
        "    }\n"
        "}\n")
        << QString("speed($gear) | Wheel.turn");
    QTest::newRow("powershell") << QByteArray(
        "# function Not-This {\n"
        "function Get-Speed {\n"
        "    param($gear)\n"
        "}\n"
        "function Start-Engine($key) {\n"
        "}\n")
        << QString("Get-Speed | Start-Engine");
    QTest::newRow("python") << QByteArray(
        "# def not_this():\n"
        "def speed(gear):\n"
        "    return gear\n"
        "\n"
        "class Wheel(object):\n"
        "    def turn(self):\n"
        "        return 1\n"
        "\n"
        "    def stop(self):\n"
        "        pass\n"
        "\n"
        "def start():\n"
        "    pass\n")
        << QString("speed(gear) | Wheel.turn(self) | Wheel.stop(self) | start()");
    QTest::newRow("raku") << QByteArray(
        "# sub not-this() {\n"
        "sub speed($gear) {\n"
        "    $gear\n"
        "}\n"
        "sub start {\n"
        "}\n")
        << QString("speed | start");
    QTest::newRow("ruby") << QByteArray(
        "class Engine\n"
        "  def speed(gear)\n"
        "    gear\n"
        "  end\n"
        "  def start\n"
        "  end\n"
        "end\n"
        "def wheel\n"
        "end\n")
        << QString("Engine.speed | Engine.start | wheel");
    QTest::newRow("rust") << QByteArray(
        "// fn not_this() {}\n"
        "fn speed(gear: i32) -> i32 {\n"
        "    gear\n"
        "}\n"
        "struct Wheel;\n"
        "impl Wheel {\n"
        "    pub fn turn(&self) {\n"
        "    }\n"
        "}\n")
        << QString("speed");
    QTest::newRow("sas") << QByteArray(
        "/* %macro notthis; */\n"
        "%macro speed(gear);\n"
        "%mend speed;\n"
        "%macro start;\n"
        "%mend start;\n")
        << QString("%macro speed | %macro start");
    QTest::newRow("sinumerik") << QByteArray(
        "%_N_SPEED_MPF\n"
        "N10 G0 X10\n"
        "M30\n"
        "%_N_START_SPF\n"
        "M17\n")
        << QString("SPEED_MPF | START_SPF");
    QTest::newRow("sql") << QByteArray(
        "-- CREATE FUNCTION not_this\n"
        "CREATE OR REPLACE FUNCTION speed(gear IN NUMBER) RETURN NUMBER IS\n"
        "BEGIN\n"
        "  RETURN gear;\n"
        "END speed;\n"
        "/\n"
        "CREATE OR REPLACE PROCEDURE start_it AS\n"
        "BEGIN\n"
        "  NULL;\n"
        "END start_it;\n"
        "/\n")
        << QString("FUNCTION speed(gear IN NUMBER) RETURN NUMBER | PROCEDURE start_it");
    QTest::newRow("tex") << QByteArray(
        "% \\section{nothing}\n"
        "\\chapter{Engine}\n"
        "text\n"
        "\\section{Gears}\n")
        << QString("\\chapter{Engine} | \\section{Gears}");
    QTest::newRow("toml") << QByteArray(
        "# [nothing]\n"
        "[engine]\n"
        "gears = 5\n"
        "[wheels.front]\n"
        "count = 2\n")
        << QString("engine | wheels.front");
    QTest::newRow("typescript") << QByteArray(
        "// function notThis() {}\n"
        "function speed(gear: number): number {\n"
        "    return gear;\n"
        "}\n"
        "class Wheel {\n"
        "    turn(): void {\n"
        "    }\n"
        "}\n")
        << QString("speed");
    QTest::newRow("universe_basic") << QByteArray(
        "* NOTHING:\n"
        "      GOSUB SPEED\n"
        "      STOP\n"
        "SPEED:\n"
        "      RETURN\n"
        "100   X = 1\n")
        << QString("SPEED | 100");
    QTest::newRow("vb") << QByteArray(
        "' Sub NotThis()\n"
        "Public Class Engine\n"
        "    Public Function Speed(ByVal gear As Integer) As Integer\n"
        "        Return gear\n"
        "    End Function\n"
        "End Class\n"
        "Sub Start()\n"
        "End Sub\n")
        << QString("Engine.Speed | Start");
    QTest::newRow("vhdl") << QByteArray(
        "entity engine is\n"
        "  port (gear : in bit);\n"
        "end engine;\n"
        "architecture fast of engine is\n"
        "begin\n"
        "end fast;\n")
        << QString("entity engine is | architecture fast of engine is");
    QTest::newRow("xml") << QByteArray(
        "<?xml version=\"1.0\"?>\n"
        "<!-- <nothing a=\"1\"> -->\n"
        "<engine gears=\"5\">\n"
        "  <wheel way=\"left\"/>\n"
        "</engine>\n")
        << QString("engine gears=\"5\" | wheel way=\"left\"");
}

void TestFunctionDefinitions::everyDefinition()
{
    QFETCH(QByteArray, text);
    QFETCH(QString, functions);
    const FunctionDefinition definition = shipped(QTest::currentDataTag());
    QCOMPARE(found(definition, text), functions);
    // With the line endings of Windows too.
    QCOMPARE(found(definition, text.replace("\n", "\r\n")), functions);
}

void TestFunctionDefinitions::everyFileHasItsSample()
{
    QStringList files = QDir(QStringLiteral(":/data/functionList")).entryList({QStringLiteral("*.xml")});
    QCOMPARE(files.size(), 47);
    // Those without a language here are reached through overrideMap.xml.
    const QStringList others{"cobol-free.xml", "krl.xml", "overrideMap.xml", "sinumerik.xml", "universe_basic.xml"};
    for (const QString &file : files) {
        const QString name = file.chopped(4);
        QCOMPARE(languages::find(name) == nullptr, others.contains(file));
        if (!others.contains(file))
            QVERIFY2(FunctionDefinition::ofLanguage(name).has_value(), qPrintable(name));
    }
    QVERIFY(FunctionDefinition::ofLanguage("javascript").has_value());
    QVERIFY(FunctionDefinition::ofLanguage("KRL").has_value());
    QVERIFY(!FunctionDefinition::ofLanguage("normal").has_value());
    QVERIFY(!FunctionDefinition::ofLanguage("json").has_value());
    QVERIFY(!FunctionDefinition::ofLanguage("../langs").has_value());
}

void TestFunctionDefinitions::lineBreaksInAttributes()
{
    const auto definition = FunctionDefinition::read("<?xml version=\"1.0\"?>\r\n<r><functionList>\r\n<!-- it's \"one\" > two\r\n -->\r\n<parser id=\"x\">\r\n<function mainExpr='(?x) # a &lt;name&gt;\r\n\t\\w+ # \"word\"\r\n'/></parser></functionList></r>");
    QVERIFY(definition.has_value());
    QCOMPARE(definition->function->expression, QString("(?x) # a <name>\n\t\\w+ # \"word\"\n"));
    QCOMPARE(found(*definition, "one two"), QString("one | two"));
}

void TestFunctionDefinitions::damagedFiles()
{
    QVERIFY(!FunctionDefinition::read("").has_value());
    QVERIFY(!FunctionDefinition::read("no xml").has_value());
    QVERIFY(!FunctionDefinition::read("<r><parser><function mainExpr=\"a\"").has_value());
    QVERIFY(!FunctionDefinition::read("<r><parser id=\"x\"/></r>").has_value());
    QVERIFY(!FunctionFinder(*FunctionDefinition::read("<r><parser><function mainExpr=\"(a\"/></parser></r>")).isValid());
    // The user's own damaged file doesn't count.
    writeOwn("c.xml", "<r><parser>");
    QVERIFY(FunctionDefinition::ofLanguage("c").has_value());
    writeOwn("c.xml", "<r><parser><function mainExpr=\"(a\"/></parser></r>");
    QCOMPARE(found(*FunctionDefinition::ofLanguage("c"), "int main()\n{\n}\n"), QString("main()"));
}

void TestFunctionDefinitions::ownFilesGoFirst()
{
    const QByteArray words = "<r><functionList><parser><function mainExpr=\"\\w+\"/></parser></functionList></r>";
    QVERIFY(!FunctionDefinition::ofLanguage("json").has_value());
    writeOwn("json.xml", words);
    QCOMPARE(found(*FunctionDefinition::ofLanguage("json"), "one two"), QString("one | two"));
    writeOwn("mine.xml", words);
    writeOwn("overrideMap.xml", "<r><functionList><associationMap><!-- <association id=\"c.xml\" langID=\"1\"/> --><association id= \"mine.xml\" langID= \"1\" />"
                                "<association id=\"cobol-free.xml\" langID=\"50\"/></associationMap></functionList></r>");
    QCOMPARE(found(*FunctionDefinition::ofLanguage("php"), "one two"), QString("one | two"));
    QCOMPARE(FunctionDefinition::ofLanguage("cobol")->function->expression, shipped("cobol-free").function->expression);
}

void TestFunctionDefinitions::commentsAreLeftOut()
{
    QCOMPARE(found(shipped("cpp"), "/* a comment with class A { */\nint one()\n{\n}\n/*\nint two()\n{\n}\n*/\nint three() {\n}\n"), QString("one | three"));
    // A closing sign in a comment doesn't end the class.
    QCOMPARE(found(shipped("cpp"), "class A\n{\n    // }\n    /* } } */\n    int one()\n    {\n    }\n};\n"), QString("A.one"));
}

void TestFunctionDefinitions::classesInClasses()
{
    QCOMPARE(found(shipped("cpp"), "class Outer\n{\n    int before() {\n    }\n    class Inner\n    {\n        int deep() {\n        }\n    };\n    int after() {\n    }\n};\nint free() {\n}\n"),
             QString("Outer.before | Inner.deep | Outer.after | free"));
    // A class that never ends goes on to the end.
    QCOMPARE(found(shipped("cpp"), "class Open\n{\n    int one() {\n    }\n"), QString("Open.one"));
}

void TestFunctionDefinitions::whereTheNamesAre()
{
    const QByteArray text = "// \u00E9\u00E9\nstatic int one()\n{\n}\n";
    const FunctionFinder finder(shipped("cpp"));
    const std::vector<FoundFunction> all = finder.find(text, QDeadlineTimer(10'000));
    QCOMPARE(all.size(), std::size_t(1));
    QCOMPARE(all[0].place, text.indexOf("one"));
    QVERIFY(finder.find({}, QDeadlineTimer(10'000)).empty());
}

void TestFunctionDefinitions::itStops()
{
    FunctionDefinition endless;
    endless.function = FunctionDefinition::Function{.expression = "(a+)+b", .names = {}, .classNames = {}};
    const FunctionFinder finder(endless);
    const QByteArray text(50, 'a');
    QVERIFY_THROWS_EXCEPTION(text_search::TakesTooLong, finder.find(text, QDeadlineTimer(200)));
    const std::atomic_bool isUnwanted = true;
    QVERIFY_THROWS_EXCEPTION(text_search::TakesTooLong, finder.find(text, QDeadlineTimer(10'000), &isUnwanted));
}

QTEST_MAIN(TestFunctionDefinitions)
#include "test_function_definitions.moc"
