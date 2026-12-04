set(QT_QML_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/qml")
qt_add_qml_module(milkdropaudio
    URI io.github.lucenx9.milkdrop.audio
    VERSION 1.0
    PLUGIN_TARGET milkdropaudio
    SOURCES audioanalyzer.cpp audioanalyzer.h audiodsp.cpp audiodsp.h
            importedview.cpp importedview.h presetcollection.cpp presetcollection.h
            presetbrowser.cpp presetbrowser.h sceneprofiles.cpp sceneprofiles.h
            presetinstaller.cpp presetinstaller.h)
target_link_libraries(milkdropaudio PRIVATE PkgConfig::PipeWire Qt6::Quick Qt6::Concurrent Qt6::Network)
target_include_directories(milkdropaudio PRIVATE "${PROJECT_SOURCE_DIR}/renderer")

if(MILKDROP_IMPORT_PRESETS)
    option(MILKDROP_RELEASE_PACKAGE "Build the plugin for the release installer" OFF)
    if(MILKDROP_RELEASE_PACKAGE)
        target_compile_definitions(milkdropaudio PRIVATE MILKDROP_RELEASE_PACKAGE)
    endif()
    target_sources(milkdropaudio PRIVATE widgetupdates.cpp widgetupdates.h updatepackage.cpp updatepackage.h updaterelease.cpp)
    target_link_libraries(milkdropaudio PRIVATE LibArchive::LibArchive KF6::CoreAddons)
endif()

include(ECMQmlModule)
# The Qt directory import finds the plugin in the same directory as its qmldir file.
ecm_finalize_qml_module(milkdropaudio DESTINATION "${plasmoid_contents}/qml")
