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
    property int cfg_pinnedColumns
    property alias cfg_showFiles: files.checked
    property bool cfg_mostUsedFirst
    property bool cfg_byName

    // (the dialog also hands over what has no control here)
    property string cfg_iconDefault
    property int cfg_pinnedColumnsDefault
    property bool cfg_showFilesDefault
    property bool cfg_mostUsedFirstDefault
    property bool cfg_byNameDefault
    property int cfg_sizedFor
    property int cfg_sizedForDefault
    property var cfg_favorites
    property var cfg_favoritesDefault
    property bool cfg_favoritesPortedToKAstats
    property bool cfg_favoritesPortedToKAstatsDefault

    readonly property bool dark: Look.light(Kirigami.Theme.textColor) > Look.light(Kirigami.Theme.backgroundColor)

    // Trays of glass as in the menu: what belongs together lies on one, with its control on the right
    component Tray: Rectangle {
        default property alias content: column.data
        Layout.fillWidth: true
        implicitHeight: column.implicitHeight
        radius: Kirigami.Units.gridUnit
        color: root.dark ? Qt.alpha(Kirigami.Theme.textColor, 0.06) : Qt.rgba(1, 1, 1, 0.5)
        border.width: 1
        border.color: Qt.alpha(Kirigami.Theme.textColor, root.dark ? 0.14 : 0.1)

        ColumnLayout {
            id: column
            width: parent.width
            spacing: 0
        }
    }

    component Line: Rectangle {
        Layout.fillWidth: true
        Layout.leftMargin: Kirigami.Units.gridUnit
        Layout.rightMargin: Kirigami.Units.gridUnit
        implicitHeight: 1
        color: Qt.alpha(Kirigami.Theme.textColor, 0.1)
    }

    component Row: RowLayout {
        id: row
        property string title
        property string note
        // The control the words belong to: a click on them is a click on it
        property QQC2.Switch buddy: null
        Layout.fillWidth: true
        Layout.margins: Kirigami.Units.gridUnit * 0.8
        Layout.leftMargin: Kirigami.Units.gridUnit
        Layout.rightMargin: Kirigami.Units.gridUnit
        spacing: Kirigami.Units.largeSpacing

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 2
            TapHandler {
                enabled: row.buddy !== null
                onTapped: row.buddy.toggle()
            }
            QQC2.Label {
                Layout.fillWidth: true
                text: row.title
                font.weight: Font.DemiBold
                wrapMode: Text.Wrap
            }
            QQC2.Label {
                Layout.fillWidth: true
                visible: text.length > 0
                text: row.note
                font: Kirigami.Theme.smallFont
                opacity: 0.85
                wrapMode: Text.Wrap
            }
        }
    }

    ColumnLayout {
        spacing: Kirigami.Units.largeSpacing * 1.5

        Tray {
            Row {
                title: Words.t("Button in the panel", "Pulsante nel pannello")
                note: root.cfg_icon === root.cfg_iconDefault ? Words.t("The menu's own drawing", "Il disegno del menu") : root.cfg_icon

                QQC2.ToolButton {
                    visible: root.cfg_icon !== root.cfg_iconDefault
                    icon.name: "edit-undo"
                    display: QQC2.AbstractButton.IconOnly
                    text: Words.t("Back to the usual icon", "Torna all'icona di sempre")
                    QQC2.ToolTip.text: text
                    QQC2.ToolTip.visible: hovered
                    QQC2.ToolTip.delay: Kirigami.Units.toolTipDelay
                    onClicked: root.cfg_icon = root.cfg_iconDefault
                }
                Rectangle {
                    implicitWidth: 44
                    implicitHeight: 36
                    radius: 12
                    gradient: Gradient {
                        orientation: Gradient.Horizontal
                        GradientStop {
                            position: 0
                            color: Look.firstOf(Kirigami.Theme.highlightColor)
                        }
                        GradientStop {
                            position: 1
                            color: Look.secondOf(Kirigami.Theme.highlightColor)
                        }
                    }
                    IconLook {
                        id: look
                        source: root.cfg_icon.startsWith("ng:") ? "" : root.cfg_icon
                    }
                    Kirigami.Icon {
                        readonly property bool outline: root.cfg_icon.startsWith("ng:") || look.outline
                        anchors.centerIn: parent
                        width: outline ? 19 : 26
                        height: width
                        source: Look.drawing(root.cfg_icon)
                        isMask: outline
                        color: outline ? "white" : "transparent"
                        roundToIconSize: false
                    }
                }
                QQC2.Button {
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
            }
        }

        Tray {
            Row {
                title: Words.t("Pinned programs side by side", "Programmi fissati per riga")
                QQC2.ComboBox {
                    // (first as many as fit, then 3 to 12)
                    model: [Words.t("As many as fit", "Quanti ne stanno")].concat(Array.from({length: 10}, (_, i) => String(i + 3)))
                    currentIndex: root.cfg_pinnedColumns < 3 ? 0 : root.cfg_pinnedColumns - 2
                    Accessible.name: parent.title
                    onActivated: index => root.cfg_pinnedColumns = index === 0 ? 0 : index + 2
                }
            }
            Line {}
            Row {
                title: Words.t("Programs arranged", "Programmi disposti")
                QQC2.ComboBox {
                    model: [Words.t("By category", "Per categoria"), Words.t("By name, A to Z", "Per nome, dalla A alla Z")]
                    currentIndex: root.cfg_byName ? 1 : 0
                    Accessible.name: Words.t("How the programs are arranged", "Come sono disposti i programmi")
                    onActivated: index => root.cfg_byName = index === 1
                }
            }
            // (by name there is only one order; a row that is off would be hard to read on dark glass)
            Line {
                visible: !root.cfg_byName
            }
            Row {
                visible: !root.cfg_byName
                title: Words.t("Order of the programs", "Ordine dei programmi")
                note: Words.t("In each group", "In ogni gruppo")
                QQC2.ComboBox {
                    model: [Words.t("Most used first", "Prima i più usati"), Words.t("Alphabetical", "Alfabetico")]
                    currentIndex: root.cfg_mostUsedFirst ? 0 : 1
                    Accessible.name: Words.t("Order of the programs in each group", "Ordine dei programmi in ogni gruppo")
                    onActivated: index => root.cfg_mostUsedFirst = index === 0
                }
            }
        }

        Tray {
            Row {
                title: Words.t("Show the last files opened", "Mostra gli ultimi file aperti")
                note: Words.t("Off, the menu does not even ask which files were opened: not on its first page, not in the menu of a program, not in the search.", "Se è spento, il menu non chiede nemmeno quali file sono stati aperti: né nella prima pagina, né nel menu di un programma, né nella ricerca.")
                buddy: files
                QQC2.Switch {
                    id: files
                    Accessible.name: parent.title
                    Accessible.description: parent.note
                }
            }
            Line {}
            Row {
                title: Words.t("What the system remembers", "Cosa ricorda il sistema")
                note: Words.t("How long the history of the files is kept, for every program", "Per quanto si conserva la cronologia dei file, per tutti i programmi")
                QQC2.Button {
                    icon.name: "view-history"
                    text: Words.t("Open…", "Apri…")
                    onClicked: KCM.KCMLauncher.openSystemSettings("kcm_recentFiles")
                }
            }
        }
    }
}
