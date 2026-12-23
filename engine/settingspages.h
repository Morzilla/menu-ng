/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// The pages of the settings, to be searched: Settings NG's and the others it shows, or System Settings' where it is not
// installed. Found in a worker thread (their descriptions are inside the plugins).

#pragma once

#include <QList>
#include <QObject>
#include <QStringList>

struct SettingsPage {
    QString id; // "kcm_ngsound"
    QString name;
    QString description;
    QString icon;
    QStringList keywords;
    bool information = false; // of the Info Center
};

namespace SettingsPages
{
/** Worker threads only. `ours`: the program of Settings NG, empty when it is not installed. */
QList<SettingsPage> find(const QString &ours);
/** The program file of Settings NG, or empty. Main thread. */
QString settingsNg();
void open(const SettingsPage &page);
}
