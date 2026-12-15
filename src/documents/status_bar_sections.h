#pragma once

#include <QString>
#include <QWidget>

#include <array>

class QLabel;

// --- Version ------------------------------------------------------------
// status_bar_sections.h 0.0.39

// --- Version history ----------------------------------------------------
// v0.0.39: Initial release

namespace chrono_text {

// Places the six sections of the status bar next to each other, each inside its own space. With too little room they
// give up room in steps: the blank space inside the sections, the language (cut off, then empty), the short forms of the
// size, the line ending and the position, and at last those three as a whole. The encoding and the typing mode stay.
//
// So that nothing jumps while a person types, a section only grows, and a step is only taken back when the width, the
// scale or the font changes, or on startAfresh().
class StatusBarSections : public QWidget
{
    Q_OBJECT

public:
    enum Section { Language, Size, Position, LineEnding, Encoding, TypingMode };
    static constexpr int sectionCount = 6;

    explicit StatusBarSections(QWidget *parent = nullptr);

    // Without a short form, the section is always whole (the language is cut off instead).
    void setText(Section section, const QString &full, const QString &brief = QString());
    QString fullText(Section section) const { return m_sections[section].full; }
    // Forgets what was given up: every section gets the room that its present text can have.
    void startAfresh();

    const QLabel *label(Section section) const { return m_sections[section].label; }

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void resizeEvent(QResizeEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    enum class Form { Full, Brief, None };
    struct Content
    {
        QLabel *label = nullptr;
        QString full;
        QString brief;
        int fullWidth = 0;   // the widest since the fresh start
        int briefWidth = 0;
    };

    Form formOf(Section section) const;
    int widthFor(Section section, const QString &text) const;
    int smallestWidthOf(Section section) const;
    void measure(Section section);
    QString languageIn(int width) const;
    void place();
    void show(Section section);

    std::array<Content, sectionCount> m_sections;
    int m_step = 0;  // how many of the steps in givingUp are taken
};

} // namespace chrono_text
