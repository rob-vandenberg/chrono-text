// SPDX-License-Identifier: AGPL-3.0-only
//
// CPageSearch, which finds and marks words on a page of the windows with sections of every Chrono program.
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

#include "shared/sections_window/c_page_search.h"

#include "shared/sections_window/c_window_look.h"

#include <QAbstractButton>
#include <QCheckBox>
#include <QComboBox>
#include <QEvent>
#include <QLabel>
#include <QListWidget>
#include <QPainter>
#include <QRadioButton>
#include <QStyle>
#include <QStyleOptionButton>
#include <QTextLayout>

#include <algorithm>
#include <cmath>

// --- Version ------------------------------------------------------------
// c_page_search.cpp 0.2.98

// --- Version history ----------------------------------------------------
// v0.2.98: Marks the words of a tick box or a round button on the line they are on
// v0.1.56: The first item of a list that is found comes into view
// v0.1.43: The items of a list
// v0.0.40: alsoFindBy
// v0.0.36: matchesWhole
// v0.0.34: Initial release

namespace {

constexpr const char *leftOutProperty = "left-out-of-search";
constexpr const char *otherNamesProperty = "also-found-by";
constexpr int outlineWidth = 2;
constexpr int outlineRounding = 4;

// A button's text without its underlined letter; "&&" is an ampersand.
QString plain(QString text)
{
    const QString ampersand(QChar(0x1));
    return text.replace(QStringLiteral("&&"), ampersand).remove(QLatin1Char('&')).replace(ampersand, QStringLiteral("&"));
}

QString textOf(const QWidget *control)
{
    if (const auto *label = qobject_cast<const QLabel *>(control))
        return label->text();
    if (const auto *button = qobject_cast<const QAbstractButton *>(control))
        return plain(button->text());
    return {};
}

bool isFound(const QWidget *control, const QString &words)
{
    if (const auto *list = qobject_cast<const QComboBox *>(control)) {
        for (int index = 0; index < list->count(); ++index) {
            if (list->itemText(index).contains(words, Qt::CaseInsensitive))
                return true;
        }
        return false;
    }
    if (const auto *list = qobject_cast<const QListWidget *>(control))
        return !list->findItems(words, Qt::MatchContains).isEmpty();
    return textOf(control).contains(words, Qt::CaseInsensitive);
}

QList<QWidget *> found(const QWidget *page, const QString &words)
{
    QList<QWidget *> controls;
    if (page == nullptr || words.isEmpty())
        return controls;
    for (QWidget *control : page->findChildren<QWidget *>()) {
        const bool isSearched = qobject_cast<QLabel *>(control) != nullptr || qobject_cast<QAbstractButton *>(control) != nullptr
                                || qobject_cast<QComboBox *>(control) != nullptr || qobject_cast<QListWidget *>(control) != nullptr;
        if (isSearched && !control->property(leftOutProperty).toBool() && control->isVisibleTo(page) && isFound(control, words))
            controls.append(control);
    }
    return controls;
}

// Where a control draws its text.
QRect textArea(const QWidget *control)
{
    if (const auto *label = qobject_cast<const QLabel *>(control)) {
        const int margin = label->margin();
        return label->contentsRect().adjusted(margin, margin, -margin, -margin);
    }
    QStyleOptionButton option;
    option.initFrom(control);
    option.text = textOf(control);
    QStyle::SubElement part = QStyle::SE_PushButtonContents;
    if (qobject_cast<const QRadioButton *>(control) != nullptr)
        part = QStyle::SE_RadioButtonContents;
    else if (qobject_cast<const QCheckBox *>(control) != nullptr)
        part = QStyle::SE_CheckBoxContents;
    return control->style()->subElementRect(part, &option, control);
}

Qt::Alignment textAlignment(const QWidget *control)
{
    if (const auto *label = qobject_cast<const QLabel *>(control))
        return QStyle::visualAlignment(label->layoutDirection(), label->alignment());
    const bool isChoice = qobject_cast<const QRadioButton *>(control) != nullptr || qobject_cast<const QCheckBox *>(control) != nullptr;
    return (isChoice ? QStyle::visualAlignment(control->layoutDirection(), Qt::AlignLeft) : Qt::Alignment(Qt::AlignHCenter)) | Qt::AlignVCenter;
}

// The rectangles of the words in the control's text, laid out in lines as the control draws it.
QList<QRectF> places(const QWidget *control, const QString &words)
{
    const QString text = textOf(control);
    const QRect area = textArea(control);
    const Qt::Alignment alignment = textAlignment(control);
    const auto *label = qobject_cast<const QLabel *>(control);
    // A tick box or a round button with a height for its width puts its words on more lines when it has no room for them.
    const bool wraps = label != nullptr ? label->wordWrap() : control->hasHeightForWidth() && control->width() < control->sizeHint().width();
    QTextLayout layout(text, control->font());
    QTextOption option;
    option.setWrapMode(wraps ? QTextOption::WordWrap : QTextOption::NoWrap);
    layout.setTextOption(option);
    qreal height = 0;
    layout.beginLayout();
    for (QTextLine line = layout.createLine(); line.isValid(); line = layout.createLine()) {
        line.setLineWidth(wraps ? area.width() : control->fontMetrics().horizontalAdvance(text) + 1);
        if (height > 0)
            height += std::max(0, control->fontMetrics().leading());
        line.setPosition(QPointF(0, std::ceil(height)));
        height += line.height();
    }
    layout.endLayout();
    qreal top = area.top();
    if ((alignment & Qt::AlignVCenter) != 0)
        top += (area.height() - height) / 2;
    else if ((alignment & Qt::AlignBottom) != 0)
        top += area.height() - height;
    QList<QRectF> all;
    for (qsizetype at = text.indexOf(words, 0, Qt::CaseInsensitive); at >= 0; at = text.indexOf(words, at + words.size(), Qt::CaseInsensitive)) {
        const auto end = static_cast<int>(at + words.size());
        for (int number = 0; number < layout.lineCount(); ++number) {
            const QTextLine line = layout.lineAt(number);
            const int from = std::max(static_cast<int>(at), line.textStart());
            const int to = std::min(end, line.textStart() + line.textLength());
            if (from >= to)
                continue;
            qreal left = area.left();
            if ((alignment & Qt::AlignHCenter) != 0)
                left += (area.width() - line.naturalTextWidth()) / 2;
            else if ((alignment & Qt::AlignRight) != 0)
                left += area.width() - line.naturalTextWidth();
            const qreal a = line.cursorToX(from);
            const qreal b = line.cursorToX(to);
            all.append(QRectF(left + std::min(a, b), top + line.y(), std::abs(b - a), line.height()));
        }
    }
    return all;
}

// Lies on its control, as large as it, and lets every click and key through.
class Mark : public QWidget
{
public:
    Mark(QWidget *control, const QString &words)
        : QWidget(control)
        , m_words(words)
    {
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setFocusPolicy(Qt::NoFocus);
        setGeometry(control->rect());
        control->installEventFilter(this);
        show();
        raise();
    }

    void setWords(const QString &words)
    {
        m_words = words;
        update();
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (watched == parentWidget() && event->type() == QEvent::Resize)
            setGeometry(parentWidget()->rect());
        return QWidget::eventFilter(watched, event);
    }

    void paintEvent(QPaintEvent *) override
    {
        const bool isDark = palette().color(QPalette::Window).lightness() < 128;
        QPainter painter(this);
        if (qobject_cast<QComboBox *>(parentWidget()) != nullptr || qobject_cast<QListWidget *>(parentWidget()) != nullptr) {
            const qreal width = CWindowLook::scaledSize(outlineWidth);
            painter.setRenderHint(QPainter::Antialiasing);
            painter.setPen(QPen(isDark ? QColor(0xff, 0xb3, 0x00) : QColor(0xe0, 0x8a, 0x00), width));
            const qreal rounding = CWindowLook::scaledSize(outlineRounding);
            painter.drawRoundedRect(QRectF(rect()).adjusted(width / 2, width / 2, -width / 2, -width / 2), rounding, rounding);
            return;
        }
        // The text is there already. Colours only what is behind it: on light, multiplying leaves dark words dark; on
        // dark, screening leaves light words light.
        painter.setCompositionMode(isDark ? QPainter::CompositionMode_Screen : QPainter::CompositionMode_Multiply);
        const QColor colour = isDark ? QColor(0x6e, 0x4c, 0x00) : QColor(0xff, 0xd9, 0x4d);
        for (const QRectF &place : places(parentWidget(), m_words))
            painter.fillRect(place, colour);
    }

private:
    QString m_words;
};

} // namespace

void CPageSearch::leaveOut(QWidget *control)
{
    control->setProperty(leftOutProperty, true);
}

void CPageSearch::alsoFindBy(QWidget *page, const QStringList &names)
{
    page->setProperty(otherNamesProperty, names);
}

bool CPageSearch::matches(const QWidget *page, const QString &words)
{
    return !found(page, words).isEmpty() || (page != nullptr && page->property(otherNamesProperty).toStringList().join(QLatin1Char('\n')).contains(words, Qt::CaseInsensitive));
}

bool CPageSearch::matchesWhole(const QWidget *page, const QString &words)
{
    const QList<QWidget *> controls = found(page, words);
    return std::any_of(controls.cbegin(), controls.cend(),
                       [&words](const QWidget *control) { return textOf(control).compare(words, Qt::CaseInsensitive) == 0; });
}

void CPageSearch::mark(const QWidget *page, const QString &words)
{
    m_words = words;
    QList<QWidget *> controls = found(page, words);
    QList<QPointer<QWidget>> kept;
    for (QWidget *control : std::as_const(controls)) {
        if (auto *list = qobject_cast<QListWidget *>(control))
            list->scrollToItem(list->findItems(words, Qt::MatchContains).constFirst());
    }
    for (const QPointer<QWidget> &mark : std::as_const(m_marks)) {
        if (mark == nullptr)
            continue;  // gone with its control
        if (controls.removeOne(mark->parentWidget())) {
            static_cast<Mark *>(mark.data())->setWords(words);
            kept.append(mark);
        } else {
            delete mark.data();
        }
    }
    for (QWidget *control : std::as_const(controls))
        kept.append(new Mark(control, words));
    m_marks = kept;
}

QWidget *CPageSearch::first(const QWidget *page) const
{
    QWidget *top = nullptr;
    int least = 0;
    bool isWhole = false;
    for (const QPointer<QWidget> &mark : m_marks) {
        if (mark == nullptr || !page->isAncestorOf(mark))
            continue;
        const int y = mark->mapTo(page, QPoint()).y();
        const bool isThisWhole = textOf(mark->parentWidget()).compare(m_words, Qt::CaseInsensitive) == 0;
        if (top == nullptr || (isThisWhole && !isWhole) || (isThisWhole == isWhole && y < least)) {
            isWhole = isThisWhole;
            top = mark->parentWidget();
            least = y;
        }
    }
    return top;
}
