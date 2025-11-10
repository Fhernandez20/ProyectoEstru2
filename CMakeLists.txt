cmake_minimum_required(VERSION 3.19)
project(ProyectoEstru2 LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Multimedia MultimediaWidgets)

qt_standard_project_setup()

qt_add_resources(RESOURCES
    resources/resources.qrc
)

qt_add_executable(ProyectoEstru2
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h


    mainwindow.ui
    ${RESOURCES}
    background.h background.cpp
    gamescene.h gamescene.cpp
    gameview.h gameview.cpp
    robot.h robot.cpp
    spaceship.h spaceship.cpp
    screen.h
    level1_screen.h level1_screen.cpp
    level2_screen.h level2_screen.cpp
    door.h
    door.cpp
    level_arte_screen.h level_arte_screen.cpp
    level_politica_screen.h level_politica_screen.cpp
    level_map_screen.h level_map_screen.cpp
    game_theme.h game_theme.cpp
    invader.h invader.cpp
    level_ciencia_screen.h level_ciencia_screen.cpp
    level_historia_screen.h level_historia_screen.cpp
    level3_screen.h level3_screen.cpp
    team_select_screen.h team_select_screen.cpp
    level4_screen.h level4_screen.cpp
    hallway_screen.h hallway_screen.cpp
    classroom_screen.h classroom_screen.cpp
    DescartesNPC.h
    kant.h
    laboratorio_screen.h laboratorio_screen.cpp
    result_screen.h result_screen.cpp



)

target_link_libraries(ProyectoEstru2
    PRIVATE
        Qt::Core
        Qt::Gui
        Qt::Widgets
        Qt::Multimedia
        Qt::MultimediaWidgets
)

include(GNUInstallDirs)

install(TARGETS ProyectoEstru2
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET ProyectoEstru2
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
