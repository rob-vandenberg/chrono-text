// SPDX-License-Identifier: AGPL-3.0-only
//
// Chrono Text, a text editor for Linux.
// Copyright (C) 2026 Rob Vandenberg <RobVandenberg64@gmail.com>
//
// This program is free software: you can redistribute it and/or modify it
// under the terms of the GNU Affero General Public License version 3 as
// published by the Free Software Foundation.
//
// This program is distributed in the hope that it will be useful, but
// WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero
// General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License
// along with this program. If not, see <https://www.gnu.org/licenses/>.

#pragma once

#include "search/result_line.h"

#include <QWidget>

#include <functional>

class QAction;
class QBoxLayout;
class QCheckBox;
class QKeyEvent;
class QLabel;
class QLineEdit;
class QSettings;
class QToolButton;

// --- Version ------------------------------------------------------------
// incremental_bar.h 2.0.199

// --- Version history ----------------------------------------------------
// v2.0.199: A shortcut with Shift and a sign is kept by its key: Ctrl+Shift+8 (D-014)
// v0.2.103: Shortcuts of two keys in a row
// v0.2.69: Initial release

namespace chrono_text {

// The tick boxes of the bar.
struct IncrementalOptions {
    bool matchesCase = false;
    bool highlightsAll = false;
    bool counts = false;
    bool operator==(const IncrementalOptions &) const = default;
};

IncrementalOptions keptIncrementalOptions(const QSettings *settings);
void keepIncrementalOptions(QSettings &settings, const IncrementalOptions &options);

// The bar of Incremental Search, across the width of the window. It only asks for what the user chose; the searching is
// the IncrementalSearch's. In a narrow window its second half goes to a second row.
class IncrementalBar : public QWidget
{
    Q_OBJECT

public:
    // The keys of `next` and `previous` work in the bar, and then search here.
    IncrementalBar(QAction *next, QAction *previous, QWidget *parent = nullptr);

    QString text() const;
    // Without searching.
    void setText(const QString &text);
    void startTyping();
    bool isTyping() const;
    IncrementalOptions options() const;
    void setOptions(const IncrementalOptions &options);
    // The arrow points to the place where the bar goes.
    void setIsAtTop(bool isAtTop);

    void showResult(ResultLine::Kind kind, const QString &message);
    ResultLine *result() const { return m_result; }

    QSize minimumSizeHint() const override;

signals:
    void textEdited();
    void optionsChanged();
    void searchAsked(bool isBackward);
    void moveAsked();
    void closeAsked();

protected:
    bool event(QEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    QToolButton *button(const std::function<QString()> &tip);
    void showIcons();
    void showField();
    void arrange();
    // The command whose key this is; null for another key.
    QAction *commandOf(const QKeySequence &keys) const;
    QAction *commandOf(const QKeyEvent &press) const;
    QAction *m_next;
    QAction *m_previous;
    QToolButton *m_close;
    QToolButton *m_move;
    QToolButton *m_back;
    QToolButton *m_forward;
    QLineEdit *m_field;
    QCheckBox *m_matchCase;
    QCheckBox *m_highlightAll;
    QCheckBox *m_count;
    ResultLine *m_result;
    QWidget *m_searching;  // the two halves
    QWidget *m_choosing;
    QBoxLayout *m_halves = nullptr;
    bool m_isAtTop = false;
    bool m_isNotFound = false;
};

} // namespace chrono_text
