#include "text_area_keys.h"

#include "chrono/sections_window/c_key_pairs.h"
#include "chrono/sections_window/c_keyboard_layout.h"
#include <Scintilla.h>
#include <ScintillaEditBase.h>

#include <QApplication>
#include <QEvent>
#include <QKeyEvent>

#include <optional>

// --- Version ------------------------------------------------------------
// text_area_keys.cpp 2.0.199

// --- Version history ----------------------------------------------------
// v2.0.199: A shortcut with Shift and a sign is kept by its key: Ctrl+Shift+8 (D-014)
// v1.0.133: Uses the Chrono C++ library
// v0.2.120: A key of the number pad never runs the command of the key of the main row
// v0.2.106: Says which command a key runs, and runs a command in a given text area
// v0.2.104: Every sign with Shift works for a command of the text area
// v0.2.103: Shortcuts of two keys in a row
// v0.0.31: The keys can be changed, to any key

namespace text_area_keys {

const std::vector<Command> &commands()
{
    // Ctrl+Num +, Ctrl+Num - and Ctrl+Num / are the shortcuts of View > Zoom. Undo, Redo, Delete and Select All stand
    // in the Edit menu with all their keys. Esc, which no user can assign, is given in assign().
    static const std::vector<Command> all{
        {SCI_NEWLINE, "NEWLINE", QT_TRANSLATE_NOOP("TextArea", "New line"), "Return Shift+Return"},
        {SCI_TAB, "TAB", QT_TRANSLATE_NOOP("TextArea", "Insert a tab, or indent the selected lines"), "Tab"},
        {SCI_BACKTAB, "BACKTAB", QT_TRANSLATE_NOOP("TextArea", "Indent less"), "Shift+Tab"},
        {SCI_EDITTOGGLEOVERTYPE, "EDITTOGGLEOVERTYPE", QT_TRANSLATE_NOOP("TextArea", "Switch between inserting and overtyping"), "Ins"},
        {SCI_DELETEBACK, "DELETEBACK", QT_TRANSLATE_NOOP("TextArea", "Delete the character before the caret"), "Backspace Shift+Backspace"},
        {SCI_DELWORDLEFT, "DELWORDLEFT", QT_TRANSLATE_NOOP("TextArea", "Delete to the start of the word"), "Ctrl+Backspace"},
        {SCI_DELWORDRIGHT, "DELWORDRIGHT", QT_TRANSLATE_NOOP("TextArea", "Delete to the start of the next word"), "Ctrl+Del"},
        {SCI_DELLINELEFT, "DELLINELEFT", QT_TRANSLATE_NOOP("TextArea", "Delete to the start of the line"), "Ctrl+Shift+Backspace"},
        {SCI_DELLINERIGHT, "DELLINERIGHT", QT_TRANSLATE_NOOP("TextArea", "Delete to the end of the line"), "Ctrl+Shift+Del"},
        {SCI_SELECTIONDUPLICATE, "SELECTIONDUPLICATE", QT_TRANSLATE_NOOP("TextArea", "Duplicate the selection or the line"), "Ctrl+D"},
        {SCI_LINECUT, "LINECUT", QT_TRANSLATE_NOOP("TextArea", "Cut the line"), "Ctrl+L"},
        {SCI_LINEDELETE, "LINEDELETE", QT_TRANSLATE_NOOP("TextArea", "Delete the line"), "Ctrl+Shift+L"},
        {SCI_LINETRANSPOSE, "LINETRANSPOSE", QT_TRANSLATE_NOOP("TextArea", "Swap the line with the one above"), "Ctrl+T"},
        {SCI_LINECOPY, "LINECOPY", QT_TRANSLATE_NOOP("TextArea", "Copy the line"), "Ctrl+Shift+X"},
        {SCI_LINEDOWN, "LINEDOWN", QT_TRANSLATE_NOOP("TextArea", "Move one line down"), "Down"},
        {SCI_LINEDOWNEXTEND, "LINEDOWNEXTEND", QT_TRANSLATE_NOOP("TextArea", "Select one line down"), "Shift+Down"},
        {SCI_LINEDOWNRECTEXTEND, "LINEDOWNRECTEXTEND", QT_TRANSLATE_NOOP("TextArea", "Select a column one line down"), "Alt+Shift+Down"},
        {SCI_LINEUP, "LINEUP", QT_TRANSLATE_NOOP("TextArea", "Move one line up"), "Up"},
        {SCI_LINEUPEXTEND, "LINEUPEXTEND", QT_TRANSLATE_NOOP("TextArea", "Select one line up"), "Shift+Up"},
        {SCI_LINEUPRECTEXTEND, "LINEUPRECTEXTEND", QT_TRANSLATE_NOOP("TextArea", "Select a column one line up"), "Alt+Shift+Up"},
        {SCI_CHARLEFT, "CHARLEFT", QT_TRANSLATE_NOOP("TextArea", "Move one character left"), "Left"},
        {SCI_CHARLEFTEXTEND, "CHARLEFTEXTEND", QT_TRANSLATE_NOOP("TextArea", "Select one character left"), "Shift+Left"},
        {SCI_CHARLEFTRECTEXTEND, "CHARLEFTRECTEXTEND", QT_TRANSLATE_NOOP("TextArea", "Select a column one character left"), "Alt+Shift+Left"},
        {SCI_CHARRIGHT, "CHARRIGHT", QT_TRANSLATE_NOOP("TextArea", "Move one character right"), "Right"},
        {SCI_CHARRIGHTEXTEND, "CHARRIGHTEXTEND", QT_TRANSLATE_NOOP("TextArea", "Select one character right"), "Shift+Right"},
        {SCI_CHARRIGHTRECTEXTEND, "CHARRIGHTRECTEXTEND", QT_TRANSLATE_NOOP("TextArea", "Select a column one character right"), "Alt+Shift+Right"},
        {SCI_LINESCROLLDOWN, "LINESCROLLDOWN", QT_TRANSLATE_NOOP("TextArea", "Scroll one line down"), "Ctrl+Down"},
        {SCI_LINESCROLLUP, "LINESCROLLUP", QT_TRANSLATE_NOOP("TextArea", "Scroll one line up"), "Ctrl+Up"},
        {SCI_PARADOWN, "PARADOWN", QT_TRANSLATE_NOOP("TextArea", "Move to the next paragraph"), "Ctrl+]"},
        {SCI_PARADOWNEXTEND, "PARADOWNEXTEND", QT_TRANSLATE_NOOP("TextArea", "Select to the next paragraph"), "Ctrl+Shift+]"},
        {SCI_PARAUP, "PARAUP", QT_TRANSLATE_NOOP("TextArea", "Move to the previous paragraph"), "Ctrl+["},
        {SCI_PARAUPEXTEND, "PARAUPEXTEND", QT_TRANSLATE_NOOP("TextArea", "Select to the previous paragraph"), "Ctrl+Shift+["},
        {SCI_WORDLEFT, "WORDLEFT", QT_TRANSLATE_NOOP("TextArea", "Move one word left"), "Ctrl+Left"},
        {SCI_WORDLEFTEXTEND, "WORDLEFTEXTEND", QT_TRANSLATE_NOOP("TextArea", "Select one word left"), "Ctrl+Shift+Left"},
        {SCI_WORDRIGHT, "WORDRIGHT", QT_TRANSLATE_NOOP("TextArea", "Move one word right"), "Ctrl+Right"},
        {SCI_WORDRIGHTENDEXTEND, "WORDRIGHTENDEXTEND", QT_TRANSLATE_NOOP("TextArea", "Select to the end of the word"), "Ctrl+Shift+Right"},
        {SCI_WORDPARTLEFT, "WORDPARTLEFT", QT_TRANSLATE_NOOP("TextArea", "Move one part of a word left"), "Ctrl+/"},
        {SCI_WORDPARTLEFTEXTEND, "WORDPARTLEFTEXTEND", QT_TRANSLATE_NOOP("TextArea", "Select one part of a word left"), "Ctrl+Shift+/"},
        {SCI_WORDPARTRIGHT, "WORDPARTRIGHT", QT_TRANSLATE_NOOP("TextArea", "Move one part of a word right"), "Ctrl+\\"},
        {SCI_WORDPARTRIGHTEXTEND, "WORDPARTRIGHTEXTEND", QT_TRANSLATE_NOOP("TextArea", "Select one part of a word right"), "Ctrl+Shift+\\"},
        {SCI_VCHOMEWRAP, "VCHOMEWRAP", QT_TRANSLATE_NOOP("TextArea", "Move to the start of the line"), "Home"},
        {SCI_VCHOMEWRAPEXTEND, "VCHOMEWRAPEXTEND", QT_TRANSLATE_NOOP("TextArea", "Select to the start of the line"), "Shift+Home"},
        {SCI_VCHOMERECTEXTEND, "VCHOMERECTEXTEND", QT_TRANSLATE_NOOP("TextArea", "Select a column to the start of the line"), "Alt+Shift+Home"},
        {SCI_HOMEDISPLAY, "HOMEDISPLAY", QT_TRANSLATE_NOOP("TextArea", "Move to the start of the line on the screen"), "Alt+Home"},
        {SCI_LINEENDWRAP, "LINEENDWRAP", QT_TRANSLATE_NOOP("TextArea", "Move to the end of the line"), "End"},
        {SCI_LINEENDWRAPEXTEND, "LINEENDWRAPEXTEND", QT_TRANSLATE_NOOP("TextArea", "Select to the end of the line"), "Shift+End"},
        {SCI_LINEENDRECTEXTEND, "LINEENDRECTEXTEND", QT_TRANSLATE_NOOP("TextArea", "Select a column to the end of the line"), "Alt+Shift+End"},
        {SCI_LINEENDDISPLAY, "LINEENDDISPLAY", QT_TRANSLATE_NOOP("TextArea", "Move to the end of the line on the screen"), "Alt+End"},
        {SCI_DOCUMENTSTART, "DOCUMENTSTART", QT_TRANSLATE_NOOP("TextArea", "Move to the start of the document"), "Ctrl+Home"},
        {SCI_DOCUMENTSTARTEXTEND, "DOCUMENTSTARTEXTEND", QT_TRANSLATE_NOOP("TextArea", "Select to the start of the document"), "Ctrl+Shift+Home"},
        {SCI_DOCUMENTEND, "DOCUMENTEND", QT_TRANSLATE_NOOP("TextArea", "Move to the end of the document"), "Ctrl+End"},
        {SCI_DOCUMENTENDEXTEND, "DOCUMENTENDEXTEND", QT_TRANSLATE_NOOP("TextArea", "Select to the end of the document"), "Ctrl+Shift+End"},
        {SCI_PAGEUP, "PAGEUP", QT_TRANSLATE_NOOP("TextArea", "Move one page up"), "PgUp"},
        {SCI_PAGEUPEXTEND, "PAGEUPEXTEND", QT_TRANSLATE_NOOP("TextArea", "Select one page up"), "Shift+PgUp"},
        {SCI_PAGEUPRECTEXTEND, "PAGEUPRECTEXTEND", QT_TRANSLATE_NOOP("TextArea", "Select a column one page up"), "Alt+Shift+PgUp"},
        {SCI_PAGEDOWN, "PAGEDOWN", QT_TRANSLATE_NOOP("TextArea", "Move one page down"), "PgDown"},
        {SCI_PAGEDOWNEXTEND, "PAGEDOWNEXTEND", QT_TRANSLATE_NOOP("TextArea", "Select one page down"), "Shift+PgDown"},
        {SCI_PAGEDOWNRECTEXTEND, "PAGEDOWNRECTEXTEND", QT_TRANSLATE_NOOP("TextArea", "Select a column one page down"), "Alt+Shift+PgDown"},
    };
    return all;
}

namespace {

// Tells the text areas that the keys have changed.
class Notifier : public QObject
{
    Q_OBJECT

signals:
    void changed();
};

Notifier &notifier()
{
    static Notifier one;
    return one;
}

Keys &inUse()
{
    static Keys keys = [] {
        Keys defaults;
        for (const Command &command : commands())
            defaults[command.message] = QKeySequence::listFromString(
                QString::fromLatin1(command.defaultKeys).replace(QLatin1Char(' '), QStringLiteral("; ")), QKeySequence::PortableText);
        return defaults;
    }();
    return keys;
}

// The key as Scintilla's own table names it; nothing for a key that table cannot hold.
std::optional<int> scintillaKey(Qt::Key key)
{
    switch (key) {
    case Qt::Key_Down:
        return SCK_DOWN;
    case Qt::Key_Up:
        return SCK_UP;
    case Qt::Key_Left:
        return SCK_LEFT;
    case Qt::Key_Right:
        return SCK_RIGHT;
    case Qt::Key_Home:
        return SCK_HOME;
    case Qt::Key_End:
        return SCK_END;
    case Qt::Key_PageUp:
        return SCK_PRIOR;
    case Qt::Key_PageDown:
        return SCK_NEXT;
    case Qt::Key_Delete:
        return SCK_DELETE;
    case Qt::Key_Insert:
        return SCK_INSERT;
    case Qt::Key_Backspace:
        return SCK_BACK;
    case Qt::Key_Tab:
        return SCK_TAB;
    case Qt::Key_Return:
        return SCK_RETURN;
    case Qt::Key_Plus:
        return SCK_ADD;
    case Qt::Key_Minus:
        return SCK_SUBTRACT;
    default:
        return key > Qt::Key_Space && key < Qt::Key_AsciiTilde ? std::optional<int>(key) : std::nullopt;
    }
}

// The key of the number pad and Shift+Tab have names of their own in Qt.
Qt::Key withOneName(Qt::Key key)
{
    return key == Qt::Key_Enter ? Qt::Key_Return : key == Qt::Key_Backtab ? Qt::Key_Tab : key;
}

// As Scintilla's table names a key with what is held.
int inTable(int key, Qt::KeyboardModifiers modifiers)
{
    const int held = (modifiers.testFlag(Qt::ShiftModifier) ? SCMOD_SHIFT : 0) | (modifiers.testFlag(Qt::ControlModifier) ? SCMOD_CTRL : 0)
                     | (modifiers.testFlag(Qt::AltModifier) ? SCMOD_ALT : 0);
    return key + (held << 16);
}

// Runs the keys that Scintilla's own table cannot hold: function keys, keys with Meta and keys of the number pad.
class OtherKeys : public QObject
{
public:
    explicit OtherKeys(ScintillaEditBase *textArea)
        : QObject(textArea)
        , m_textArea(textArea)
    {
        textArea->installEventFilter(this);
    }

    void clear()
    {
        m_commands.clear();
        m_inTable.clear();
    }
    void add(QKeyCombination key, int message) { m_commands[key.toCombined()] = message; }
    // One that Scintilla's own table has; only to know it.
    void addInTable(int key, int message) { m_inTable[key] = message; }
    int commandOf(const QKeyEvent &press) const
    {
        if (m_coming)
            return *m_coming;
        if (const int message = commandOfSign(press); message != 0)
            return message;
        if (const auto found = m_commands.find(press.keyCombination().toCombined()); found != m_commands.end())
            return found->second;
        if (CKeyPairs::isNumberPadKey(press.keyCombination()) && press.modifiers() != Qt::KeypadModifier)
            return 0;  // a key of its own, never that of the main row; without Ctrl or Alt it types
        const std::optional<int> key = press.key() == Qt::Key_Escape ? SCK_ESCAPE : scintillaKey(withOneName(static_cast<Qt::Key>(press.key())));
        if (!key || press.modifiers().testFlag(Qt::MetaModifier))
            return 0;
        const auto found = m_inTable.find(inTable(*key, press.modifiers()));
        return found == m_inTable.end() ? 0 : found->second;
    }
    // Those that look at the keys of the text area get this one too.
    void run(QKeyCombination key, int message)
    {
        m_coming = message;
        QKeyEvent press(QEvent::KeyPress, key.key(), key.keyboardModifiers());
        QCoreApplication::sendEvent(m_textArea, &press);
        m_coming.reset();
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (watched != m_textArea || event->type() != QEvent::KeyPress)
            return false;
        if (m_coming) {
            m_textArea->send(static_cast<unsigned int>(*m_coming));
            event->accept();
            return true;
        }
        const auto &press = *static_cast<QKeyEvent *>(event);
        int message = commandOfSign(press);
        if (const auto found = m_commands.find(press.keyCombination().toCombined()); message == 0 && found != m_commands.end())
            message = found->second;
        if (message == 0)
            return false;
        m_textArea->send(static_cast<unsigned int>(message));
        event->accept();
        return true;
    }

private:
    // With Shift held, Qt tells the sign on the key, "}", while the shortcut has the key itself, "]". 0: none, or not such a key.
    int commandOfSign(const QKeyEvent &press) const
    {
        if (!CKeyboardLayout::isSign(press.key()) || !press.modifiers().testFlag(Qt::ShiftModifier) || press.modifiers().testFlag(Qt::KeypadModifier))
            return 0;
        for (const QKeyCombination each : CKeyPairs::waysToWrite(press)) {
            if (const auto found = m_commands.find(each.toCombined()); found != m_commands.end())
                return found->second;
            const std::optional<int> key = scintillaKey(each.key());
            if (!key || each.keyboardModifiers().testFlag(Qt::MetaModifier))
                continue;
            if (const auto found = m_inTable.find(inTable(*key, each.keyboardModifiers())); found != m_inTable.end())
                return found->second;
        }
        return 0;
    }

    ScintillaEditBase *m_textArea;
    std::map<int, int> m_commands;
    std::map<int, int> m_inTable;
    std::optional<int> m_coming;  // the command of the press that is sent now
};

// Null for another widget.
OtherKeys *keysOf(const QWidget *textArea)
{
    if (textArea == nullptr)
        return nullptr;
    for (QObject *child : textArea->children()) {
        if (auto *own = dynamic_cast<OtherKeys *>(child); own != nullptr)
            return own;
    }
    return nullptr;
}

// Those of the text area with the focus; null when none has it.
OtherKeys *withFocus()
{
    return keysOf(QApplication::focusWidget());
}

void assign(ScintillaEditBase *textArea, OtherKeys *others)
{
    textArea->send(SCI_CLEARALLCMDKEYS);
    textArea->send(SCI_ASSIGNCMDKEY, SCK_ESCAPE, SCI_CANCEL);
    others->clear();
    others->addInTable(SCK_ESCAPE, SCI_CANCEL);
    for (const auto &[message, keys] : inUse()) {
        for (const QKeySequence &sequence : keys) {
            if (sequence.count() != 1)
                continue;  // run() does two keys in a row
            const QKeyCombination key = sequence[0];
            const Qt::KeyboardModifiers modifiers = key.keyboardModifiers();
            const std::optional<int> own = scintillaKey(key.key());
            if (!own || (modifiers & (Qt::MetaModifier | Qt::KeypadModifier)) != 0) {
                others->add(key, message);
                continue;
            }
            textArea->send(SCI_ASSIGNCMDKEY, static_cast<uptr_t>(inTable(*own, modifiers)), message);
            others->addInTable(inTable(*own, modifiers), message);
        }
    }
}

} // namespace

void setKeys(const Keys &keys)
{
    for (const auto &[message, sequences] : keys)
        inUse()[message] = sequences;
    emit notifier().changed();
}

QList<QKeySequence> keys(int message)
{
    const auto found = inUse().find(message);
    return found == inUse().end() ? QList<QKeySequence>() : found->second;
}

void follow(ScintillaEditBase *textArea)
{
    auto *others = new OtherKeys(textArea);
    assign(textArea, others);
    QObject::connect(&notifier(), &Notifier::changed, textArea, [textArea, others] { assign(textArea, others); });
}

bool hasFocus()
{
    return withFocus() != nullptr;
}

void run(int message, QKeyCombination first)
{
    if (OtherKeys *keys = withFocus(); keys != nullptr)
        keys->run(first, message);
}

int commandOf(ScintillaEditBase *textArea, const QKeyEvent &press)
{
    const OtherKeys *keys = keysOf(textArea);
    return keys == nullptr ? 0 : keys->commandOf(press);
}

void runIn(ScintillaEditBase *textArea, int message)
{
    OtherKeys *keys = keysOf(textArea);
    if (keys == nullptr)
        return;
    QKeyCombination key(Qt::Key_Escape);
    for (const Command &command : commands()) {
        if (command.message == message)
            key = QKeySequence::listFromString(QString::fromLatin1(command.defaultKeys).section(QLatin1Char(' '), 0, 0), QKeySequence::PortableText).constFirst()[0];
    }
    keys->run(key, message);
}

} // namespace text_area_keys

#include "text_area_keys.moc"
