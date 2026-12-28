/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "letters.h"

#include <QCollator>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Ng
{
static char32_t firstOf(const QString &text)
{
    // (what is not seen does not count: a mark for the direction of the text, a space)
    const QList<uint> points = text.toUcs4();
    for (const char32_t c : points) {
        if (!QChar::isSpace(c) && QChar::category(c) != QChar::Other_Format) {
            return c;
        }
    }
    return 0;
}

// Letters with a stroke or a tail, and two in one: Unicode does not take these apart
static char32_t plainLetter(char32_t c)
{
    static const QHash<char32_t, char32_t> known{
        {U'Ø', U'O'}, {U'Ł', U'L'}, {U'Đ', U'D'}, {U'Ð', U'D'}, {U'Ħ', U'H'}, {U'Ŧ', U'T'}, {U'Æ', U'A'}, {U'Œ', U'O'}, {U'ß', U'S'}, {U'ẞ', U'S'}, {U'Ё', U'Е'},
    };
    return known.value(c, c);
}

QString letterOf(const QString &name)
{
    char32_t c = firstOf(name.normalized(QString::NormalizationForm_C));
    if (!QChar::isLetter(c)) {
        return u"#"_s;
    }
    // In Cyrillic, Й is a letter and not an И with a mark; elsewhere the marks go
    if (QChar::script(c) != QChar::Script_Cyrillic) {
        const char32_t bare = firstOf(QString::fromUcs4(&c, 1).normalized(QString::NormalizationForm_KD));
        c = QChar::isLetter(bare) ? bare : c;
    }
    // (not toUpper: Georgian has capitals that no font shows, and does not use them here)
    c = plainLetter(QChar::toTitleCase(plainLetter(c)));
    return QString::fromUcs4(&c, 1);
}

ByName byName(const QList<Program> &programs, const QLocale &locale)
{
    QCollator collator(locale);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    collator.setNumericMode(true);
    const auto before = [&collator](const QString &a, const QString &b) {
        const int c = collator.compare(a, b);
        return c != 0 ? c < 0 : a < b;
    };

    QHash<QString, QList<const Program *>> under;
    QHash<QString, const Program *> byId;
    for (const Program &p : programs) {
        byId.insert(p.id, &p);
        if (p.parent.isEmpty()) {
            under[letterOf(p.name)].append(&p);
        }
    }
    QStringList titles;
    for (char16_t c = u'A'; c <= u'Z'; ++c) {
        titles.append(QChar(c));
    }
    for (auto it = under.cbegin(); it != under.cend(); ++it) {
        if (it.key() != "#"_L1 && !titles.contains(it.key())) {
            titles.append(it.key());
        }
    }
    std::ranges::sort(titles, before);
    titles.prepend(u"#"_s);

    ByName all;
    all.programs.reserve(programs.size());
    for (const QString &title : std::as_const(titles)) {
        QList<const Program *> own = under.value(title);
        std::ranges::sort(own, [&collator](const Program *a, const Program *b) {
            const int c = collator.compare(a->name, b->name);
            return c != 0 ? c < 0 : a->id < b->id;
        });
        const QString group = u"az:"_s + title;
        all.letters.append({group, title, int(own.size())});
        const auto put = [&all, &group](const Program *p) {
            all.programs.append(*p);
            all.programs.last().group = group;
        };
        for (const Program *p : std::as_const(own)) {
            put(p);
            for (const QString &id : p->children) {
                if (const Program *child = byId.value(id)) {
                    put(child);
                }
            }
        }
    }
    return all;
}

QList<Line> letterLines(const ByName &all, int columns, const QStringList &open)
{
    QList<Group> groups;
    for (const Letter &letter : all.letters) {
        groups.append({letter.group, letter.title, {}, {}});
    }
    return programLines(all.programs, groups, columns, open, true);
}

QVariantList toList(const QList<Letter> &letters)
{
    QVariantList list;
    for (const Letter &letter : letters) {
        list.append(QVariantMap{{u"group"_s, letter.group}, {u"title"_s, letter.title}, {u"total"_s, letter.count}});
    }
    return list;
}
}
