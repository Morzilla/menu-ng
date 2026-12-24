/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// The head of the menu, the same on every page: who is using the computer and what day it is, the search, the lock and
// the way out.

import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Item {
    id: head

    required property var page
    required property MenuEngine engine
    readonly property alias field: field
    readonly property alias buttons: buttons
    readonly property alias powerButton: power
    readonly property var session: engine.session
    // Looked at when the menu opens, and at every new minute while it is open
    property date now: new Date()

    signal keyPressed(var event)

    implicitHeight: Look.px(44)

    Connections {
        target: head.engine
        function onActiveChanged() {
            if (head.engine.active) {
                head.now = new Date();
            }
        }
    }
    Timer {
        running: head.engine.active
        interval: 60050 - head.now.getTime() % 60000
        onTriggered: {
            head.now = new Date();
            restart();
        }
    }

    RowLayout {
        anchors.fill: parent
        spacing: Look.px(10)

        Item {
            Layout.preferredWidth: Look.px(42)
            Layout.preferredHeight: Look.px(42)
            Accessible.role: Accessible.Graphic
            Accessible.name: Words.t("Picture of %1", "Foto di %1").arg(head.session.userName)

            Rectangle {
                anchors.fill: parent
                visible: face.status !== Image.Ready
                radius: width / 2
                gradient: Gradient {
                    GradientStop {
                        position: 0
                        color: Look.near(2, 0.5, 0.5, 1)
                    }
                    GradientStop {
                        position: 1
                        color: Look.near(50, 0.42, 0.5, 1)
                    }
                }
                Label {
                    anchors.centerIn: parent
                    text: head.session.userName.charAt(0).toUpperCase()
                    color: "white"
                    font.pixelSize: Look.px(17)
                    font.weight: Font.DemiBold
                    Accessible.ignored: true
                }
            }
            Kirigami.ShadowedImage {
                id: face
                anchors.fill: parent
                visible: status === Image.Ready
                radius: width / 2
                source: head.session.userPicture
                fillMode: Image.PreserveAspectCrop
                asynchronous: true
                sourceSize.width: 160
                sourceSize.height: 160
            }
            Rectangle {
                anchors.fill: parent
                radius: width / 2
                color: "transparent"
                border.width: 1
                border.color: Qt.rgba(1, 1, 1, 0.28)
            }
        }

        // (on a narrow page the search needs the room more)
        ColumnLayout {
            visible: head.width > Look.px(640)
            Layout.leftMargin: Look.px(3)
            Layout.preferredWidth: Math.min(Look.px(290), Math.max(Look.px(233), Math.ceil(greeting.implicitWidth) + Look.px(8)))
            Layout.maximumWidth: Layout.preferredWidth
            spacing: 0

            Label {
                id: greeting
                // (the first name is enough: "Good evening, Ada")
                readonly property string name: head.session.userName.trim().split(/\s+/)[0]
                Layout.fillWidth: true
                text: name.length > 0 ? Words.greeting(head.now) + ", " + name : Words.greeting(head.now)
                font.pixelSize: Look.px(19)
                font.weight: Font.DemiBold
                font.letterSpacing: -0.3
                Accessible.role: Accessible.Heading
                Accessible.name: text + ", " + Words.today(head.now)
            }
            Label {
                Layout.fillWidth: true
                small: true
                text: Words.today(head.now)
            }
        }

        SearchField {
            id: field
            Layout.fillWidth: true
            focus: true
            onKeyPressed: event => head.keyPressed(event)
        }

        Row {
            id: buttons
            property bool navArea: true
            visible: head.session.canLock || head.session.actions.length > 0
            spacing: Look.px(10)

            RoundButton {
                id: lock
                visible: head.session.canLock
                symbol: "ng:lock"
                text: Words.t("Lock the screen", "Blocca lo schermo")
                onClicked: {
                    head.page.close();
                    head.session.lock();
                }
            }
            RoundButton {
                id: power
                visible: head.session.actions.length > 0
                symbol: "ng:power"
                text: head.session.updatesWaiting ? Words.t("Shut down or log out. Updates are ready", "Spegni o esci. Aggiornamenti pronti") : Words.t("Shut down or log out", "Spegni o esci")
                held: head.page.powerOpen
                Accessible.role: Accessible.ButtonMenu
                onClicked: head.page.togglePower()

                Rectangle {
                    x: parent.width - width - Look.px(1)
                    y: Look.px(1)
                    visible: head.session.updatesWaiting
                    width: Look.px(9)
                    height: width
                    radius: width / 2
                    color: Look.amber
                }
            }
        }
    }
}
