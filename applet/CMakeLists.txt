# SPDX-FileCopyrightText: 2026 Morzilla
# SPDX-License-Identifier: GPL-2.0-or-later

set(engine ../engine)
set_source_files_properties(Look.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
set_source_files_properties(Navigator.js PROPERTIES QT_QML_SKIP_QMLDIR_ENTRY TRUE)

plasma_add_applet(org.morzilla.ngmenu
    QML_SOURCES
        main.qml
        BestHit.qml
        ConfigGeneral.qml
        DragOut.qml
        Fade.qml
        FadeEffect.qml
        FileCard.qml
        FileMenu.qml
        Glass.qml
        Glyph.qml
        GroupIndex.qml
        Head.qml
        HomePage.qml
        IconButton.qml
        Label.qml
        LetterGrid.qml
        LetterHeading.qml
        LetterPicker.qml
        LineCell.qml
        LinesView.qml
        Look.qml
        MenuData.qml
        MenuPage.qml
        NavButton.qml
        OrderSwitch.qml
        PanelButton.qml
        Pill.qml
        PinnedCell.qml
        PinnedGrid.qml
        PopCard.qml
        PopLine.qml
        PopRow.qml
        PowerCard.qml
        ProgramCard.qml
        ProgramsPage.qml
        RoundButton.qml
        Scroller.qml
        SearchField.qml
        SearchPage.qml
        Selection.qml
        Shine.qml
        SideColumn.qml
        SlimBar.qml
        TextLink.qml
        Thumb.qml
        Tile.qml
        config.qml
        Navigator.js
    CPP_SOURCES
        ${engine}/auroralights.h
        ${engine}/cover.cpp ${engine}/cover.h
        ${engine}/drawings.cpp ${engine}/drawings.h
        ${engine}/filefacts.cpp ${engine}/filefacts.h
        ${engine}/glass.cpp ${engine}/glass.h
        ${engine}/iconlook.cpp ${engine}/iconlook.h
        ${engine}/letters.cpp ${engine}/letters.h
        ${engine}/lines.cpp ${engine}/lines.h
        ${engine}/menuengine.cpp ${engine}/menuengine.h
        ${engine}/open.cpp ${engine}/open.h
        ${engine}/order.cpp ${engine}/order.h
        ${engine}/picture.cpp ${engine}/picture.h
        ${engine}/pinned.cpp ${engine}/pinned.h
        ${engine}/programmenu.cpp ${engine}/programmenu.h
        ${engine}/programs.cpp ${engine}/programs.h
        ${engine}/programtable.cpp ${engine}/programtable.h
        ${engine}/roundwindow.cpp ${engine}/roundwindow.h
        ${engine}/search.cpp ${engine}/search.h
        ${engine}/session.cpp ${engine}/session.h
        ${engine}/settingspages.cpp ${engine}/settingspages.h
        ${engine}/themeaccent.cpp ${engine}/themeaccent.h
        ${engine}/usage.cpp ${engine}/usage.h
        ${engine}/windowshape.cpp ${engine}/windowshape.h
        ${engine}/words.cpp ${engine}/words.h
        ${engine}/worker.cpp ${engine}/worker.h
    RESOURCES
        main.xml
    GENERATE_APPLET_CLASS
)

# (the registration of the QML types includes the headers by their name alone)
target_include_directories(org.morzilla.ngmenu PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/${engine})

file(GLOB ngmenu_icons ${CMAKE_CURRENT_SOURCE_DIR}/../data/icons/*.svg)
qt_add_resources(org.morzilla.ngmenu ngmenu_data
    PREFIX /ngmenu
    BASE ${CMAKE_CURRENT_SOURCE_DIR}/../data
    FILES ${CMAKE_CURRENT_SOURCE_DIR}/../data/programs.json ${ngmenu_icons}
)

target_link_libraries(org.morzilla.ngmenu PRIVATE
    Qt6::DBus
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    KF6::ConfigCore
    KF6::CoreAddons
    KF6::GuiAddons
    KF6::IconThemes
    KF6::KIOCore
    KF6::KIOGui
    KF6::KIOWidgets
    KF6::Notifications
    KF6::Runner
    KF6::Service
    KF6::Svg
    KF6::WindowSystem
    Plasma::Activities
    Plasma::ActivitiesStats
    Plasma::Plasma
    Plasma::PlasmaQuick
    PW::KWorkspace
)
if(AppStreamQt_FOUND)
    target_link_libraries(org.morzilla.ngmenu PRIVATE AppStreamQt)
    target_compile_definitions(org.morzilla.ngmenu PRIVATE HAVE_APPSTREAM)
endif()
