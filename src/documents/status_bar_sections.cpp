#include "documents/status_bar_sections.h"

#include "chrono/look/program_scale.h"
#include "chrono_library.h"
#include "chrono/look/window_colours.h"

#include <QEvent>
#include <QLabel>
#include <QPainter>
#include <QResizeEvent>
#include <QStyle>

#include <algorithm>
#include <cmath>

// --- Version ------------------------------------------------------------
// status_bar_sections.cpp 1.1.153

// --- Version history ----------------------------------------------------
// v1.1.153: The lines in the colour of separators in a window
// v1.0.133: Uses the Chrono C++ library
// v0.1.46: Sections the user switches off; clicks; a help text
// v0.1.43: The lines in a stronger color
// v0.0.42: A line between the sections
// v0.0.41: No fixed widths: the room is divided over the texts shown; the short form of the encoding
// v0.0.39: Initial release

namespace chrono_text {

namespace {

using Sections = StatusBarSections;

constexpr int betweenSections = 6;  // the distance a status bar keeps between its parts, the same at every scale
// The least blank space after a text, at 100%. More after a text with wide gaps of its own ("length: 1    lines: 2"), so
// that it ends clearly where the next section starts.
constexpr int blankAfterText = 4;
constexpr int blankAfterGaps = 12;
constexpr int lineToText = 4;    // at 100%; from a line to the text after it
constexpr int aboveLine = 2;     // at 100%; and below it
constexpr int fewestLetters = 6;    // of a language that is cut off

enum class GivenUp { Words, All };

struct Step
{
    Sections::Section section;
    GivenUp givenUp;
};

// What gives way when the texts do not fit, the first one first. The encoding and the typing mode never go as a whole.
constexpr std::array<Step, 8> givingUp{{{Sections::Language, GivenUp::All},
                                        {Sections::Encoding, GivenUp::Words},
                                        {Sections::Size, GivenUp::Words},
                                        {Sections::LineEnding, GivenUp::Words},
                                        {Sections::Position, GivenUp::Words},
                                        {Sections::Size, GivenUp::All},
                                        {Sections::LineEnding, GivenUp::All},
                                        {Sections::Position, GivenUp::All}}};

constexpr std::array<Sections::Section, Sections::sectionCount> leftToRight{
    Sections::Language, Sections::Size, Sections::Position, Sections::LineEnding, Sections::Encoding, Sections::TypingMode};

} // namespace

StatusBarSections::StatusBarSections(QWidget *parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    for (Content &content : m_sections) {
        content.label = new QLabel(this);
        content.label->setTextFormat(Qt::PlainText);
    }
    connect(&ProgramScaleNotifier::instance(), &ProgramScaleNotifier::changed, this, &StatusBarSections::startAfresh);
}

void StatusBarSections::setText(Section section, const QString &full, const QString &brief)
{
    Content &content = m_sections[section];
    if (content.full == full && content.brief == (brief.isEmpty() ? full : brief))
        return;
    const bool wasCutOff = section == Language && content.label->text() != content.full;
    content.full = full;
    content.brief = brief.isEmpty() ? full : brief;
    measure(section);
    if (formOf(section) == Form::None || wasCutOff || widthFor(section, textOf(section)) <= content.label->width())
        show(section);
    else
        place();
}

void StatusBarSections::setSwitchedOn(Section section, bool isOn)
{
    if (m_sections[section].isSwitchedOn == isOn)
        return;
    m_sections[section].isSwitchedOn = isOn;
    startAfresh();
}

void StatusBarSections::setHelp(Section section, const QString &help)
{
    m_sections[section].help = help;
    show(section);
}

void StatusBarSections::startAfresh()
{
    m_step = 0;
    for (int section = 0; section < sectionCount; ++section) {
        m_sections[section].fullWidth = 0;
        m_sections[section].briefWidth = 0;
        measure(static_cast<Section>(section));
    }
    place();
}

StatusBarSections::Form StatusBarSections::formOf(Section section) const
{
    if (!m_sections[section].isSwitchedOn)
        return Form::None;
    Form form = Form::Full;
    for (int step = 0; step < m_step; ++step) {
        if (givingUp[static_cast<std::size_t>(step)].section == section)
            form = givingUp[static_cast<std::size_t>(step)].givenUp == GivenUp::All ? Form::None : Form::Brief;
    }
    return form;
}

QString StatusBarSections::textOf(Section section) const
{
    switch (formOf(section)) {
    case Form::Full:
        return m_sections[section].full;
    case Form::Brief:
        return m_sections[section].brief;
    case Form::None:
        break;
    }
    return {};
}

int StatusBarSections::widthFor(Section section, const QString &text) const
{
    const bool hasGaps = text.contains(QLatin1String("  "));
    const int blank = section == TypingMode ? 0 : scaledSize(hasGaps ? blankAfterGaps : blankAfterText);
    return fontMetrics().horizontalAdvance(text) + blank;
}

void StatusBarSections::measure(Section section)
{
    Content &content = m_sections[section];
    content.fullWidth = std::max(content.fullWidth, widthFor(section, content.full));
    content.briefWidth = std::max(content.briefWidth, widthFor(section, content.brief));
}

int StatusBarSections::smallestWidthOf(Section section) const
{
    switch (formOf(section)) {
    case Form::Full:
        return m_sections[section].fullWidth;
    case Form::Brief:
        return m_sections[section].briefWidth;
    case Form::None:
        break;
    }
    return 0;
}

// The language's name as it fits in the width: whole, cut off with three dots, or empty.
QString StatusBarSections::languageIn(int width) const
{
    const QString &name = m_sections[Language].full;
    if (widthFor(Language, name) <= width)
        return name;
    for (qsizetype letters = name.size() - 1; letters >= fewestLetters; --letters) {
        QString start = name.left(letters);
        while (start.endsWith(QLatin1Char(' ')))
            start.chop(1);
        const QString cutOff = start + QStringLiteral("...");
        if (start.size() >= fewestLetters && widthFor(Language, cutOff) <= width)
            return cutOff;
    }
    return {};
}

void StatusBarSections::show(Section section)
{
    const Content &content = m_sections[section];
    const QString text = section == Language && formOf(section) == Form::Full ? languageIn(content.label->width()) : textOf(section);
    content.label->setText(text);
    if (!content.help.isEmpty())
        content.label->setToolTip(content.help);
    else
        content.label->setToolTip(text == content.full ? QString() : content.full);
}

// What is left of the width when every section shown has the room for its text; negative when the texts do not fit.
int StatusBarSections::roomLeft() const
{
    int room = width() + betweenSections;
    for (const Section section : leftToRight) {
        if (formOf(section) != Form::None)
            room -= smallestWidthOf(section) + betweenSections;
    }
    return room;
}

// The language may be cut off, as long as enough of it stays.
bool StatusBarSections::fits() const
{
    const int room = roomLeft();
    return room >= 0 || (formOf(Language) == Form::Full && !languageIn(smallestWidthOf(Language) + room).isEmpty());
}

// The one routine for every window width: chooses the forms, divides the room that is left, and places the sections.
void StatusBarSections::place()
{
    while (!fits() && m_step < static_cast<int>(givingUp.size()))
        ++m_step;
    // At least 1: every section can be switched off.
    const auto shown = std::max(1, static_cast<int>(
        std::count_if(leftToRight.begin(), leftToRight.end(), [this](Section section) { return formOf(section) != Form::None; })));
    const int room = roomLeft();
    const int share = std::max(0, room) / shown;
    int pixelsOver = std::max(0, room) % shown;
    int left = 0;
    for (const Section section : leftToRight) {
        QLabel *label = m_sections[section].label;
        const bool isShown = formOf(section) != Form::None;
        label->setVisible(isShown);
        if (isShown) {
            const int cutOff = section == Language ? std::min(0, room) : 0;
            const int sectionWidth = smallestWidthOf(section) + cutOff + share + (pixelsOver-- > 0 ? 1 : 0);
            label->setGeometry(QStyle::visualRect(layoutDirection(), rect(), QRect(left, 0, sectionWidth, height())));
            left += sectionWidth + betweenSections;
        }
        show(section);
    }
    update();  // the lines
}

// Each stands just before the text of a section, none before the first. A line is one whole pixel of the screen wide, also
// where the desktop itself is scaled and a pixel of the program is not one of the screen.
QList<QRectF> StatusBarSections::lines() const
{
    QList<QRectF> lines;
    const qreal ratio = devicePixelRatio();
    const qreal start = mapTo(window(), QPoint()).x();
    const int above = scaledSize(aboveLine);
    const int distance = scaledSize(lineToText);
    bool isFirst = true;
    for (const Section section : leftToRight) {
        if (formOf(section) == Form::None)
            continue;
        const QRect place = m_sections[section].label->geometry();
        if (!isFirst) {
            const int left = layoutDirection() == Qt::RightToLeft ? place.right() + 1 + distance : place.left() - distance - 1;
            lines.append(QRectF(std::round((start + left) * ratio) / ratio - start, above, 1 / ratio, height() - 2 * above));
        }
        isFirst = false;
    }
    return lines;
}

void StatusBarSections::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    for (const QRectF &line : lines())
        painter.fillRect(line, coloursOf(this).colour(ColourRole::WindowSeparator));
}

QSize StatusBarSections::sizeHint() const
{
    // As high as a text, also without any section: a right click can bring them back.
    return {0, fontMetrics().boundingRect(QRect(0, 0, QWIDGETSIZE_MAX, QWIDGETSIZE_MAX), 0, QStringLiteral("X")).height()};
}

QSize StatusBarSections::minimumSizeHint() const
{
    return sizeHint();
}

std::optional<StatusBarSections::Section> StatusBarSections::sectionAt(const QPoint &position) const
{
    // The distance between two sections belongs to both, half each.
    constexpr int half = betweenSections / 2;
    for (const Section section : leftToRight) {
        if (formOf(section) != Form::None && m_sections[section].label->geometry().adjusted(-half, 0, half, 0).contains(position))
            return section;
    }
    return std::nullopt;
}

void StatusBarSections::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
        m_pressed = sectionAt(event->position().toPoint());
    else
        QWidget::mousePressEvent(event);
}

void StatusBarSections::mouseDoubleClickEvent(QMouseEvent *event)
{
    m_pressed.reset();  // its first click did it all
    event->accept();
}

void StatusBarSections::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton) {
        QWidget::mouseReleaseEvent(event);
        return;
    }
    const std::optional<Section> pressed = std::exchange(m_pressed, std::nullopt);
    if (pressed && sectionAt(event->position().toPoint()) == pressed)
        emit clicked(*pressed, event->globalPosition().toPoint());
}

void StatusBarSections::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    if (event->size().width() != event->oldSize().width())
        startAfresh();
    else
        place();
}

void StatusBarSections::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::FontChange || event->type() == QEvent::StyleChange
        || event->type() == QEvent::LayoutDirectionChange) {
        updateGeometry();
        startAfresh();
    }
}

} // namespace chrono_text
