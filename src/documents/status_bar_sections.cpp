#include "documents/status_bar_sections.h"

#include "settings/program_scale.h"

#include <QEvent>
#include <QLabel>
#include <QResizeEvent>
#include <QStyle>

#include <algorithm>

// --- Version ------------------------------------------------------------
// status_bar_sections.cpp 0.0.39

// --- Version history ----------------------------------------------------
// v0.0.39: Initial release

namespace chrono_text {

namespace {

using Sections = StatusBarSections;

constexpr std::array<int, Sections::sectionCount> standardWidths{0, 220, 260, 110, 120, 45};  // at 100%
constexpr int betweenSections = 6;  // the distance a status bar keeps between its parts, the same at every scale
// The least blank space after a text, at 100%. More after a text with wide gaps of its own ("length: 1    lines: 2"), so
// that it ends clearly where the next section starts.
constexpr int blankAfterText = 4;
constexpr int blankAfterGaps = 12;
constexpr int fewestLetters = 5;    // of a language that is cut off

// The sections that become short, and after that empty, in this order.
constexpr std::array<Sections::Section, 3> givingUp{Sections::Size, Sections::LineEnding, Sections::Position};
constexpr int lastStep = 2 * static_cast<int>(givingUp.size());

constexpr std::array<Sections::Section, 5> allButLanguage{Sections::Size, Sections::Position, Sections::LineEnding,
                                                          Sections::Encoding, Sections::TypingMode};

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
    if (content.full == full && content.brief == brief)
        return;
    const bool wasCutOff = section == Language && content.label->text() != content.full;
    content.full = full;
    content.brief = brief;
    measure(section);
    const bool fits = formOf(section) == Form::None || wasCutOff
                      || widthFor(section, formOf(section) == Form::Full ? full : brief) <= content.label->width();
    if (fits)
        show(section);
    else
        place();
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
    if (section == Language)
        return m_step == 0 ? Form::Full : Form::None;
    const auto place = std::find(givingUp.begin(), givingUp.end(), section);
    if (place == givingUp.end())
        return Form::Full;
    const int step = static_cast<int>(place - givingUp.begin()) + 1;
    if (m_step >= step + static_cast<int>(givingUp.size()))
        return Form::None;
    return m_step >= step ? Form::Brief : Form::Full;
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
    QString text;
    if (section == Language)
        text = formOf(section) == Form::Full ? languageIn(content.label->width()) : QString();
    else if (formOf(section) != Form::None)
        text = formOf(section) == Form::Full ? content.full : content.brief;
    content.label->setText(text);
    content.label->setToolTip(text == content.full ? QString() : content.full);
}

void StatusBarSections::place()
{
    // The sections on the right, with as few blanks as can be; a section that is empty takes no room at all.
    int smallest = 0;
    const auto add = [this, &smallest] {
        smallest = -betweenSections;
        for (const Section section : allButLanguage) {
            if (formOf(section) != Form::None)
                smallest += smallestWidthOf(section) + betweenSections;
        }
        return smallest;
    };
    while (add() > width() && m_step < lastStep)
        ++m_step;

    // The room that is left goes to the language first, then to the blanks of the sections, up to their standard width.
    int wishes = 0;
    const auto wishOf = [this](Section section) {
        return std::max(0, scaledSize(standardWidths[section]) - smallestWidthOf(section));
    };
    int blanks = 0;
    if (m_step == 0) {
        for (const Section section : allButLanguage)
            wishes += wishOf(section);
        const int languageWidth = widthFor(Language, m_sections[Language].full) + betweenSections;
        blanks = std::clamp(width() - smallest - languageWidth, 0, wishes);
    }

    // From the right to the left, so that the language gets the rest.
    int right = width();
    for (auto section = allButLanguage.rbegin(); section != allButLanguage.rend(); ++section) {
        QLabel *label = m_sections[*section].label;
        const bool isShown = formOf(*section) != Form::None;
        int sectionWidth = 0;
        if (isShown) {
            const int wish = m_step == 0 ? wishOf(*section) : 0;
            sectionWidth = smallestWidthOf(*section) + (wishes > 0 ? static_cast<int>(qint64(blanks) * wish / wishes) : 0);
        }
        label->setVisible(isShown);
        label->setGeometry(QStyle::visualRect(layoutDirection(), rect(), QRect(right - sectionWidth, 0, sectionWidth, height())));
        if (isShown)
            right -= sectionWidth + betweenSections;
    }
    m_sections[Language].label->setGeometry(
        QStyle::visualRect(layoutDirection(), rect(), QRect(0, 0, std::max(0, right), height())));
    for (int section = 0; section < sectionCount; ++section)
        show(static_cast<Section>(section));
}

QSize StatusBarSections::sizeHint() const
{
    return {0, m_sections[Language].label->sizeHint().height()};
}

QSize StatusBarSections::minimumSizeHint() const
{
    return sizeHint();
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
