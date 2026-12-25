/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// The head of the menu, the same on every page: a greeting with the day, and the search.

import QtQuick
import QtQuick.Layouts

Item {
    id: head

    required property var page
    required property MenuEngine engine
    readonly property alias field: field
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

        // (on a narrow page the search needs the room more)
        ColumnLayout {
            visible: head.width > Look.px(480)
            Layout.leftMargin: Look.px(4)
            Layout.preferredWidth: Math.min(Look.px(220), Math.ceil(Math.max(greeting.implicitWidth, day.implicitWidth)) + Look.px(8))
            Layout.maximumWidth: Layout.preferredWidth
            spacing: 0

            Label {
                id: greeting
                Layout.fillWidth: true
                text: Words.greeting(head.now)
                font.pixelSize: Look.px(19)
                font.weight: Font.DemiBold
                font.letterSpacing: -0.3
                Accessible.role: Accessible.Heading
                Accessible.name: text + ", " + Words.today(head.now)
            }
            Label {
                id: day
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
    }
}
