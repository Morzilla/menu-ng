/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.plasmoid

PlasmoidItem {
    id: root

    readonly property MenuEngine engine: menuData.engine

    // (its own drawing is not in any icon theme: where Plasma shows the widget in a list, the usual one)
    Plasmoid.icon: Plasmoid.configuration.icon.startsWith("ng:") ? "start-here-kde-symbolic" : Plasmoid.configuration.icon
    Plasmoid.status: expanded ? PlasmaCore.Types.AcceptingInputStatus : PlasmaCore.Types.PassiveStatus
    activationTogglesExpanded: true
    // (while something is dragged out the menu stays)
    hideOnWindowDeactivate: !(fullRepresentationItem?.dragging ?? false)
    preferredRepresentation: compactRepresentation
    switchWidth: Kirigami.Units.gridUnit * 20
    switchHeight: Kirigami.Units.gridUnit * 20
    toolTipMainText: Words.t("Programs", "Programmi")
    toolTipSubText: ""

    MenuData {
        id: menuData
        active: root.expanded
    }

    compactRepresentation: PanelButton {
        plasmoidItem: root
    }

    fullRepresentation: MenuPage {
        engine: root.engine
        // (the size of the mock-up, edges included; never larger than the screen)
        Layout.preferredWidth: Math.min(Look.px(860) - edgeLeft - edgeRight, Screen.width - Look.px(40))
        Layout.preferredHeight: Math.min(Look.px(634) - edgeTop - edgeBottom, Screen.height - Look.px(90))
        Layout.minimumWidth: Math.min(Look.px(620), Layout.preferredWidth)
        Layout.minimumHeight: Math.min(Look.px(440), Layout.preferredHeight)
        onCloseRequested: root.expanded = false
    }
}
