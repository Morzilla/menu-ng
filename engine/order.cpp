/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "order.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace Ng
{
double faded(double score, const QDateTime &last, const QDateTime &now)
{
    const double days = double(last.secsTo(now)) / 86400;
    return score * std::exp(-std::max(0.0, days) / 32);
}

QStringList settle(const QList<Program> &programs, const QStringList &before, const QHash<QString, double> &scores)
{
    constexpr double least = 0.1; // (opened once, ten weeks ago: as good as never)
    // What it takes to go past another one
    const auto clearly = [](double score) {
        return score * 1.2 + 0.5;
    };
    QHash<QString, int> places;
    for (int i = 0; i < before.size(); ++i) {
        places.insert(before.at(i), i);
    }

    QStringList out;
    for (qsizetype from = 0; from < programs.size();) {
        QStringList known;
        QStringList others;
        qsizetype to = from;
        for (; to < programs.size() && programs.at(to).group == programs.at(from).group; ++to) {
            const Program &p = programs.at(to);
            if (p.parent.isEmpty() && scores.value(p.id) >= least) {
                (places.contains(p.id) ? known : others).append(p.id);
            }
        }
        from = to;
        std::ranges::sort(known, {}, [&places](const QString &id) {
            return places.value(id);
        });
        std::ranges::stable_sort(others, std::greater(), [&scores](const QString &id) {
            return scores.value(id);
        });
        QStringList own;
        for (const QString &id : std::as_const(known) + others) {
            const double score = scores.value(id);
            const auto place = std::ranges::find_if(own, [&](const QString &other) {
                return clearly(scores.value(other)) < score;
            });
            own.insert(place, id);
        }
        out += own;
    }
    return out;
}

QList<Program> arrangedBy(const QStringList &order, const QList<Program> &programs)
{
    if (order.isEmpty()) {
        return programs;
    }
    QHash<QString, int> places;
    for (int i = 0; i < order.size(); ++i) {
        places.insert(order.at(i), i);
    }
    // A program and the ones folded under it move together
    struct Family {
        qsizetype first;
        qsizetype size;
        int place;
    };
    QList<Program> out;
    out.reserve(programs.size());
    for (qsizetype from = 0; from < programs.size();) {
        QList<Family> own;
        qsizetype to = from;
        for (; to < programs.size() && programs.at(to).group == programs.at(from).group; ++to) {
            if (programs.at(to).parent.isEmpty() || own.isEmpty()) {
                own.append({to, 1, places.value(programs.at(to).id, std::numeric_limits<int>::max())});
            } else {
                ++own.last().size;
            }
        }
        from = to;
        std::ranges::stable_sort(own, {}, &Family::place);
        for (const Family &family : std::as_const(own)) {
            out += programs.mid(family.first, family.size);
        }
    }
    return out;
}
}
