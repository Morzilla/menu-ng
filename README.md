<!--
    SPDX-FileCopyrightText: 2026 Morzilla
    SPDX-License-Identifier: GPL-2.0-or-later
-->
# Menu NG

An application menu for KDE Plasma 6: pinned programs, the last files, every program once in plain groups with a
plain description, and one search for programs, files, folders and settings. The first page has the last files, the
last of them as a large cover, and the pinned programs; the groups are on the left, with the user, the lock and the way out under them. It sits beside Kickoff and shares its favourites.

It knows Dolphin NG and Settings NG and uses them where they are installed; without them it opens KDE's own.

Inside each group the programs used most in these days come first, or all of them go by name (in the widget's settings).
The programs can also be in one list by name, A to Z, under their letters: the switch is at the head of the list.
A program that belongs elsewhere is moved with "Move to…" in its menu; the menu remembers it in
`~/.local/state/ngmenustaterc`, also after an update or when the program is installed again.

## Building

Needs Qt 6.8, KDE Frameworks 6.33 and Plasma 6 (development files). AppStreamQt is optional: with it a program can be
uninstalled from its menu.

    cmake -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_INSTALL_PREFIX=/usr
    cmake --build build
    ctest --test-dir build
    sudo cmake --install build

## Where things are

- `applet/`: the widget, its settings and its pages (QML). `MenuPage` holds the views and the keyboard, `Look` the
  colours and measures, `Navigator.js` what the arrow keys reach.
- `engine/`: what the pages show (C++). `MenuEngine` holds all of it. Nothing in it waits: disks and databases are read
  in `worker.h`'s threads, and nothing runs while the menu is closed.
- `data/programs.json`: group, description and colour of the known programs, in Italian and English. Programs that are
  not in it are placed by their categories. To add one, write its desktop file's name in lower case without `.desktop`.
- `data/icons/`: the drawings of the menu itself. They start with `ngmenu-` so that no icon theme takes their place.
- `autotests/`: grouping, folding, matching and the rest of what can be tested without a desktop.

## State

Early: used on one computer (Fedora 45, Plasma 6.8), tested with a pretend session. Logging out, shutting down and
uninstalling a program from the menu have not been tried on a real one yet. Texts are in Italian and English.
