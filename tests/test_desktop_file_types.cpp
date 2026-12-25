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

#include "files_on_disk/file_associations.h"

#include <QDir>
#include <QFile>
#include <QHash>
#include <QProcess>
#include <QProcessEnvironment>
#include <QSet>
#include <QStandardPaths>
#include <QStringList>
#include <QTemporaryDir>
#include <QTest>
#include <QXmlStreamReader>

// --- Version ------------------------------------------------------------
// test_desktop_file_types.cpp 1.3.185

// --- Version history ----------------------------------------------------
// v1.3.185: The launcher names plain text alone; installing changes no program, as gio answers it
// v1.3.183: The launcher leaves out the kinds that only we name
// v1.1.152: Initial release: the launcher names the text type of every language's extensions, and no other kind (decision 273)

class TestDesktopFileTypes : public QObject
{
    Q_OBJECT

private slots:
    void theLauncherNamesOnlyPlainText();
    void everyLanguagesFileTypeDescendsFromPlainText();
    void installingChangesNoProgram_data();
    void installingChangesNoProgram();
    void ourKindsDescendFromPlainText();
};

namespace {

QStringList lines(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return {};
    return QString::fromUtf8(file.readAll()).split(QLatin1Char('\n'));
}

// The extensions of every language Chrono Text knows.
QStringList extensions()
{
    QStringList found;
    for (const QString &path : {QStringLiteral(":/data/langs.xml"), QStringLiteral(":/data/more_langs.xml")}) {
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly))
            continue;
        QXmlStreamReader xml(&file);
        while (!xml.atEnd()) {
            xml.readNext();
            if (xml.isStartElement() && xml.name() == QLatin1String("Language"))
                found << xml.attributes().value(QLatin1String("ext")).toString().split(QLatin1Char(' '), Qt::SkipEmptyParts);
        }
    }
    return found;
}

QSet<QString> namedByTheLauncher()
{
    QSet<QString> named;
    for (const QString &line : lines(QStringLiteral(LAUNCHER_PATH))) {
        if (line.startsWith(QLatin1String("MimeType=")))
            for (const QString &kind : line.mid(9).split(QLatin1Char(';'), Qt::SkipEmptyParts))
                named << kind;
    }
    return named;
}

// The kinds that our package brings, written out whole.
QSet<QString> ownKinds()
{
    QSet<QString> kinds;
    QFile file(QStringLiteral(OUR_KINDS));
    if (!file.open(QIODevice::ReadOnly))
        return kinds;
    QXmlStreamReader xml(&file);
    QString kind;
    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.isStartElement() && xml.name() == QLatin1String("mime-type"))
            kind = xml.attributes().value(QLatin1String("type")).toString();
        else if (xml.isStartElement() && xml.name() == QLatin1String("comment"))
            kinds << kind;
    }
    return kinds;
}

// The kinds of every language's extensions that are the system's own, as the program itself decides it, and those of the
// formats without a language. Empty without a database.
QSet<QString> kindsOfLanguages()
{
    if (!QFile::exists(QStringLiteral("/usr/share/mime/globs2")))
        return {};
    QSet<QString> kinds{QStringLiteral("text/plain"), QStringLiteral("application/xml"), QStringLiteral("application/json"), QStringLiteral("application/yaml")};
    for (const QString &extension : extensions())
        for (const QString &kind : chrono_text::file_associations::kindsOf(extension, true))
            kinds << kind;
    return kinds - ownKinds();
}

} // namespace

// Many desktops open a kind with the only program that names it, without a choice of the user.
void TestDesktopFileTypes::theLauncherNamesOnlyPlainText()
{
    QCOMPARE(namedByTheLauncher(), QSet<QString>({QStringLiteral("text/plain")}));
}

// A desktop offers a program for every kind below the one it names. It goes by what the database writes, and knows no
// parent that isn't written there.
void TestDesktopFileTypes::everyLanguagesFileTypeDescendsFromPlainText()
{
    const QSet<QString> kinds = kindsOfLanguages();
    if (kinds.isEmpty())
        QSKIP("This machine has no file type database");
    QMultiHash<QString, QString> parents;
    for (const QString &line : lines(QStringLiteral("/usr/share/mime/subclasses")))
        parents.insert(line.section(QLatin1Char(' '), 0, 0), line.section(QLatin1Char(' '), 1, 1));
    QStringList missing;
    for (const QString &kind : kinds) {
        QStringList above{kind};
        for (qsizetype each = 0; each < above.size(); ++each)
            for (const QString &parent : parents.values(above.at(each)))
                if (!above.contains(parent))
                    above << parent;
        if (!above.contains(QStringLiteral("text/plain")))
            missing << kind;
    }
    QVERIFY2(missing.isEmpty(), qPrintable(QStringLiteral("Not offered in Open With: ") + missing.join(QStringLiteral(", "))));
}

void TestDesktopFileTypes::installingChangesNoProgram_data()
{
    QTest::addColumn<QString>("desktops");  // what the desktop says itself
    QTest::addColumn<QString>("users");     // what the user chose
    const QString chosen = QStringLiteral("[Default Applications]\ntext/plain=editor.desktop\n");
    QTest::newRow("the desktop has an editor") << chosen << QString();
    QTest::newRow("the user chose an editor") << QString() << chosen;
}

// As the desktop's own tool answers it, for made-up programs in a made-up folder.
void TestDesktopFileTypes::installingChangesNoProgram()
{
    QFETCH(const QString, desktops);
    QFETCH(const QString, users);
    if (QStandardPaths::findExecutable(QStringLiteral("gio")).isEmpty() || QStandardPaths::findExecutable(QStringLiteral("update-desktop-database")).isEmpty())
        QSKIP("This machine has no gio or no update-desktop-database");
    const QSet<QString> kinds = kindsOfLanguages();
    if (kinds.isEmpty())
        QSKIP("This machine has no file type database");

    const QTemporaryDir folder;
    const QString programs = folder.filePath(QStringLiteral("share/applications"));
    QVERIFY(QDir().mkpath(programs) && QDir().mkpath(folder.filePath(QStringLiteral("home/.config"))));
    QVERIFY(QFile::link(QStringLiteral("/usr/share/mime"), folder.filePath(QStringLiteral("share/mime"))));
    const auto write = [](const QString &path, const QString &text) {
        QFile file(path);
        return file.open(QIODevice::WriteOnly) && file.write(text.toUtf8()) == text.toUtf8().size();
    };
    const QString program = QStringLiteral("[Desktop Entry]\nType=Application\nName=%1\nExec=true %F\nMimeType=%2\n");
    QVERIFY(write(programs + QStringLiteral("/editor.desktop"), program.arg(QStringLiteral("Editor"), QStringLiteral("text/plain;"))));
    QVERIFY(write(programs + QStringLiteral("/browser.desktop"), program.arg(QStringLiteral("Browser"), QStringLiteral("text/html;application/xhtml+xml;"))));
    QVERIFY(write(programs + QStringLiteral("/viewer.desktop"), program.arg(QStringLiteral("Viewer"), QStringLiteral("image/svg+xml;"))));
    QVERIFY(write(programs + QStringLiteral("/mimeapps.list"), desktops));
    const QString usersList = folder.filePath(QStringLiteral("home/.config/mimeapps.list"));
    QVERIFY(write(usersList, users));

    QStringList asked(kinds.begin(), kinds.end());
    asked << QStringLiteral("image/svg+xml");
    QProcessEnvironment environment;
    environment.insert(QStringLiteral("PATH"), qEnvironmentVariable("PATH"));
    environment.insert(QStringLiteral("LANG"), QStringLiteral("C.UTF-8"));
    environment.insert(QStringLiteral("HOME"), folder.filePath(QStringLiteral("home")));
    environment.insert(QStringLiteral("XDG_DATA_DIRS"), folder.filePath(QStringLiteral("share")));
    environment.insert(QStringLiteral("XDG_CONFIG_DIRS"), folder.filePath(QStringLiteral("none")));
    // The answer of the tool for every kind: first the program that opens it, then all that are offered.
    const auto answers = [&] {
        QHash<QString, QString> found;
        QProcess::execute(QStringLiteral("update-desktop-database"), {programs});
        for (const QString &kind : std::as_const(asked)) {
            QProcess gio;
            gio.setProcessEnvironment(environment);
            gio.start(QStringLiteral("gio"), {QStringLiteral("mime"), kind});
            gio.waitForFinished();
            found.insert(kind, QString::fromUtf8(gio.readAllStandardOutput()));
        }
        return found;
    };
    const auto opens = [](const QString &answer) { return answer.section(QLatin1Char('\n'), 0, 0).section(QStringLiteral(": "), 1); };

    const QHash<QString, QString> before = answers();
    QCOMPARE(opens(before.value(QStringLiteral("text/x-python"))), QStringLiteral("editor.desktop"));
    QCOMPARE(opens(before.value(QStringLiteral("text/html"))), QStringLiteral("browser.desktop"));
    QVERIFY(QFile::copy(QStringLiteral(LAUNCHER_PATH), programs + QStringLiteral("/chrono-text.desktop")));
    const QHash<QString, QString> after = answers();
    for (const QString &kind : std::as_const(asked)) {
        QVERIFY2(opens(after.value(kind)) == opens(before.value(kind)), qPrintable(kind + QStringLiteral(": ") + after.value(kind)));
        QVERIFY2(after.value(kind).contains(QStringLiteral("chrono-text.desktop")), qPrintable(kind + QStringLiteral(" isn't offered")));
    }

    // A tick writes these lines, and they hold without the launcher naming the kind.
    QVERIFY(write(usersList, QStringLiteral("[Default Applications]\ntext/x-python=chrono-text.desktop\n\n[Added Associations]\ntext/x-python=chrono-text.desktop;\n")));
    asked = {QStringLiteral("text/x-python")};
    QCOMPARE(opens(answers().value(asked.first())), QStringLiteral("chrono-text.desktop"));
}

void TestDesktopFileTypes::ourKindsDescendFromPlainText()
{
    const QSet<QString> own = ownKinds();
    QVERIFY(own.contains(QStringLiteral("text/x-swift")) && own.contains(QStringLiteral("text/x-typescript")));
    // One below another kind opens with the program of that one: only pages for the browser have such a parent.
    QFile file(QStringLiteral(OUR_KINDS));
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QString text = QString::fromUtf8(file.readAll());
    QCOMPARE(text.count(QLatin1String("<sub-class-of ")), text.count(QLatin1String("<sub-class-of type=\"text/plain\"/>")) + text.count(QLatin1String("<sub-class-of type=\"text/html\"/>")));
}

QTEST_GUILESS_MAIN(TestDesktopFileTypes)
#include "test_desktop_file_types.moc"
