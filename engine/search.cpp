/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "search.h"
#include "open.h"
#include "programs.h"
#include "usage.h"
#include "words.h"
#include "worker.h"

#include <KRunner/AbstractRunner>
#include <KRunner/Action>
#include <KRunner/RunnerManager>
#include <KSystemClipboard>

#include <QIcon>
#include <QMimeData>
#include <QMimeDatabase>
#include <QSet>

#include <algorithm>

using namespace Qt::StringLiterals;

SearchModel::SearchModel(std::shared_ptr<ProgramStore> store, FrequentModel *frequent, QObject *parent)
    : QObject(parent)
    , m_store(std::move(store))
    , m_frequent(frequent)
{
    // (one question for a word typed quickly, not one for each letter)
    m_launch.setSingleShot(true);
    m_launch.setInterval(60);
    connect(&m_launch, &QTimer::timeout, this, &SearchModel::launch);
    // How long a slow part of KRunner may keep the results of the text before on show
    m_patience.setSingleShot(true);
    m_patience.setInterval(1200);
    connect(&m_patience, &QTimer::timeout, this, [this] {
        dropStale(Files);
        dropStale(Answers);
        publish();
    });
    m_settle.setSingleShot(true);
    m_settle.setInterval(700);
    connect(&m_settle, &QTimer::timeout, this, &SearchModel::openIfWaiting);
    connect(m_store.get(), &ProgramStore::changed, this, [this] {
        m_wordsReady = false;
        if (!m_text.isEmpty()) {
            searchOurs();
            publish();
        }
    });
}

SearchModel::~SearchModel() = default;

QString SearchModel::text() const
{
    return m_text;
}

QString SearchModel::kind() const
{
    return m_kind;
}

LinesModel *SearchModel::lines()
{
    return &m_lines;
}

bool SearchModel::running() const
{
    return m_running;
}

bool SearchModel::held() const
{
    return m_held;
}

int SearchModel::columns() const
{
    return m_columns;
}

int SearchModel::few() const
{
    return m_few;
}

void SearchModel::setHeld(bool held)
{
    if (held != m_held) {
        m_held = held;
        if (held) {
            m_waiting = false; // (the arrows went elsewhere after Enter)
        }
        Q_EMIT heldChanged();
    }
}

void SearchModel::setColumns(int columns)
{
    columns = std::clamp(columns, 1, 6);
    if (columns != m_columns) {
        m_columns = columns;
        publish();
        Q_EMIT columnsChanged();
    }
}

void SearchModel::setFew(int few)
{
    few = std::clamp(few, 1, 20);
    if (few != m_few) {
        m_few = few;
        publish();
        Q_EMIT fewChanged();
    }
}

void SearchModel::setKind(const QString &kind)
{
    if (kind != m_kind) {
        m_kind = kind;
        publish();
        Q_EMIT kindChanged();
    }
}

void SearchModel::setRecentAllowed(bool allowed)
{
    if (allowed == m_recentAllowed) {
        return;
    }
    m_recentAllowed = allowed;
    // (which parts of KRunner are loaded is decided when it is made)
    for (Source &source : m_sources) {
        if (source.manager) {
            source.manager->disconnect(this);
            source.manager->deleteLater();
        }
        source = Source();
    }
    if (!m_text.isEmpty()) {
        m_launch.start();
    }
}

void SearchModel::setActive(bool active)
{
    if (active) {
        if (!m_pagesAsked) {
            m_pagesAsked = true;
            Ng::later(
                this,
                [ours = SettingsPages::settingsNg()] {
                    return SettingsPages::find(ours);
                },
                [this](const QList<SettingsPage> &pages) {
                    m_pages = pages;
                    m_pageWords.clear();
                    for (const SettingsPage &page : pages) {
                        m_pageWords.append(Ng::Findable({page.name}, page.description, page.keywords));
                    }
                    if (!m_text.isEmpty()) {
                        searchOurs();
                        publish();
                    }
                });
        }
        return;
    }
    // (looked up again the next time: a page may have been installed, and the list is not kept for nothing)
    m_pagesAsked = false;
    setText({});
    m_facts.clear();
}

void SearchModel::makeManagers()
{
    // What our own lists answer already, and what does things at a keystroke or fills the list with noise
    static const QSet<QString> left{u"krunner_services"_s,    u"krunner_systemsettings"_s, u"krunner_shell"_s,          u"krunner_kill"_s,   u"helprunner"_s,
                                    u"krunner_spellcheck"_s,  u"krunner_charrunner"_s,     u"krunner_plasma-desktop"_s, u"krunner_kwin"_s,   u"krunner_colors"_s,
                                    u"krunner_keys"_s,        u"krunner_appstream"_s};
    static const QStringList sums{u"calculator"_s, u"unitconverter"_s};
    QStringList files;
    const QList<KPluginMetaData> known = KRunner::RunnerManager::runnerMetaDataList();
    for (const KPluginMetaData &runner : known) {
        const QString id = runner.pluginId();
        if (!left.contains(id) && !sums.contains(id) && (m_recentAllowed || id != "krunner_recentdocuments"_L1)) {
            files.append(id);
        }
    }
    for (int i : {Files, Answers}) {
        auto *manager = new KRunner::RunnerManager(this);
        manager->setHistoryEnabled(false);
        manager->setAllowedRunners(i == Files ? files : sums); // (those switched off in the settings stay off)
        connect(manager, &KRunner::RunnerManager::matchesChanged, this, [this, i](const QList<KRunner::QueryMatch> &matches) {
            take(i, matches);
        });
        connect(manager, &KRunner::RunnerManager::queryFinished, this, [this, i] {
            finish(i);
        });
        connect(manager, &KRunner::RunnerManager::requestUpdateQueryString, this, [this](const QString &text) {
            Q_EMIT textRequested(text);
        });
        m_sources[i].manager = manager;
    }
}

void SearchModel::setText(const QString &typed)
{
    const QString text = typed.left(2 * MostText).simplified().left(MostText);
    if (text == m_text) {
        return;
    }
    m_text = text;
    ++m_question;
    m_waiting = false;
    m_best.clear();
    m_shown.clear();
    m_order.clear();
    setHeld(false);
    m_launch.stop();
    m_patience.stop();
    m_settle.stop();
    if (text.isEmpty()) {
        m_ours.clear();
        for (Source &source : m_sources) {
            source.found.clear();
            source.finished = true;
            source.facts = 0;
            if (source.manager) {
                source.manager->reset();
                source.manager->matchSessionComplete();
            }
        }
        if (m_kind != "all"_L1) {
            m_kind = u"all"_s;
            Q_EMIT kindChanged();
        }
    } else {
        for (Source &source : m_sources) {
            source.finished = false;
            source.facts = 0;
            // (what still fits stays until the answers are in: the list does not blink at each letter)
            erase_if(source.found, [typed = Ng::Typed(text)](const Found &f) {
                return (f.kind != "files"_L1 && f.kind != "folders"_L1) || Ng::rank(typed, Ng::Findable({f.name}, {})) == Ng::NoMatch;
            });
            for (Found &f : source.found) {
                f.stale = true;
            }
        }
        searchOurs();
        m_launch.start();
        m_patience.start();
        m_settle.start();
    }
    updateRunning();
    Q_EMIT textChanged();
    publish();
}

void SearchModel::launch()
{
    if (m_text.isEmpty()) {
        return;
    }
    if (!m_sources[Files].manager) {
        makeManagers();
    }
    m_sources[Files].manager->launchQuery(m_text);
    m_sources[Answers].manager->launchQuery(Ng::sum(m_text));
}

void SearchModel::searchOurs()
{
    m_ours.clear();
    QList<std::pair<std::tuple<int, int, double, QString>, Found>> hits;
    const QList<Ng::Program> &programs = m_store->programs();
    if (!m_wordsReady || m_programWords.size() != programs.size()) {
        m_programWords.clear();
        for (const Ng::Program &p : programs) {
            m_programWords.append(Ng::Findable({p.name, p.fullName}, p.subtitle, p.keywords));
        }
        m_wordsReady = true;
    }
    const Ng::Typed typed(m_text);
    for (int i = 0; i < programs.size(); ++i) {
        const Ng::Program &p = programs.at(i);
        const int rank = Ng::rank(typed, m_programWords.at(i));
        if (rank == Ng::NoMatch) {
            continue;
        }
        Found f;
        f.key = p.id;
        f.kind = u"programs"_s;
        f.name = p.name;
        f.subtitle = p.subtitle;
        f.icon = p.icon;
        f.tint = p.tint;
        f.rank = rank;
        hits.append({{rank, p.technical || !p.parent.isEmpty(), -m_frequent->weight(p.id), p.name}, f});
    }
    std::ranges::stable_sort(hits, {}, [](const auto &hit) {
        return hit.first;
    });
    for (const auto &hit : std::as_const(hits)) {
        m_ours.append(hit.second);
    }
    QList<Found> pages;
    const QColor tint = Ng::ProgramTable::self().group(u"sistema"_s).tint;
    for (int i = 0; i < m_pages.size(); ++i) {
        const SettingsPage &page = m_pages.at(i);
        const int rank = Ng::rank(typed, m_pageWords.at(i));
        if (rank == Ng::NoMatch) {
            continue;
        }
        Found f;
        f.key = u"page:"_s + page.id;
        f.kind = u"settings"_s;
        f.name = page.name;
        f.subtitle = page.description == page.name ? QString() : page.description;
        f.icon = page.icon;
        f.tint = tint;
        f.page = page;
        f.rank = rank;
        pages.append(f);
    }
    // (what can be changed before what can only be read)
    std::ranges::stable_sort(pages, {}, [](const Found &f) {
        return std::pair(f.page.information, f.rank);
    });
    m_ours.append(pages);
}

void SearchModel::take(int source, const QList<KRunner::QueryMatch> &found)
{
    if (m_text.isEmpty() || m_launch.isActive() || m_sources[source].manager->query() != (source == Answers ? Ng::sum(m_text) : m_text)) {
        return; // (an answer to the text before)
    }
    QList<KRunner::QueryMatch> matches = found;
    std::ranges::stable_sort(matches, [](const KRunner::QueryMatch &a, const KRunner::QueryMatch &b) {
        return std::pair(a.categoryRelevance(), a.relevance()) > std::pair(b.categoryRelevance(), b.relevance());
    });
    QStringList unknown;
    QSet<QString> seen;
    QList<Found> list;
    for (const KRunner::QueryMatch &match : std::as_const(matches)) {
        if (!match.isValid() || match.text().isEmpty()) {
            continue;
        }
        Found f;
        f.source = source;
        f.match = match;
        f.name = match.text().trimmed();
        f.subtitle = match.subtext();
        f.icon = match.iconName().isEmpty() ? QVariant::fromValue(match.icon()) : QVariant(match.iconName());
        const QUrl url = match.urls().value(0);
        if (source == Answers) {
            f.kind = u"answers"_s;
            f.key = u"answer:"_s + match.text();
        } else if (url.isLocalFile() && !url.path().endsWith(".desktop"_L1)) {
            f.kind = u"files"_s; // (or a folder: the disk says it, below)
            f.url = url.adjusted(QUrl::StripTrailingSlash);
            f.key = u"file:"_s + f.url.toLocalFile();
            f.name = f.url.fileName().isEmpty() ? match.text() : f.url.fileName();
            if (!m_facts.contains(f.url.toLocalFile())) {
                unknown.append(f.url.toLocalFile());
            }
        } else {
            f.kind = u"other"_s;
            f.key = u"other:"_s + match.runner()->id() + u':' + match.id();
        }
        if (!seen.contains(f.key)) {
            seen.insert(f.key);
            list.append(f);
        }
    }
    const auto place = [this, source](QList<Found> list) {
        const QDateTime now = QDateTime::currentDateTime();
        for (auto it = list.begin(); it != list.end();) {
            Found &f = *it;
            if (f.kind == "files"_L1) {
                f.facts = m_facts.value(f.url.toLocalFile());
                if (!f.facts.slow && !f.facts.exists) {
                    it = list.erase(it); // (the index still remembers it, the disk does not)
                    continue;
                }
                const QString in = Ng::folderName(f.facts.path);
                if (f.facts.folder) {
                    f.kind = u"folders"_s;
                    const QString n = f.facts.children < 0 ? QString()
                        : f.facts.children == 1            ? Ng::t(" · 1 item", " · 1 elemento")
                                                           : Ng::t(" · %1 items", " · %1 elementi").arg(QLocale().toString(f.facts.children));
                    f.subtitle = Ng::t("In %1", "In %1").arg(in) + n;
                } else {
                    f.mimeType = QMimeDatabase().mimeTypeForFile(f.facts.path, QMimeDatabase::MatchExtension).name();
                    const QString when = Ng::ago(f.facts.modified, now);
                    f.subtitle = when.isEmpty() ? in : when + u" · "_s + in;
                }
                f.tint = Ng::ProgramTable::self().group(u"internet"_s).tint;
            } else if (!f.tint.isValid()) {
                f.tint = Ng::ProgramTable::self().group(f.kind == "answers"_L1 ? u"strumenti"_s : u"sistema"_s).tint;
            }
            ++it;
        }
        Source &s = m_sources[source];
        QSet<QString> now2;
        for (const Found &f : std::as_const(list)) {
            now2.insert(f.key);
        }
        for (const Found &f : std::as_const(s.found)) {
            if (f.stale && !now2.contains(f.key)) {
                list.append(f);
            }
        }
        s.found = list;
        if (s.finished && s.facts == 0) {
            dropStale(source);
        }
        publish();
        updateRunning();
    };
    if (unknown.isEmpty()) {
        place(list);
        return;
    }
    ++m_sources[source].facts;
    Ng::later(
        this,
        [unknown] {
            const QStringList slow = Ng::slowMounts();
            QList<Ng::FileFacts> facts;
            for (const QString &path : unknown) {
                facts.append(Ng::factsOf(path, slow, true));
            }
            return facts;
        },
        [this, source, list, place, question = m_question](const QList<Ng::FileFacts> &facts) {
            for (const Ng::FileFacts &f : facts) {
                m_facts.insert(f.path, f);
            }
            if (question == m_question) {
                --m_sources[source].facts;
                place(list);
            }
        });
}

void SearchModel::dropStale(int source)
{
    erase_if(m_sources[source].found, [](const Found &f) {
        return f.stale;
    });
}

void SearchModel::finish(int source)
{
    if (m_text.isEmpty() || m_launch.isActive()) {
        return;
    }
    m_sources[source].finished = true;
    if (m_sources[source].facts == 0) {
        dropStale(source);
        publish();
    }
    updateRunning();
}

void SearchModel::updateRunning()
{
    const bool running = !m_text.isEmpty() && std::ranges::any_of(m_sources, [](const Source &s) {
        return !s.finished || s.facts > 0;
    });
    if (running != m_running) {
        m_running = running;
        Q_EMIT runningChanged();
        Q_EMIT changed(); // (`nothing` depends on it)
    }
    openIfWaiting();
}

void SearchModel::openIfWaiting()
{
    if (!m_waiting) {
        return;
    }
    const Found *best = m_best.isEmpty() ? nullptr : find(m_best);
    if (best && (!m_running || !m_settle.isActive() || scoreOf(*best) <= Ng::SureScore)) {
        m_waiting = false;
        if (run(m_best)) {
            Q_EMIT done();
        }
    } else if (!best && !m_running) {
        m_waiting = false;
        Q_EMIT noBest();
    }
}

int SearchModel::scoreOf(const Found &f) const
{
    using enum Ng::Kind;
    if (f.kind == "answers"_L1) {
        return 0; // (a sum is meant as one)
    }
    if (f.source < 0) {
        return Ng::score(f.kind == "programs"_L1 ? Program : f.page.information ? InformationPage : Page, f.rank);
    }
    // (a file is called what it is called without its ending)
    QStringList names{f.name};
    if (f.kind == "files"_L1 && f.name.lastIndexOf(u'.') > 0) {
        names.append(f.name.left(f.name.lastIndexOf(u'.')));
    }
    const int rank = Ng::rank(Ng::Typed(m_text), Ng::Findable(names, f.kind == "other"_L1 ? f.subtitle : QString()));
    if (f.kind == "other"_L1) {
        const QString runner = f.match.runner()->id();
        return Ng::score(runner == "krunner_sessions"_L1 || runner == "krunner_powerdevil"_L1 ? Command : Other, rank);
    }
    return Ng::score(f.kind == "folders"_L1 ? Folder : File, rank);
}

// The one Enter opens. For a moment after the last letter something that is called exactly so may still take the place
// of a program or a page of ours that only fits by a word; later it stays what one is looking at.
void SearchModel::chooseBest(const QHash<QString, const Found *> &byKey, const QStringList &inOrder)
{
    const Found *now = byKey.value(m_best);
    if (!now) {
        m_best.clear();
    }
    if (m_held) {
        return;
    }
    int least = 1000;
    const Found *first = nullptr;
    for (const QString &key : inOrder) {
        const Found *f = byKey.value(key);
        // (Enter must not send to a web search what was meant to be found here)
        if (f->kind == "other"_L1 && f->match.runner()->id() == "krunner_webshortcuts"_L1 && !m_text.contains(u':')) {
            continue;
        }
        if (const int score = scoreOf(*f); score < least) {
            least = score;
            first = f;
        }
    }
    if (!first) {
        return;
    }
    const bool sum = first->kind == "answers"_L1 && now && now->kind != "answers"_L1;
    const bool better = now && m_settle.isActive() && least < scoreOf(*now) && (now->source < 0 || least <= Ng::ExactScore);
    if (!now || sum || better) {
        m_best = first->key;
    }
}

QString SearchModel::titleOf(const QString &kind, bool others) const
{
    if (kind == "programs"_L1) {
        return others ? Ng::t("Other programs", "Altri programmi") : Ng::t("Programs", "Programmi");
    }
    if (kind == "files"_L1) {
        return others ? Ng::t("Other files", "Altri file") : Ng::t("Files", "File");
    }
    if (kind == "folders"_L1) {
        return others ? Ng::t("Other folders", "Altre cartelle") : Ng::t("Folders", "Cartelle");
    }
    if (kind == "settings"_L1) {
        return others ? Ng::t("Other settings", "Altre impostazioni") : Ng::t("Settings", "Impostazioni");
    }
    if (kind == "answers"_L1) {
        return others ? Ng::t("Other answers", "Altre risposte") : Ng::t("Answers", "Risposte");
    }
    return Ng::t("More", "Altro");
}

QVariantMap SearchModel::cellOf(const Found &f) const
{
    QVariantMap cell{{u"key"_s, f.key}, {u"kind"_s, f.kind}, {u"name"_s, f.name}, {u"subtitle"_s, f.subtitle}, {u"icon"_s, f.icon}, {u"tint"_s, f.tint}, {u"url"_s, f.url}};
    QVariantList actions;
    const auto action = [&actions](const QString &id, const QString &text, const QString &icon) {
        actions.append(QVariantMap{{u"id"_s, id}, {u"text"_s, text}, {u"icon"_s, icon}});
    };
    if (f.kind == "programs"_L1) {
        cell.insert(u"id"_s, f.key);
        if (const Ng::Program *p = m_store->find(f.key)) {
            cell.insert(u"isNew"_s, p->isNew);
            cell.insert(u"path"_s, p->path);
        }
    } else if (f.kind == "files"_L1) {
        const Ng::Badge badge = Ng::badge(f.name);
        cell.insert(u"badge"_s, badge.text);
        cell.insert(u"badgeColour"_s, badge.colour);
        cell.insert(u"mimeType"_s, f.mimeType);
        cell.insert(u"picture"_s, f.facts.slow ? QUrl() : f.url);
        cell.insert(u"folder"_s, Ng::folderName(f.facts.path));
        action(u"showInFolder"_s, Ng::t("Show in folder", "Mostra nella cartella"), u"folder-open"_s);
    } else if (f.source >= 0 && f.kind == "other"_L1) {
        const auto theirs = f.match.actions();
        for (const KRunner::Action &a : theirs) {
            action(a.id(), a.text(), a.iconSource());
        }
    }
    cell.insert(u"actions"_s, actions);
    return cell;
}

const SearchModel::Found *SearchModel::find(const QString &key) const
{
    for (const QList<Found> *list : {&m_ours, &m_sources[Files].found, &m_sources[Answers].found}) {
        for (const Found &f : *list) {
            if (f.key == key) {
                return &f;
            }
        }
    }
    return nullptr;
}

void SearchModel::publish()
{
    if (m_text.isEmpty()) {
        m_lines.setLines({});
        Q_EMIT changed();
        return;
    }
    static const QStringList natural{u"answers"_s, u"programs"_s, u"files"_s, u"folders"_s, u"settings"_s, u"other"_s};
    QHash<QString, QStringList> now;
    QHash<QString, const Found *> byKey;
    for (const QList<Found> *list : {&m_ours, &m_sources[Files].found, &m_sources[Answers].found}) {
        for (const Found &f : *list) {
            if (!byKey.contains(f.key)) {
                byKey.insert(f.key, &f);
                now[f.kind].append(f.key);
            }
        }
    }
    QStringList order;
    for (const QString &kind : natural) {
        if (now.contains(kind)) {
            now[kind] = Ng::keepOrder(m_shown.value(kind), now.value(kind));
            order.append(kind);
        }
    }
    // (once the selection has moved, a kind that arrives late goes at the end instead of pushing the others down)
    m_order = m_held ? Ng::keepOrder(m_order, order) : order;
    m_shown = now;

    QStringList inOrder;
    for (const QString &kind : natural) {
        inOrder += now.value(kind);
    }
    chooseBest(byKey, inOrder);

    QList<Ng::Line> lines;
    const Found *best = byKey.value(m_best);
    if (best && (m_kind == "all"_L1 || m_kind == best->kind)) {
        lines.append({u"best"_s, best->kind, {}, 1, true, {cellOf(*best)}});
    }
    for (const QString &kind : std::as_const(m_order)) {
        if (m_kind != "all"_L1 && m_kind != kind) {
            continue;
        }
        QStringList keys = now.value(kind);
        const int total = keys.size();
        const bool others = keys.removeOne(m_best);
        const int most = m_kind == "all"_L1 ? m_few : 60;
        const bool allThere = keys.size() <= most;
        keys = keys.mid(0, most);
        if (keys.isEmpty()) {
            continue;
        }
        lines.append({u"header"_s, kind, titleOf(kind, others), total, allThere, {}});
        for (int from = 0; from < keys.size(); from += m_columns) {
            Ng::Line row{u"row"_s, kind, {}, 0, false, {}};
            for (const QString &key : keys.mid(from, m_columns)) {
                row.cells.append(cellOf(*byKey.value(key)));
            }
            lines.append(row);
        }
    }
    const QVariantMap inside{{u"key"_s, u"inside"_s},
                             {u"kind"_s, u"inside"_s},
                             {u"name"_s, Ng::t("Search for “%1” inside the files too, with %2", "Cerca «%1» anche dentro i file, con %2").arg(m_text, Open::fileManagerName())},
                             {u"icon"_s, u"edit-find"_s}};
    lines.append({u"inside"_s, u"inside"_s, {}, 0, true, {inside}});
    m_lines.setLines(lines);
    Q_EMIT changed();

    openIfWaiting();
}

QVariantList SearchModel::kinds() const
{
    QVariantList out;
    int all = 0;
    for (const QString &kind : m_order) {
        const int total = m_shown.value(kind).size();
        all += total;
        out.append(QVariantMap{{u"kind"_s, kind}, {u"title"_s, titleOf(kind, false)}, {u"total"_s, total}});
    }
    if (!out.isEmpty()) {
        out.prepend(QVariantMap{{u"kind"_s, u"all"_s}, {u"title"_s, Ng::t("All", "Tutto")}, {u"total"_s, all}});
    }
    return out;
}

QVariantMap SearchModel::best() const
{
    const Found *f = find(m_best);
    return f ? cellOf(*f) : QVariantMap();
}

bool SearchModel::nothing() const
{
    return !m_text.isEmpty() && !m_running && m_order.isEmpty();
}

bool SearchModel::run(const QString &key)
{
    if (key == "inside"_L1) {
        Open::searchInside(m_text);
        return true;
    }
    const Found *found = find(key);
    if (!found) {
        return false;
    }
    const Found f = *found; // (what is opened may change the lists)
    if (f.kind == "programs"_L1) {
        return m_store->launch(f.key);
    }
    if (f.kind == "settings"_L1) {
        SettingsPages::open(f.page);
        return true;
    }
    if (f.kind == "folders"_L1) {
        Open::folder(f.url);
        return true;
    }
    if (f.kind == "files"_L1) {
        Open::file(f.url, f.mimeType);
        return true;
    }
    if (f.kind == "answers"_L1) {
        auto *data = new QMimeData;
        data->setText(f.name);
        KSystemClipboard::instance()->setMimeData(data, QClipboard::Clipboard);
        return true;
    }
    return m_sources[f.source].manager->run(f.match);
}

bool SearchModel::runAction(const QString &key, const QString &action)
{
    const Found *found = find(key);
    if (!found) {
        return false;
    }
    const Found f = *found;
    if (action == "showInFolder"_L1) {
        Open::inItsFolder(f.url);
        return true;
    }
    if (f.source >= 0) {
        const auto actions = f.match.actions();
        for (const KRunner::Action &a : actions) {
            if (a.id() == action) {
                return m_sources[f.source].manager->run(f.match, a);
            }
        }
    }
    return false;
}

bool SearchModel::runBest()
{
    if (m_text.isEmpty()) {
        return false;
    }
    const Found *best = m_best.isEmpty() ? nullptr : find(m_best);
    if (best && (!m_running || !m_settle.isActive() || scoreOf(*best) <= Ng::SureScore)) {
        return run(m_best);
    }
    m_waiting = m_running;
    return false;
}

QString SearchModel::mark(const QString &text, const QString &typed, const QColor &colour, bool underline) const
{
    const QString open = u"<font color=\""_s + colour.name() + (underline ? u"\"><b><u>"_s : u"\"><b>"_s);
    return Ng::marked(text, typed, open, underline ? u"</u></b></font>"_s : u"</b></font>"_s);
}

#include "moc_search.cpp"
