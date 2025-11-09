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

add_executable(fight_game WIN32 main/main.cpp
        main/mainwindow.cpp
        main/mainwindow.h
        entities/player_entity.cpp
        entities/player_entity.h
        entities/character_definition.cpp
        entities/character_definition.h
        entities/platform_entity.cpp
        entities/platform_entity.h
        scenes/start_scene.cpp
        scenes/start_scene.h
        scenes/settings_scene.cpp
        scenes/settings_scene.h
        scenes/character_select_scene.cpp
        scenes/character_select_scene.h
        systems/player_manager.cpp
        systems/player_manager.h
        systems/combat_system.cpp
        systems/combat_system.h
        common/config_manager.cpp
        common/config_manager.h
        common/game_constants.h
        common/shape_item.h
        resources.qrc
        widgets/health_energy_widget.cpp
        widgets/health_energy_widget.h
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
