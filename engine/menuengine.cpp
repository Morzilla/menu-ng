/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "menuengine.h"
#include "iconlook.h"
#include "open.h"
#include "order.h"
#include "words.h"
#include "worker.h"

#include <KNotification>
#include <Plasma/Applet>
#include <Plasma/Containment>
#include <Plasma/Corona>
#include <PlasmaActivities/Consumer>

#include <QJSEngine>
#include <QLocale>

using namespace Qt::StringLiterals;

MenuEngine::MenuEngine(QObject *parent)
    : QObject(parent)
    , m_store(ProgramStore::self())
    , m_activities(new KActivities::Consumer(this))
    , m_programs(m_store, nullptr)
    , m_pinned(m_store, nullptr)
    , m_frequent(m_store, nullptr)
    , m_recent(m_store, nullptr)
    , m_search(m_store, &m_frequent, nullptr)
    , m_programMenu(m_store, &m_pinned, nullptr)
    , m_session(nullptr)
{
    // (members, not children: QML must not think it may delete them)
    for (QObject *part : std::initializer_list<QObject *>{&m_programs, m_programs.lines(), m_programs.groups(), &m_pinned, &m_frequent, &m_recent,
                                                         &m_search, m_search.lines(), &m_programMenu, m_programMenu.files(), &m_session}) {
        QJSEngine::setObjectOwnership(part, QJSEngine::CppOwnership);
    }
    connect(&m_pinned, &PinnedModel::idsChanged, this, [this] {
        if (m_store->isLoaded()) {
            m_frequent.setPinned(m_pinned.programIds());
        }
    });
    connect(m_activities, &KActivities::Consumer::currentActivityChanged, this, [this] {
        if (m_active) {
            refresh();
        }
    });
    connect(&m_programs, &ProgramsPage::byNameChanged, this, [this] {
        m_programMenu.setByName(m_programs.byName());
    });
    connect(&m_session, &Session::failed, this, &MenuEngine::tell);
    connect(&m_programMenu, &ProgramMenu::failed, this, &MenuEngine::tell);

    // A few seconds after the panel has started the list of the programs is read, so that the first opening is as quick
    // as the others
    m_prepare.setSingleShot(true);
    m_prepare.setInterval(5000);
    connect(&m_prepare, &QTimer::timeout, this, &MenuEngine::prepare);
    m_prepare.start();
}

MenuEngine::~MenuEngine() = default;

QObject *MenuEngine::applet() const
{
    return m_applet;
}

void MenuEngine::setApplet(QObject *applet)
{
    if (applet != m_applet) {
        m_applet = applet;
        m_programMenu.setApplet(qobject_cast<Plasma::Applet *>(applet));
        Q_EMIT appletChanged();
    }
}

bool MenuEngine::active() const
{
    return m_active;
}

void MenuEngine::setActive(bool active)
{
    if (active == m_active) {
        return;
    }
    m_active = active;
    if (active) {
        prepare();
        m_programs.collapse();
        refresh();
    } else {
        ++m_question;
        m_programMenu.setProgram({});
        m_recent.setProgram({});
    }
    m_recent.setActive(active);
    m_search.setActive(active);
    m_session.setActive(active);
    Q_EMIT activeChanged();
}

void MenuEngine::tell(const QString &message)
{
    if (m_active) {
        Q_EMIT failed(message);
        return;
    }
    // (most answers come after the menu has closed: said where they can be seen)
    KNotification::event(KNotification::Error, Ng::t("Application menu", "Menu dei programmi"), message, u"dialog-warning"_s);
}

bool MenuEngine::recentFilesAllowed() const
{
    return m_recentAllowed;
}

void MenuEngine::setRecentFilesAllowed(bool allowed)
{
    if (allowed != m_recentAllowed) {
        m_recentAllowed = allowed;
        m_recent.setAllowed(allowed);
        m_programMenu.files()->setAllowed(allowed);
        m_search.setRecentAllowed(allowed);
        Q_EMIT recentFilesAllowedChanged();
    }
}

void MenuEngine::prepare()
{
    m_prepare.stop();
    if (const auto *applet = qobject_cast<Plasma::Applet *>(m_applet); applet && applet->containment() && applet->containment()->corona()) {
        m_store->setPanels(applet->containment()->corona()->config());
    }
    const bool first = !m_store->isLoaded() || m_programs.total() == 0;
    m_programs.ensure();
    if (!first) {
        return;
    }
    m_frequent.setPinned(m_pinned.programIds());
    QStringList icons;
    for (const Ng::Program &p : m_store->programs()) {
        icons.append(p.icon);
    }
    IconLook::prepare(icons);
}

QHash<QString, double> MenuEngine::scoresOf(const QList<Usage::Used> &used) const
{
    const QDateTime now = QDateTime::currentDateTime();
    QHash<QString, double> scores;
    QSet<QString> seen;
    for (const Usage::Used &u : used) {
        // (the same record may be among the most used and among the last ones)
        const Ng::Program *p = seen.contains(u.resource) ? nullptr : m_store->findAgent(u.resource);
        seen.insert(u.resource);
        if (p) {
            scores[p->id] += Ng::faded(u.score, u.last, now);
        }
    }
    return scores;
}

void MenuEngine::refresh()
{
    const QString activity = m_activities->currentActivity();
    m_recent.setActivity(activity);
    m_programMenu.files()->setActivity(activity);
    const int question = ++m_question;
    struct Answer {
        QList<Usage::Used> often;
        QList<Usage::Used> last;
    };
    Ng::later(
        this,
        [activity] {
            Answer answer;
            if (Usage::historyKept(activity)) {
                answer.often = Usage::programs(activity, true, 60);
                answer.last = Usage::programs(activity, false, 60);
            }
            return answer;
        },
        [this, question](const Answer &answer) {
            if (question != m_question) {
                return;
            }
            m_frequent.setUsed(answer.often);
            if (!m_programs.isHeld()) {
                m_store->setUse(scoresOf(answer.often + answer.last));
            }
            // (a new program opened from somewhere else, the software centre for one, is not new any more)
            for (const Usage::Used &used : answer.last) {
                if (const Ng::Program *p = m_store->findAgent(used.resource); p && p->isNew && used.last.date() >= m_store->newSince(p->id)) {
                    m_store->setOpened(QString(p->id));
                }
            }
        });
}

ProgramsPage *MenuEngine::programs()
{
    return &m_programs;
}

PinnedModel *MenuEngine::pinned()
{
    return &m_pinned;
}

FrequentModel *MenuEngine::frequent()
{
    return &m_frequent;
}

RecentFilesModel *MenuEngine::recent()
{
    return &m_recent;
}

SearchModel *MenuEngine::search()
{
    return &m_search;
}

ProgramMenu *MenuEngine::programMenu()
{
    return &m_programMenu;
}

Session *MenuEngine::session()
{
    return &m_session;
}

void MenuEngine::openRecentList()
{
    Open::recentList();
}

bool Words::italian()
{
    return Ng::italian();
}

QString Words::fileManager()
{
    return Open::fileManagerName();
}

QString Words::t(const QString &en, const QString &it)
{
    return Ng::italian() ? it : en;
}

QString Words::greeting(const QDateTime &when)
{
    return Ng::greeting(when.time().hour());
}

QString Words::today(const QDateTime &when)
{
    return Ng::today(when.date()) + u" · "_s + QLocale::system().toString(when.time(), QLocale::ShortFormat);
}

#include "moc_menuengine.cpp"
