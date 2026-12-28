/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// The engine and Kicker's favourites, one of each for the widget. Lives as long as the widget, not as the popup.

import QtQuick
import org.kde.plasma.plasmoid
import org.kde.plasma.private.kicker as Kicker

Item {
    id: root

    property alias active: menuEngine.active
    readonly property MenuEngine engine: menuEngine

    visible: false

    MenuEngine {
        id: menuEngine

        applet: Plasmoid
        recentFilesAllowed: Plasmoid.configuration.showFiles
    }

    Binding {
        target: menuEngine.programs
        property: "mostUsedFirst"
        value: Plasmoid.configuration.mostUsedFirst
    }

    Binding {
        target: menuEngine.programs
        property: "byName"
        value: Plasmoid.configuration.byName
    }

    // (inside an item on purpose: without a parent this model crashes)
    Kicker.KAStatsFavoritesModel {
        id: kickerFavorites
    }

    Component.onCompleted: {
        kickerFavorites.initForClient("org.kde.plasma.kicker.favorites.instance-" + Plasmoid.id);
        if (!Plasmoid.configuration.favoritesPortedToKAstats) {
            if (kickerFavorites.count < 1) {
                kickerFavorites.portOldFavorites(Plasmoid.configuration.favorites);
            }
            Plasmoid.configuration.favoritesPortedToKAstats = true;
        }
        menuEngine.pinned.favorites = kickerFavorites;
    }
}
