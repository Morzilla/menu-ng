/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// How the programs are arranged, at the head of their list: in groups, or by name. Kept in the settings of the widget.

import QtQuick
import org.kde.plasma.plasmoid

Rectangle {
    id: order

    required property MenuEngine engine
    readonly property bool navArea: true

    implicitWidth: both.implicitWidth + Look.px(4)
    implicitHeight: both.implicitHeight + Look.px(4)
    radius: height / 2
    color: Look.keyGround
    border.width: 1
    border.color: Look.line
    Accessible.role: Accessible.Grouping
    Accessible.name: Words.t("Arrange the programs", "Disponi i programmi")

    Row {
        id: both
        anchors.centerIn: parent

        Choice {
            text: Words.t("Categories", "Categorie")
            on: !order.engine.programs.byName
            onClicked: Plasmoid.configuration.byName = false
        }
        Choice {
            text: "A-Z"
            on: order.engine.programs.byName
            Accessible.name: Words.t("By name, A to Z", "Per nome, dalla A alla Z")
            onClicked: Plasmoid.configuration.byName = true
        }
    }

    component Choice: Pill {
        choice: true
        size: 22
        raised: false
        font.pixelSize: Look.px(12)
    }
}
