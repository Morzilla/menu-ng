/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.iconthemes as KIconThemes
import org.kde.kcmutils as KCM
import org.kde.kirigami as Kirigami

KCM.SimpleKCM {
    id: root

    property string cfg_icon
    property alias cfg_pinnedColumns: columns.value
    property alias cfg_showFiles: files.checked
    property bool cfg_mostUsedFirst
    property bool cfg_byName

    // (the dialog also hands over what has no control here)
    property string cfg_iconDefault
    property int cfg_pinnedColumnsDefault
    property bool cfg_showFilesDefault
    property bool cfg_mostUsedFirstDefault
    property bool cfg_byNameDefault
    property var cfg_favorites
    property var cfg_favoritesDefault
    property bool cfg_favoritesPortedToKAstats
    property bool cfg_favoritesPortedToKAstatsDefault

    Kirigami.FormLayout {
        RowLayout {
            Kirigami.FormData.label: Words.t("Icon:", "Icona:")
            spacing: Kirigami.Units.smallSpacing

            QQC2.Button {
                id: pick
                icon.name: root.cfg_icon
                icon.width: Kirigami.Units.iconSizes.medium
                icon.height: Kirigami.Units.iconSizes.medium
                text: Words.t("Choose…", "Scegli…")
                Accessible.description: Words.t("The icon in the panel, now %1", "L'icona nel pannello, ora %1").arg(root.cfg_icon)
                onClicked: iconDialog.open()

                KIconThemes.IconDialog {
                    id: iconDialog
                    onAccepted: if (iconName) {
                        root.cfg_icon = iconName;
                    }
                }
            }
            QQC2.ToolButton {
                visible: root.cfg_icon !== "start-here-kde-symbolic"
                icon.name: "edit-undo"
                display: QQC2.AbstractButton.IconOnly
                text: Words.t("Back to the usual icon", "Torna all'icona di sempre")
                QQC2.ToolTip.text: text
                QQC2.ToolTip.visible: hovered
                QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
                onClicked: root.cfg_icon = "start-here-kde-symbolic"
            }
        }

        QQC2.SpinBox {
            id: columns
            Kirigami.FormData.label: Words.t("Pinned programs side by side:", "Programmi fissati per riga:")
            from: 3
            to: 6
        }

        QQC2.ComboBox {
            Kirigami.FormData.label: Words.t("Programs arranged:", "Programmi disposti:")
            model: [Words.t("By category", "Per categoria"), Words.t("By name, A to Z", "Per nome, dalla A alla Z")]
            currentIndex: root.cfg_byName ? 1 : 0
            Accessible.name: Words.t("How the programs are arranged", "Come sono disposti i programmi")
            onActivated: index => root.cfg_byName = index === 1
        }

        QQC2.ComboBox {
            // (by name there is only one order)
            enabled: !root.cfg_byName
            Kirigami.FormData.label: Words.t("Order of the programs:", "Ordine dei programmi:")
            model: [Words.t("Most used first", "Prima i più usati"), Words.t("Alphabetical", "Alfabetico")]
            currentIndex: root.cfg_mostUsedFirst ? 0 : 1
            Accessible.name: Words.t("Order of the programs in each group", "Ordine dei programmi in ogni gruppo")
            onActivated: index => root.cfg_mostUsedFirst = index === 0
        }

        Item {
            Kirigami.FormData.isSection: true
        }

        QQC2.CheckBox {
            id: files
            Kirigami.FormData.label: Words.t("Privacy:", "Riservatezza:")
            text: Words.t("Show the last files opened", "Mostra gli ultimi file aperti")
        }
        QQC2.Label {
            Layout.fillWidth: true
            Layout.maximumWidth: Kirigami.Units.gridUnit * 22
            wrapMode: Text.Wrap
            font: Kirigami.Theme.smallFont
            color: Kirigami.Theme.textColor
            opacity: 0.85
            text: Words.t("Off, the menu does not even ask which files were opened: not on its first page, not in the menu of a program, not in the search.", "Se è spento, il menu non chiede nemmeno quali file sono stati aperti: né nella prima pagina, né nel menu di un programma, né nella ricerca.")
        }
        QQC2.Button {
            icon.name: "view-history"
            text: Words.t("What the system remembers…", "Cosa ricorda il sistema…")
            onClicked: KCM.KCMLauncher.openSystemSettings("kcm_recentFiles")
        }
    }
}
