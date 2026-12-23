/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// The menu's own drawings (data/icons) as icons. Given to Kirigami.Icon as addresses each of them would first be looked
// for, by its file's name, in every folder of every icon theme: most of the time of the first opening went there.

#pragma once

#include <QHash>
#include <QIcon>
#include <QObject>
#include <QtQmlIntegration>

class Drawings : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    /** "next": the drawing in ngmenu-next.svg. */
    Q_INVOKABLE QIcon named(const QString &name);

private:
    QHash<QString, QIcon> m_icons;
};
