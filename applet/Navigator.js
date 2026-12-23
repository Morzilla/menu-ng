/*
    SPDX-FileCopyrightText: 2026 Morzilla

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// Moving with the arrows by where things are: the next button is the nearest one on that side.

.pragma library

// The buttons one can go to, under `root`
function buttons(root) {
    const found = [];
    const walk = item => {
        if (!item.visible || item.opacity === 0) {
            return;
        }
        if (item.navigable === true && item.enabled && !item.owner) {
            found.push(item);
            return;
        }
        for (const child of item.children) {
            walk(child);
        }
    };
    walk(root);
    return found;
}

// In the order they are read
function inOrder(root) {
    const places = buttons(root).map(item => ({item: item, at: item.mapToItem(root, 0, 0)}));
    places.sort((a, b) => Math.abs(a.at.y - b.at.y) > 4 ? a.at.y - b.at.y : a.at.x - b.at.x);
    return places.map(p => p.item);
}

function nearest(from, root, dx, dy) {
    const a = from.mapToItem(root, 0, 0);
    const own = {l: a.x, t: a.y, r: a.x + from.width, b: a.y + from.height};
    let best = null;
    let least = Infinity;
    for (const item of buttons(root)) {
        if (item === from) {
            continue;
        }
        const p = item.mapToItem(root, 0, 0);
        const box = {l: p.x, t: p.y, r: p.x + item.width, b: p.y + item.height};
        let ahead, aside;
        if (dy !== 0) {
            ahead = dy > 0 ? box.t - own.b : own.t - box.b;
            aside = Math.max(0, box.l - own.r, own.l - box.r) + Math.abs(box.l + box.r - own.l - own.r) / 20;
        } else {
            ahead = dx > 0 ? box.l - own.r : own.l - box.r;
            aside = Math.max(0, box.t - own.b, own.t - box.b) * 4 + Math.abs(box.t + box.b - own.t - own.b) / 2;
        }
        // (neighbours may touch or overlap by a hair)
        if (ahead < -3) {
            continue;
        }
        const far = Math.max(0, ahead) + aside * (dy !== 0 ? 0.6 : 1);
        if (far < least) {
            least = far;
            best = item;
        }
    }
    return best;
}

// The areas Tab goes through: what has a `navArea`, with something in it
function areas(root) {
    const found = [];
    const walk = item => {
        if (!item.visible) {
            return;
        }
        if (item.navArea === true) {
            if (buttons(item).length > 0) {
                found.push(item);
            }
            return;
        }
        for (const child of item.children) {
            walk(child);
        }
    };
    walk(root);
    return found;
}

function isInside(item, root) {
    for (let i = item; i; i = i.parent) {
        if (i === root) {
            return true;
        }
    }
    return false;
}

// The nearest parent that has this function
function parentWith(item, name) {
    for (let i = item ? item.parent : null; i; i = i.parent) {
        if (typeof i[name] === "function") {
            return i;
        }
    }
    return null;
}
