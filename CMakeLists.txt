cmake_minimum_required(VERSION 3.20)

project(graphics_lab VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets LinguistTools)

set(GRAPHICS_LAB_UI_SOURCES
    src/core/GeometryTypes.h
    src/core/TraceTypes.h
    src/core/raster/LineAlgorithms.h
    src/core/raster/LineAlgorithms.cpp
    src/core/raster/CircleAlgorithms.h
    src/core/raster/CircleAlgorithms.cpp
    src/core/raster/EllipseAlgorithms.h
    src/core/raster/EllipseAlgorithms.cpp
    src/core/transform/TransformationAlgorithms.h
    src/core/transform/TransformationAlgorithms.cpp
    src/core/clipping/ClippingAlgorithms.h
    src/core/clipping/ClippingAlgorithms.cpp
    src/app/Localization.h
    src/app/Localization.cpp
    src/app/MainWindow.h
    src/app/MainWindow.cpp
    src/ui/CanvasWidget.h
    src/ui/CanvasWidget.cpp
    src/ui/PlaybackBar.h
    src/ui/PlaybackBar.cpp
    src/ui/workspaces/LineDrawingWorkspace.h
    src/ui/workspaces/LineDrawingWorkspace.cpp
    src/ui/workspaces/CircleDrawingWorkspace.h
    src/ui/workspaces/CircleDrawingWorkspace.cpp
    src/ui/workspaces/EllipseDrawingWorkspace.h
    src/ui/workspaces/EllipseDrawingWorkspace.cpp
    src/ui/workspaces/TransformWorkspace.h
    src/ui/workspaces/TransformWorkspace.cpp
    src/ui/workspaces/ClippingWorkspace.h
    src/ui/workspaces/ClippingWorkspace.cpp
    src/ui/workspaces/DashboardPage.h
    src/ui/workspaces/DashboardPage.cpp
    src/ui/workspaces/LearningPage.h
    src/ui/workspaces/LearningPage.cpp
    src/ui/workspaces/PlaceholderPage.h
    src/ui/workspaces/PlaceholderPage.cpp
)

qt_add_executable(graphics_lab WIN32
    src/main.cpp
    ${GRAPHICS_LAB_UI_SOURCES}
)

target_include_directories(graphics_lab PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

target_link_libraries(graphics_lab PRIVATE
    Qt6::Widgets
)

if(MSVC)
    target_compile_options(graphics_lab PRIVATE /W4 /utf-8)
else()
    target_compile_options(graphics_lab PRIVATE -Wall -Wextra -Wpedantic)
endif()

include(CTest)

if(BUILD_TESTING)
    find_package(Qt6 QUIET COMPONENTS Test)
    if(Qt6Test_FOUND)
        qt_add_executable(tst_smoke
            tests/tst_smoke.cpp
            ${GRAPHICS_LAB_UI_SOURCES}
        )
        target_include_directories(tst_smoke PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/src"
        )
        target_link_libraries(tst_smoke PRIVATE
            Qt6::Widgets
            Qt6::Test
        )
        if(MSVC)
            target_compile_options(tst_smoke PRIVATE /W4 /utf-8)
        else()
            target_compile_options(tst_smoke PRIVATE -Wall -Wextra -Wpedantic)
        endif()
        add_test(NAME smoke COMMAND tst_smoke)
    else()
        message(STATUS "Qt6::Test not found; skipping tst_smoke target.")
    endif()
endif()

set(GRAPHICS_LAB_I18N_TARGETS graphics_lab)
if(TARGET tst_smoke)
    list(APPEND GRAPHICS_LAB_I18N_TARGETS tst_smoke)
endif()

qt_add_translations(
    TARGETS ${GRAPHICS_LAB_I18N_TARGETS}
    SOURCE_TARGETS graphics_lab
    TS_FILES translations/graphics_lab_fa_IR.ts
    RESOURCE_PREFIX "/i18n"
    NO_GENERATE_PLURALS_TS_FILE
    MERGE_QT_TRANSLATIONS
    QT_TRANSLATION_CATALOGS qtbase
)
