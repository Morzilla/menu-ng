/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// On the left, always the same: the first page, and the groups of the programs. At the foot, who is using the computer, the
// lock and the way out.

import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Item {
    id: side

    required property var page
    required property MenuEngine engine
    readonly property var session: engine.session
    readonly property alias foot: foot

    Rectangle {
        x: parent.width + Look.px(12)
        y: Look.px(4)
        width: 1
        height: parent.height - 2 * y
        gradient: Gradient {
            GradientStop {
                position: 0
                color: Qt.alpha(Look.line, 0)
            }
            GradientStop {
                position: 0.12
                color: Look.line
            }
            GradientStop {
                position: 0.88
                color: Look.line
            }
            GradientStop {
                position: 1
                color: Qt.alpha(Look.line, 0)
            }
        }
    }

    Item {
        id: middle
        property bool navArea: true
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: foot.top
        anchors.bottomMargin: Look.px(8)

        GroupIndex {
            anchors.fill: parent
            engine: side.engine
            page: side.page
        }
    }

    Rectangle {
        anchors.bottom: foot.top
        width: parent.width
        height: 1
        color: Look.line
    }

    RowLayout {
        id: foot
        property bool navArea: true
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.leftMargin: Look.px(6)
        height: Look.px(50)
        spacing: Look.px(9)

        Item {
            Layout.preferredWidth: Look.px(36)
            Layout.preferredHeight: Look.px(36)
            Accessible.role: Accessible.Graphic
            Accessible.name: Words.t("Picture of %1", "Foto di %1").arg(side.session.userName)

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
                    text: side.session.userName.charAt(0).toUpperCase()
                    color: "white"
                    font.pixelSize: Look.px(15)
                    font.weight: Font.DemiBold
                    Accessible.ignored: true
                }
            }
            Kirigami.ShadowedImage {
                id: face
                anchors.fill: parent
                visible: status === Image.Ready
                radius: width / 2
                source: side.session.userPicture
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

        Label {
            id: who
            Layout.fillWidth: true
            text: side.session.userName
            font.weight: Font.DemiBold
        }

        Row {
            visible: side.session.canLock || side.session.actions.length > 0
            spacing: Look.px(6)

            RoundButton {
                id: lock
                visible: side.session.canLock
                symbol: "ng:lock"
                text: Words.t("Lock the screen", "Blocca lo schermo")
                onClicked: {
                    side.page.close();
                    side.session.lock();
                }
            }
            RoundButton {
                id: power
                visible: side.session.actions.length > 0
                symbol: "ng:power"
                text: side.session.updatesWaiting ? Words.t("Shut down or log out. Updates are ready", "Spegni o esci. Aggiornamenti pronti") : Words.t("Shut down or log out", "Spegni o esci")
                held: side.page.powerOpen
                Accessible.role: Accessible.ButtonMenu
                onClicked: side.page.togglePower()

                Rectangle {
                    x: parent.width - width - Look.px(1)
                    y: Look.px(1)
                    visible: side.session.updatesWaiting
                    width: Look.px(9)
                    height: width
                    radius: width / 2
                    color: Look.amber
                }
            }
        }
    }
}
