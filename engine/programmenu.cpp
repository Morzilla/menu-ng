/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "programmenu.h"
#include "open.h"
#include "pinned.h"
#include "programs.h"
#include "words.h"
#include "worker.h"

#include <KApplicationTrader>
#include <KAuthorized>
#include <KIO/OpenUrlJob>
#include <KNotificationJobUiDelegate>
#include <Plasma/Applet>
#include <Plasma/Containment>
#include <PlasmaQuick/AppletQuickItem>

#ifdef HAVE_APPSTREAM
#include <AppStreamQt/pool.h>
#endif

using namespace Qt::StringLiterals;

namespace
{
// The panel this menu is in, if things can be added to it
Plasma::Containment *panelOf(Plasma::Applet *applet)
{
    Plasma::Containment *containment = applet ? applet->containment() : nullptr;
    const bool panel = containment && containment->pluginMetaData().pluginId() == "org.kde.panel"_L1;
    return panel && containment->immutability() == Plasma::Types::Mutable ? containment : nullptr;
}

// Its task bar, if it keeps programs pinned
QQuickItem *taskBarOf(Plasma::Containment *panel)
{
    static const QStringList known{u"org.kde.plasma.taskmanager"_s, u"org.kde.plasma.icontasks"_s, u"org.kde.plasma.expandingiconstaskmanager"_s};
    const QList<Plasma::Applet *> applets = panel->applets();
    for (Plasma::Applet *applet : applets) {
        if (known.contains(applet->pluginMetaData().pluginId())) {
            PlasmaQuick::AppletQuickItem *item = PlasmaQuick::AppletQuickItem::itemForApplet(applet);
            return item && item->property("supportsLaunchers").toBool() ? item : nullptr;
        }
    }
    return nullptr;
}

bool isInTaskBar(QQuickItem *bar, const KService::Ptr &service)
{
    // (declared in QML with types: asked for with the same ones, as KDE's menus do)
    bool there = false;
    QMetaObject::invokeMethod(bar, "hasLauncher", Q_RETURN_ARG(bool, there), Q_ARG(QUrl, QUrl(u"applications:"_s + service->storageId())));
    return there;
}

QVariantMap entry(const QString &id, const QString &text, const QString &icon)
{
    return {{u"id"_s, id}, {u"text"_s, text}, {u"icon"_s, icon}};
}
}

ProgramMenu::ProgramMenu(std::shared_ptr<ProgramStore> store, PinnedModel *pinned, QObject *parent)
    : QObject(parent)
    , m_store(std::move(store))
    , m_pinned(pinned)
    , m_files(m_store, nullptr)
{
    m_files.setLimit(3);
    connect(m_pinned, &PinnedModel::idsChanged, this, [this] {
        if (m_service) {
            Q_EMIT changed();
        }
    });
}

void ProgramMenu::setApplet(Plasma::Applet *applet)
{
    m_applet = applet;
}

void ProgramMenu::setByName(bool byName)
{
    m_byName = byName;
    Q_EMIT changed();
}

QString ProgramMenu::program() const
{
    return m_program;
}

void ProgramMenu::setProgram(const QString &id)
{
    if (id == m_program) {
        return;
    }
    m_program = id;
    m_service = id.isEmpty() ? KService::Ptr() : KService::serviceByStorageId(id);
    m_files.setProgram(id);
    m_files.setActive(m_service);
    Q_EMIT programChanged();
    Q_EMIT changed();
}

QString ProgramMenu::name() const
{
    const Ng::Program *p = m_program.isEmpty() ? nullptr : m_store->find(m_program);
    return p ? p->name : m_service ? m_service->name() : QString();
}

RecentFilesModel *ProgramMenu::files()
{
    return &m_files;
}

QVariantList ProgramMenu::actions() const
{
    QVariantList list;
    if (!m_service) {
        return list;
    }
    const auto actions = m_service->actions();
    for (const KServiceAction &action : actions) {
        if (!action.noDisplay() && !action.isSeparator() && !action.text().isEmpty()) {
            list.append(entry(u"action:"_s + action.name(), action.text(), action.icon()));
        }
    }
    return list;
}

QVariantList ProgramMenu::management() const
{
    QVariantList list;
    if (!m_service) {
        return list;
    }
    if (m_pinned->favorites()) {
        const bool pinned = m_pinned->contains(m_program);
        list.append(pinned ? entry(u"unpin"_s, Ng::t("Unpin", "Togli dai fissati"), u"window-unpin"_s) : entry(u"pin"_s, Ng::t("Pin to the menu", "Fissa nel menu"), u"window-pin"_s));
    }
    if (Plasma::Containment *panel = panelOf(m_applet)) {
        QQuickItem *bar = taskBarOf(panel);
        if (!bar || !isInTaskBar(bar, m_service)) {
            list.append(entry(u"panel"_s, Ng::t("Add to the panel", "Aggiungi al pannello"), u"list-add"_s));
        }
    }
    // (one that is folded goes where its NG version goes)
    if (const Ng::Program *p = m_store->find(m_program); p && p->parent.isEmpty() && !m_byName) {
        list.append(entry(u"move"_s, Ng::t("Move to…", "Sposta in…"), u"ng:move"_s));
    }
    // (a desktop locked by who manages the computer: nothing to edit or remove)
    const bool locked = m_applet && m_applet->immutability() == Plasma::Types::SystemImmutable;
    if (!locked && KService::serviceByStorageId(u"org.kde.kmenuedit.desktop"_s)) {
        list.append(entry(u"edit"_s, Ng::t("Edit the entry…", "Modifica la voce…"), u"document-edit"_s));
    }
#ifdef HAVE_APPSTREAM
    if (!locked && KApplicationTrader::preferredService(u"x-scheme-handler/appstream"_s)) {
        list.append(entry(u"uninstall"_s, Ng::t("Uninstall…", "Disinstalla…"), u"edit-delete"_s));
    }
#endif
    return list;
}

QVariantList ProgramMenu::groups() const
{
    QVariantList list;
    const Ng::Program *p = m_program.isEmpty() ? nullptr : m_store->find(m_program);
    if (!p) {
        return list;
    }
    const QList<Ng::Group> all = Ng::ProgramTable::self().groups();
    for (const Ng::Group &group : all) {
        QVariantMap line = entry(u"move:"_s + group.id, group.title, group.icon);
        line.insert(u"tint"_s, group.tint);
        line.insert(u"here"_s, group.id == p->group);
        list.append(line);
    }
    return list;
}

bool ProgramMenu::moved() const
{
    const Ng::Program *p = m_program.isEmpty() ? nullptr : m_store->find(m_program);
    return p && p->parent.isEmpty() && p->group != p->usual;
}

bool ProgramMenu::run(const QString &id)
{
    if (!m_service) {
        return false;
    }
    if (id.startsWith("action:"_L1)) {
        const auto actions = m_service->actions();
        for (const KServiceAction &action : actions) {
            if (action.name() == id.mid(7)) {
                Open::action(action);
                m_store->setOpened(m_program);
                return true;
            }
        }
        return false;
    }
    if (id == "pin"_L1) {
        m_pinned->add(m_program);
        return false;
    }
    if (id == "unpin"_L1) {
        m_pinned->remove(m_program);
        return false;
    }
    if (id == "panel"_L1) {
        if (Plasma::Containment *panel = panelOf(m_applet)) {
            const QUrl file = QUrl::fromLocalFile(m_service->entryPath());
            if (QQuickItem *bar = taskBarOf(panel)) {
                QMetaObject::invokeMethod(bar, "addLauncher", Q_ARG(QUrl, file));
            } else {
                panel->createApplet(u"org.kde.plasma.icon"_s, {file});
            }
            Q_EMIT changed();
        }
        return false;
    }
    if (id.startsWith("move:"_L1) || id == "moveBack"_L1) {
        m_store->move(m_program, id == "moveBack"_L1 ? QString() : id.mid(5));
        return false;
    }
    if (id == "edit"_L1) {
        Open::command(KService::serviceByStorageId(u"org.kde.kmenuedit.desktop"_s), {m_service->menuId()});
        return true;
    }
    if (id == "uninstall"_L1) {
        uninstall();
        return true;
    }
    return false;
}

void ProgramMenu::uninstall()
{
#ifdef HAVE_APPSTREAM
    // The software centre is asked by the name of the component, which only its catalogue knows. The catalogue is large:
    // read in a worker, and not kept
    Ng::later(
        this,
        [desktop = m_service->desktopEntryName() + ".desktop"_L1] {
            AppStream::Pool pool;
            if (!pool.load()) {
                return QString();
            }
            const auto found = pool.componentsByLaunchable(AppStream::Launchable::KindDesktopId, desktop).toList();
            return found.isEmpty() ? QString() : found.constFirst().id();
        },
        [this, name = name()](const QString &component) {
            if (component.isEmpty()) {
                Q_EMIT failed(Ng::t("The software centre does not know %1: it was installed in another way.", "Il gestore dei programmi non conosce %1: è stato installato in un altro modo.").arg(name));
                return;
            }
            auto *job = new KIO::OpenUrlJob(QUrl(u"appstream://"_s + component));
            job->setUiDelegate(new KNotificationJobUiDelegate(KJobUiDelegate::AutoHandlingEnabled));
            job->start();
        });
#endif
}

#include "moc_programmenu.cpp"
