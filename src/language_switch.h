#pragma once

#include <QString>

#include <functional>

// --- Version ------------------------------------------------------------
// language_switch.h 0.0.5

// --- Version history ----------------------------------------------------
// v0.0.5: Initial release, copied from Chrono IP Scanner

class QWidget;

// Puts this language in use ("nl", "en_US"): the program's texts and Qt's own (buttons, the file windows, key names).
// US English, installed by setUpApplication, stays underneath. Every open window is told, and shows its texts again
// in the new language.
void showLanguage(const QString &code);

// Sets texts now, and again whenever the language changes, for as long as the owner lives. The owner is the widget
// the texts belong to, or one that lives as long as they do.
void showTranslated(QWidget *owner, std::function<void()> setTexts);
