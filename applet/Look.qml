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
    readonly property color ink: dark ? mix(text, Qt.rgba(1, 1, 1, 1), 0.35) : mix(text, Qt.rgba(0.04, 0.09, 0.18, 1), 0.6)
    readonly property color ground: around ? around.Kirigami.Theme.backgroundColor : "#27292d"
    readonly property bool dark: light(text) > light(ground)
    readonly property string family: letters.family

    // The mock-up is drawn for a text of 10 points; with larger letters everything grows with them
    readonly property font letters: around ? around.Kirigami.Theme.defaultFont : Qt.application.font
    readonly property real zoom: Math.min(1.7, Math.max(1, letters.pointSizeF > 0 ? letters.pointSizeF / 10 : letters.pixelSize / 13.3))

    // The accent of the scheme. Plasma's activeTextColor is the plain highlight, too dark for a text on dark glass
    readonly property color base: around ? around.Kirigami.Theme.highlightColor : "#4f7fb0"
    readonly property real hue: hueOf(base)
    readonly property bool grey: base.hslSaturation < 0.15
    readonly property real strength: grey ? 0 : Math.min(0.72, Math.max(0.5, base.hslSaturation))
    readonly property color accent: readable(Qt.hsla(hue, Math.min(1, strength * (dark ? 2 : 1.5)), dark ? 0.86 : 0.33, 1))
    readonly property color first: firstOf(base)
    readonly property color second: secondOf(base)
    readonly property color amber: dark ? "#f4ad6b" : "#b85f14"

    // The glass (see glass.h) wears the accent as Breeze NG's panel and windows do. The ground is the tint of the panel
    // (panelTint in ng/kirigami-platform/plugin.cpp: the same hues and saturations), over it are the lights of the windows
    // (Helper::renderAuroraLightsNow). On dark glass both are deeper than there, or the small texts could not be read over
    // a white window, and equally bright whatever the accent: a yellow or a green of the same lightness as a blue has
    // twice its light
    readonly property color veil: dark ? lit(hue + 0.035, tint(0.44), 0.05, 0.9) : shine(hue + 0.035, tint(0.58), 0.885, 0.8)
    readonly property color veilEnd: dark ? lit(otherHue(hue, 0.1), tint(0.36), 0.05, 0.9) : shine(otherHue(hue, 0.1), tint(0.52), 0.885, 0.8)
    readonly property real lightStrength: grey ? base.hslSaturation : Math.min(0.95, Math.max(0.6, base.hslSaturation * 1.4))
    // (the windows take the second colour for their light also when it is close to the accent)
    readonly property real glowHue: ThemeAccent.secondHue >= 0 ? ThemeAccent.secondHue : hue + 0.17
    readonly property color sky: dark ? lit(hue, lightStrength, 0.27, 0.26) : shine(hue, lightStrength, 0.76, 0.42)
    readonly property color glow: dark ? lit(glowHue, lightStrength, 0.27, 0.18) : shine(glowHue, lightStrength, 0.78, 0.34)
    readonly property color dusk: dark ? lit(hue, lightStrength, 0.27, 0.16) : shine(hue, lightStrength, 0.76, 0.3)

    readonly property color soft: dark ? mix(ink, shine(hue, tint(0.45), 0.8, 1), 0.7) : mix(ink, shine(hue, tint(0.3), 0.5, 1), 0.75)
    // A tray of glass: its top, its foot, its rim, and the light on its upper edge. On light glass it is frost, white with
    // a tenth of the accent in it
    readonly property color frost: mix(Qt.rgba(1, 1, 1, 1), shine(hue, chosenStrength, 0.52, 1), 0.9)
    readonly property color trayTop: dark ? pale(0.07) : Qt.alpha(frost, 0.42)
    readonly property color trayFoot: dark ? pale(0.035) : Qt.alpha(frost, 0.26)
    readonly property color rim: dark ? pale(0.2) : Qt.alpha(frost, 0.66)
    readonly property color lip: dark ? Qt.rgba(1, 1, 1, 0.22) : Qt.rgba(1, 1, 1, 0.5)
    readonly property color control: dark ? pale(0.07) : Qt.alpha(frost, 0.4)
    readonly property color hover: dark ? pale(0.09) : shine(hue, chosenStrength, 0.52, 0.12)
    readonly property color line: dark ? pale(0.14) : shine(hue, tint(0.4), 0.36, 0.18)
    readonly property color keyGround: dark ? lit(hue + 0.035, tint(0.5), 0.012, 0.4) : Qt.alpha(frost, 0.5)
    // What is chosen, or what Enter opens: from the accent to the second colour across it, as Breeze NG paints every
    // selection (Helper::auroraSelection and auroraSecondOf in its breezehelper.cpp). On dark glass it can
    // only be a little lighter than its ground, or its text could not be read over a white window: a thin rim helps. With
    // the keyboard on it, it has a stronger edge
    readonly property real chosenStrength: fillOf(base)
    readonly property real secondHue: otherHue(hue, 0.17)
    readonly property color chosen: chosenOf(hue)
    readonly property color chosenEnd: chosenOf(secondHue)
    // (a pill that is on lies among others that are brighter than the ground: on light glass it needs more than a shade)
    readonly property color pillOn: dark ? chosen : Qt.hsla(hue, chosenStrength, 0.62, 0.4)
    readonly property color pillOnEnd: dark ? chosenEnd : Qt.hsla(secondHue, chosenStrength, 0.62, 0.4)
    readonly property color chosenRim: dark ? pale(0.2) : Qt.alpha(frost, 0.4)
    readonly property color chosenEdge: Qt.alpha(accent, dark ? 0.85 : 0.75)
    // Cards over the page: nearly opaque, or what is under them could be read through them
    readonly property color popFirst: dark ? lit(hue + 0.035, tint(0.44), 0.055, 0.985) : shine(hue + 0.035, tint(0.58), 0.925, 0.985)
    readonly property color popSecond: dark ? lit(otherHue(hue, 0.1), tint(0.36), 0.05, 0.985) : shine(otherHue(hue, 0.1), tint(0.52), 0.915, 0.985)
    readonly property color shade: shine(hue, tint(0.5), dark ? 0.05 : 0.28, dark ? 0.5 : 0.3)
    readonly property color drop: shine(hue, tint(0.5), dark ? 0.05 : 0.32, dark ? 0.42 : 0.24)
    // Under a text in white: the user's first letter, what Enter does
    readonly property color plateFirst: lit(hue, chosenStrength, 0.15, 1)
    readonly property color plateSecond: lit(secondHue, chosenStrength, 0.15, 1)

    // The ground of the large cover of a file, the light in its corner, and the dark under the name
    readonly property color coverFirst: lit(hue, tint(0.83), 0.36, 1)
    readonly property color coverLast: lit(secondHue, tint(0.57), 0.32, 1)
    readonly property color coverMiddle: mix(coverFirst, coverLast, 0.5)
    readonly property color coverLight: shine(hue + 0.49, tint(1), 0.81, 1)
    readonly property color coverShade: lit(otherHue(hue, 0.1), tint(0.56), 0.032, 1)
    readonly property color coverChip: lit(hue + 0.035, tint(0.41), 0.032, 0.7)
    readonly property color coverText: shine(hue, tint(0.7), 0.93, 1)

    // The hue of the other end of a gradient: the second colour of Breeze NG's settings, or, if none was chosen or it is so
    // close to the accent that no gradient would show, the one `next` to it (Helper::auroraSecondHue)
    function otherHue(hue: real, next: real): real {
        const apart = Math.abs(ThemeAccent.secondHue - hue);
        return ThemeAccent.secondHue >= 0 && Math.min(apart, 1 - apart) > 0.05 ? ThemeAccent.secondHue : (hue + next) % 1;
    }

    // A grey accent makes a grey glass
    function tint(saturation: real): real {
        return grey ? Math.min(saturation, 0.06) : saturation;
    }

    function shine(hue: real, saturation: real, lightness: real, alpha: real): color {
        return Qt.hsla(hue % 1, saturation, lightness, alpha);
    }

    // The colour of that hue which is as bright to the eye as asked (its luminance, as light() gives it)
    function lit(hue: real, saturation: real, bright: real, alpha: real): color {
        let low = 0;
        let high = 1;
        for (let i = 0; i < 12; ++i) {
            const middle = (low + high) / 2;
            if (light(Qt.hsla(hue % 1, saturation, middle, 1)) < bright) {
                low = middle;
            } else {
                high = middle;
            }
        }
        return Qt.hsla(hue % 1, saturation, low, alpha);
    }

    // A breath of light on dark glass
    function pale(alpha: real): color {
        return shine(hue, chosenStrength, 0.92, alpha);
    }

    function chosenOf(hue: real): color {
        return dark ? lit(hue, chosenStrength, 0.21, ThemeAccent.full ? 0.52 : 0.42) : Qt.hsla(hue, chosenStrength, 0.52, ThemeAccent.full ? 0.38 : 0.26);
    }

    function hueOf(base: color): real {
        return base.hslHue < 0 ? 0.58 : base.hslHue;
    }
    function fillOf(base: color): real {
        return base.hslSaturation < 0.15 ? base.hslSaturation : Math.min(0.9, Math.max(0.55, base.hslSaturation * 1.3));
    }

    // The two ends of a gradient in the accent, with white drawings on it. (The button in the panel asks for its own: there
    // the colours are others)
    function firstOf(base: color): color {
        return lit(hueOf(base), fillOf(base), 0.27, 1);
    }
    function secondOf(base: color): color {
        return lit(otherHue(hueOf(base), 0.17), fillOf(base), 0.27, 1);
    }

    // The tile behind the drawing of a program: the many colours of the table come together in a few calm families, each a
    // gradient, so that ten programs side by side are one picture and not ten
    function tones(tint: color): var {
        const h = tint.hslHue * 360;
        if (tint.hslSaturation < 0.3 || h < 0) {
            return [Qt.hsla(0.625, 0.33, 0.65, 1), Qt.hsla(0.63, 0.29, 0.44, 1)]; // slate
        }
        if (h < 60 || h >= 340) {
            return [Qt.hsla(0.045, 0.78, 0.67, 1), Qt.hsla(0.983, 0.5, 0.54, 1)]; // coral
        }
        if (h < 195) {
            return [Qt.hsla(0.49, 0.42, 0.59, 1), Qt.hsla(0.54, 0.48, 0.42, 1)]; // sea
        }
        if (h < 222) {
            return [Qt.hsla(0.57, 0.8, 0.65, 1), Qt.hsla(0.603, 0.59, 0.51, 1)]; // azure
        }
        if (h < 300) {
            return [Qt.hsla(0.689, 0.8, 0.75, 1), Qt.hsla(0.694, 0.5, 0.54, 1)]; // violet
        }
        return [Qt.hsla(0.87, 0.55, 0.72, 1), Qt.hsla(0.84, 0.36, 0.5, 1)]; // orchid
    }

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

    function mix(a: color, b: color, part: real): color {
        return Qt.rgba(a.r * part + b.r * (1 - part), a.g * part + b.g * (1 - part), a.b * part + b.b * (1 - part), 1);
    }

    // One colour of glass laid on another
    function over(top: color, under: color): color {
        const a = top.a + under.a * (1 - top.a);
        const part = (t, u) => a > 0 ? (t * top.a + u * under.a * (1 - top.a)) / a : 0;
        return Qt.rgba(part(top.r, under.r), part(top.g, under.g), part(top.b, under.b), a);
    }

    function light(c: color): real {
        const line = v => v <= 0.03928 ? v / 12.92 : Math.pow((v + 0.055) / 1.055, 2.4);
        return 0.2126 * line(c.r) + 0.7152 * line(c.g) + 0.0722 * line(c.b);
    }

    // At least 4.5:1 on the glass and on a tray, even over a white window (a black one, for the light scheme)
    function readable(c: color): color {
        const under = dark ? 0.13 : 0.45;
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
