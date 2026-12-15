#pragma once

#include <QList>
#include <QRectF>
#include <QString>
#include <QWidget>

#include <array>

class QLabel;

// --- Version ------------------------------------------------------------
// status_bar_sections.h 0.0.42

// --- Version history ----------------------------------------------------
// v0.0.42: A line between the sections
// v0.0.41: No fixed widths: the room is divided over the texts shown; the short form of the encoding
// v0.0.39: Initial release

namespace chrono_text {

// Places the sections of the status bar next to each other from left to right: each as wide as its own text, which is
// measured because it depends on the language, plus an equal share of the room that is left. A section without a text
// takes no room. With too little room the language is cut off, and then texts give way in the steps of givingUp.
//
// So that nothing jumps while a person types, the places stay as they are until a text no longer fits; a section only
// grows then. All is measured and divided again when the width, the scale or the font changes, or on startAfresh().
class StatusBarSections : public QWidget
{
    Q_OBJECT

public:
    enum Section { Language, Size, Position, LineEnding, Encoding, TypingMode };
    static constexpr int sectionCount = 6;

    explicit StatusBarSections(QWidget *parent = nullptr);

    // Without a short form, the section is always whole until it is left out (the language is cut off instead).
    void setText(Section section, const QString &full, const QString &brief = QString());
    QString fullText(Section section) const { return m_sections[section].full; }
    // Forgets what was given up: every section gets the room that its present text can have.
    void startAfresh();

    const QLabel *label(Section section) const { return m_sections[section].label; }
    // The lines between the sections shown, from left to right.
    QList<QRectF> lines() const;

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void resizeEvent(QResizeEvent *event) override;
    void changeEvent(QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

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
    QString textOf(Section section) const;  // in its present form
    QString languageIn(int width) const;
    int roomLeft() const;
    bool fits() const;
    void place();
    void show(Section section);

    std::array<Content, sectionCount> m_sections;
    int m_step = 0;  // how many of the steps in givingUp are taken
};

} // namespace chrono_text
