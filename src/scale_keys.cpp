#include "scale_keys.h"

#include "settings/program_scale.h"

#include <QAction>
#include <QKeySequence>
#include <QSettings>
#include <QWidget>

// --- Version ------------------------------------------------------------
// scale_keys.cpp 0.0.10

// --- Version history ----------------------------------------------------
// v0.0.10: Initial release: Ctrl+Alt++, Ctrl+Alt+- and Ctrl+Alt+0 change the UI scaling (the owner)

namespace {

constexpr int standardScale = 100;

void addKey(QWidget *window, QSettings *settings, const QList<QKeySequence> &keys, int change)
{
    auto *action = new QAction(window);
    action->setShortcuts(keys);
    QObject::connect(action, &QAction::triggered, window, [settings, change] {
        const int scale = change == 0 ? standardScale : chrono_text::validProgramScale(chrono_text::programScale() + change);
        chrono_text::setProgramScale(scale);
        // The group "appearance", key "scale" (application-requirements.md, section 10.5 item 10).
        if (settings != nullptr)
            settings->setValue(QStringLiteral("appearance/scale"), chrono_text::programScale());
    });
    window->addAction(action);
}

} // namespace

void addScaleKeys(QWidget *window, QSettings *settings)
{
    // "+" shares its key with "=" on most keyboards: without Shift that key reaches Qt as "=".
    addKey(window, settings,
           {QKeySequence(QStringLiteral("Ctrl+Alt++"), QKeySequence::PortableText),
            QKeySequence(QStringLiteral("Ctrl+Alt+="), QKeySequence::PortableText)},
           chrono_text::programScaleStep);
    addKey(window, settings, {QKeySequence(QStringLiteral("Ctrl+Alt+-"), QKeySequence::PortableText)},
           -chrono_text::programScaleStep);
    addKey(window, settings, {QKeySequence(QStringLiteral("Ctrl+Alt+0"), QKeySequence::PortableText)}, 0);
}
