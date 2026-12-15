#pragma once

// --- Version ------------------------------------------------------------
// scale_keys.h 0.0.31

// --- Version history ----------------------------------------------------
// v0.0.31: Returns the actions
// v0.0.10: Initial release: Ctrl+Alt++, Ctrl+Alt+- and Ctrl+Alt+0 change the UI scaling (the owner)

#include <QList>

class QAction;
class QSettings;
class QWidget;

// Gives the window the keys of the UI scaling: Ctrl+Alt++ (or Ctrl+Alt+=) one step larger, Ctrl+Alt+- one step
// smaller, Ctrl+Alt+0 back to 100%. The whole program shows the new scale at once; with `settings` it is stored at
// once too, so the program opens at it next time. Returns the three actions, whose keys can be changed.
QList<QAction *> addScaleKeys(QWidget *window, QSettings *settings);
