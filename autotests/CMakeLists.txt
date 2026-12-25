# SPDX-FileCopyrightText: 2026 Morzilla
# SPDX-License-Identifier: GPL-2.0-or-later


# Only what thinks and does not touch the session: no panel, no bus, no files of the user
set(engine ${CMAKE_CURRENT_SOURCE_DIR}/../engine)

function(engine_test name)
    ecm_add_test(${name}.cpp ${ARGN} TEST_NAME ${name} LINK_LIBRARIES Qt6::Test Qt6::Gui Qt6::Qml)
    target_include_directories(${name} PRIVATE ${engine})
    target_compile_definitions(${name} PRIVATE TABLE="${CMAKE_CURRENT_SOURCE_DIR}/../data/programs.json")
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;TZ=Europe/Rome;LC_ALL=C.UTF-8")
endfunction()

engine_test(wordstest ${engine}/words.cpp)
engine_test(filefactstest ${engine}/filefacts.cpp ${engine}/words.cpp)
engine_test(programtabletest ${engine}/programtable.cpp ${engine}/words.cpp)
engine_test(linestest ${engine}/lines.cpp ${engine}/lines.h ${engine}/programtable.cpp ${engine}/words.cpp)
engine_test(letterstest ${engine}/letters.cpp ${engine}/lines.cpp ${engine}/lines.h ${engine}/programtable.cpp ${engine}/words.cpp)
engine_test(ordertest ${engine}/order.cpp ${engine}/programtable.cpp ${engine}/words.cpp)
engine_test(windowshapetest ${engine}/windowshape.cpp ${engine}/windowshape.h)
target_link_libraries(windowshapetest KF6::Svg)
engine_test(glasstest ${engine}/glass.cpp ${engine}/glass.h)
target_link_libraries(glasstest Qt6::Quick)
engine_test(roundwindowtest ${engine}/roundwindow.cpp ${engine}/roundwindow.h)
target_link_libraries(roundwindowtest Qt6::Quick KF6::WindowSystem Plasma::Plasma Plasma::PlasmaQuick)
