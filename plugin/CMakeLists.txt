set(QT_QML_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/qml")
qt_add_qml_module(milkdropaudio
    URI io.github.lucenx9.milkdrop.audio
    VERSION 1.0
    PLUGIN_TARGET milkdropaudio
    SOURCES audioanalyzer.cpp audioanalyzer.h audiodsp.cpp audiodsp.h)
target_link_libraries(milkdropaudio PRIVATE PkgConfig::PipeWire)

include(ECMQmlModule)
# The Qt directory import finds the plugin in the same directory as its qmldir file.
ecm_finalize_qml_module(milkdropaudio DESTINATION "${plasmoid_contents}/qml")
