/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// The whole menu: the head with the search, the page under it, the groups on the left, and the menus over them. Here is what they
// have in common: where one is, and the keyboard.

import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.ksvg as KSvg
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.plasmoid
import org.kde.plasma.private.kicker as Kicker

import "Navigator.js" as Navigator

FocusScope {
    id: root

    required property MenuEngine engine
    signal closeRequested

    Component.onCompleted: Look.around = root
    Component.onDestruction: if (Look.around === root) {
        Look.around = null;
    }

    // "home" or "all"; while something is typed, the search is over either
    property string view: "home"
    readonly property SearchField field: head.field
    readonly property bool searching: field.text.length > 0
    readonly property bool fieldLive: field.live && !pop
    // What is chosen on the left: "home", a group of the programs, or nothing while searching
    readonly property string group: searching ? "" : view === "home" ? "home" : programsLoader.item?.group ?? ""
    readonly property bool powerOpen: powerLoader.item?.open ?? false
    // The program whose menu is open
    readonly property string fileMenuOf: fileLoader.item?.open ? fileLoader.item.url : ""
    readonly property string menuOf: programLoader.item?.open ? engine.programMenu.program : ""
    readonly property string onlyName: engine.recent.program.length > 0 ? engine.programs.program(engine.recent.program).name ?? "" : ""
    // The menu that is open, and what to go back to when it closes
    property Item pop: null
    property Item before: null
    property bool dragging: dragHelper.dragging

    readonly property real edgeLeft: Math.round(frame.margins.left - Math.max(0, frame.inset.left))
    readonly property real edgeRight: Math.round(frame.margins.right - Math.max(0, frame.inset.right))
    readonly property real edgeTop: Math.round(frame.margins.top - Math.max(0, frame.inset.top))
    readonly property real edgeBottom: Math.round(frame.margins.bottom - Math.max(0, frame.inset.bottom))

    function close() {
        closeRequested();
    }

    function launch(id: string) {
        if (engine.programs.launch(id)) {
            close();
        }
    }

    function openPinned(row: int) {
        close();
        engine.pinned.open(row);
    }

    function goHome() {
        view = "home";
        field.take();
    }

    function goToGroup(group: string) {
        if (group === "home") {
            showFilesOf("");
            homeLoader.item?.toTop();
            return;
        }
        closePop(false);
        // (from another page one is there at once: only inside the list does it glide)
        const glides = view === "all" && !searching;
        field.text = "";
        view = "all";
        programsLoader.item?.goToGroup(group, glides);
        field.take();
    }

    // The home page with the files of one program, or of all
    function showFilesOf(id: string) {
        const wanted = id;
        closePop(false);
        field.text = "";
        view = "home";
        engine.recent.program = wanted;
        engine.recent.limit = wanted.length > 0 ? 12 : 4;
        field.take();
        if (wanted.length > 0) {
            Qt.callLater(() => homeLoader.item?.showFiles());
        }
    }

    function dragOut(url: url, icon: string) {
        dragHelper.startDrag(root, url, icon);
    }

    // The menus -------------------------------------------------------------------------------------------------------

    function place(card: Item, item: Item) {
        const at = item.mapToItem(root, 0, 0);
        const room = Look.px(8);
        card.x = Math.round(Math.max(room, Math.min(at.x + Look.px(1), root.width - card.width - room)));
        // Under the thing, over it when there is no room, or as near as it goes
        card.y = Qt.binding(() => {
            const under = at.y + item.height + room;
            const over = at.y - card.height - room;
            return Math.round(under + card.height <= root.height - room ? under : over >= room ? over : Math.max(room, root.height - card.height - room));
        });
        card.transformOrigin = Item.TopLeft;
    }

    function openPop(card: Item) {
        before = root.Window.activeFocusItem;
        pop = card;
        card.open = true;
        focusFirst(card);
    }

    function focusFirst(card: Item, wanted = null) {
        // (lines just made have no place yet)
        card.arrange();
        const first = wanted ?? card.first ?? Navigator.inOrder(card.area)[0];
        if (first) {
            card.reveal(first);
            first.forceActiveFocus(Qt.PopupFocusReason);
        } else {
            card.forceActiveFocus(Qt.PopupFocusReason);
        }
    }

    function closePop(giveBack = true) {
        waitForFiles.stop(); // (a menu still on its way is not wanted any more either)
        if (!pop) {
            return;
        }
        const was = pop;
        pop = null;
        was.open = false;
        const back = before;
        before = null;
        if (giveBack && back && Navigator.isInside(back, root) && back.visible) {
            back.forceActiveFocus(Qt.PopupFocusReason);
        } else {
            field.take();
        }
    }

    function openMenu(id: string, item: Item) {
        closePop();
        programLoader.active = true;
        engine.programMenu.program = "";
        engine.programMenu.program = id;
        waitForFiles.item = item;
        if (engine.programMenu.files.ready || !engine.recentFilesAllowed) {
            showMenu();
        } else {
            waitForFiles.restart();
        }
    }

    function showMenu() {
        waitForFiles.stop();
        if (!waitForFiles.item || !programLoader.item || pop) {
            return;
        }
        place(programLoader.item, waitForFiles.item);
        openPop(programLoader.item);
    }

    // The last files are read elsewhere: the menu waits for them a moment, not to grow under the pointer
    Timer {
        id: waitForFiles
        property Item item
        interval: 150
        onTriggered: root.showMenu()
    }
    Connections {
        target: root.engine.programMenu.files
        function onReadyChanged() {
            if (waitForFiles.running && root.engine.programMenu.files.ready) {
                root.showMenu();
            }
        }
    }

    function openPinnedMenu(row: int, id: string, name: string, item: Item) {
        if (id.length > 0) {
            openMenu(id, item);
            return;
        }
        // (a file pinned from another menu)
        openFiles(name, () => root.engine.pinned.open(row), null, item);
    }

    function openFileMenu(files: var, row: int, name: string, item: Item) {
        openFiles(name, () => files.open(row), () => files.showInFolder(row), item);
        if (pop) {
            fileLoader.item.url = item.url.toString();
        }
    }

    function openFoundMenu(cell: var, item: Item) {
        openFiles(cell.name, () => root.engine.search.run(cell.key), () => root.engine.search.runAction(cell.key, "showInFolder"), item);
    }

    function openFiles(name: string, openFile: var, showFile: var, item: Item) {
        closePop();
        fileLoader.active = true;
        const card = fileLoader.item;
        card.name = name;
        card.url = "";
        card.openFile = openFile;
        card.showFile = showFile;
        place(card, item);
        openPop(card);
    }

    function runInMenu(id: string) {
        const done = engine.programMenu.run(id);
        closePop();
        if (done) {
            close();
        }
    }

    // The program goes to another group, and one stays where one was: the next one takes its place under the hand
    function moveInMenu(id: string) {
        const list = shownList();
        const key = engine.programMenu.program;
        const wasOn = list !== null && before?.key === key;
        const other = list?.lines.beside(key) ?? "";
        const change = () => engine.programMenu.run(id);
        if (list && !searching) {
            list.changeAround(key, change);
        } else {
            change();
        }
        closePop(!wasOn);
        if (list && other.length > 0 && !searching) {
            if (wasOn) {
                list.go(other);
            } else if (list.currentKey === key) {
                list.currentKey = other;
            }
        }
        programsLoader.item?.checkGroup();
    }

    function togglePower() {
        if (powerOpen) {
            closePop();
            return;
        }
        closePop();
        powerLoader.active = true;
        openPop(powerLoader.item);
    }

    function leave(action: string) {
        close();
        engine.session.run(action);
    }

    // The keyboard ----------------------------------------------------------------------------------------------------

    function focusOn(item: Item) {
        const list = Navigator.parentWith(item, "go");
        if (list && item.key) {
            list.go(item.key);
            return;
        }
        Navigator.parentWith(item, "reveal")?.reveal(item);
        item.forceActiveFocus(Qt.TabFocusReason);
    }

    // A thing of a list that was drawn again while it had the keyboard, or scrolled away and back: with nothing else to
    // go to, the keyboard has fallen to the page itself
    function takeBack(item: Item, list: Item) {
        if (item.key === list.currentKey && !pop && root.Window.activeFocusItem === root) {
            item.forceActiveFocus(Qt.OtherFocusReason);
        }
    }

    function shownList(): Item {
        return (searching ? searchLoader.item?.list : view === "all" ? programsLoader.item?.list : null) ?? null;
    }

    // On the page or in its list: where the arrows go from while the search has the keyboard
    function suggestedButton(): Item {
        return Navigator.buttons(main).find(b => b.suggested) ?? null;
    }

    function current(): Item {
        const item = root.Window.activeFocusItem;
        return item && item.navigable !== undefined ? item : null;
    }

    function move(dx: int, dy: int) {
        const from = current() ?? (field.live ? suggestedButton() : null);
        if (!from) {
            const list = field.live || pop ? null : shownList();
            if (list) {
                if (!list.stepFrom({key: list.currentKey}, dx, dy)) {
                    list.go(list.currentKey);
                }
            } else if (!field.live || dy > 0 || dx > 0) {
                const first = Navigator.inOrder(pop ? pop.area : main)[0];
                if (first) {
                    focusOn(first);
                }
            }
            return;
        }
        const inner = dx > 0 && from.inner?.visible ? from.inner : null;
        if (inner && from.innerFirst) {
            inner.forceActiveFocus(Qt.TabFocusReason);
            return;
        }
        if (from.owner && dx < 0) {
            from.owner.forceActiveFocus(Qt.TabFocusReason);
            return;
        }
        const own = from.owner ?? from;
        const list = Navigator.parentWith(own, "stepFrom");
        if (list && list.stepFrom(own, dx, dy)) {
            return;
        }
        if (pop) {
            if (dx > 0 && from.opensMore) {
                from.click();
                return;
            }
            if (dx < 0 && pop.stepBack?.()) {
                return;
            }
            const next = Navigator.nearest(own, pop.area, dx, dy);
            if (next) {
                focusOn(next);
            } else if (inner) {
                inner.forceActiveFocus(Qt.TabFocusReason);
            } else if (dy !== 0) {
                // round again, as in every menu
                const all = Navigator.inOrder(pop.area);
                focusOn(dy > 0 ? all[0] : all[all.length - 1]);
            }
            return;
        }
        const inMain = Navigator.isInside(own, main);
        let next = null;
        if (list && dy !== 0) {
            // (at the end of a list: not to something of the same list that lies beyond its edge)
            next = dy < 0 ? Navigator.areas(main).filter(a => a !== list).map(a => Navigator.nearest(own, a, dx, dy)).find(b => b) ?? null : null;
        } else if (!list) {
            next = Navigator.nearest(own, inMain ? main : sideColumn, dx, dy);
        }
        if (!next && inner) {
            inner.forceActiveFocus(Qt.TabFocusReason);
            return;
        }
        if (!next && dx < 0 && inMain) {
            // (to the group one is in, not to the one that happens to be at the same height)
            next = Navigator.buttons(sideColumn).find(b => b.held) ?? Navigator.nearest(own, sideColumn, dx, 0);
        } else if (!next && dx > 0 && !inMain) {
            next = backToPage(own);
        }
        if (next) {
            focusOn(next);
        } else if (dy < 0) {
            field.take();
        }
    }

    // From the groups to the page: in a list to the thing chosen there, else to what is at the same height
    function backToPage(own: Item): Item {
        const list = shownList();
        return (list ? list.buttonOf(list.currentKey) : null) ?? Navigator.nearest(own, main, 1, 0);
    }

    function tab(step: int) {
        if (pop) {
            move(0, step);
            return;
        }
        const areas = Navigator.areas(main).concat(Navigator.areas(sideColumn));
        const item = root.Window.activeFocusItem;
        let at = areas.findIndex(a => Navigator.isInside(item, a));
        at += step;
        // (before the first and after the last there is the search field)
        if (field.live && step < 0) {
            at = areas.length - 1;
        }
        if (at < 0 || at >= areas.length) {
            field.take();
            return;
        }
        const area = areas[at];
        if (area.currentKey && typeof area.go === "function") {
            area.go(area.currentKey);
        } else {
            focusOn(area.entrance ?? Navigator.inOrder(area)[0]);
        }
    }

    function back() {
        if (pop) {
            if (!pop.stepBack?.()) {
                closePop();
            }
        } else if (searching) {
            field.text = "";
            field.take();
        } else if (view !== "home") {
            goHome();
        } else if (engine.recent.program.length > 0) {
            showFilesOf("");
        } else {
            close();
        }
    }

    function pressed(event: var) {
        const inField = field.live;
        event.accepted = true;
        switch (event.key) {
        case Qt.Key_Escape:
            back();
            return;
        case Qt.Key_Tab:
            tab(event.modifiers & Qt.ShiftModifier ? -1 : 1);
            return;
        case Qt.Key_Backtab:
            tab(-1);
            return;
        case Qt.Key_Up:
            // (in the search this goes up from what Enter would open; with something written that is the first thing)
            if (!inField || !searching) {
                move(0, -1);
            }
            return;
        case Qt.Key_Down:
            move(0, 1);
            return;
        case Qt.Key_Left:
        case Qt.Key_Right:
            // (with something written, these move in the text)
            if (inField && searching) {
                event.accepted = false;
                return;
            }
            move((event.key === Qt.Key_Right) !== (Application.layoutDirection === Qt.RightToLeft) ? 1 : -1, 0);
            return;
        case Qt.Key_Home:
        case Qt.Key_End:
        case Qt.Key_PageUp:
        case Qt.Key_PageDown: {
            if (pop && (event.key === Qt.Key_Home || event.key === Qt.Key_End)) {
                const all = Navigator.inOrder(pop.area);
                if (all.length > 0) {
                    focusOn(all[event.key === Qt.Key_Home ? 0 : all.length - 1]);
                }
                return;
            }
            const list = pop || (inField && searching && (event.key === Qt.Key_Home || event.key === Qt.Key_End)) ? null : shownList();
            event.accepted = list?.jump(event) ?? false;
            return;
        }
        case Qt.Key_Return:
        case Qt.Key_Enter:
            if (inField) {
                if (searching) {
                    // (after the arrows have moved on, Enter is pressed on that thing and not here)
                    if (searchLoader.item?.enter()) {
                        close();
                    }
                } else {
                    suggestedButton()?.click();
                }
            }
            return;
        case Qt.Key_Menu:
            if (inField) {
                const button = suggestedButton();
                if (button?.hasMenu) {
                    button.menuWanted();
                }
            }
            return;
        }
        // Whatever is typed goes to the search, from anywhere
        if (!inField && (event.key === Qt.Key_Backspace || (event.text.length > 0 && event.text.charCodeAt(0) > 32 && event.text.charCodeAt(0) !== 127 && !(event.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier))))) {
            closePop(false);
            field.take();
            field.input.cursorPosition = field.text.length;
            if (event.key === Qt.Key_Backspace) {
                field.input.remove(field.text.length - 1, field.text.length);
            } else {
                field.input.insert(field.input.cursorPosition, event.text);
            }
            return;
        }
        event.accepted = false;
    }

    Keys.onPressed: event => pressed(event)
    onActiveFocusChanged: if (activeFocus && !root.Window.activeFocusItem?.navigable) {
        field.take();
    }

    // The engine ------------------------------------------------------------------------------------------------------

    Connections {
        target: root.engine
        function onActiveChanged() {
            if (root.engine.active) {
                Look.around = root;
                field.take();
                makeReady.start();
                return;
            }
            // As new for the next time, and light in the meantime
            root.closePop(false);
            field.text = "";
            root.view = "home";
            root.engine.recent.limit = 4;
            message.text = "";
            field.take();
            homeLoader.item?.toTop();
            makeReady.stop();
            programsLoader.active = false;
            searchLoader.active = false;
            programLoader.active = false;
            fileLoader.active = false;
            powerLoader.active = false;
        }
        function onFailed(text) {
            message.text = text;
            hideMessage.restart();
        }
    }
    Connections {
        target: root.engine.search
        function onDone() {
            root.close();
        }
        function onTextRequested(text) {
            field.text = text;
            field.take();
        }
    }
    Binding {
        target: root.engine.search
        property: "text"
        value: field.text
    }
    Connections {
        target: field
        function onTextChanged() {
            waitForFiles.stop();
        }
    }
    onSearchingChanged: if (searching) {
        searchLoader.active = true;
    }
    onViewChanged: {
        waitForFiles.stop();
        if (view === "all") {
            engine.programs.hold();
            // (what is not made yet, now)
            programsLoader.asynchronous = false;
            programsLoader.active = true;
        }
    }

    // The groups are a click away: their page is made a little at a time once the menu has shown itself
    Timer {
        id: makeReady
        interval: 400
        onTriggered: if (!programsLoader.active) {
            programsLoader.asynchronous = true;
            programsLoader.active = true;
        }
    }

    Kicker.DragHelper {
        id: dragHelper
        dragIconSize: Kirigami.Units.iconSizes.medium
    }

    // The page --------------------------------------------------------------------------------------------------------

    KSvg.FrameSvgItem {
        id: frame
        visible: false
        imagePath: Plasmoid.formFactor === PlasmaCore.Types.Planar ? "widgets/background" : "dialogs/background"
    }

    // The window with the round corners of the mock-up. Where Plasma's own shape stays (on the desktop), the light takes that one
    RoundWindow {
        id: roundWindow
        radius: Look.px(30)
        shade: Look.shade
        blur: 48
        drop: 14
    }

    readonly property rect whole: roundWindow.active ? Qt.rect(roundWindow.outline.x - edgeLeft, roundWindow.outline.y - edgeTop, roundWindow.outline.width, roundWindow.outline.height) : Qt.rect(-edgeLeft, -edgeTop, width + edgeLeft + edgeRight, height + edgeTop + edgeBottom)

    GlassLight {
        x: root.whole.x
        y: root.whole.y
        width: root.whole.width
        height: root.whole.height
        // (a round corner larger than the window's would leave a gap, a smaller one would stick out)
        radius: root.corner
        // (the style paints its own ground where the shape is its own: what is missing is added)
        sheet: roundWindow.active ? Look.sheet : Qt.alpha(Look.sheet, Math.max(0, 1 - (1 - Look.cover) / Math.max(0.01, 1 - shape.ground.a)))
        frost: Look.frostWash
        tint: Look.tintWash
        first: Look.lamp
        second: Look.secondLamp
        firstPower: Look.power * ThemeAccent.firstLight
        secondPower: Look.power * ThemeAccent.secondLight
        mirrored: ThemeAccent.accentRight
        grain: Look.grain
        dark: Look.dark
        thickness: ThemeAccent.thickness
        accent: Look.base
        secondAccent: ThemeAccent.second

        // The column of the groups: up to the edges of the window, or a card inside them (SidebarFlush)
        readonly property real gap: ThemeAccent.flush ? 0 : 6
        side: Qt.rect(gap, gap, sideColumn.x + sideColumn.width + Look.px(12) - x - 2 * gap, height - 2 * gap)
        sideRadius: gap > 0 ? Math.max(0, radius - gap) : 0
        sideCover: Look.sideCover
        sideTop: Look.sideTop
        sideFoot: Look.sideFoot
        sideEdge: Look.sideEdge
        relief: ThemeAccent.relief
        reliefTint: Qt.alpha(Look.shine(Look.secondHue, Look.chosenStrength, Look.dark ? 0.66 : 0.52, 1), Look.dark ? 0.16 : 0.13)
    }
    Binding {
        target: Look
        property: "blurred"
        value: !roundWindow.active || roundWindow.blurred
    }
    // The light along its edge
    Rectangle {
        x: root.whole.x
        y: root.whole.y
        width: root.whole.width
        height: root.whole.height
        visible: roundWindow.active
        radius: root.corner
        color: "transparent"
        border.width: 1
        border.color: Look.rim
    }
    readonly property real corner: roundWindow.active ? roundWindow.radius : shape.radius
    WindowShape {
        id: shape
        imagePath: frame.imagePath
    }

    Head {
        id: head
        anchors.left: main.left
        anchors.right: main.right
        y: Look.px(18) - root.edgeTop
        page: root
        engine: root.engine
        onKeyPressed: event => root.pressed(event)
    }

    SideColumn {
        id: sideColumn
        anchors.left: parent.left
        anchors.leftMargin: Look.px(16) - root.edgeLeft
        anchors.top: head.top
        anchors.bottom: parent.bottom
        anchors.bottomMargin: Look.px(12) - root.edgeBottom
        width: Look.px(200)
        page: root
        engine: root.engine
    }

    Item {
        id: main
        anchors.left: sideColumn.right
        anchors.leftMargin: Look.px(24)
        anchors.right: parent.right
        anchors.rightMargin: Look.px(20) - root.edgeRight
        anchors.top: head.bottom
        anchors.topMargin: Look.px(16)
        anchors.bottom: parent.bottom
        anchors.bottomMargin: Look.px(20) - root.edgeBottom

        Item {
            id: pages
            anchors.fill: parent

            Loader {
                id: homeLoader
                anchors.fill: parent
                visible: root.view === "home" && !root.searching
                sourceComponent: HomePage {
                    page: root
                    engine: root.engine
                }
            }
            Loader {
                id: programsLoader
                anchors.fill: parent
                anchors.bottomMargin: -Look.px(12)
                active: false
                visible: root.view === "all" && !root.searching
                sourceComponent: ProgramsPage {
                    page: root
                    engine: root.engine
                }
            }
            Loader {
                id: searchLoader
                anchors.fill: parent
                active: false
                visible: root.searching
                sourceComponent: SearchPage {
                    page: root
                    engine: root.engine
                }
            }
        }

        // Something that could not be done
        Rectangle {
            id: message
            property alias text: words.text
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            width: parent.width
            height: words.implicitHeight + Look.px(22)
            radius: Look.px(16)
            visible: text.length > 0
            color: Look.pop
            border.width: 1
            border.color: Look.popRim

            Glyph {
                id: sign
                x: Look.px(14)
                anchors.verticalCenter: parent.verticalCenter
                symbol: "dialog-warning-symbolic"
                color: Look.amber
            }
            Label {
                id: words
                anchors.left: sign.right
                anchors.leftMargin: Look.px(10)
                anchors.right: parent.right
                anchors.rightMargin: Look.px(14)
                anchors.verticalCenter: parent.verticalCenter
                wrapMode: Text.Wrap
                maximumLineCount: 4
                Accessible.role: Accessible.AlertMessage
                Accessible.name: text
            }
            TapHandler {
                onTapped: message.text = ""
            }
            Timer {
                id: hideMessage
                interval: 8000
                onTriggered: message.text = ""
            }
        }
    }

    MouseArea {
        anchors.fill: parent
        anchors.leftMargin: -root.edgeLeft
        anchors.rightMargin: -root.edgeRight
        anchors.topMargin: -root.edgeTop
        anchors.bottomMargin: -root.edgeBottom
        visible: root.pop !== null
        acceptedButtons: Qt.AllButtons
        hoverEnabled: true
        // (a card that has just turned over may have left the pointer outside)
        onPressed: if (!root.pop?.settling) {
            root.closePop();
        }
        onWheel: wheel => wheel.accepted = true
    }

    Loader {
        id: programLoader
        active: false
        sourceComponent: ProgramCard {
            page: root
            parent: root
        }
    }
    Loader {
        id: fileLoader
        active: false
        sourceComponent: FileMenu {
            page: root
            parent: root
        }
    }
    Loader {
        id: powerLoader
        active: false
        sourceComponent: PowerCard {
            page: root
            parent: root
            // (over its button)
            x: sideColumn.x
            y: sideColumn.y + sideColumn.foot.y - height - Look.px(6)
            transformOrigin: Item.BottomRight
        }
    }
}
