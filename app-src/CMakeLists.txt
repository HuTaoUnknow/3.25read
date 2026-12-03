cmake_minimum_required(VERSION 3.16)

project(Arknights VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 REQUIRED COMPONENTS Widgets Quick Quick3D QuickWidgets Multimedia Network)
find_package(Qt6 REQUIRED COMPONENTS Widgets Quick Quick3D QuickWidgets Multimedia Network)

set(PROJECT_SOURCES
    src/main.cpp
    src/Theme.h
    src/DataStore.h
    src/DataStore.cpp
    src/HexLattice.h
    src/HexTile.h
    src/HexTile.cpp
    src/HexPrismGeometry.h
    src/HexPrismGeometry.cpp
    src/HexInstancing.h
    src/HexInstancing.cpp
    src/MapCamera.h
    src/MapCamera.cpp
    src/HexMapWidget.h
    src/HexMapWidget.cpp
    src/TimelineBar.h
    src/TimelineBar.cpp
    src/StoryFilmstrip.h
    src/StoryFilmstrip.cpp
    src/StoryTimelinePanel.h
    src/StoryTimelinePanel.cpp
    src/OperatorPanel.h
    src/OperatorPanel.cpp
    src/MainWindow.h
    src/MainWindow.cpp
    src/EventStoryPanel.h
    src/EventStoryPanel.cpp
    src/StoryPlayer.h
    src/StoryPlayer.cpp
    src/StoryMusic.h
    src/StoryMusic.cpp
    src/StoryLibrary.h
    src/StoryLibrary.cpp
    src/UpdatePack.h
    src/UpdatePack.cpp
    src/MusicCatalog.h
    src/MusicCatalog.cpp
    src/AssetIndex.h
    src/AssetIndex.cpp
    src/StoryUpdate.h
    src/StoryUpdate.cpp
    src/SettingsPage.h
    src/SettingsPage.cpp
    src/OperatorArtPanel.h
    src/OperatorArtPanel.cpp
    src/OperatorStatsPanel.h
    src/OperatorStatsPanel.cpp
    src/OperatorTrainPage.h
    src/OperatorTrainPage.cpp
    resources.qrc
)

qt_add_executable(Arknights
    MANUAL_FINALIZATION
    ${PROJECT_SOURCES}
)

if(WIN32)
    enable_language(RC)
    set(APP_ICON_PATH_RC "${CMAKE_SOURCE_DIR}/resources/app_icon.ico")
    file(TO_CMAKE_PATH "${APP_ICON_PATH_RC}" APP_ICON_PATH_RC)
    configure_file(
        "${CMAKE_SOURCE_DIR}/resources/app_icon.rc.in"
        "${CMAKE_BINARY_DIR}/app_icon.rc"
        @ONLY
    )
    target_sources(Arknights PRIVATE "${CMAKE_BINARY_DIR}/app_icon.rc")
    set_source_files_properties("${CMAKE_BINARY_DIR}/app_icon.rc" PROPERTIES
        OBJECT_DEPENDS "${CMAKE_SOURCE_DIR}/resources/app_icon.ico"
    )
endif()

target_include_directories(Arknights PRIVATE src)

target_link_libraries(Arknights PRIVATE
    Qt6::Widgets
    Qt6::Quick
    Qt6::Quick3D
    Qt6::QuickWidgets
    Qt6::Multimedia
    Qt6::Network
)

if(MINGW)
    target_compile_options(Arknights PRIVATE -finput-charset=UTF-8 -fexec-charset=UTF-8)
endif()

set_target_properties(Arknights PROPERTIES
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
    OUTPUT_NAME "Arknights"
)

# 把可替换的 JSON 复制到可执行文件旁，后续官方结构化数据可直接覆盖 data/
add_custom_command(TARGET Arknights POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/data"
            "$<TARGET_FILE_DIR:Arknights>/data"
    COMMENT "Copy official data JSON next to the executable"
)

include(GNUInstallDirs)
install(TARGETS Arknights
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(DIRECTORY data DESTINATION ${CMAKE_INSTALL_BINDIR})

qt_finalize_executable(Arknights)
