#pragma once

#include <QString>

#include <functional>

// --- Version ------------------------------------------------------------
// language_switch.h 0.1.52

// --- Version history ----------------------------------------------------
// v0.1.52: shownLanguage
// v0.0.30: Whether a language is carried
// v0.0.5: Initial release, copied from Chrono IP Scanner

class QWidget;

// Puts this language in use ("nl", "en_US"): the program's texts and Qt's own (buttons, the file windows, key names).
// US English, installed by setUpApplication, stays underneath. Every open window is told, and shows its texts again
// in the new language.
void showLanguage(const QString &code);
// The code of the language in use.
QString shownLanguage();

// Whether this version has a translation into the language. US English is in the code itself.
bool isLanguageCarried(const QString &code);

// Sets texts now, and again whenever the language changes, for as long as the owner lives. The owner is the widget
// the texts belong to, or one that lives as long as they do.
void showTranslated(QWidget *owner, std::function<void()> setTexts);
