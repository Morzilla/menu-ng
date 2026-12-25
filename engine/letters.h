/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// The programs by name, under the letter they begin with. A letter is a group like the others: the lines, the arrows and
// the jumps are those of the groups. Pure, as the table is.

#pragma once

#include <QList>
#include <QLocale>
#include <QStringList>

#include "lines.h"
#include "programtable.h"

namespace Ng
{
/** The heading a name stands under: "É" is under "E", "Ø" under "O", digits and signs under "#", the other scripts under a
 *  letter of their own. */
QString letterOf(const QString &name);

struct Letter {
    QString group; // "az:E", never the id of a group of the table
    QString title;
    int count = 0; // the folded programs are not counted

    bool operator==(const Letter &) const = default;
};

struct ByName {
    /** "#", A to Z and the others that are needed, in the order of the language; also those without programs. */
    QList<Letter> letters;
    /** By letter and by name, each with its letter as its group. The folded ones follow their NG version. */
    QList<Program> programs;
};
ByName byName(const QList<Program> &programs, const QLocale &locale = QLocale().collation());

QList<Line> letterLines(const ByName &all, int columns, const QStringList &open);

/** For QML: maps with "group", "title" and "total". */
QVariantList toList(const QList<Letter> &letters);
}
