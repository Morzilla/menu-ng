/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// The colours and the measures of the menu. Everything comes from the colour scheme: its text, its ground and the hue of
// its accent, made lighter or darker until it can be read on the glass.

pragma Singleton

import QtQuick
import org.kde.kirigami as Kirigami

Item {
    id: look

    // The open menu: the colours of the Plasma style are known only to what stands in a window
    property Item around: null

    readonly property color text: around ? around.Kirigami.Theme.textColor : "#eef3fa"
    // (a touch stronger than on the plain grounds the scheme is made for)
    readonly property color ink: dark ? mix(text, Qt.rgba(1, 1, 1, 1), 0.45) : mix(text, Qt.rgba(0.04, 0.09, 0.18, 1), 0.6)
    readonly property color ground: around ? around.Kirigami.Theme.backgroundColor : "#27292d"
    readonly property bool dark: light(text) > light(ground)
    readonly property string family: letters.family

    // The mock-up is drawn for a text of 10 points; with larger letters everything grows with them
    readonly property font letters: around ? around.Kirigami.Theme.defaultFont : Qt.application.font
    readonly property real zoom: Math.min(1.7, Math.max(1, letters.pointSizeF > 0 ? letters.pointSizeF / 10 : letters.pixelSize / 13.3))

    // The accent of the scheme. Plasma's activeTextColor is the plain highlight, too dark for a text on dark glass
    readonly property color base: around ? around.Kirigami.Theme.highlightColor : "#4f7fb0"
    readonly property real hue: Math.max(0, base.hslHue)
    readonly property real strength: base.hslSaturation < 0.08 ? 0 : Math.min(0.72, Math.max(0.5, base.hslSaturation))
    readonly property color accent: readable(Qt.hsla(hue, Math.min(1, strength * (dark ? 2 : 1.5)), dark ? 0.85 : 0.29, 1))
    readonly property color first: Qt.hsla(hue, strength, 0.61, 1)
    readonly property color second: Qt.hsla((hue + 0.12) % 1, strength * 0.9, 0.64, 1)
    readonly property color amber: dark ? "#f0a35e" : "#b45f16"

    // A veil over the glass of the popup: the glass changes with what is behind it, and the small texts must stay
    // readable over a white page too
    readonly property color veil: dark ? Qt.hsla(hue, strength * 1.2, 0.155, 0.66) : Qt.hsla(hue, strength, 0.94, 0.34)
    readonly property color veilEnd: dark ? Qt.hsla((hue + 0.14) % 1, strength * 0.85, 0.17, 0.66) : Qt.hsla((hue + 0.1) % 1, strength, 0.94, 0.34)
    readonly property color soft: mix(ink, ground, dark ? 0.92 : 0.89)
    readonly property color card: dark ? tint(0.115) : Qt.rgba(1, 1, 1, 0.34)
    readonly property color control: dark ? tint(0.14) : Qt.rgba(1, 1, 1, 0.42)
    readonly property color line: dark ? tint(0.15) : Qt.hsla(hue, strength, 0.33, 0.18)
    readonly property color side: dark ? tint(0.10) : Qt.rgba(1, 1, 1, 0.27)
    readonly property color track: dark ? tint(0.22) : Qt.hsla(hue, strength, 0.33, 0.2)
    readonly property color keyGround: dark ? Qt.hsla(hue, strength * 0.8, 0.1, 0.45) : Qt.rgba(1, 1, 1, 0.46)
    readonly property color selectedFirst: dark ? Qt.hsla(hue, strength, 0.49, 0.6) : Qt.alpha(first, 0.42)
    readonly property color selectedSecond: dark ? Qt.hsla((hue + 0.12) % 1, strength * 0.7, 0.53, 0.6) : Qt.alpha(second, 0.4)
    readonly property color selectedEdge: dark ? Qt.hsla(hue, strength > 0 ? 0.9 : 0, 0.87, 0.72) : Qt.hsla(hue, strength, 0.45, 0.62)
    readonly property color ring: Qt.alpha(first, dark ? 0.3 : 0.24)
    // Cards over the page: nearly opaque, or what is under them could be read through them
    readonly property color popFirst: dark ? Qt.hsla(hue, strength * 0.62, 0.285, 0.985) : Qt.hsla(hue, strength, 0.915, 0.985)
    readonly property color popSecond: dark ? Qt.hsla((hue + 0.07) % 1, strength * 0.48, 0.27, 0.985) : Qt.hsla((hue + 0.1) % 1, strength, 0.92, 0.985)
    readonly property color popEdge: dark ? tint(0.34) : Qt.rgba(1, 1, 1, 0.74)
    readonly property color shade: dark ? Qt.rgba(0.02, 0.03, 0.12, 0.5) : Qt.rgba(0.16, 0.2, 0.43, 0.3)

    // "ng:next" is one of our own drawings (data/icons), a plain name one of the icon theme
    function drawing(name: string): var {
        return name.startsWith("ng:") ? Drawings.named(name.slice(3)) : name;
    }

    function programs(n: int): string {
        return n === 1 ? Words.t("1 program", "1 programma") : Words.t("%1 programs", "%1 programmi").arg(n);
    }

    function px(n: real): int {
        return Math.round(n * zoom);
    }

    function tint(alpha: real): color {
        return Qt.hsla(hue, strength > 0 ? 0.95 : 0, 0.88, alpha);
    }

    function mix(a: color, b: color, part: real): color {
        return Qt.rgba(a.r * part + b.r * (1 - part), a.g * part + b.g * (1 - part), a.b * part + b.b * (1 - part), 1);
    }

    function light(c: color): real {
        const line = v => v <= 0.03928 ? v / 12.92 : Math.pow((v + 0.055) / 1.055, 2.4);
        return 0.2126 * line(c.r) + 0.7152 * line(c.g) + 0.0722 * line(c.b);
    }

    // At least 4.5:1 on a card on the glass, even over a white window (a black one, for the light scheme)
    function readable(c: color): color {
        const under = dark ? 0.108 : 0.6;
        for (let i = 0; i < 20; ++i) {
            const l = light(c);
            if ((Math.max(l, under) + 0.05) / (Math.min(l, under) + 0.05) >= 4.6) {
                break;
            }
            c = Qt.hsla(Math.max(0, c.hslHue), c.hslSaturation, Math.min(1, Math.max(0, c.hslLightness + (dark ? 0.03 : -0.03))), 1);
        }
        return c;
    }
}
