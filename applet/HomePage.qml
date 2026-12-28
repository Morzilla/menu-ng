/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// The first page: the last file as a large cover with the ones before it at its side, and the pinned programs on a tray.
// It always fills its place: what is not there leaves its room to the rest.

import QtQuick
import QtQuick.Layouts

Item {
    id: home

    required property var page
    required property MenuEngine engine
    // The files of one program alone ("Show all" of its menu)
    readonly property string only: engine.recent.program
    readonly property bool showsFiles: engine.recentFilesAllowed

    // How many files there are to show. Until the answer is there as many as last time: at the first opening the places
    // are ready and nothing moves
    property int files: 4
    function count() {
        if (engine.recent.ready) {
            files = engine.recent.count;
        }
    }
    Component.onCompleted: count()
    Connections {
        target: home.engine.recent
        function onReadyChanged() {
            home.count();
        }
        function onCountChanged() {
            home.count();
        }
    }

    readonly property bool narrow: width < Look.px(430)
    readonly property bool withFiles: showsFiles && files > 0
    // Without the files the programs used often have a tray of their own, and more of them are shown
    readonly property bool often: !withFiles && engine.frequent.count > 0

    readonly property real headHeight: Look.px(30)
    readonly property real gap: Look.px(18)
    readonly property int rows: Math.max(1, Math.ceil(engine.pinned.count / grid.columns))
    readonly property real leastTray: rows * Look.px(84) - Look.px(2) + 2 * Look.px(8)
    readonly property real above: withFiles ? headHeight + Look.px(6) + gap : showsFiles ? headHeight + Look.px(6) + nothing.height + gap : 0
    readonly property real below: often ? gap + headHeight + Look.px(8) + oftenCards.height : 0
    // A lower cover before anything has to be scrolled
    readonly property bool low: withFiles && only.length === 0 && !narrow && above + Look.px(262) + headHeight + Look.px(8) + leastTray > height + 1
    // Still not enough (large letters on a small screen): no cover, two small files side by side
    readonly property bool lowest: low && above + Look.px(178) + headHeight + Look.px(8) + leastTray > height + 1
    readonly property real trayRoom: height - above - (withFiles ? covers.height : 0) - headHeight - Look.px(8) - below

    function showFiles() {
        scroller.contentY = 0;
    }

    function toTop() {
        scroller.contentY = 0;
    }

    Binding {
        target: home.engine.frequent
        property: "limit"
        value: home.withFiles ? 3 : 6
    }

    component Title: Label {
        font.pixelSize: Look.px(15)
        font.weight: Font.DemiBold
        font.letterSpacing: -0.1
        Accessible.role: Accessible.Heading
        Accessible.name: text
    }

    Scroller {
        id: scroller
        anchors.fill: parent
        barOffset: Look.px(5)

        // The last files ------------------------------------------------------------------------------------------------

        Item {
            property bool navArea: true
            visible: home.showsFiles
            width: parent.width
            height: home.headHeight + Look.px(6)

            RowLayout {
                width: parent.width
                height: home.headHeight
                spacing: Look.px(10)

                Title {
                    Layout.leftMargin: Look.px(4)
                    text: Words.t("Resume", "Riprendi")
                }
                Pill {
                    visible: home.only.length > 0
                    size: 28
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
                    Layout.rightMargin: -Look.px(4)
                    text: Words.t("All recent files", "Tutti i recenti")
                    tailSymbol: "ng:next"
                    onClicked: {
                        home.page.close();
                        home.engine.openRecentList();
                    }
                }
            }
        }

        Item {
            id: covers
            property bool navArea: true
            // One file: a cover as wide as the page. Two: two covers. From three on one cover and the others beside it,
            // and after the first four (the files of one program) in two columns under them
            readonly property int side: home.narrow ? 0 : home.lowest ? 1 : home.low ? 2 : 3
            readonly property real tall: Look.px(home.narrow ? 180 : home.lowest ? 80 : home.low ? 178 : 262)
            readonly property real space: Look.px(12)
            readonly property real between: Look.px(11)
            readonly property real coverWidth: home.narrow || home.files < 2 ? width : home.files === 2 || home.lowest ? (width - space) / 2 : Math.round((width - space) * 0.5714)
            readonly property int beside: Math.min(side, home.files - 1)
            readonly property int under: Math.max(0, home.files - 1 - side)

            function placeOf(i: int): rect {
                if (i === 0) {
                    return Qt.rect(0, 0, coverWidth, tall);
                }
                if (i <= beside) {
                    const h = (tall - (beside - 1) * between) / beside;
                    return Qt.rect(coverWidth + space, Math.round((i - 1) * (h + between)), width - coverWidth - space, Math.round(h));
                }
                const n = i - 1 - side;
                const columns = home.narrow ? 1 : 2;
                const w = (width - (columns - 1) * space) / columns;
                return Qt.rect((n % columns) * (w + space), tall + space + Math.floor(n / columns) * (Look.px(80) + between), w, Look.px(80));
            }

            visible: home.withFiles
            width: parent.width
            height: tall + (under > 0 && !home.low ? space + Math.ceil(under / (home.narrow ? 1 : 2)) * (Look.px(80) + between) - between : 0)

            Repeater {
                model: home.showsFiles ? home.engine.recent : null
                FileCard {
                    readonly property rect place: covers.placeOf(index)
                    visible: !home.low || index <= covers.side
                    x: place.x
                    y: place.y
                    width: place.width
                    height: place.height
                    big: !home.lowest && (index === 0 || home.files === 2 && !home.narrow)
                    page: home.page
                    recent: home.engine.recent
                }
            }
        }

        Glass {
            id: nothing
            visible: home.showsFiles && !home.withFiles
            width: parent.width
            height: Look.px(56)
            radius: Look.px(20)

            Glyph {
                id: clock
                x: Look.px(18)
                anchors.verticalCenter: parent.verticalCenter
                size: 19
                symbol: "ng:clock"
                color: Look.accent
            }
            Label {
                anchors.left: clock.right
                anchors.leftMargin: Look.px(13)
                anchors.right: parent.right
                anchors.rightMargin: Look.px(16)
                anchors.verticalCenter: parent.verticalCenter
                maximumLineCount: 2
                wrapMode: Text.Wrap
                text: home.engine.recent.historyKept ? Words.t("No recent files.", "Nessun file recente.") : Words.t("The system is set not to remember which files are opened.", "Il sistema è impostato per non ricordare i file aperti.")
            }
        }

        // The pinned programs ------------------------------------------------------------------------------------------

        Item {
            property bool navArea: true
            width: parent.width
            height: home.headHeight + Look.px(8) + (home.showsFiles ? home.gap : 0)

            RowLayout {
                width: parent.width
                height: home.headHeight
                anchors.bottom: parent.bottom
                anchors.bottomMargin: Look.px(8)
                spacing: Look.px(7)

                Title {
                    Layout.leftMargin: Look.px(4)
                    Layout.fillWidth: true
                    Layout.minimumWidth: Look.px(56)
                    text: Words.t("Pinned", "Fissati")
                }
                Label {
                    visible: home.withFiles && home.engine.frequent.count > 0 && !home.narrow
                    Layout.rightMargin: Look.px(4)
                    small: true
                    text: Words.t("Used often", "Usati spesso")
                }
                Repeater {
                    model: home.withFiles ? home.engine.frequent : null

                    NavButton {
                        id: often

                        required property int index
                        required property string programId
                        required property string name
                        required property string subtitle
                        required property string drawing

                        visible: index < (home.narrow ? 1 : 3)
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
                                Layout.leftMargin: Look.px(9)
                                size: 15
                                glyph: 15
                                bare: true
                                ink: often.selected ? Look.chosenInk : Look.accent
                                icon: often.drawing
                            }
                            Label {
                                Layout.fillWidth: true
                                Layout.rightMargin: Look.px(12)
                                text: often.name
                                color: often.letters
                                font.pixelSize: Look.px(12.5)
                            }
                        }
                    }
                }
            }
        }

        Glass {
            id: tray
            readonly property real edge: Look.px(8)
            width: parent.width
            height: Math.max(home.leastTray, Math.floor(home.trayRoom))

            PinnedGrid {
                id: grid
                x: tray.edge
                y: tray.edge
                width: parent.width - 2 * x
                room: tray.height - 2 * y
                page: home.page
                engine: home.engine
            }
            Column {
                visible: home.engine.pinned.count === 0
                anchors.centerIn: parent
                width: parent.width - Look.px(48)
                spacing: Look.px(8)
                Glyph {
                    anchors.horizontalCenter: parent.horizontalCenter
                    size: 26
                    symbol: "ng:grid"
                    color: Look.accent
                }
                Label {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    maximumLineCount: 3
                    wrapMode: Text.Wrap
                    text: Words.t("Nothing here yet. Right click on a program, then “Pin to the menu”.", "Ancora niente. Clic destro su un programma, poi «Fissa nel menu».")
                }
            }
        }

        // The programs used often, when there are no files --------------------------------------------------------------

        Title {
            visible: home.often
            topPadding: home.gap
            leftPadding: Look.px(4)
            height: home.gap + home.headHeight + Look.px(8)
            bottomPadding: Look.px(8)
            text: Words.t("Used often", "Usati spesso")
        }

        Grid {
            id: oftenCards
            property bool navArea: true
            visible: home.often
            columns: home.narrow ? 1 : Math.min(3, Math.max(1, home.engine.frequent.count))
            width: parent.width
            spacing: Look.px(11)

            Repeater {
                model: home.often ? home.engine.frequent : null

                NavButton {
                    id: used

                    required property string programId
                    required property string name
                    required property string subtitle
                    required property string drawing
                    required property color tint

                    width: Math.floor((oftenCards.width - (oftenCards.columns - 1) * oftenCards.spacing) / oftenCards.columns)
                    height: Look.px(66)
                    corner: Look.px(20)
                    glass: true
                    hasMenu: true
                    text: name
                    hint: usedNote.truncated ? subtitle : ""
                    Accessible.description: subtitle
                    held: home.page.menuOf === programId
                    onClicked: home.page.launch(programId)
                    onMenuWanted: home.page.openMenu(programId, used)

                    contentItem: Item {
                        Tile {
                            id: usedTile
                            x: Look.px(12)
                            anchors.verticalCenter: parent.verticalCenter
                            size: 40
                            corner: 13
                            glyph: 21
                            icon: used.drawing
                            tint: used.tint
                        }
                        Column {
                            anchors.left: usedTile.right
                            anchors.leftMargin: Look.px(11)
                            anchors.right: parent.right
                            anchors.rightMargin: Look.px(12)
                            anchors.verticalCenter: parent.verticalCenter
                            Label {
                                width: parent.width
                                text: used.name
                                font.weight: Font.DemiBold
                            }
                            Label {
                                id: usedNote
                                width: parent.width
                                small: true
                                color: used.selected ? Look.chosenInk : Look.soft
                                text: used.subtitle
                            }
                        }
                    }
                }
            }
        }
    }
}
