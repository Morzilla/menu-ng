# SPDX-FileCopyrightText: 2026 Morzilla
# SPDX-License-Identifier: GPL-2.0-or-later

cmake_minimum_required(VERSION 3.22)
project(menu-ng VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(ECM 6.20 REQUIRED NO_MODULE)
set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH})

include(KDEInstallDirs)
include(KDECMakeSettings)
include(KDECompilerSettings NO_POLICY_SCOPE)
include(ECMAddTests)
include(FeatureSummary)

find_package(Qt6 6.8 REQUIRED COMPONENTS Core DBus Gui Qml Quick Widgets)
find_package(KF6 6.33 REQUIRED COMPONENTS Config CoreAddons GuiAddons IconThemes KIO Notifications Runner Service Svg WindowSystem)
find_package(Plasma REQUIRED)
find_package(PlasmaQuick REQUIRED)
find_package(PlasmaActivities REQUIRED)
find_package(PlasmaActivitiesStats REQUIRED)
find_package(LibKWorkspace REQUIRED)
find_package(AppStreamQt 1.0)
set_package_properties(AppStreamQt PROPERTIES TYPE OPTIONAL PURPOSE "Finding a program in the software centre, to uninstall it")

add_subdirectory(applet)
if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    add_subdirectory(autotests)
endif()

feature_summary(WHAT ALL FATAL_ON_MISSING_REQUIRED_PACKAGES)
