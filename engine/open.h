/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// Opening things, always without waiting.

#pragma once

#include <KService>

#include <QString>
#include <QUrl>

namespace Open
{
/** With the program it was last used with, if that one opens this kind of file; else with the usual one. */
void file(const QUrl &url, const QString &mimeType = {}, const KService::Ptr &with = {});
/** In Dolphin NG where it is installed, else in the usual file manager. */
void folder(const QUrl &url);
/** The folder of the file, with the file selected. */
void inItsFolder(const QUrl &url);
/** Dolphin NG's list of what happened lately (KDE's own recent files without it). */
void recentList();
/** The text inside the files of the home folder. */
void searchInside(const QString &text);
void program(const KService::Ptr &service);
void action(const KServiceAction &action);
/** A command of ours with its arguments, `service` says whose it is. */
void command(const KService::Ptr &service, const QStringList &arguments);

KService::Ptr dolphinNg();
/** "Dolphin NG", or the name of the usual file manager. */
QString fileManagerName();
}
