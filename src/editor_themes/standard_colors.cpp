#include "editor_themes/standard_colors.h"

#include <algorithm>
#include <utility>

// --- Version ------------------------------------------------------------
// standard_colors.cpp 1.2.160

// --- Version history ----------------------------------------------------
// v1.2.160: Files with clear names and places
// v1.2.154: Initial release

namespace chrono_text {

namespace {

const std::vector<std::pair<StandardColor, QString>> &names()
{
    static const std::vector<std::pair<StandardColor, QString>> table{
        {StandardColor::Comments, QStringLiteral("comments")},
        {StandardColor::DocumentationComments, QStringLiteral("documentation-comments")},
        {StandardColor::Keywords, QStringLiteral("keywords")},
        {StandardColor::Types, QStringLiteral("types")},
        {StandardColor::Numbers, QStringLiteral("numbers")},
        {StandardColor::Strings, QStringLiteral("strings")},
        {StandardColor::Characters, QStringLiteral("characters")},
        {StandardColor::EscapeSequences, QStringLiteral("escape-sequences")},
        {StandardColor::RegularExpressions, QStringLiteral("regular-expressions")},
        {StandardColor::Operators, QStringLiteral("operators")},
        {StandardColor::Functions, QStringLiteral("functions")},
        {StandardColor::Classes, QStringLiteral("classes")},
        {StandardColor::Variables, QStringLiteral("variables")},
        {StandardColor::Labels, QStringLiteral("labels")},
        {StandardColor::Preprocessor, QStringLiteral("preprocessor")},
        {StandardColor::Tags, QStringLiteral("tags")},
        {StandardColor::Attributes, QStringLiteral("attributes")},
        {StandardColor::Headings, QStringLiteral("headings")},
        {StandardColor::Errors, QStringLiteral("errors")},
    };
    return table;
}

} // namespace

namespace standard_colors {

const std::vector<StandardColor> &all()
{
    static const std::vector<StandardColor> colors = [] {
        std::vector<StandardColor> found;
        for (const auto &[color, name] : names())
            found.push_back(color);
        return found;
    }();
    return colors;
}

QString nameOf(StandardColor color)
{
    const auto found = std::find_if(names().begin(), names().end(), [color](const auto &each) { return each.first == color; });
    return found == names().end() ? QString() : found->second;
}

StandardColor named(const QString &name)
{
    const auto found = std::find_if(names().begin(), names().end(), [&name](const auto &each) { return each.second == name; });
    return found == names().end() ? StandardColor::None : found->first;
}

} // namespace standard_colors

} // namespace chrono_text
