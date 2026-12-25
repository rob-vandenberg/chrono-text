#include "editor_themes/theme_files.h"

#include "editor_themes/text_theme.h"
#include "editor_themes/theme_conversion.h"
#include "editor_themes/theme_folder.h"
#include "editor_themes/theme_json.h"

#include <QFile>
#include <QFileInfo>

#include <map>

// --- Version ------------------------------------------------------------
// theme_files.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: High-contrast light and dark, borders in themes
// v1.3.177: The default themes keep the font they name on Windows too
// v1.2.174: On Windows the default themes name no font
// v1.2.160: Files with clear names and places
// v1.2.155: Initial release

namespace chrono_text {

namespace {

std::optional<QByteArray> textOf(const QString &file)
{
    QFile input(file);
    if (!QFileInfo(file).isFile() || !input.open(QIODevice::ReadOnly))
        return std::nullopt;
    const QByteArray text = input.readAll();
    return input.error() == QFileDevice::NoError ? std::optional(text) : std::nullopt;
}

} // namespace

namespace theme_files {

std::optional<LayeredTheme> in(const QByteArray &text)
{
    std::optional<LayeredTheme> theme = theme_json::read(text);
    if (!theme || theme->changedTheme.isEmpty())
        return theme;
    if (const std::optional<LayeredTheme> unchanged = shipped(theme->changedTheme))
        return layered_theme::withChanges(*unchanged, *theme);
    theme->changedTheme.clear();
    return theme;
}

std::optional<LayeredTheme> read(const QString &file)
{
    if (const QString name = QFileInfo(file).fileName(); file == text_themes::shippedFile(name))
        return shipped(name);
    const std::optional<QByteArray> text = textOf(file);
    return text ? in(*text) : std::nullopt;
}

std::optional<LayeredTheme> shipped(const QString &name)
{
    static std::map<QString, std::optional<LayeredTheme>> known;
    const auto found = known.find(name);
    if (found != known.end())
        return found->second;
    const std::optional<QByteArray> text = textOf(text_themes::shippedFile(name));
    const std::optional<LayeredTheme> theme = text ? theme_json::read(*text) : std::nullopt;
    return known[name] = theme;
}

std::optional<LayeredTheme> from(const QByteArray &text, const QString &name)
{
    const std::optional<LayeredTheme> unchanged = shipped(name);
    const std::optional<LayeredTheme> own = in(text);
    // Behind a changed theme lies the root theme of the shipped one.
    // One of the other mode is no change of it but a whole theme with that name, and says its mode itself.
    if (own && (!unchanged || own->isDark == unchanged->isDark || own->changedTheme.isEmpty()))
        return own;
    const std::optional<TextTheme> complete = own ? std::optional(layered_theme::complete(*own)) : theme_folder::olderThemeIn(text);
    return complete ? std::optional(theme_conversion::layered(*complete, unchanged ? &*unchanged : nullptr)) : std::nullopt;
}

bool save(const QString &name, const LayeredTheme &theme)
{
    const QString file = text_themes::ownFile(name);
    const std::optional<LayeredTheme> unchanged = shipped(name);
    if (!unchanged || theme.isDark != unchanged->isDark)
        return theme_folder::write(file, theme_json::write(theme));
    const LayeredTheme changes = layered_theme::changes(name, *unchanged, theme);
    if (changes.general.empty() && changes.standard.empty() && changes.languages.empty() && !changes.hasSelectionText)
        return !QFileInfo::exists(file) || QFile::remove(file);
    return theme_folder::write(file, theme_json::write(changes));
}

std::optional<bool> isDark(const QString &name)
{
    std::optional<LayeredTheme> theme = read(text_themes::ownFile(name));
    if (!theme)
        theme = shipped(name);
    return theme ? std::optional(theme->isDark) : std::nullopt;
}

} // namespace theme_files

} // namespace chrono_text
