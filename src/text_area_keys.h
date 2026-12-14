#pragma once

class ScintillaEditBase;

// --- Version ------------------------------------------------------------
// text_area_keys.h 0.0.3

// --- Version history ----------------------------------------------------
// v0.0.3: Initial release

// Clears every key the text area has by itself and gives it the reference program's default keys instead. A key not
// in that table does nothing in the text area; the menus' own shortcuts are not part of it.
void assignDefaultKeys(ScintillaEditBase *textArea);
