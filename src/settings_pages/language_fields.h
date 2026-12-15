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

#include "documents/own_words.h"

#include <QWidget>

class QComboBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;

// --- Version ------------------------------------------------------------
// language_fields.h 0.1.63

// --- Version history ----------------------------------------------------
// v0.1.63: Initial release

namespace chrono_text {

// The fields of one language: its extensions and keywords, which can only be read, and those the user adds. A language without lists of
// words has no fields for them.
class LanguageFields : public QWidget
{
    Q_OBJECT

public:
    explicit LanguageFields(QWidget *parent = nullptr);

    // Shows another language, by its key.
    void showLanguage(const QString &language);
    void use(const own_words::Extensions &extensions, const own_words::Keywords &keywords);
    const own_words::Extensions &extensions() const { return m_extensions; }
    const own_words::Keywords &keywords() const { return m_keywords; }
    // The names of all fields, for the search: also those that this language doesn't have.
    QStringList names() const;

    QLineEdit *extensionsField() const { return m_itsExtensions; }
    QLineEdit *ownExtensionsField() const { return m_ownExtensions; }
    // Says which other language has the same own extension, and for which one it counts; hidden else.
    QLabel *sameExtensionNote() const { return m_sameNote; }
    QComboBox *kindList() const { return m_kind; }
    QPlainTextEdit *keywordsField() const { return m_itsKeywords; }
    QPlainTextEdit *ownKeywordsField() const { return m_ownKeywords; }

signals:
    // The user typed something.
    void changed();

protected:
    void changeEvent(QEvent *event) override;

private:
    void showTexts();
    void showExtensions();
    void showSameExtensions();
    void showKinds();
    void showKeywords();
    void takeExtensions();
    void takeKeywords();

    QString m_language;
    own_words::Extensions m_extensions;
    own_words::Keywords m_keywords;
    QLabel *m_itsExtensionsLabel;
    QLineEdit *m_itsExtensions;
    QLabel *m_ownExtensionsLabel;
    QLineEdit *m_ownExtensions;
    QLabel *m_sameNote;
    QWidget *m_words;  // holds what a language without lists doesn't have
    QLabel *m_kindLabel;
    QComboBox *m_kind;
    QLabel *m_itsKeywordsLabel;
    QPlainTextEdit *m_itsKeywords;
    QLabel *m_ownKeywordsLabel;
    QPlainTextEdit *m_ownKeywords;
};

} // namespace chrono_text
