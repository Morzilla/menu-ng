/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "usage.h"
#include "open.h"
#include "programs.h"
#include "words.h"
#include "worker.h"

#include <KConfig>
#include <KConfigGroup>
#include <PlasmaActivities/Stats/Query>
#include <PlasmaActivities/Stats/ResultSet>
#include <PlasmaActivities/Stats/Terms>

#include <QSet>

using namespace Qt::StringLiterals;
namespace Stats = KActivities::Stats;
using namespace KActivities::Stats::Terms;

namespace Usage
{
// (the activity by its id: Activity::current() would wait for the activity manager, turning the event loop meanwhile)
static Activity activityTerm(const QString &activity)
{
    return activity.isEmpty() ? Activity::any() : Activity(activity);
}

static QList<Used> read(const Stats::Query &query)
{
    QList<Used> out;
    const Stats::ResultSet results(query);
    for (const auto &r : results) {
        out.append({r.resource(), r.agent(), r.mimetype(), QDateTime::fromSecsSinceEpoch(r.lastUpdate()), r.score()});
    }
    return out;
}

QList<Used> programs(const QString &activity, bool often, int limit)
{
    Stats::Query query = Stats::Query(UsedResources) | (often ? HighScoredFirst : RecentlyUsedFirst) | Agent::any() | Type::any() | activityTerm(activity)
        | Url::startsWith(u"applications:"_s) | Limit(limit);
    return read(query);
}

QList<UsedFile> files(const QString &activity, const QStringList &agents, int limit)
{
    // (more than wanted: some are gone from the disk, and the same file comes once for each program that opened it)
    const Stats::Query query = Stats::Query(UsedResources) | RecentlyUsedFirst | (agents.isEmpty() ? Agent::any() : Agent(agents)) | Type::files() | activityTerm(activity) | Url::file()
        | Limit(limit * 3);
    const QStringList slow = Ng::slowMounts();
    QList<UsedFile> out;
    QSet<QString> seen;
    const QList<Used> found = read(query);
    for (const Used &used : found) {
        const QString path = used.resource.startsWith(u'/') ? used.resource : QUrl(used.resource).toLocalFile();
        if (path.isEmpty() || seen.contains(path) || path.contains("/.cache/"_L1) || path.contains("/.local/share/Trash/"_L1)) {
            continue;
        }
        seen.insert(path);
        const Ng::FileFacts facts = Ng::factsOf(path, slow);
        if (facts.slow || (facts.exists && !facts.folder)) {
            out.append({used, facts});
        }
        if (out.size() >= limit) {
            break;
        }
    }
    return out;
}

bool historyKept(const QString &activity)
{
    const KConfig config(u"kactivitymanagerd-pluginsrc"_s, KConfig::SimpleConfig);
    const KConfigGroup scoring = config.group(u"Plugin-org.kde.ActivityManager.Resources.Scoring"_s);
    constexpr int nothing = 2;
    return scoring.readEntry("what-to-remember", 0) != nothing && !scoring.readEntry("off-the-record-activities", QStringList()).contains(activity);
}
}

FrequentModel::FrequentModel(std::shared_ptr<ProgramStore> store, QObject *parent)
    : QAbstractListModel(parent)
    , m_store(std::move(store))
{
    connect(m_store.get(), &ProgramStore::changed, this, &FrequentModel::rebuild);
}

int FrequentModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_shown.size();
}

int FrequentModel::count() const
{
    return m_shown.size();
}

int FrequentModel::limit() const
{
    return m_limit;
}

void FrequentModel::setLimit(int limit)
{
    if (limit != m_limit) {
        m_limit = limit;
        rebuild();
        Q_EMIT limitChanged();
    }
}

QVariant FrequentModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid)) {
        return {};
    }
    const Ng::Program *p = m_store->find(m_shown.at(index.row()));
    if (!p) {
        return {};
    }
    switch (role) {
    case IdRole:
        return p->id;
    case Qt::DisplayRole:
    case NameRole:
        return p->name;
    case SubtitleRole:
        return p->subtitle;
    case IconRole:
        return p->icon;
    case TintRole:
        return p->tint;
    case PathRole:
        return p->path;
    }
    return {};
}

QHash<int, QByteArray> FrequentModel::roleNames() const
{
    return {{IdRole, "programId"}, {NameRole, "name"}, {SubtitleRole, "subtitle"}, {IconRole, "drawing"}, {TintRole, "tint"}, {PathRole, "path"}};
}

void FrequentModel::setUsed(const QList<Usage::Used> &used)
{
    m_used = used;
    m_weights.clear();
    double most = 0;
    for (const Usage::Used &u : used) {
        most = std::max(most, u.score);
    }
    for (const Usage::Used &u : used) {
        if (const Ng::Program *p = m_store->findAgent(u.resource); p && most > 0) {
            m_weights.insert(p->id, u.score / most);
        }
    }
    rebuild();
}

void FrequentModel::setPinned(const QStringList &ids)
{
    if (ids != m_pinned) {
        m_pinned = ids;
        rebuild();
    }
}

double FrequentModel::weight(const QString &id) const
{
    return m_weights.value(id);
}

void FrequentModel::rebuild()
{
    // "In these days": what was not opened in the last two weeks does not count, whatever its score was
    const QDateTime since = QDateTime::currentDateTime().addDays(-14);
    QStringList shown;
    for (const Usage::Used &u : std::as_const(m_used)) {
        if (shown.size() >= m_limit) {
            break;
        }
        const Ng::Program *p = u.last < since ? nullptr : m_store->findAgent(u.resource);
        if (p && !m_pinned.contains(p->id) && !shown.contains(p->id)) {
            shown.append(p->id);
        }
    }
    if (shown == m_shown) {
        if (!shown.isEmpty()) {
            Q_EMIT dataChanged(index(0), index(shown.size() - 1));
        }
        return;
    }
    const bool other = shown.size() != m_shown.size();
    beginResetModel();
    m_shown = shown;
    endResetModel();
    if (other) {
        Q_EMIT countChanged();
    }
}

RecentFilesModel::RecentFilesModel(std::shared_ptr<ProgramStore> store, QObject *parent)
    : QAbstractListModel(parent)
    , m_store(std::move(store))
{
    m_ask.setSingleShot(true);
    m_ask.setInterval(0);
    connect(&m_ask, &QTimer::timeout, this, &RecentFilesModel::refresh);
}

int RecentFilesModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : count();
}

int RecentFilesModel::count() const
{
    return std::min<int>(m_all.size(), m_limit);
}

int RecentFilesModel::total() const
{
    return m_all.size();
}

int RecentFilesModel::limit() const
{
    return m_limit;
}

void RecentFilesModel::setLimit(int limit)
{
    limit = std::clamp(limit, 0, 40);
    if (limit == m_limit) {
        return;
    }
    const int before = count();
    const int after = std::min<int>(m_all.size(), limit);
    if (after > before) {
        beginInsertRows({}, before, after - 1);
        m_limit = limit;
        endInsertRows();
    } else if (after < before) {
        beginRemoveRows({}, after, before - 1);
        m_limit = limit;
        endRemoveRows();
    } else {
        m_limit = limit;
    }
    Q_EMIT limitChanged();
    Q_EMIT countChanged();
}

QString RecentFilesModel::program() const
{
    return m_program;
}

void RecentFilesModel::setProgram(const QString &id)
{
    if (id == m_program) {
        return;
    }
    m_program = id;
    // (somebody else's files must not be shown under this name while the answer is on its way)
    setRows({});
    m_ready = false;
    Q_EMIT programChanged();
    Q_EMIT readyChanged();
    ++m_question;
    if (m_active) {
        m_ask.start();
    }
}

bool RecentFilesModel::ready() const
{
    return m_ready;
}

bool RecentFilesModel::historyKept() const
{
    return m_kept;
}

void RecentFilesModel::setAllowed(bool allowed)
{
    if (allowed == m_allowed) {
        return;
    }
    m_allowed = allowed;
    if (!allowed) {
        ++m_question;
        setRows({});
    } else if (m_active) {
        m_ask.start();
    }
}

void RecentFilesModel::setActivity(const QString &activity)
{
    if (activity != m_activity) {
        m_activity = activity;
        if (m_active) {
            m_ask.start();
        }
    }
}

void RecentFilesModel::setActive(bool active)
{
    if (active == m_active) {
        return;
    }
    m_active = active;
    if (active) {
        m_ask.start();
    } else {
        m_ask.stop();
    }
}

void RecentFilesModel::refresh()
{
    const int question = ++m_question;
    if (!m_allowed) {
        setRows({});
        if (!m_ready) {
            m_ready = true;
            Q_EMIT readyChanged();
        }
        return;
    }
    QStringList agents;
    if (!m_program.isEmpty()) {
        // (the records call a program by its file's name without ".desktop", some with it)
        QString id = m_program;
        agents << id;
        if (id.endsWith(".desktop"_L1)) {
            id.chop(8);
            agents << id;
        }
    }
    struct Answer {
        QList<Usage::UsedFile> files;
        bool kept = true;
    };
    Ng::later(
        this,
        [activity = m_activity, agents] {
            Answer answer;
            answer.kept = Usage::historyKept(activity);
            if (answer.kept) {
                answer.files = Usage::files(activity, agents, 40);
            }
            return answer;
        },
        [this, question](const Answer &answer) {
            if (question != m_question) {
                return;
            }
            QList<Row> rows;
            for (const Usage::UsedFile &f : answer.files) {
                rows.append({QUrl::fromLocalFile(f.facts.path), f.facts.path, f.facts.path.section(u'/', -1), f.used.mimeType, f.used.last, f.used.agent, f.facts.slow});
            }
            setRows(rows);
            m_ready = true;
            m_kept = answer.kept;
            Q_EMIT readyChanged();
        });
}

void RecentFilesModel::setRows(const QList<Row> &rows)
{
    if (rows == m_all) {
        if (count() > 0) {
            Q_EMIT dataChanged(index(0), index(count() - 1), {WhenRole}); // ("10 minutes ago" grows old)
        }
        return;
    }
    beginResetModel();
    m_all = rows;
    endResetModel();
    Q_EMIT countChanged();
}

QVariant RecentFilesModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid)) {
        return {};
    }
    const Row &row = m_all.at(index.row());
    switch (role) {
    case KeyRole:
    case PathRole:
        return row.path;
    case Qt::DisplayRole:
    case NameRole:
        return row.name;
    case UrlRole:
        return row.url;
    case MimeTypeRole:
        return row.mimeType;
    case WhenRole:
        return Ng::ago(row.last, QDateTime::currentDateTime());
    case ProgramRole: {
        const Ng::Program *p = m_store->findAgent(row.agent);
        return p ? p->name : QString();
    }
    case ProgramIdRole: {
        const Ng::Program *p = m_store->findAgent(row.agent);
        return p ? p->id : QString();
    }
    case FolderRole:
        return Ng::folderName(row.path);
    case BadgeRole:
        return Ng::badge(row.name).text;
    case BadgeColourRole:
        return Ng::badge(row.name).colour;
    case PictureRole:
        return row.slow ? QUrl() : row.url;
    }
    return {};
}

QHash<int, QByteArray> RecentFilesModel::roleNames() const
{
    return {{KeyRole, "key"},
            {NameRole, "name"},
            {UrlRole, "url"},
            {PathRole, "path"},
            {MimeTypeRole, "mimeType"},
            {WhenRole, "when"},
            {ProgramRole, "program"},
            {ProgramIdRole, "programId"},
            {FolderRole, "folder"},
            {BadgeRole, "badge"},
            {BadgeColourRole, "badgeColour"},
            {PictureRole, "picture"}};
}

void RecentFilesModel::open(int row)
{
    if (row < 0 || row >= count()) {
        return;
    }
    const Row &r = m_all.at(row);
    const Ng::Program *p = m_store->findAgent(r.agent);
    Open::file(r.url, r.mimeType, p ? KService::serviceByStorageId(p->id) : KService::Ptr());
}

void RecentFilesModel::showInFolder(int row)
{
    if (row >= 0 && row < count()) {
        Open::inItsFolder(m_all.at(row).url);
    }
}

bool RecentFilesModel::has(const QString &programId) const
{
    return std::ranges::any_of(m_all, [this, &programId](const Row &row) {
        const Ng::Program *p = m_store->findAgent(row.agent);
        return p && p->id == programId;
    });
}

#include "moc_usage.cpp"
