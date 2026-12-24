# SPDX-License-Identifier: CC0-1.0
%global commit      43e2afb1e778dd222f15dce6be02cee009577c89
%global shortcommit %(c=%{commit}; echo ${c:0:7})
%global snapdate    202612232241
# snapdate: date and time of the commit (YYYYMMDDHHMM), so that two snapshots of one day sort in order

# One file: a widget with a name of its own (org.morzilla.ngmenu), its pages, drawings and list of programs inside it.
# It goes in Qt's plugin folder, where Plasma finds it at once, beside its own launchers: no folder of its own, no
# QT_PLUGIN_PATH and no script for the session. (The desktop's installer needs one because it installs in the home
# folder.) The package puts it in no panel: whoever wants it chooses it there, and can go back the same way.

# What registers its QML types is a private part of Qt, so the package requires the Qt minor version it was built with.
# When a Fedora moves to a new one, the same sources are built again with the macro qtbuilt set to ".qt6.13" before this
# spec. It must be a fixed text: a value read from the build root changes the source package's name between mock's two
# passes and the build fails.

Name:           menu-ng
Version:        0.1.0^%{snapdate}git%{shortcommit}
Release:        1%{?qtbuilt}%{?dist}
Summary:        An application menu for the Plasma panel, for the NG desktop
License:        GPL-2.0-or-later AND CC0-1.0
URL:            https://github.com/Morzilla/menu-ng
Source0:        %{url}/archive/%{commit}/menu-ng-%{shortcommit}.tar.gz

BuildRequires:  cmake >= 3.22
BuildRequires:  gcc-c++
BuildRequires:  extra-cmake-modules >= 6.20
BuildRequires:  qt6-qtbase-devel >= 6.8
BuildRequires:  qt6-qtdeclarative-devel
BuildRequires:  cmake(KF6Config) >= 6.33
BuildRequires:  cmake(KF6CoreAddons)
BuildRequires:  cmake(KF6GuiAddons)
BuildRequires:  cmake(KF6IconThemes)
BuildRequires:  cmake(KF6KIO)
BuildRequires:  cmake(KF6Notifications)
BuildRequires:  cmake(KF6Runner)
BuildRequires:  cmake(KF6Service)
BuildRequires:  cmake(KF6Svg)
BuildRequires:  cmake(Plasma)
BuildRequires:  cmake(PlasmaQuick)
BuildRequires:  cmake(PlasmaActivities)
BuildRequires:  cmake(PlasmaActivitiesStats)
BuildRequires:  cmake(LibKWorkspace)
# (to find a program in the software centre, and uninstall it)
BuildRequires:  cmake(AppStreamQt) >= 1.0
# (used at run time: Plasma's panel; the module for the favourites, which this menu and Kickoff share; the pages'
# controls; the service that remembers what was used)
Requires:       plasma-desktop
Requires:       plasma-workspace
Requires:       libplasma
Requires:       kf6-kcmutils
Requires:       kf6-kiconthemes >= 6.33
Requires:       kf6-kirigami >= 6.33
Requires:       kf6-ksvg
Requires:       kactivitymanagerd
# (used where they are; without them it opens KDE's own)
Suggests:       dolphin-ng
Suggests:       settings-ng
Enhances:       breeze-ng

%description
Menu NG is an application menu for KDE Plasma's panel: pinned programs, the
last files, every program once in plain groups with a plain description, and
one search for programs, files, folders and settings. It is installed beside
Plasma's own launchers, which stay as they are, and shares Kickoff's
favourites.

To use it: right click on the application menu in the panel, Show Alternatives,
Menu NG. Plasma's own comes back the same way; it is best chosen again before
this package is removed.

%prep
%autosetup -n menu-ng-%{commit}

%build
%cmake -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
%cmake_build

%install
%cmake_install
test -f %{buildroot}%{_qt6_plugindir}/plasma/applets/org.morzilla.ngmenu.so

%check
%ctest

%files
%license LICENSES/*
%doc README.md
%{_qt6_plugindir}/plasma/applets/org.morzilla.ngmenu.so

%changelog
* Thu Dec 24 2026 Morzilla <3956663+Morzilla@users.noreply.github.com> - 0.1.0^202612232241git43e2afb-1
- First package
