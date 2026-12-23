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

#include "chrono/dialog/c_dialog_window.h"
#include "search/find_settings.h"
#include "search/result_line.h"
#include "search/search_options.h"


class QAbstractButton;
class QButtonGroup;
class QCheckBox;
class QGridLayout;
class QGroupBox;
class QLabel;
class QPushButton;
class QRadioButton;
class QSlider;
class QTabBar;
class QToolButton;

// --- Version ------------------------------------------------------------
// find_window.h 1.2.156

// --- Version history ----------------------------------------------------
// v1.2.156: On the shared CDialogWindow
// v0.2.94: Mark
// v0.2.74: Replace in Files
// v0.2.73: Find in Files
// v0.2.72: The list of search results
// v0.2.69: Select and Find
// v0.1.66: Import and Export
// v0.1.57: Replacing without a question or without going on, expressions backward, and how much is remembered
// v0.1.50: Regular expressions
// v0.1.49: The controls of Replace
// v0.1.45: Initial release

namespace chrono_text {

class HistoryField;

// The window of Find, Replace, Find in Files and Mark, with a tab for each. It stays open beside the text; it only asks for what
// the user chose, the searching is the Finder's. Its height is that of the tab, its width is the user's.
class FindWindow : public CDialogWindow
{
    Q_OBJECT

public:
    enum class Tab { Find, Replace, Files, Mark };

    FindWindow(const SearchOptions &options, const WindowTransparency &transparency, QWidget *parent = nullptr);

    SearchOptions options() const;
    // Everything but the texts.
    void showChoices(const SearchOptions &options, const WindowTransparency &transparency);
    WindowTransparency transparency() const;
    void setText(const QString &text);
    // A text to search as it is: the search mode becomes Normal.
    void setPlainText(const QString &text);
    // Puts the keyboard in "Find what", with its text selected.
    void startTyping();
    void showTab(Tab tab);
    Tab tab() const;

    QStringList history() const;
    void setHistory(const QStringList &texts);
    void remember();
    QStringList replacementHistory() const;
    void setReplacementHistory(const QStringList &texts);
    void rememberReplacement();
    // Replace and Replace All are grey for a text that may not be changed.
    void setMayReplace(bool mayReplace);

    QStringList filterHistory() const;
    void setFilterHistory(const QStringList &texts);
    QStringList folderHistory() const;
    void setFolderHistory(const QStringList &texts);
    void rememberFiles();  // the filters and the folder
    void setFolder(const QString &folder);
    // That of the current file, for its button; empty: it has none.
    void setCurrentFolder(const QString &folder);
    // False while one is running.
    void setMayUseFiles(bool mayUse);

    void setMonospaced(bool isMonospaced);
    // Takes over what Settings says: the font, how many texts the lists show, with how many are kept, and whether a regular
    // expression can go back.
    void setSettings(const FindSettings &shown, const FindSettings &kept);

    // "In selection" is grey without a selection.
    void setHasSelection(bool hasSelection);
    // Ticks "In selection" for a large selection; `false` takes back only a tick that was set here.
    void searchInSelection(bool isLarge);

    ResultLine *result() const { return m_result; }

signals:
    void optionsChanged();
    // One of the two fields could not hold all of a text, only its first `kept` characters.
    void textCutOff(int kept);
    void transparencyChanged();
    void findAsked(bool isBackward);
    void countAsked();
    void findAllAsked(bool isInAllDocuments);
    void replaceAsked();
    void replaceAllAsked();
    void replaceInAllAsked();
    void findInFilesAsked();
    void replaceInFilesAsked();
    void markAllAsked();
    void clearMarksAsked();
    void copyMarksAsked();
    // Hidden by Esc, Close or its title bar.
    void closed();

protected:
    void done(int result) override;
    void keyPressEvent(QKeyEvent *event) override;
    void changeEvent(QEvent *event) override;
    bool event(QEvent *event) override;

private:
    void addFields(QGridLayout *grid);
    void addSwapButton(QGridLayout *grid);
    void addFileFields(QGridLayout *grid);
    void addFileButtons(QGridLayout *grid);
    void addMarkButtons(QGridLayout *grid);
    void chooseFolder();
    QList<HistoryField *> fields() const { return {m_text, m_replacement, m_filters, m_folder}; }
    QWidget *optionBoxes();
    QGroupBox *modeBox();
    QGroupBox *transparencyBox();
    void addButtons(QGridLayout *grid);
    void showChosen();
    void showOpacity();
    // What the chosen search mode makes grey.
    void showMode();
    void followScale();
    void takeWidth();

    QTabBar *m_tabs;
    HistoryField *m_text;
    bool m_mayGoBackWithExpression = false;
    QLabel *m_replaceLabel;
    HistoryField *m_replacement;
    QToolButton *m_swap;
    HistoryField *m_filters;
    HistoryField *m_folder;
    QToolButton *m_currentFolder;
    QString m_folderOfFile;
    QGridLayout *m_grid = nullptr;
    QWidget *m_options = nullptr;
    QCheckBox *m_hasBookmarks;
    QCheckBox *m_purges;
    QCheckBox *m_inSelection;
    QCheckBox *m_backward;
    QCheckBox *m_wholeWord;
    QCheckBox *m_matchCase;
    QCheckBox *m_wrap;
    QCheckBox *m_inSubFolders;
    QCheckBox *m_inHiddenFolders;
    QButtonGroup *m_modes;
    QCheckBox *m_dotMatchesNewline;
    QGroupBox *m_transparency;
    QRadioButton *m_onLosingFocus;
    QRadioButton *m_always;
    QSlider *m_opacity;
    QPushButton *m_findNext;
    QPushButton *m_replace;
    QPushButton *m_replaceAll;
    QPushButton *m_findInFiles;
    QPushButton *m_replaceInFiles;
    QPushButton *m_markAll;
    QList<QWidget *> m_ofFind;     // on that tab only
    QList<QWidget *> m_ofReplace;
    QList<QWidget *> m_ofFiles;
    QList<QWidget *> m_ofMark;
    QList<QWidget *> m_ofText;     // of the three tabs that search the open text
    ResultLine *m_result;
    bool m_isTickedHere = false;  // "In selection", by searchInSelection()
    int m_scale;
    int m_wantedWidth = 0;  // after a change of the scaling, until the contents have their new size
};

} // namespace chrono_text
