/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "settingspages.h"
#include "open.h"

#include <KAuthorized>
#include <KJsonUtils>
#include <KPluginMetaData>
#include <KShell>

#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QHash>
#include <QSet>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace SettingsPages
{
static KService::Ptr ngService()
{
    return KService::serviceByStorageId(u"org.ng.settings.desktop"_s);
}

QString settingsNg()
{
    const KService::Ptr service = ngService();
    return service ? KShell::splitArgs(service->exec()).value(0) : QString();
}

QList<SettingsPage> find(const QString &ours)
{
    QList<std::pair<KPluginMetaData, bool>> found;
    const auto add = [&found](const QString &where, bool information = false) {
        const QList<KPluginMetaData> plugins = KPluginMetaData::findPlugins(where);
        for (const KPluginMetaData &plugin : plugins) {
            found.append({plugin, information});
        }
    };
    if (!ours.isEmpty()) {
        // (it may live in a folder of its own, that the panel does not look in)
        const QString prefix = QDir::cleanPath(QFileInfo(ours).absolutePath() + "/.."_L1);
        for (const auto &lib : {"/lib64/plugins"_L1, "/lib/plugins"_L1, "/lib64/qt6/plugins"_L1}) {
            add(prefix + lib + "/plasma/kcms/systemsettings"_L1);
        }
    }
    add(u"plasma/kcms/systemsettings"_s);
    add(u"plasma/kcms/systemsettings_qwidgets"_s);
    add(u"plasma/kcms/kinfocenter"_s, true);

    QSet<QString> there;
    for (const auto &[plugin, information] : std::as_const(found)) {
        there.insert(plugin.pluginId());
    }
    // Pages Settings NG has redrawn: the new one says the same and leads to the old one for the rest
    static const QHash<QString, QString> redrawn{
        {u"kcm_kscreen"_s, u"kcm_ngscreens"_s},
        {u"kcm_networkmanagement"_s, u"kcm_ngnetwork"_s},
        {u"kcm_bluetooth"_s, u"kcm_ngbluetooth"_s},
        {u"kcm_mouse"_s, u"kcm_ngpointer"_s},
        {u"kcm_touchpad"_s, u"kcm_ngpointer"_s},
        {u"kcm_pulseaudio"_s, u"kcm_ngsound"_s},
        {u"kcm_nightlight"_s, u"kcm_ngnight"_s},
        {u"kcm_lookandfeel"_s, u"kcm_nglook"_s},
        {u"kcm_powerdevilprofilesconfig"_s, u"kcm_ngpower"_s},
        {u"kcm_screenlocker"_s, u"kcm_nglock"_s},
        {u"kcm_notifications"_s, u"kcm_ngnotifications"_s},
        {u"kcm_componentchooser"_s, u"kcm_ngapps"_s},
    };
    const QString platform = QGuiApplication::platformName();
    QList<SettingsPage> pages;
    QSet<QString> seen{u"kcm_ngsettingshome"_s, u"kcm_landingpage"_s};
    for (const auto &[plugin, information] : std::as_const(found)) {
        const QString id = plugin.pluginId();
        const bool ng = id.startsWith("kcm_ng"_L1);
        if (seen.contains(id) || (ng && ours.isEmpty()) || plugin.name().isEmpty() || !KAuthorized::authorizeControlModule(id)) {
            continue;
        }
        if (!ours.isEmpty() && redrawn.contains(id) && there.contains(redrawn.value(id))) {
            continue;
        }
        // (made for telephones, or for the other kind of session: the settings do not show them either)
        const QStringList factors = plugin.formFactors();
        const QStringList platforms = plugin.value(u"X-KDE-OnlyShowOnQtPlatforms"_s, QStringList());
        const bool here = platforms.isEmpty() || std::ranges::any_of(platforms, [&platform](const QString &p) {
                              return platform.startsWith(p);
                          });
        if (!here || !(factors.isEmpty() || factors.contains("desktop"_L1) || factors.contains("all"_L1))) {
            continue;
        }
        seen.insert(id);
        QStringList keywords = plugin.value(u"X-KDE-Keywords"_s).split(u',', Qt::SkipEmptyParts);
        keywords << KJsonUtils::readTranslatedString(plugin.rawData(), u"X-KDE-Keywords"_s).split(u',', Qt::SkipEmptyParts);
        keywords.removeDuplicates();
        pages.append({id, plugin.name(), plugin.description(), plugin.iconName(), keywords, information});
    }
    return pages;
}

void open(const SettingsPage &page)
{
    if (const KService::Ptr ours = ngService()) {
        Open::command(ours, {page.id});
        return;
    }
    Open::command(KService::serviceByStorageId(page.information ? u"org.kde.kinfocenter.desktop"_s : u"systemsettings.desktop"_s), {page.id});
}
}
