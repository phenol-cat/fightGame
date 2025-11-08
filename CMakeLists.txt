cmake_minimum_required(VERSION 3.28)
project(fight_game)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_PREFIX_PATH "D:/Qt/6.9.3/mingw_64")

set(CMAKE_WIN32_EXECUTABLE ON)

find_package(Qt6 COMPONENTS
        Core
        Gui
        Widgets
        REQUIRED)

add_executable(fight_game WIN32 main.cpp
        scene_and_view/mainwindow.cpp
        scene_and_view/mainwindow.h
        player/player.cpp
        player/player.h
        player/character.cpp
        player/character.h
        platform/platform.cpp
        platform/platform.h
        scene_and_view/start_scene.cpp
        scene_and_view/start_scene.h
        scene_and_view/settings_scene.cpp
        scene_and_view/settings_scene.h
        scene_and_view/character_select_scene.cpp
        scene_and_view/character_select_scene.h
        player/player_manager.cpp
        player/player_manager.h
        player/attack_manager.cpp
        player/attack_manager.h
        config_manager.cpp
        config_manager.h
        game_constants.h
        shape_item.h
        resources.qrc
        scene_and_view/health_energy_widget.cpp
        scene_and_view/health_energy_widget.h
        )

qt_add_resources(fight_game RESOURCES
    FILES
        assets/background1.png
        assets/background2.png
        assets/background3.png
)

target_link_libraries(fight_game
        Qt::Core
        Qt::Gui
        Qt::Widgets
)
target_include_directories(fight_game PRIVATE
        ${CMAKE_SOURCE_DIR}/platform
        ${CMAKE_SOURCE_DIR}/player
        ${CMAKE_SOURCE_DIR}/scene_and_view
        ${CMAKE_SOURCE_DIR}  # 用于 game_constants.h
)


if (WIN32 AND NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(DEBUG_SUFFIX)
    if (MSVC AND CMAKE_BUILD_TYPE MATCHES "Debug")
        set(DEBUG_SUFFIX "d")
    endif ()
    set(QT_INSTALL_PATH "${CMAKE_PREFIX_PATH}")
    if (NOT EXISTS "${QT_INSTALL_PATH}/bin")
        set(QT_INSTALL_PATH "${QT_INSTALL_PATH}/..")
        if (NOT EXISTS "${QT_INSTALL_PATH}/bin")
            set(QT_INSTALL_PATH "${QT_INSTALL_PATH}/..")
        endif ()
    endif ()
    if (EXISTS "${QT_INSTALL_PATH}/plugins/platforms/qwindows${DEBUG_SUFFIX}.dll")
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E make_directory
                "$<TARGET_FILE_DIR:${PROJECT_NAME}>/plugins/platforms/")
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy
                "${QT_INSTALL_PATH}/plugins/platforms/qwindows${DEBUG_SUFFIX}.dll"
                "$<TARGET_FILE_DIR:${PROJECT_NAME}>/plugins/platforms/")
    endif ()
    foreach (QT_LIB Core Gui Widgets)
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy
                "${QT_INSTALL_PATH}/bin/Qt6${QT_LIB}${DEBUG_SUFFIX}.dll"
                "$<TARGET_FILE_DIR:${PROJECT_NAME}>")
    endforeach (QT_LIB)
endif ()
