cmake_minimum_required(VERSION 3.22)
project(milkdrop-plasma VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Qml Quick Concurrent Network ShaderTools)
qt_standard_project_setup(REQUIRES 6.8)

find_package(ECM 6 REQUIRED NO_MODULE)
list(APPEND CMAKE_MODULE_PATH ${ECM_MODULE_PATH})
include(KDEInstallDirs)
find_package(KF6 6 REQUIRED COMPONENTS Package CoreAddons)
find_package(Plasma 6.3 REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(PipeWire REQUIRED IMPORTED_TARGET libpipewire-0.3>=1.4)

plasma_install_package(package io.github.lucenx9.milkdrop)
install(FILES assets/icon.svg
        DESTINATION "${KDE_INSTALL_ICONDIR}/hicolor/scalable/apps"
        RENAME io.github.lucenx9.milkdrop.svg)
foreach(size IN ITEMS 16 22 24)
    install(FILES package/contents/images/milkdrop-small.svg
            DESTINATION "${KDE_INSTALL_ICONDIR}/hicolor/${size}x${size}/apps"
            RENAME io.github.lucenx9.milkdrop.svg)
endforeach()
set(plasmoid_contents "${PLASMA_DATA_INSTALL_DIR}/plasmoids/io.github.lucenx9.milkdrop/contents")
option(MILKDROP_IMPORT_PRESETS "Build the renderer for imported MilkDrop presets" ON)
if(MILKDROP_IMPORT_PRESETS)
    find_package(LibArchive REQUIRED)
    add_subdirectory(renderer)
endif()
add_subdirectory(plugin)

file(GLOB shader_sources CONFIGURE_DEPENDS
    "package/contents/shaders/*.vert" "package/contents/shaders/*.frag")
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/shaders")
set(shader_bundles)
foreach(shader IN LISTS shader_sources)
    get_filename_component(name "${shader}" NAME)
    set(bundle "${CMAKE_CURRENT_BINARY_DIR}/shaders/${name}.qsb")
    add_custom_command(OUTPUT "${bundle}"
        COMMAND Qt6::qsb --glsl "100es,120,150" --hlsl 50 --msl 12 -o "${bundle}" "${shader}"
        DEPENDS "${shader}" Qt6::qsb
        VERBATIM)
    list(APPEND shader_bundles "${bundle}")
endforeach()
add_custom_target(milkdrop_shaders ALL DEPENDS ${shader_bundles})
if(shader_bundles)
    install(FILES ${shader_bundles} DESTINATION "${plasmoid_contents}/shaders")
endif()

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
