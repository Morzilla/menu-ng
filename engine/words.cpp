/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "words.h"

#include <QLocale>
#include <QRegularExpression>
#include <QSet>

#include <algorithm>
#include <cmath>

namespace Ng
{
bool italian()
{
    static const bool is = QLocale().language() == QLocale::Italian;
    return is;
}

QString t(const char *en, const char *it)
{
    return QString::fromUtf8(italian() ? it : en);
}

QString plain(const QString &text)
{
    QString out;
    out.reserve(text.size());
    for (const QChar c : text) {
        // (one character for one, or the marks would land on the wrong letters)
        const QString parts = c.decomposition();
        const QChar base = !parts.isEmpty() && parts.at(0).isLetter() && c.decompositionTag() == QChar::Canonical ? parts.at(0) : c;
        out.append(base.toLower());
    }
    return out;
}

static bool startsWord(const QString &text, qsizetype at)
{
    return at == 0 || !text.at(at - 1).isLetterOrNumber();
}

static qsizetype wordStart(const QString &text, const QString &word)
{
    for (qsizetype at = text.indexOf(word); at >= 0; at = text.indexOf(word, at + 1)) {
        if (startsWord(text, at)) {
            return at;
        }
    }
    return -1;
}

static QStringList split(const QString &typed)
{
    return plain(typed).split(QLatin1Char(' '), Qt::SkipEmptyParts);
}

// Singular and plural are the same word for who searches: "stampante" and "stampanti", "screens" and "screen"
static QString stemOf(const QString &word)
{
    static const QString endings = QStringLiteral("aeious");
    return word.size() >= 5 && endings.contains(word.back()) ? word.chopped(1) : word;
}

enum Fit { No, Near, Start, Whole };

static Fit fitOf(const QString &text, const QString &word, qsizetype *where = nullptr)
{
    const QString stem = stemOf(word);
    Fit best = No;
    for (qsizetype at = text.indexOf(stem); at >= 0; at = text.indexOf(stem, at + 1)) {
        if (!startsWord(text, at)) {
            continue;
        }
        Fit fit = No;
        if (QStringView(text).mid(at).startsWith(word)) {
            const qsizetype end = at + word.size();
            fit = end == text.size() || !text.at(end).isLetterOrNumber() ? Whole : Start;
        } else if (word.size() >= 5) {
            qsizetype end = at + stem.size();
            while (end < text.size() && end <= at + stem.size() + 1 && text.at(end).isLetterOrNumber()) {
                ++end;
            }
            fit = end - at <= stem.size() + 1 ? Near : No;
        }
        if (fit > best) {
            best = fit;
            if (where) {
                *where = at;
            }
            if (best == Whole) {
                break;
            }
        }
    }
    return best;
}

Typed::Typed(const QString &text)
    : words(split(text))
{
    whole = words.join(QLatin1Char(' '));
}

Findable::Findable(const QStringList &n, const QString &s, const QStringList &k)
    : subtitle(plain(s))
{
    for (const QString &name : n) {
        if (!name.isEmpty()) {
            names.append(plain(name));
        }
    }
    for (const QString &word : k) {
        if (!word.isEmpty()) {
            keywords.append(plain(word));
        }
    }
    keywords.removeDuplicates();
}

static int rankOfWord(const QString &word, const Findable &what)
{
    int own = NoMatch;
    for (const QString &name : what.names) {
        const Fit fit = fitOf(name, word);
        own = std::min<int>(own, fit >= Start ? NameWord : fit == Near ? NameNear : name.contains(word) ? NameInside : NoMatch);
    }
    if (own <= NameNear || word.size() < 3) {
        return own;
    }
    const Fit sub = fitOf(what.subtitle, word);
    if (sub == Whole) {
        return Subtitle;
    }
    if (sub != No) {
        own = std::min<int>(own, SubtitleStart);
    }
    for (const QString &keyword : what.keywords) {
        const Fit fit = fitOf(keyword, word);
        if (fit == Whole) {
            return Keyword;
        }
        if (fit != No) {
            own = std::min<int>(own, KeywordStart);
        }
    }
    return own;
}

int rank(const Typed &typed, const Findable &what)
{
    if (typed.words.isEmpty()) {
        return NoMatch;
    }
    int best = NoMatch;
    for (const QString &name : what.names) {
        const qsizetype at = name.indexOf(typed.whole);
        if (typed.words.size() == 1 && name != typed.whole && typed.whole.size() >= 5) {
            const QString stem = stemOf(typed.whole);
            best = std::min<int>(best, name.startsWith(stem) && name.size() <= stem.size() + 1 ? SameName : NoMatch);
        }
        best = std::min<int>(best, name == typed.whole ? ExactName : at == 0 ? NameStart : at > 0 && wordStart(name, typed.whole) > 0 ? NameWord : at > 0 ? NameInside : NoMatch);
    }
    if (best <= NameWord) {
        return best;
    }
    int worst = ExactName;
    for (const QString &word : typed.words) {
        worst = std::max(worst, rankOfWord(word, what));
        if (worst == NoMatch) {
            break; // (a long text pasted by mistake costs one word, not all of them)
        }
    }
    return std::min(best, worst);
}

int score(Kind kind, int rank)
{
    //                                Exact Same Start Word Near Subtitle Keyword Sub.. Key.. Inside
    static constexpr int program[] = {0, 2, 10, 20, 30, 40, 60, 64, 72, 90};
    static constexpr int page[] = {5, 7, 15, 45, 47, 62, 70, 74, 76, 92};
    static constexpr int folder[] = {42, 65, 66, 68, 69, 95, 95, 95, 95, 93};
    static constexpr int file[] = {43, 67, 67, 69, 70, 96, 96, 96, 96, 94};
    static constexpr int command[] = {32, 71, 71, 73, 73, 80, 80, 81, 81, 95};
    static constexpr int other[] = {61, 80, 80, 82, 82, 97, 97, 97, 97, 97};
    if (rank < ExactName || rank > NameInside) {
        return 98;
    }
    switch (kind) {
    case Kind::Program:
        return program[rank];
    case Kind::Page:
        return page[rank];
    case Kind::InformationPage:
        return page[rank] + 25;
    case Kind::Folder:
        return folder[rank];
    case Kind::File:
        return file[rank];
    case Kind::Command:
        return command[rank];
    case Kind::Other:
        break;
    }
    return other[rank];
}

QString marked(const QString &text, const QString &typed, const QString &open, const QString &close)
{
    const QString p = plain(text);
    QList<bool> hit(text.size(), false);
    QStringList words = split(typed);
    const QString whole = words.join(QLatin1Char(' '));
    if (words.size() > 1 && p.contains(whole)) {
        words = {whole};
    }
    for (const QString &word : std::as_const(words)) {
        qsizetype at = wordStart(p, word);
        qsizetype length = word.size();
        if (at < 0 && fitOf(p, word, &at) == Near) {
            length = stemOf(word).size();
        }
        if (at < 0) {
            at = p.indexOf(word);
        }
        for (qsizetype i = at; at >= 0 && i < at + length; ++i) {
            hit[i] = true;
        }
    }
    QString out;
    qsizetype from = 0;
    while (from < text.size()) {
        qsizetype to = from;
        while (to < text.size() && hit.at(to) == hit.at(from)) {
            ++to;
        }
        const QString piece = text.mid(from, to - from).toHtmlEscaped();
        out += hit.at(from) ? open + piece + close : piece;
        from = to;
    }
    return out;
}

QString ago(const QDateTime &when, const QDateTime &now, bool it)
{
    if (!when.isValid()) {
        return {};
    }
    const auto say = [it](const char *en, const char *italianText) {
        return QString::fromUtf8(it ? italianText : en);
    };
    const QLocale locale = it ? QLocale(QLocale::Italian) : QLocale().language() == QLocale::English ? QLocale() : QLocale(QLocale::English);
    const qint64 minutes = when.secsTo(now) / 60;
    const qint64 days = when.date().daysTo(now.date());
    // (a clock put back, a file from another computer: a date is true whatever the clock says)
    if (minutes < -1 || days > 6) {
        return locale.toString(when.date(), when.date().year() == now.date().year() ? QStringLiteral("d MMMM") : QStringLiteral("d MMMM yyyy"));
    }
    if (minutes < 1) {
        return say("just now", "adesso");
    }
    if (minutes < 60) {
        return minutes == 1 ? say("a minute ago", "un minuto fa") : say("%1 minutes ago", "%1 minuti fa").arg(minutes);
    }
    if (days == 0 || minutes < 180) {
        const qint64 hours = minutes / 60;
        return hours == 1 ? say("an hour ago", "un'ora fa") : say("%1 hours ago", "%1 ore fa").arg(hours);
    }
    return days == 1 ? say("yesterday", "ieri") : locale.dayName(when.date().dayOfWeek());
}

QString greeting(int hour, bool inItalian)
{
    // (at one o'clock an Italian still says good morning, an Englishman does not)
    if (hour >= 5 && hour < (inItalian ? 13 : 12)) {
        return inItalian ? QStringLiteral("Buongiorno") : QStringLiteral("Good morning");
    }
    if (hour >= 12 && hour < 18) {
        return inItalian ? QStringLiteral("Buon pomeriggio") : QStringLiteral("Good afternoon");
    }
    return inItalian ? QStringLiteral("Buonasera") : QStringLiteral("Good evening");
}

QString today(const QDate &date, bool inItalian)
{
    return QLocale(inItalian ? QLocale::Italian : QLocale::English).toString(date, QStringLiteral("dddd d MMMM"));
}

QString bytes(qint64 size)
{
    static const char *const units[] = {"B", "kB", "MB", "GB", "TB", "PB"};
    double value = double(std::max<qint64>(size, 0));
    int unit = 0;
    while (value >= 999.5 && unit < 5) {
        value /= 1000;
        ++unit;
    }
    // (rounded down: never more room than there is)
    const bool tenths = unit > 0 && value < 10;
    value = tenths ? std::floor(value * 10) / 10 : std::floor(value);
    return QLocale().toString(value, 'f', tenths && value != std::floor(value) ? 1 : 0) + QLatin1Char(' ') + QLatin1String(units[unit]);
}

QString sum(const QString &typed)
{
    static const QRegularExpression share(QStringLiteral("^\\s*([\\d.,]+)\\s*%\\s*(?:di|del|su|of)\\s+([\\d.,]+)\\s*$"), QRegularExpression::CaseInsensitiveOption);
    const auto match = share.match(typed);
    return match.hasMatch() ? match.captured(1) + QLatin1String("% * ") + match.captured(2) : typed;
}

QStringList keepOrder(const QStringList &shown, const QStringList &found)
{
    const QSet<QString> now(found.cbegin(), found.cend());
    QSet<QString> placed;
    QStringList out;
    for (const QStringList *list : {&shown, &found}) {
        for (const QString &key : *list) {
            if (now.contains(key) && !placed.contains(key)) {
                placed.insert(key);
                out.append(key);
            }
        }
    }
    return out;
}
}
