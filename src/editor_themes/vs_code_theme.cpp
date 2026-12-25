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

#include "editor_themes/vs_code_theme.h"

#include "editor_themes/json_with_comments.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <algorithm>
#include <utility>

// --- Version ------------------------------------------------------------
// vs_code_theme.cpp 1.3.186

// --- Version history ----------------------------------------------------
// v1.3.186: Initial release

namespace chrono_text {

namespace {

constexpr qsizetype largestFile = 10 * 1024 * 1024;  // as every theme
constexpr int mostIncluded = 8;  // files that include each other in a row
constexpr double middle = 0.5;  // between a dark and a light background

const std::vector<std::pair<int, QString>> &styleWords()
{
    static const std::vector<std::pair<int, QString>> words{{1, QStringLiteral("bold")}, {2, QStringLiteral("italic")}, {4, QStringLiteral("underline")}};
    return words;
}

QString written(const QColor &color)
{
    const QString plain = color.name(QColor::HexRgb);
    return color.alpha() == 255 ? plain : plain + QStringLiteral("%1").arg(color.alpha(), 2, 16, QLatin1Char('0'));
}

VsCodeTokenRow rowIn(const QJsonObject &object)
{
    VsCodeTokenRow row;
    QStringList given;
    if (const QJsonValue scope = object.value(QStringLiteral("scope")); scope.isArray()) {
        for (const QJsonValue &each : scope.toArray())
            given += each.toString();
    } else {
        given += scope.toString();
    }
    for (const QString &each : std::as_const(given)) {
        for (const QString &one : each.split(QLatin1Char(','), Qt::SkipEmptyParts)) {
            if (const QString trimmed = one.simplified(); !trimmed.isEmpty())
                row.scopes += trimmed;
        }
    }
    const QJsonObject settings = object.value(QStringLiteral("settings")).toObject();
    row.text = vs_code_theme::colorIn(settings.value(QStringLiteral("foreground")));
    if (const QJsonValue style = settings.value(QStringLiteral("fontStyle")); style.isString()) {
        const QStringList words = style.toString().split(QLatin1Char(' '), Qt::SkipEmptyParts);
        int bits = 0;
        for (const auto &[bit, word] : styleWords())
            bits |= words.contains(word) ? bit : 0;
        row.style = bits;
    }
    return row;
}

// What the file says; without that, what its background says.
VsCodeKind kindIn(const QJsonObject &object, const VsCodeTheme &theme)
{
    const QString type = object.value(QStringLiteral("type")).toString().toLower().remove(QLatin1Char('-'));
    if (type == QLatin1String("hclight"))
        return VsCodeKind::HighContrastLight;
    if (type == QLatin1String("hc") || type == QLatin1String("hcdark") || type == QLatin1String("hcblack"))
        return VsCodeKind::HighContrastDark;
    if (type == QLatin1String("light") || type == QLatin1String("dark"))
        return type == QLatin1String("light") ? VsCodeKind::Light : VsCodeKind::Dark;
    const auto background = theme.colors.find(QStringLiteral("editor.background"));
    return background == theme.colors.end() || background->second.lightnessF() < middle ? VsCodeKind::Dark : VsCodeKind::Light;
}

// The theme of the file, above those that it includes.
QJsonObject withIncluded(const QByteArray &text, const std::function<QByteArray(const QString &)> &beside, int depth)
{
    QJsonObject own = QJsonDocument::fromJson(plainJson(text)).object();
    const QString included = own.value(QStringLiteral("include")).toString();
    if (included.isEmpty() || !beside || depth <= 0)
        return own;
    const QJsonObject below = withIncluded(beside(included), beside, depth - 1);
    const QString colorsKey = QStringLiteral("colors");
    const QString rowsKey = QStringLiteral("tokenColors");
    if (below.value(colorsKey).isObject()) {
        QJsonObject colors = below.value(colorsKey).toObject();
        const QJsonObject above = own.value(colorsKey).toObject();
        for (auto each = above.begin(); each != above.end(); ++each)
            colors.insert(each.key(), each.value());
        own.insert(colorsKey, colors);
    }
    if (below.value(rowsKey).isArray()) {
        QJsonArray rows = below.value(rowsKey).toArray();
        for (const QJsonValue &each : own.value(rowsKey).toArray())
            rows.append(each);
        own.insert(rowsKey, rows);
    }
    if (const QString type = QStringLiteral("type"); !own.contains(type) && below.contains(type))
        own.insert(type, below.value(type));
    return own;
}

} // namespace

namespace vs_code_theme {

std::optional<QColor> colorIn(const QJsonValue &value)
{
    QString digits = value.toString().trimmed();
    if (!digits.startsWith(QLatin1Char('#')))
        return std::nullopt;
    digits.remove(0, 1);
    if (digits.size() == 3 || digits.size() == 4) {
        QString doubled;
        for (const QChar digit : std::as_const(digits))
            doubled += QString(2, digit);
        digits = doubled;
    }
    bool isNumber = false;
    const uint number = digits.toUInt(&isNumber, 16);
    if (!isNumber || (digits.size() != 6 && digits.size() != 8))
        return std::nullopt;
    if (digits.size() == 6)
        return QColor(QRgb(number | 0xFF000000U));
    return QColor::fromRgba((number >> 8U) | ((number & 0xFFU) << 24U));
}

std::optional<VsCodeTheme> read(const QByteArray &text, const std::function<QByteArray(const QString &)> &beside)
{
    if (text.size() > largestFile)
        return std::nullopt;
    const QJsonObject object = withIncluded(text, beside, mostIncluded);
    const QJsonValue colors = object.value(QStringLiteral("colors"));
    const QJsonValue rows = object.value(QStringLiteral("tokenColors"));
    if ((!colors.isObject() && !rows.isArray()) || object.contains(QStringLiteral("editor-theme")) || object.contains(QStringLiteral("ui-theme")))
        return std::nullopt;
    VsCodeTheme theme;
    const QJsonObject given = colors.toObject();
    for (auto each = given.begin(); each != given.end(); ++each) {
        if (const std::optional<QColor> color = colorIn(each.value()))
            theme.colors[each.key()] = *color;
    }
    for (const QJsonValue &each : rows.toArray()) {
        if (const VsCodeTokenRow row = rowIn(each.toObject()); row.text || row.style)
            theme.rows.push_back(row);
    }
    if (theme.colors.empty() && theme.rows.empty())
        return std::nullopt;
    theme.kind = kindIn(object, theme);
    return theme;
}

QByteArray write(const VsCodeTheme &theme)
{
    QJsonObject colors;
    for (const auto &[name, color] : theme.colors)
        colors.insert(name, written(color));
    QJsonArray rows;
    for (const VsCodeTokenRow &row : theme.rows) {
        QJsonObject settings;
        if (row.text)
            settings.insert(QStringLiteral("foreground"), written(*row.text));
        if (row.style) {
            QStringList words;
            for (const auto &[bit, word] : styleWords()) {
                if ((*row.style & bit) != 0)
                    words += word;
            }
            settings.insert(QStringLiteral("fontStyle"), words.join(QLatin1Char(' ')));
        }
        QJsonObject one{{QStringLiteral("settings"), settings}};
        if (!row.scopes.isEmpty())
            one.insert(QStringLiteral("scope"), QJsonArray::fromStringList(row.scopes));
        rows.append(one);
    }
    return QJsonDocument(QJsonObject{{QStringLiteral("type"), theme.isDark() ? QStringLiteral("dark") : QStringLiteral("light")},
                                     {QStringLiteral("colors"), colors},
                                     {QStringLiteral("tokenColors"), rows}})
        .toJson();
}

QColor over(const QColor &color, const QColor &background)
{
    const double strength = color.alphaF();
    const auto part = [strength](int above, int below) { return qRound(above * strength + below * (1 - strength)); };
    return {part(color.red(), background.red()), part(color.green(), background.green()), part(color.blue(), background.blue())};
}

} // namespace vs_code_theme

} // namespace chrono_text
