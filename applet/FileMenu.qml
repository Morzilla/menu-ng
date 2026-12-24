/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// The small menu of a file: open it, or see where it is.

import QtQuick

PopCard {
    id: card

    property string name
    property string url
    property var openFile: null
    property var showFile: null

    width: Look.px(250)
    title: name

    Label {
        width: parent.width
        height: Look.px(30)
        leftPadding: Look.px(9)
        rightPadding: Look.px(9)
        text: card.name
        elide: Text.ElideMiddle
        font.weight: Font.DemiBold
        Accessible.role: Accessible.Heading
        Accessible.name: text
    }
    PopRow {
        text: Words.t("Open", "Apri")
        symbol: "document-open-symbolic"
        onClicked: {
            card.openFile();
            card.page.close();
        }
    }
    PopRow {
        text: Words.t("Show in the folder", "Mostra nella cartella")
        symbol: "ng:showin"
        onClicked: {
            card.showFile();
            card.page.close();
        }
    }
}
