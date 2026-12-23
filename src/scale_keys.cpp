#include "scale_keys.h"

#include "language_switch.h"
#include "chrono/look/program_scale.h"
#include "chrono_library.h"

#include <QAction>
#include <QCoreApplication>
#include <QKeySequence>
#include <QSettings>
#include <QWidget>

// --- Version ------------------------------------------------------------
// scale_keys.cpp 1.2.162

// --- Version history ----------------------------------------------------
// v1.2.162: Comment: the window is called Preferences
// v1.0.133: Uses the Chrono C++ library
// v0.0.31: The actions have names; their keys can be changed
// v0.0.10: Initial release: Ctrl+Alt++, Ctrl+Alt+- and Ctrl+Alt+0 change the UI scaling (the owner)

namespace {

constexpr int standardScale = 100;

QAction *addKey(QWidget *window, QSettings *settings, const char *name, const QList<QKeySequence> &keys, int change)
{
    auto *action = new QAction(window);
    action->setData(QString::fromLatin1(name));
    showTranslated(window, [action, name] { action->setText(QCoreApplication::translate("ScaleKeys", name)); });
    action->setShortcuts(keys);
    QObject::connect(action, &QAction::triggered, window, [settings, change] {
        const int scale = change == 0 ? standardScale : chrono_text::validProgramScale(chrono_text::programScale() + change);
        chrono_text::setProgramScale(scale);
        // The group "appearance", key "scale" (cpp-application-requirements.md, section 10.5 item 10).
        if (settings != nullptr)
            settings->setValue(QStringLiteral("appearance/scale"), chrono_text::programScale());
    });
    window->addAction(action);
    return action;
}

} // namespace

QList<QAction *> addScaleKeys(QWidget *window, QSettings *settings)
{
    // "+" shares its key with "=" on most keyboards: without Shift that key reaches Qt as "=".
    QAction *larger = addKey(window, settings, QT_TRANSLATE_NOOP("ScaleKeys", "Larger"),
           {QKeySequence(QStringLiteral("Ctrl+Alt++"), QKeySequence::PortableText),
            QKeySequence(QStringLiteral("Ctrl+Alt+="), QKeySequence::PortableText)},
           chrono_text::programScaleStep);
    QAction *smaller = addKey(window, settings, QT_TRANSLATE_NOOP("ScaleKeys", "Smaller"), {QKeySequence(QStringLiteral("Ctrl+Alt+-"), QKeySequence::PortableText)},
           -chrono_text::programScaleStep);
    QAction *standard = addKey(window, settings, QT_TRANSLATE_NOOP("ScaleKeys", "Back to 100%"),
                               {QKeySequence(QStringLiteral("Ctrl+Alt+0"), QKeySequence::PortableText)}, 0);
    return {larger, smaller, standard};
}
