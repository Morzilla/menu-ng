/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "programs.h"
#include "letters.h"
#include "open.h"
#include "order.h"

#include <KConfigGroup>
#include <KServiceGroup>
#include <KSycoca>

#include <QFile>
#include <QStandardPaths>

using namespace Qt::StringLiterals;

namespace
{
QSet<QString> hiddenInOtherMenus(const KSharedConfig::Ptr &panels)
{
    // What was hidden with "Hide Application" in KDE's own menus is hidden here too: it is in the settings of their
    // widgets. (The panel's own copy, already read: it is only looked at.)
    QSet<QString> hidden;
    const auto config = panels ? panels : KSharedConfig::openConfig(u"plasma-org.kde.plasma.desktop-appletsrc"_s);
    const KConfigGroup containments = config->group(u"Containments"_s);
    const QStringList all = containments.groupList();
    for (const QString &panel : all) {
        const KConfigGroup applets = containments.group(panel).group(u"Applets"_s);
        const QStringList ids = applets.groupList();
        for (const QString &id : ids) {
            const KConfigGroup applet = applets.group(id);
            const QString plugin = applet.readEntry("plugin");
            if (plugin == "org.kde.plasma.kickoff"_L1 || plugin == "org.kde.plasma.kicker"_L1 || plugin == "org.kde.plasma.kickerdash"_L1) {
                const QStringList names = applet.group(u"Configuration"_s).group(u"General"_s).readEntry("hiddenApplications", QStringList());
                hidden.unite(QSet<QString>(names.cbegin(), names.cend()));
            }
        }
    }
    return hidden;
}

Ng::Facts factsOf(const KService::Ptr &service)
{
    return {service->storageId(),
            service->name(),
            service->genericName(),
            service->comment(),
            service->icon(),
            service->entryPath(),
            service->categories(),
            service->keywords() + QStringList{service->untranslatedName(), service->untranslatedGenericName()},
            service->terminal()};
}

// The menu as KDE's other launchers walk it: it knows NoDisplay, OnlyShowIn, and what the menu editor took away
void walk(const KServiceGroup::Ptr &group, const QSet<QString> &hidden, QSet<QString> &seen, QList<Ng::Facts> &out, int depth = 0)
{
    if (!group || !group->isValid() || depth > 12) {
        return;
    }
    const KServiceGroup::List entries = group->entries(false, true);
    for (const KServiceGroup::SPtr &entry : entries) {
        if (entry->isType(KST_KService)) {
            const KService::Ptr service(static_cast<KService *>(entry.data()));
            const QString id = service->storageId();
            if (!service->noDisplay() && service->isApplication() && !service->exec().isEmpty() && !hidden.contains(service->menuId()) && !seen.contains(id)) {
                seen.insert(id);
                out.append(factsOf(service));
            }
        } else if (entry->isType(KST_KServiceGroup)) {
            const KServiceGroup::Ptr sub(static_cast<KServiceGroup *>(entry.data()));
            if (!sub->noDisplay()) {
                walk(sub, hidden, seen, out, depth + 1);
            }
        }
    }
}
}

std::shared_ptr<ProgramStore> ProgramStore::self()
{
    static std::weak_ptr<ProgramStore> shared;
    std::shared_ptr<ProgramStore> store = shared.lock();
    if (!store) {
        store.reset(new ProgramStore);
        shared = store;
    }
    return store;
}

ProgramStore::ProgramStore()
{
    m_again.setSingleShot(true);
    m_again.setInterval(300);
    connect(&m_again, &QTimer::timeout, this, &ProgramStore::load);
    connect(KSycoca::self(), &KSycoca::databaseChanged, this, [this] {
        if (m_loaded) {
            m_again.start();
        }
    });
    m_save.setSingleShot(true);
    m_save.setInterval(1000);
    connect(&m_save, &QTimer::timeout, this, [this] {
        KConfigGroup group = KSharedConfig::openStateConfig(u"ngmenustaterc"_s)->group(u"Programs"_s);
        group.writeEntry("Seen", m_new.save());
        if (m_order.isEmpty()) {
            group.deleteEntry("Order"); // (nothing of a history that is not kept any more)
        } else {
            group.writeEntry("Order", m_order);
        }
        group.syncLater();
    });
}

ProgramStore::~ProgramStore() = default;

bool ProgramStore::isLoaded() const
{
    return m_loaded;
}

void ProgramStore::load()
{
    QList<Ng::Facts> facts;
    QSet<QString> seen;
    m_hidden = hiddenInOtherMenus(m_panels);
    walk(KServiceGroup::root(), m_hidden, seen, facts);

    if (!m_loaded) {
        const KConfigGroup state = KSharedConfig::openStateConfig(u"ngmenustaterc"_s)->group(u"Programs"_s);
        m_new.load(state.readEntry("Seen", QStringList()));
        m_order = state.readEntry("Order", QStringList());
        const QStringList moved = state.readEntry("Moved", QStringList());
        for (const QString &line : moved) {
            m_moved.insert(line.section(u'|', 0, 0), line.section(u'|', 1));
        }
    }
    const QDate today = QDate::currentDate();
    m_day = today;
    // (an empty list is a menu that could not be read, not a computer without programs)
    if (!facts.isEmpty() && m_new.update(QStringList(seen.cbegin(), seen.cend()), today)) {
        m_save.start();
    }
    m_facts = facts;
    m_loaded = true;
    arrange();
}

void ProgramStore::arrange()
{
    QList<Ng::Program> programs = Ng::ProgramTable::self().arrange(m_facts, m_moved);
    m_byKey.clear();
    for (int i = 0; i < programs.size(); ++i) {
        programs[i].isNew = m_new.isNew(programs.at(i).id, m_day);
        m_byKey.insert(Ng::ProgramTable::key(programs.at(i).id), i);
    }
    if (programs != m_programs) {
        m_programs = programs;
        Q_EMIT changed();
    }
}

void ProgramStore::move(const QString &id, const QString &group)
{
    const Ng::Program *p = find(id);
    if (!p) {
        return;
    }
    const QString key = Ng::ProgramTable::key(p->id);
    m_order.removeOne(p->id); // (it finds its place among the others)
    if (group.isEmpty() || group == p->usual) {
        m_moved.remove(key);
    } else {
        m_moved.insert(key, group);
    }
    QStringList lines;
    for (auto it = m_moved.cbegin(); it != m_moved.cend(); ++it) {
        lines.append(it.key() + u'|' + it.value());
    }
    lines.sort();
    KConfigGroup state = KSharedConfig::openStateConfig(u"ngmenustaterc"_s)->group(u"Programs"_s);
    state.writeEntry("Moved", lines);
    state.syncLater();
    {
        // (told once, when the order is right too)
        const QSignalBlocker quiet(this);
        arrange();
        settle();
    }
    Q_EMIT changed();
}

const QStringList &ProgramStore::order() const
{
    return m_order;
}

void ProgramStore::setUse(const QHash<QString, double> &scores)
{
    m_scores = scores;
    m_asked = true;
    settle();
}

void ProgramStore::settle()
{
    if (!m_asked) {
        return; // (the order of the last time stands)
    }
    const QStringList order = Ng::settle(m_programs, m_order, m_scores);
    if (order != m_order) {
        m_order = order;
        m_save.start();
        Q_EMIT orderChanged();
    }
}

const QList<Ng::Program> &ProgramStore::programs()
{
    if (!m_loaded) {
        load();
    }
    return m_programs;
}

void ProgramStore::setPanels(const KSharedConfig::Ptr &config)
{
    m_panels = config;
}

void ProgramStore::refresh()
{
    if (m_loaded && (m_day != QDate::currentDate() || hiddenInOtherMenus(m_panels) != m_hidden)) {
        load();
    }
}

const Ng::Program *ProgramStore::find(const QString &id)
{
    const QList<Ng::Program> &all = programs();
    int at = m_byKey.value(Ng::ProgramTable::key(id), -1);
    if (at < 0) {
        at = m_byKey.value(id.toLower(), -1); // ("org.telegram.desktop", without its second ".desktop")
    }
    return at < 0 ? nullptr : &all.at(at);
}

const Ng::Program *ProgramStore::findAgent(const QString &agent)
{
    return find(agent.startsWith("applications:"_L1) ? agent.mid(13).section(u'?', 0, 0) : agent);
}

bool ProgramStore::launch(const QString &id)
{
    const KService::Ptr service = KService::serviceByStorageId(id);
    if (!service) {
        return false;
    }
    Open::program(service);
    setOpened(id);
    return true;
}

QDate ProgramStore::newSince(const QString &id) const
{
    return m_new.since(id);
}

void ProgramStore::setOpened(const QString &id)
{
    if (!m_new.setOpened(id)) {
        return;
    }
    m_save.start();
    for (Ng::Program &p : m_programs) {
        if (p.id == id && p.isNew) {
            p.isNew = false;
            Q_EMIT changed();
            return;
        }
    }
}

void GroupsModel::setRows(const QList<Row> &rows)
{
    const bool same = std::ranges::equal(rows, m_rows, [](const Row &a, const Row &b) {
        return a.group.id == b.group.id;
    });
    if (same) {
        m_rows = rows;
        if (!rows.isEmpty()) {
            Q_EMIT dataChanged(index(0), index(rows.size() - 1), {CountRole});
        }
        return;
    }
    beginResetModel();
    m_rows = rows;
    endResetModel();
    Q_EMIT countChanged();
}

int GroupsModel::rowCountNow() const
{
    return m_rows.size();
}

int GroupsModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_rows.size();
}

QVariant GroupsModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid)) {
        return {};
    }
    const Row &row = m_rows.at(index.row());
    switch (role) {
    case GroupRole:
        return row.group.id;
    case Qt::DisplayRole:
    case TitleRole:
        return row.group.title;
    case IconRole:
        return row.group.icon;
    case TintRole:
        return row.group.tint;
    case CountRole:
        return row.count;
    case TechnicalRole:
        return row.group.id == QLatin1String(Ng::TechnicalGroup);
    }
    return {};
}

QHash<int, QByteArray> GroupsModel::roleNames() const
{
    return {{GroupRole, "group"}, {TitleRole, "title"}, {IconRole, "icon"}, {TintRole, "tint"}, {CountRole, "total"}, {TechnicalRole, "technical"}};
}

QString GroupsModel::groupAt(int row) const
{
    return row >= 0 && row < m_rows.size() ? m_rows.at(row).group.id : QString();
}

int GroupsModel::rowOf(const QString &group) const
{
    for (int i = 0; i < m_rows.size(); ++i) {
        if (m_rows.at(i).group.id == group) {
            return i;
        }
    }
    return -1;
}

ProgramsPage::ProgramsPage(std::shared_ptr<ProgramStore> store, QObject *parent)
    : QObject(parent)
    , m_store(std::move(store))
{
    connect(m_store.get(), &ProgramStore::changed, this, [this] {
        if (m_wanted) {
            rebuild();
        }
    });
    connect(m_store.get(), &ProgramStore::orderChanged, this, [this] {
        if (m_mostUsedFirst) {
            rebuild();
        }
    });
}

LinesModel *ProgramsPage::lines()
{
    return &m_lines;
}

GroupsModel *ProgramsPage::groups()
{
    return &m_groups;
}

int ProgramsPage::total() const
{
    return m_total;
}

int ProgramsPage::columns() const
{
    return m_columns;
}

void ProgramsPage::setColumns(int columns)
{
    columns = std::clamp(columns, 1, 6);
    if (columns != m_columns) {
        m_columns = columns;
        rebuild();
        Q_EMIT columnsChanged();
    }
}

bool ProgramsPage::mostUsedFirst() const
{
    return m_mostUsedFirst;
}

void ProgramsPage::setMostUsedFirst(bool first)
{
    if (first != m_mostUsedFirst) {
        m_mostUsedFirst = first;
        rebuild();
        Q_EMIT mostUsedFirstChanged();
    }
}

bool ProgramsPage::byName() const
{
    return m_byName;
}

void ProgramsPage::setByName(bool byName)
{
    if (byName != m_byName) {
        m_byName = byName;
        rebuild();
        Q_EMIT byNameChanged();
    }
}

QVariantList ProgramsPage::letters() const
{
    return m_letters;
}

bool ProgramsPage::technicalOpen() const
{
    return m_technicalOpen;
}

void ProgramsPage::setTechnicalOpen(bool open)
{
    if (open != m_technicalOpen) {
        m_technicalOpen = open;
        rebuild();
        Q_EMIT technicalOpenChanged();
    }
}

QVariantMap ProgramsPage::program(const QString &id) const
{
    const Ng::Program *p = m_store->find(id);
    return p ? Ng::toMap(*p) : QVariantMap();
}

bool ProgramsPage::launch(const QString &id)
{
    return m_store->launch(id);
}

void ProgramsPage::toggleChildren(const QString &id)
{
    if (!m_open.removeOne(id)) {
        m_open.append(id);
    }
    rebuild();
}

void ProgramsPage::collapse()
{
    m_held = false;
    m_open.clear();
    if (m_technicalOpen) {
        setTechnicalOpen(false);
    } else {
        rebuild();
    }
}

void ProgramsPage::hold()
{
    m_held = true;
}

bool ProgramsPage::isHeld() const
{
    return m_held;
}

void ProgramsPage::ensure()
{
    if (!m_wanted) {
        m_store->programs(); // (read before we listen: one rebuild, not two)
        m_wanted = true;
        rebuild();
    } else {
        m_store->refresh();
    }
}

void ProgramsPage::rebuild()
{
    if (!m_wanted) {
        return;
    }
    const QList<Ng::Group> groups = Ng::ProgramTable::self().groups();
    const QList<Ng::Program> programs = m_mostUsedFirst ? Ng::arrangedBy(m_store->order(), m_store->programs()) : m_store->programs();
    const Ng::ByName named = m_byName ? Ng::byName(programs) : Ng::ByName();
    m_lines.setLines(m_byName ? Ng::letterLines(named, m_columns, m_open) : Ng::programLines(programs, groups, m_columns, m_open, m_technicalOpen));
    if (const QVariantList letters = Ng::toList(named.letters); letters != m_letters) {
        m_letters = letters;
        Q_EMIT lettersChanged();
    }
    QList<GroupsModel::Row> rows;
    int total = 0;
    for (const Ng::Group &group : groups) {
        const int n = std::ranges::count_if(programs, [&group](const Ng::Program &p) {
            return p.group == group.id && p.parent.isEmpty();
        });
        if (n > 0) {
            rows.append({group, n});
            total += n;
        }
    }
    m_groups.setRows(rows);
    if (total != m_total) {
        m_total = total;
    }
    Q_EMIT changed();
}

#include "moc_programs.cpp"
