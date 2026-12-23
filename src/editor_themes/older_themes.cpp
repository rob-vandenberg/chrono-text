#include "editor_themes/older_themes.h"

#include "editor_themes/text_theme.h"
#include "editor_themes/theme_files.h"
#include "editor_themes/theme_folder.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <optional>

// --- Version ------------------------------------------------------------
// older_themes.cpp 1.2.160

// --- Version history ----------------------------------------------------
// v1.2.160: Files with clear names and places
// v1.2.155: Initial release

namespace chrono_text {

namespace {

const QString doneKey = QStringLiteral("converted");

QString doneFile()
{
    return text_themes::ownFile(QStringLiteral(".converted-themes.json"));
}

QStringList filesDone()
{
    QFile file(doneFile());
    QStringList names;
    if (file.open(QIODevice::ReadOnly)) {
        for (const QJsonValue &name : QJsonDocument::fromJson(file.readAll()).object().value(doneKey).toArray())
            names += name.toString();
    }
    return names;
}

} // namespace

namespace older_themes {

QStringList convert()
{
    const QStringList before = filesDone();
    QStringList done = before;
    QStringList failed;
    for (const QString &file : QDir(text_themes::ownFile({})).entryList({QStringLiteral("*.xml")}, QDir::Files)) {
        if (before.contains(file))
            continue;
        const QString name = text_themes::renamedFile(file);
        bool isDone = true;
        if (!QFileInfo::exists(text_themes::ownFile(name))) {
            const theme_folder::ThemeFile old = theme_folder::read(text_themes::ownFile(file));
            const std::optional<LayeredTheme> theme = old.problem == theme_folder::FileProblem::None ? theme_files::from(old.text, name) : std::nullopt;
            // A file that can't be read now is tried again, a damaged one not.
            isDone = theme ? theme_files::save(name, *theme) : old.problem != theme_folder::FileProblem::Unreadable;
            if (!theme || !isDone)
                failed += file;
        }
        if (isDone)
            done += file;
    }
    if (done != before)
        theme_folder::write(doneFile(), QJsonDocument(QJsonObject{{doneKey, QJsonArray::fromStringList(done)}}).toJson());
    return failed;
}

} // namespace older_themes

} // namespace chrono_text
