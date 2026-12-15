#pragma once

#include <QKeySequence>
#include <QList>

#include <map>
#include <vector>

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// text_area_keys.h 0.0.31

// --- Version history ----------------------------------------------------
// v0.0.31: The keys can be changed; Undo, Redo, Delete and Select All have all their keys in the menu

namespace text_area_keys {

// A command of the text area that no menu has.
struct Command {
    int message;  // Scintilla's own
    const char *id;
    const char *name;         // translated in the context "TextArea"
    const char *defaultKeys;  // in Qt's portable form, a space between two
};

// The commands with the reference program's default keys (REQUIREMENTS.md, Keys of the text area).
const std::vector<Command> &commands();

using Keys = std::map<int, QList<QKeySequence>>;  // by Scintilla's message

// The keys in use in every text area of the program; a command not named keeps its keys.
void setKeys(const Keys &keys);
QList<QKeySequence> keys(int message);

// Clears every key the text area has by itself and gives it the keys in use, now and whenever they change. Any other
// key does nothing in the text area; the menus' own shortcuts are not part of it.
void follow(ScintillaEditBase *textArea);

} // namespace text_area_keys
