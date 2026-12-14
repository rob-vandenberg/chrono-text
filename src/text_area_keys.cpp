#include "text_area_keys.h"

#include <ScintillaEditBase.h>
#include <Scintilla.h>

// --- Version ------------------------------------------------------------
// text_area_keys.cpp 0.0.3

// --- Version history ----------------------------------------------------
// v0.0.3: Initial release

namespace {

constexpr int none = 0;
constexpr int shift = SCMOD_SHIFT;
constexpr int control = SCMOD_CTRL;
constexpr int alt = SCMOD_ALT;

struct KeyBinding {
    int key;
    int modifiers;
    int command;
};

// The reference program's default table, as the reading chat described it (REQUIREMENTS.md, Keys of the text area).
constexpr KeyBinding defaultKeys[] = {
    // Editing
    {'A', control, SCI_SELECTALL},
    {SCK_DELETE, none, SCI_CLEAR},
    {'Z', control, SCI_UNDO},
    {SCK_BACK, alt, SCI_UNDO},
    {'Y', control, SCI_REDO},
    {'Z', control | shift, SCI_REDO},
    {SCK_RETURN, none, SCI_NEWLINE},
    {SCK_RETURN, shift, SCI_NEWLINE},
    {SCK_TAB, none, SCI_TAB},
    {SCK_TAB, shift, SCI_BACKTAB},
    {SCK_INSERT, none, SCI_EDITTOGGLEOVERTYPE},
    {SCK_ESCAPE, none, SCI_CANCEL},
    {SCK_BACK, none, SCI_DELETEBACK},
    {SCK_BACK, shift, SCI_DELETEBACK},
    {SCK_BACK, control, SCI_DELWORDLEFT},
    {SCK_DELETE, control, SCI_DELWORDRIGHT},
    {SCK_BACK, control | shift, SCI_DELLINELEFT},
    {SCK_DELETE, control | shift, SCI_DELLINERIGHT},
    // Lines
    {'D', control, SCI_SELECTIONDUPLICATE},
    {'L', control, SCI_LINECUT},
    {'L', control | shift, SCI_LINEDELETE},
    {'T', control, SCI_LINETRANSPOSE},
    {'X', control | shift, SCI_LINECOPY},
    // Zoom: Ctrl+Num +, Ctrl+Num - and Ctrl+Num / are the shortcuts of View > Zoom. They are not in this table, because
    // the Qt widget gives the keypad's keys the main keyboard's codes: Ctrl+- would zoom too, and Ctrl+Num / would
    // reach the Ctrl+/ row.
    // Moving the caret: Shift extends the selection, Alt+Shift makes a column selection
    {SCK_DOWN, none, SCI_LINEDOWN},
    {SCK_DOWN, shift, SCI_LINEDOWNEXTEND},
    {SCK_DOWN, alt | shift, SCI_LINEDOWNRECTEXTEND},
    {SCK_UP, none, SCI_LINEUP},
    {SCK_UP, shift, SCI_LINEUPEXTEND},
    {SCK_UP, alt | shift, SCI_LINEUPRECTEXTEND},
    {SCK_LEFT, none, SCI_CHARLEFT},
    {SCK_LEFT, shift, SCI_CHARLEFTEXTEND},
    {SCK_LEFT, alt | shift, SCI_CHARLEFTRECTEXTEND},
    {SCK_RIGHT, none, SCI_CHARRIGHT},
    {SCK_RIGHT, shift, SCI_CHARRIGHTEXTEND},
    {SCK_RIGHT, alt | shift, SCI_CHARRIGHTRECTEXTEND},
    {SCK_DOWN, control, SCI_LINESCROLLDOWN},
    {SCK_UP, control, SCI_LINESCROLLUP},
    {']', control, SCI_PARADOWN},
    {']', control | shift, SCI_PARADOWNEXTEND},
    {'}', control | shift, SCI_PARADOWNEXTEND},  // with Shift held, Qt reports the shifted character of the key
    {'[', control, SCI_PARAUP},
    {'[', control | shift, SCI_PARAUPEXTEND},
    {'{', control | shift, SCI_PARAUPEXTEND},
    {SCK_LEFT, control, SCI_WORDLEFT},
    {SCK_LEFT, control | shift, SCI_WORDLEFTEXTEND},
    {SCK_RIGHT, control, SCI_WORDRIGHT},
    {SCK_RIGHT, control | shift, SCI_WORDRIGHTENDEXTEND},
    {'/', control, SCI_WORDPARTLEFT},
    {'/', control | shift, SCI_WORDPARTLEFTEXTEND},
    {'?', control | shift, SCI_WORDPARTLEFTEXTEND},
    {'\\', control, SCI_WORDPARTRIGHT},
    {'\\', control | shift, SCI_WORDPARTRIGHTEXTEND},
    {'|', control | shift, SCI_WORDPARTRIGHTEXTEND},
    {SCK_HOME, none, SCI_VCHOMEWRAP},
    {SCK_HOME, shift, SCI_VCHOMEWRAPEXTEND},
    {SCK_HOME, alt | shift, SCI_VCHOMERECTEXTEND},
    {SCK_HOME, alt, SCI_HOMEDISPLAY},
    {SCK_END, none, SCI_LINEENDWRAP},
    {SCK_END, shift, SCI_LINEENDWRAPEXTEND},
    {SCK_END, alt | shift, SCI_LINEENDRECTEXTEND},
    {SCK_END, alt, SCI_LINEENDDISPLAY},
    {SCK_HOME, control, SCI_DOCUMENTSTART},
    {SCK_HOME, control | shift, SCI_DOCUMENTSTARTEXTEND},
    {SCK_END, control, SCI_DOCUMENTEND},
    {SCK_END, control | shift, SCI_DOCUMENTENDEXTEND},
    {SCK_PRIOR, none, SCI_PAGEUP},
    {SCK_PRIOR, shift, SCI_PAGEUPEXTEND},
    {SCK_PRIOR, alt | shift, SCI_PAGEUPRECTEXTEND},
    {SCK_NEXT, none, SCI_PAGEDOWN},
    {SCK_NEXT, shift, SCI_PAGEDOWNEXTEND},
    {SCK_NEXT, alt | shift, SCI_PAGEDOWNRECTEXTEND},
};

} // namespace

void assignDefaultKeys(ScintillaEditBase *textArea)
{
    textArea->send(SCI_CLEARALLCMDKEYS);
    for (const KeyBinding &binding : defaultKeys)
        textArea->send(SCI_ASSIGNCMDKEY, static_cast<uptr_t>(binding.key + (binding.modifiers << 16)), binding.command);
}
