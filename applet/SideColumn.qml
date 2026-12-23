/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// On the left: the places, or the index of the groups while all the programs are listed. At the foot, who is using the
// computer, the lock and the way out.

import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Item {
    id: side

    required property var page
    required property MenuEngine engine
    property bool index: false
    property alias powerButton: power

    Item {
        id: middle
        property bool navArea: true
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: foot.top
        anchors.leftMargin: Look.px(10)
        anchors.rightMargin: Look.px(10)

        Loader {
            anchors.fill: parent
            active: !side.index
            sourceComponent: Places {
                engine: side.engine
                page: side.page
            }
        }
        Loader {
            anchors.fill: parent
            active: side.index
            sourceComponent: GroupIndex {
                engine: side.engine
                page: side.page
            }
        }
    }

    Item {
        id: foot
        property bool navArea: true
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.leftMargin: Look.px(10)
        anchors.rightMargin: Look.px(10)
        anchors.bottomMargin: Look.px(11)
        height: Look.px(48)

        Rectangle {
            width: parent.width
            height: 1
            color: Look.line
        }

        RowLayout {
            anchors.fill: parent
            anchors.topMargin: Look.px(12)
            anchors.leftMargin: Look.px(6)
            spacing: Look.px(7)

            Item {
                Layout.preferredWidth: Look.px(34)
                Layout.preferredHeight: Look.px(34)
                Accessible.role: Accessible.Graphic
                Accessible.name: Words.t("Picture of %1", "Foto di %1").arg(side.engine.session.userName)

                Rectangle {
                    anchors.fill: parent
                    visible: face.status !== Image.Ready
                    radius: width / 2
                    gradient: Gradient {
                        GradientStop {
                            position: 0
                            color: Look.first
                        }
                        GradientStop {
                            position: 1
                            color: Look.second
                        }
                    }
                    Label {
                        anchors.centerIn: parent
                        text: side.engine.session.userName.charAt(0).toUpperCase()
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
                    source: side.engine.session.userPicture
                    fillMode: Image.PreserveAspectCrop
                    asynchronous: true
                    sourceSize.width: 128
                    sourceSize.height: 128
                }
            }
            Label {
                Layout.fillWidth: true
                Layout.leftMargin: Look.px(3)
                text: side.engine.session.userName
                font.weight: Font.DemiBold
            }
            RoundButton {
                id: lock
                visible: side.engine.session.canLock
                symbol: "ng:lock"
                text: Words.t("Lock the screen", "Blocca lo schermo")
                onClicked: {
                    side.page.close();
                    side.engine.session.lock();
                }
            }
            RoundButton {
                id: power
                visible: side.engine.session.actions.length > 0
                symbol: "ng:power"
                text: side.engine.session.updatesWaiting ? Words.t("Shut down or log out. Updates are ready", "Spegni o esci. Aggiornamenti pronti") : Words.t("Shut down or log out", "Spegni o esci")
                held: side.page.powerOpen
                Accessible.role: Accessible.ButtonMenu
                onClicked: side.page.togglePower()

                Rectangle {
                    x: parent.width - width + Look.px(1)
                    y: -Look.px(1)
                    visible: side.engine.session.updatesWaiting
                    width: Look.px(13)
                    height: width
                    radius: width / 2
                    color: Look.popFirst
                    Rectangle {
                        anchors.centerIn: parent
                        width: Look.px(9)
                        height: width
                        radius: width / 2
                        color: Look.amber
                    }
                }
            }
        }
    }
}
