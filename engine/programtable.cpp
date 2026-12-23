/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "programtable.h"
#include "words.h"

#include <QCollator>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Ng
{
const ProgramTable &ProgramTable::self()
{
    static const ProgramTable table = [] {
        ProgramTable read;
        QFile file(u":/ngmenu/programs.json"_s);
        if (!file.open(QIODevice::ReadOnly) || !read.load(file.readAll(), italian())) {
            qWarning("Menu NG: the table of the programs cannot be read");
        }
        return read;
    }();
    return table;
}

QString ProgramTable::key(const QString &id)
{
    QString k = id.toLower();
    if (k.endsWith(".desktop"_L1)) {
        k.chop(8);
    }
    return k;
}

bool ProgramTable::load(const QByteArray &json, bool inItalian)
{
    const QJsonObject root = QJsonDocument::fromJson(json).object();
    if (root.isEmpty()) {
        return false;
    }
    m_italian = inItalian;
    const auto say = [inItalian](const QJsonObject &o, const char *it, const char *en) {
        return o.value(QLatin1String(inItalian ? it : en)).toString();
    };
    const QJsonObject tints = root.value("tints"_L1).toObject();
    for (auto it = tints.begin(); it != tints.end(); ++it) {
        m_tints.insert(it.key(), QColor(it.value().toString()));
    }
    const QJsonArray groups = root.value("groups"_L1).toArray();
    for (const QJsonValue &value : groups) {
        const QJsonObject o = value.toObject();
        m_groups.append({o.value("id"_L1).toString(), say(o, "it", "en"), o.value("icon"_L1).toString(), m_tints.value(o.value("tint"_L1).toString())});
    }
    const QJsonObject folds = root.value("folds"_L1).toObject();
    for (auto it = folds.begin(); it != folds.end(); ++it) {
        m_folds.insert(it.key(), it.value().toString());
    }
    const QJsonArray programs = root.value("programs"_L1).toArray();
    for (const QJsonValue &value : programs) {
        const QJsonObject o = value.toObject();
        QStringList words{say(o, "en", "it")};
        const QJsonArray more = o.value("words"_L1).toArray();
        for (const QJsonValue &word : more) {
            words.append(word.toString());
        }
        const Entry entry{o.value("group"_L1).toString(),
                          say(o, "it", "en"),
                          say(o, "name_it", "name_en"),
                          words,
                          m_tints.value(o.value("tint"_L1).toString()),
                          o.value("group"_L1).toString() == QLatin1String(TechnicalGroup)};
        const QJsonArray ids = o.value("ids"_L1).toArray();
        for (const QJsonValue &id : ids) {
            m_entries.insert(id.toString(), entry);
        }
    }
    return !m_groups.isEmpty();
}

QList<Group> ProgramTable::groups() const
{
    return m_groups;
}

Group ProgramTable::group(const QString &id) const
{
    const auto found = std::ranges::find(m_groups, id, &Group::id);
    return found == m_groups.cend() ? Group{} : *found;
}

int ProgramTable::size() const
{
    return m_entries.size();
}

QString ProgramTable::groupFor(const Facts &facts)
{
    // The first that fits wins: the narrow categories before the broad ones, since many programs carry several (an
    // image viewer says Office too, a mail program Office and Network)
    static const QList<std::pair<QString, QStringList>> rules{
        {u"giochi"_s, {u"Game"_s}},
        {u"internet"_s, {u"WebBrowser"_s}},
        {u"telefono"_s, {u"RemoteAccess"_s, u"TelephonyTools"_s}},
        {u"posta"_s, {u"Email"_s, u"InstantMessaging"_s, u"Chat"_s, u"IRCClient"_s, u"VideoConference"_s, u"Telephony"_s, u"ContactManagement"_s}},
        {u"internet"_s, {u"Feed"_s, u"News"_s, u"P2P"_s, u"FileTransfer"_s, u"Maps"_s}},
        {u"sviluppo"_s, {u"IDE"_s, u"Debugger"_s, u"Profiling"_s, u"RevisionControl"_s, u"GUIDesigner"_s, u"WebDevelopment"_s, u"Building"_s, u"Translation"_s}},
        {u"documenti"_s,
         {u"Scanning"_s, u"OCR"_s, u"WordProcessor"_s, u"Spreadsheet"_s, u"Presentation"_s, u"Calendar"_s, u"ProjectManagement"_s, u"Dictionary"_s, u"Finance"_s}},
        {u"foto"_s, {u"Photography"_s, u"RasterGraphics"_s, u"VectorGraphics"_s, u"2DGraphics"_s, u"3DGraphics"_s}},
        {u"file"_s, {u"FileManager"_s, u"FileTools"_s, u"Filesystem"_s, u"Archiving"_s, u"Compression"_s, u"DiscBurning"_s}},
        {u"accessori"_s, {u"Calculator"_s, u"Clock"_s, u"Accessibility"_s, u"TextTools"_s}},
        {u"sistema"_s, {u"TerminalEmulator"_s, u"Settings"_s, u"PackageManager"_s, u"HardwareSettings"_s, u"Monitor"_s}},
        {u"video"_s, {u"AudioVideo"_s, u"Audio"_s, u"Video"_s, u"Player"_s, u"Music"_s}},
        {u"sviluppo"_s, {u"Development"_s}},
        {u"foto"_s, {u"Graphics"_s}},
        {u"documenti"_s, {u"Office"_s, u"TextEditor"_s}},
        {u"accessori"_s, {u"Education"_s, u"Science"_s}},
        {u"internet"_s, {u"Network"_s}},
        // (what looks after the system often says Utility too)
        {u"sistema"_s, {u"System"_s}},
        {u"accessori"_s, {u"Utility"_s}},
        {u"sistema"_s, {u"Documentation"_s}},
    };
    const auto says = [&facts](QLatin1String name) {
        return facts.categories.contains(name, Qt::CaseInsensitive);
    };
    // (PDFs and scans are pictures to their makers; a drawing program has no Viewer)
    const bool papers = says("Office"_L1) && !says("Photography"_L1) && !says("RasterGraphics"_L1) && (says("Viewer"_L1) || !says("VectorGraphics"_L1));
    for (const auto &[group, names] : rules) {
        if (papers && group == "foto"_L1) {
            continue;
        }
        for (const QString &name : names) {
            if (facts.categories.contains(name, Qt::CaseInsensitive)) {
                return group;
            }
        }
    }
    return u"accessori"_s;
}

QString ProgramTable::subtitleFor(const Facts &facts)
{
    const auto fits = [&facts](QString text, int most) {
        text = text.simplified();
        while (text.endsWith(u'.')) {
            text.chop(1);
        }
        const bool says = !text.isEmpty() && text.compare(facts.name, Qt::CaseInsensitive) != 0;
        return says && text.size() <= most ? text : QString();
    };
    if (const QString generic = fits(facts.genericName, 48); !generic.isEmpty()) {
        return generic;
    }
    return fits(facts.comment, 64);
}

bool ProgramTable::looksTechnical(const Facts &facts)
{
    const auto says = [&facts](QLatin1String name) {
        return facts.categories.contains(name, Qt::CaseInsensitive);
    };
    if (says("Game"_L1)) {
        return false;
    }
    // (a terminal program that nobody has described says nothing to who does not know it already; an editor for
    // programmers that can debug too is still an editor)
    return facts.terminal || (!says("IDE"_L1) && (says("Debugger"_L1) || says("Profiling"_L1)));
}

Program ProgramTable::describe(const Facts &facts) const
{
    Program p;
    p.id = facts.id;
    p.fullName = facts.name;
    p.icon = facts.icon;
    p.path = facts.path;
    p.keywords = facts.keywords;
    const QString k = key(facts.id);
    if (const auto known = m_entries.constFind(k); known != m_entries.cend()) {
        p.name = known->name.isEmpty() ? facts.name : known->name;
        p.subtitle = known->subtitle;
        p.group = known->group;
        p.technical = known->technical;
        p.tint = known->tint;
        p.keywords << known->otherWords;
    } else {
        p.name = facts.name;
        p.subtitle = subtitleFor(facts);
        p.group = groupFor(facts);
        p.technical = looksTechnical(facts);
        // (of our own making: qHash changes at every start, and so would the colour)
        static const QStringList wheel{u"blue"_s, u"indigo"_s, u"violet"_s, u"teal"_s, u"green"_s, u"orange"_s, u"pink"_s, u"red"_s, u"ochre"_s};
        quint32 hash = 2166136261u;
        for (const QChar c : k) {
            hash = (hash ^ c.unicode()) * 16777619u;
        }
        p.tint = m_tints.value(wheel.at(hash % wheel.size()));
    }
    if (p.name.isEmpty()) {
        p.name = k;
    }
    if (p.technical) {
        p.group = QLatin1String(TechnicalGroup);
    }
    p.usual = p.group;
    for (const QString &more : {facts.genericName, facts.comment}) {
        if (!more.isEmpty()) {
            p.keywords << more;
        }
    }
    return p;
}

QList<Program> ProgramTable::arrange(const QList<Facts> &facts, const QHash<QString, QString> &moved) const
{
    QHash<QString, Program> all; // by key: the same program in two menus is one
    for (const Facts &f : facts) {
        const QString k = key(f.id);
        if (!k.isEmpty() && !all.contains(k)) {
            Program p = describe(f);
            if (const QString chosen = moved.value(k); !chosen.isEmpty() && !group(chosen).id.isEmpty()) {
                p.group = chosen;
                p.technical = chosen == QLatin1String(TechnicalGroup);
            }
            all.insert(k, p);
        }
    }
    for (auto it = m_folds.cbegin(); it != m_folds.cend(); ++it) {
        const auto original = all.find(it.key());
        const auto ours = all.find(it.value());
        if (original == all.end() || ours == all.end()) {
            continue;
        }
        original->parent = ours->id;
        original->group = ours->group;
        original->technical = ours->technical;
        original->keywords << original->subtitle;
        original->subtitle = m_italian ? u"Originale di KDE"_s : u"KDE's original"_s;
        ours->children.append(original->id);
    }

    QCollator collator;
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    collator.setNumericMode(true);
    const auto byName = [&collator](const Program &a, const Program &b) {
        const int c = collator.compare(a.name, b.name);
        return c != 0 ? c < 0 : a.id < b.id;
    };
    QList<Program> out;
    out.reserve(all.size());
    for (const Group &group : m_groups) {
        QList<Program> own;
        for (const Program &p : std::as_const(all)) {
            if (p.group == group.id && p.parent.isEmpty()) {
                own.append(p);
            }
        }
        std::ranges::sort(own, byName);
        for (Program &p : own) {
            p.children.sort();
            out.append(p);
            for (const QString &child : std::as_const(p.children)) {
                out.append(all.value(key(child)));
            }
        }
    }
    return out;
}

bool NewPrograms::update(const QStringList &ids, const QDate &today)
{
    QStringList unseen;
    for (const QString &id : ids) {
        if (!m_entries.contains(id)) {
            unseen.append(id);
        }
    }
    if (unseen.isEmpty()) {
        return false;
    }
    // The first time, or when most of the list is unknown (a new version of the system, folders that were missing at
    // login): that is not news
    const bool known = !m_entries.isEmpty() && unseen.size() * 2 < ids.size();
    for (const QString &id : std::as_const(unseen)) {
        m_entries.insert(id, {known ? today : QDate(), false});
    }
    return true;
}

bool NewPrograms::setOpened(const QString &id)
{
    const auto it = m_entries.find(id);
    if (it == m_entries.end() || it->opened) {
        return false;
    }
    it->opened = true;
    return it->since.isValid(); // (for the others it changes nothing)
}

bool NewPrograms::isNew(const QString &id, const QDate &today) const
{
    const auto it = m_entries.constFind(id);
    if (it == m_entries.cend() || it->opened || !it->since.isValid()) {
        return false;
    }
    const qint64 days = it->since.daysTo(today);
    return days >= 0 && days < Days;
}

QDate NewPrograms::since(const QString &id) const
{
    return m_entries.value(id).since;
}

QStringList NewPrograms::save() const
{
    QStringList lines;
    for (auto it = m_entries.cbegin(); it != m_entries.cend(); ++it) {
        lines.append(it.key() + u'|' + it->since.toString(Qt::ISODate) + (it->opened ? "|1"_L1 : "|0"_L1));
    }
    lines.sort();
    return lines;
}

void NewPrograms::load(const QStringList &lines)
{
    m_entries.clear();
    for (const QString &line : lines) {
        const QStringList parts = line.split(u'|');
        if (parts.size() == 3 && !parts.at(0).isEmpty()) {
            m_entries.insert(parts.at(0), {QDate::fromString(parts.at(1), Qt::ISODate), parts.at(2) == "1"_L1});
        }
    }
}
}
