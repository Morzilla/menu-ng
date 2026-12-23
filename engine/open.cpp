/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "open.h"
#include "words.h"

#include <KApplicationTrader>
#include <KIO/ApplicationLauncherJob>
#include <KIO/CommandLauncherJob>
#include <KIO/OpenFileManagerWindowJob>
#include <KIO/OpenUrlJob>
#include <KNotificationJobUiDelegate>
#include <KProtocolInfo>
#include <KShell>
#include <PlasmaActivities/ResourceInstance>

#include <QDir>
#include <QUrlQuery>

using namespace Qt::StringLiterals;

namespace Open
{
static KNotificationJobUiDelegate *tell()
{
    return new KNotificationJobUiDelegate(KJobUiDelegate::AutoHandlingEnabled);
}

KService::Ptr dolphinNg()
{
    return KService::serviceByStorageId(u"dolphin-ng.desktop"_s);
}

QString fileManagerName()
{
    KService::Ptr manager = dolphinNg();
    if (!manager) {
        manager = KApplicationTrader::preferredService(u"inode/directory"_s);
    }
    return manager ? manager->name() : Ng::t("the file manager", "il gestore dei file");
}

void program(const KService::Ptr &service)
{
    if (!service) {
        return;
    }
    auto *job = new KIO::ApplicationLauncherJob(service);
    job->setUiDelegate(tell());
    job->start();
    // (under the name the other KDE menus use, so that "used often" is one count and not two)
    KActivities::ResourceInstance::notifyAccessed(QUrl(u"applications:"_s + service->storageId()), u"org.kde.plasma.kicker"_s);
}

void action(const KServiceAction &action)
{
    auto *job = new KIO::ApplicationLauncherJob(action);
    job->setUiDelegate(tell());
    job->start();
}

void command(const KService::Ptr &service, const QStringList &arguments)
{
    if (!service) {
        return;
    }
    const QString executable = KShell::splitArgs(service->exec()).value(0);
    if (executable.isEmpty()) {
        return;
    }
    auto *job = new KIO::CommandLauncherJob(executable, arguments);
    job->setDesktopName(service->desktopEntryName());
    job->setUiDelegate(tell());
    job->start();
}

void file(const QUrl &url, const QString &mimeType, const KService::Ptr &with)
{
    if (with && !mimeType.isEmpty() && with->hasMimeType(mimeType)) {
        auto *job = new KIO::ApplicationLauncherJob(with);
        job->setUrls({url});
        job->setUiDelegate(tell());
        job->start();
        return;
    }
    auto *job = new KIO::OpenUrlJob(url);
    job->setUiDelegate(tell());
    // (a script is shown, never run, from a list of recent files)
    job->setRunExecutables(false);
    job->start();
}

void folder(const QUrl &url)
{
    if (const KService::Ptr ours = dolphinNg()) {
        auto *job = new KIO::ApplicationLauncherJob(ours);
        job->setUrls({url});
        job->setUiDelegate(tell());
        job->start();
        return;
    }
    auto *job = new KIO::OpenUrlJob(url);
    job->setUiDelegate(tell());
    job->start();
}

void inItsFolder(const QUrl &url)
{
    if (const KService::Ptr ours = dolphinNg()) {
        command(ours, {u"--select"_s, url.toString()});
    } else {
        KIO::highlightInFileManager({url});
    }
}

void recentList()
{
    const bool ours = KProtocolInfo::isKnownProtocol(u"ngrecent"_s);
    folder(QUrl(ours ? u"ngrecent:/"_s : u"recentlyused:/files"_s));
}

void searchInside(const QString &text)
{
    // (as Dolphin writes the address of a search of its own)
    const auto encoded = [](const QString &value) {
        return QString::fromLatin1(QUrl::toPercentEncoding(value));
    };
    QUrlQuery query;
    query.addQueryItem(u"search"_s, encoded(text));
    query.addQueryItem(u"checkContent"_s, u"yes"_s);
    query.addQueryItem(u"url"_s, encoded(QUrl::fromLocalFile(QDir::homePath()).url()));
    query.addQueryItem(u"title"_s, encoded(Ng::t("Files with “%1”", "File con «%1»").arg(text)));
    QUrl url;
    url.setScheme(u"filenamesearch"_s);
    url.setQuery(query);
    folder(url);
}
}
