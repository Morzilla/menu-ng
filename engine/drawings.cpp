/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "drawings.h"

using namespace Qt::StringLiterals;

QIcon Drawings::named(const QString &name)
{
    QIcon &icon = m_icons[name];
    if (icon.isNull()) {
        icon = QIcon(u":/ngmenu/icons/ngmenu-%1.svg"_s.arg(name));
    }
    return icon;
}

#include "moc_drawings.cpp"
