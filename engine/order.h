/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// Which programs come first in their group: the ones used most in these days. Pure, as the table is.

#pragma once

#include <QDateTime>
#include <QHash>
#include <QStringList>

#include "programtable.h"

namespace Ng
{
/** What a score of the past is worth now: a third after a month, nothing after a season. The activity manager lets the
 *  scores fade at the same pace, but only when the program is used again. */
double faded(double score, const QDateTime &last, const QDateTime &now);

/** The programs used, by group and the most used first. `before` is the order until now: two that are nearly as much used
 *  stay as they were, so that the list does not change at every opening. */
QStringList settle(const QList<Program> &programs, const QStringList &before, const QHash<QString, double> &scores);

/** The programs of each group with those of `order` first. The others stay by name; the folded ones stay under theirs. */
QList<Program> arrangedBy(const QStringList &order, const QList<Program> &programs);
}
