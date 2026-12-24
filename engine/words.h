/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// Texts and words: the helper for the two languages, matching what is typed, times in plain words. No state, no I/O.

#pragma once

#include <QDateTime>
#include <QString>
#include <QStringList>

namespace Ng
{
bool italian();
/** The interface text, in Italian when the desktop's language is Italian and in English otherwise. */
QString t(const char *en, const char *it);

/** Lower case, without accents, same length as the text: "Perché" -> "perche". */
QString plain(const QString &text);

enum Rank {
    ExactName,
    SameName, // but in the singular or the plural: "stampante", "Stampanti"
    NameStart,
    NameWord,
    NameNear, // a word of it in the singular or the plural
    Subtitle, // a whole word of it
    Keyword,
    SubtitleStart, // the start of a word, or its singular or plural
    KeywordStart,
    NameInside, // in the middle of a word: often by chance ("posta" in "impostazioni")
    NoMatch = 99,
};

/** What is typed, made ready once and compared with everything. */
struct Typed {
    explicit Typed(const QString &text);
    QString whole;
    QStringList words;
};

/** What something can be found by, made ready once: it is compared at every letter. */
struct Findable {
    Findable() = default;
    Findable(const QStringList &names, const QString &subtitle, const QStringList &keywords = {});
    QStringList names;
    QString subtitle;
    QStringList keywords;
};

/** How well what is typed fits: the lower the better. Every word typed must be found somewhere. The names match
 *  anywhere, the rest only at the start of a word and from three letters on. */
int rank(const Typed &typed, const Findable &what);

enum class Kind {
    Program,
    Page, // of the settings
    InformationPage, // of the settings, that can only be read
    Folder,
    File,
    Command, // "Shut down", "Lock"
    Other,
};

/** Which of two things is meant by the same text: the lower. A program by its name, then a command or a page by theirs,
 *  a program by what it is for, a folder or a file called exactly so, and what only fits by a hidden word at the end. */
int score(Kind kind, int rank);
/** Up to here nothing that arrives later can be meant more. */
inline constexpr int SureScore = 32;
/** Up to here it is meant even when something else is already on show: it is called exactly like that. */
inline constexpr int ExactScore = 44;

/** The text escaped for StyledText, with the words found between `open` and `close`. */
QString marked(const QString &text, const QString &typed, const QString &open, const QString &close);

/** "just now", "10 minutes ago", "3 hours ago", "yesterday", "Monday", "12 December", "3 May 2024"; empty when unknown. */
QString ago(const QDateTime &when, const QDateTime &now, bool inItalian = italian());

/** "Good morning", "Good afternoon", "Good evening", by the hour. */
QString greeting(int hour, bool inItalian = italian());

/** "Thursday 24 December", in the language of the texts. */
QString today(const QDate &date, bool inItalian = italian());

/** "247 GB", "9.4 GB", as disks are sold (1 GB = 10^9). */
QString bytes(qint64 size);

/** A sum as one says it, "15% di 240", in the words the calculator knows: "15% * 240". The same text when there is nothing to say again. */
QString sum(const QString &typed);

/** What stays where it is, what is gone, and what is new at the end: nothing moves under the selection. */
QStringList keepOrder(const QStringList &shown, const QStringList &found);
}
