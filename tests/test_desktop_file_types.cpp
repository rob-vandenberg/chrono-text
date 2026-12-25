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

#include <QFile>
#include <QMimeDatabase>
#include <QSet>
#include <QStringList>
#include <QTest>
#include <QXmlStreamReader>

#include <algorithm>
#include <array>

// --- Version ------------------------------------------------------------
// test_desktop_file_types.cpp 1.3.183

// --- Version history ----------------------------------------------------
// v1.3.183: The launcher leaves out the kinds that only we name
// v1.1.152: Initial release: the launcher names the text type of every language's extensions, and no other kind (decision 273)

class TestDesktopFileTypes : public QObject
{
    Q_OBJECT

private slots:
    void theLauncherNamesEveryLanguagesFileType();
    void theLauncherLeavesOutWhatOnlyWeName();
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

} // namespace

void TestDesktopFileTypes::theLauncherNamesEveryLanguagesFileType()
{
    if (!QFile::exists(QStringLiteral("/usr/share/mime/globs2")))
        QSKIP("This machine has no file type database");
    const QSet<QString> named = namedByTheLauncher();
    const QSet<QString> own = ownKinds();
    const QStringList all = extensions();
    QVERIFY(all.size() > 100);

    // Every text type of a language's extension, as the program itself decides it.
    QStringList missing;
    for (const QString &extension : all) {
        for (const QString &kind : chrono_text::file_associations::kindsOf(extension, true))
            if (!named.contains(kind) && !own.contains(kind))
                missing << kind + QStringLiteral(" (.") + extension + QLatin1Char(')');
    }
    for (const QString &kind : {QStringLiteral("text/plain"), QStringLiteral("application/xml"), QStringLiteral("application/json"), QStringLiteral("application/yaml")})
        if (!named.contains(kind))
            missing << kind;
    QVERIFY2(missing.isEmpty(), qPrintable(QStringLiteral("The launcher does not name: ") + missing.join(QStringLiteral(", ")) + QStringLiteral(". Run packaging/desktop-file-types.py.")));

    // A kind for something else is never named: .ts is a video as well as a text.
    constexpr std::array others{"image/", "video/", "audio/", "font/", "model/"};
    const QMimeDatabase database;
    QStringList foreign;
    for (const QString &kind : std::as_const(named)) {
        const QMimeType type = database.mimeTypeForName(kind);
        const bool isOther = std::any_of(others.begin(), others.end(), [&kind](const char *each) { return kind.startsWith(QLatin1String(each)); });
        if (!type.isValid() || !type.inherits(QStringLiteral("text/plain")) || isOther)
            foreign << kind;
    }
    QVERIFY2(foreign.isEmpty(), qPrintable(QStringLiteral("The launcher names kinds that aren't text: ") + foreign.join(QStringLiteral(", "))));
}

void TestDesktopFileTypes::theLauncherLeavesOutWhatOnlyWeName()
{
    // Many desktops open a kind with the only program that names it, without a choice of the user.
    const QSet<QString> named = namedByTheLauncher();
    const QSet<QString> own = ownKinds();
    QVERIFY(own.contains(QStringLiteral("text/x-swift")) && own.contains(QStringLiteral("text/x-typescript")));
    QVERIFY(!named.contains(QStringLiteral("image/svg+xml")));
    for (const QString &kind : own)
        QVERIFY2(!named.contains(kind), qPrintable(kind));
    // One below another kind opens with the program of that one: only pages for the browser have such a parent.
    QFile file(QStringLiteral(OUR_KINDS));
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QString text = QString::fromUtf8(file.readAll());
    QCOMPARE(text.count(QLatin1String("<sub-class-of ")), text.count(QLatin1String("<sub-class-of type=\"text/plain\"/>")) + text.count(QLatin1String("<sub-class-of type=\"text/html\"/>")));
}

QTEST_GUILESS_MAIN(TestDesktopFileTypes)
#include "test_desktop_file_types.moc"
