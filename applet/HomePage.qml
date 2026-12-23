/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick
import QtQuick.Layouts

Item {
    id: home

    required property var page
    required property MenuEngine engine
    // The files of one program alone ("Show all" of its menu)
    readonly property string only: engine.recent.program
    readonly property bool showsFiles: engine.recentFilesAllowed

    function showFiles() {
        scroller.contentY = scroller.limit(resume.y);
    }

    function toTop() {
        scroller.contentY = 0;
    }

    Scroller {
        id: scroller
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: all.top
        anchors.bottomMargin: Look.px(8)
        barOffset: Look.px(6)

        Label {
            height: Look.px(38)
            topPadding: Look.px(8)
            leftPadding: Look.px(8)
            text: Words.t("Pinned", "Fissati")
            font.pixelSize: Look.px(14)
            font.weight: Font.DemiBold
            Accessible.role: Accessible.Heading
            Accessible.name: text
        }

        PinnedGrid {
            width: parent.width
            page: home.page
            engine: home.engine
        }

        Label {
            visible: home.engine.pinned.count === 0
            width: parent.width
            height: Look.px(56)
            leftPadding: Look.px(8)
            rightPadding: Look.px(8)
            small: true
            maximumLineCount: 3
            wrapMode: Text.Wrap
            text: Words.t("Nothing here yet. Right click on a program, then “Pin to the menu”.", "Ancora niente. Clic destro su un programma, poi «Fissa nel menu».")
        }

        Item {
            property bool navArea: true
            visible: home.engine.frequent.count > 0
            width: parent.width
            height: Look.px(38)

            RowLayout {
                anchors.fill: parent
                anchors.topMargin: Look.px(8)
                anchors.leftMargin: Look.px(8)
                spacing: Look.px(7)

                Label {
                    Layout.fillWidth: true
                    Layout.minimumWidth: Look.px(60)
                    small: true
                    text: Words.t("Used often these days", "Usati spesso in questi giorni")
                }
                Repeater {
                    model: home.engine.frequent

                    NavButton {
                        id: often

                        required property string programId
                        required property string name
                        required property string subtitle
                        required property string drawing
                        required property color tint

                        Layout.preferredHeight: Look.px(30)
                        Layout.preferredWidth: Math.min(Math.ceil(oftenRow.implicitWidth), Look.px(150))
                        corner: Look.px(15)
                        raised: true
                        hasMenu: true
                        text: name
                        hint: subtitle
                        held: home.page.menuOf === programId
                        onClicked: home.page.launch(programId)
                        onMenuWanted: home.page.openMenu(programId, often)

                        contentItem: RowLayout {
                            id: oftenRow
                            spacing: Look.px(7)
                            Tile {
                                Layout.leftMargin: Look.px(5)
                                size: 21
                                corner: 10.5
                                glyph: 13
                                icon: often.drawing
                                tint: often.tint
                            }
                            Label {
                                Layout.fillWidth: true
                                Layout.rightMargin: Look.px(12)
                                text: often.name
                            }
                        }
                    }
                }
            }
        }

        Item {
            id: resume
            property bool navArea: true
            visible: home.showsFiles
            width: parent.width
            height: Look.px(46)

            RowLayout {
                anchors.fill: parent
                anchors.topMargin: Look.px(12)
                anchors.bottomMargin: Look.px(6)
                anchors.leftMargin: Look.px(8)
                spacing: Look.px(10)

                Label {
                    text: Words.t("Resume", "Riprendi")
                    font.pixelSize: Look.px(14)
                    font.weight: Font.DemiBold
                    Accessible.role: Accessible.Heading
                    Accessible.name: text
                }
                Pill {
                    visible: home.only.length > 0
                    size: 26
                    on: true
                    leftPadding: Look.px(11)
                    rightPadding: Look.px(8)
                    text: home.page.onlyName
                    tailSymbol: "ng:close"
                    hint: Words.t("Show the files of every program", "Mostra i file di tutti i programmi")
                    onClicked: home.page.showFilesOf("")
                }
                Item {
                    Layout.fillWidth: true
                }
                TextLink {
                    text: Words.t("All recent files", "Tutti i recenti")
                    tailSymbol: "ng:next"
                    onClicked: {
                        home.page.close();
                        home.engine.openRecentList();
                    }
                }
            }
        }

        Grid {
            id: files
            property bool navArea: true
            visible: home.showsFiles && home.engine.recent.count > 0
            width: parent.width
            columns: width < Look.px(420) ? 1 : 2
            spacing: Look.px(9)

            Repeater {
                model: home.showsFiles ? home.engine.recent : null
                FileCard {
                    width: (files.width - (files.columns - 1) * files.spacing) / files.columns
                    page: home.page
                    recent: home.engine.recent
                }
            }
        }

        Label {
            visible: home.showsFiles && home.engine.recent.ready && home.engine.recent.count === 0
            width: parent.width
            leftPadding: Look.px(8)
            rightPadding: Look.px(8)
            topPadding: Look.px(4)
            small: true
            maximumLineCount: 3
            wrapMode: Text.Wrap
            text: home.engine.recent.historyKept ? Words.t("No recent files.", "Nessun file recente.") : Words.t("The system is set not to remember which files are opened.", "Il sistema è impostato per non ricordare i file aperti.")
        }
    }

    NavButton {
        id: all
        property bool navArea: true
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: Look.px(42)
        corner: Look.px(21)
        raised: true
        text: Words.t("All programs", "Tutti i programmi")
        Accessible.description: Words.t("%1 programs", "%1 programmi").arg(home.engine.programs.total)
        onClicked: home.page.goAll()

        contentItem: RowLayout {
            spacing: Look.px(11)
            Glyph {
                Layout.leftMargin: Look.px(15)
                size: 17
                symbol: "ng:grid"
                fallback: "view-grid-symbolic"
            }
            Label {
                Layout.fillWidth: true
                text: all.text
                font.weight: Font.DemiBold
            }
            Label {
                small: true
                color: all.selected ? Look.ink : Look.soft
                text: home.engine.programs.total
            }
            Glyph {
                Layout.rightMargin: Look.px(15)
                size: 14
                symbol: "ng:next"
            }
        }
    }
}
