add_executable(audio_dsp_test audio_dsp_test.cpp ../plugin/audiodsp.cpp)
target_include_directories(audio_dsp_test PRIVATE ../plugin)
add_test(NAME audio_dsp COMMAND audio_dsp_test)

add_executable(preset_browser_test preset_browser_test.cpp ../plugin/presetbrowser.cpp ../plugin/presetcollection.cpp)
target_include_directories(preset_browser_test PRIVATE ../plugin)
target_link_libraries(preset_browser_test PRIVATE Qt6::Qml Qt6::Concurrent)
add_test(NAME preset_browser COMMAND preset_browser_test)

add_executable(preset_installer_test preset_installer_test.cpp
    ../plugin/presetinstaller.cpp ../plugin/presetinstaller.h ../plugin/presetcollection.cpp)
target_include_directories(preset_installer_test PRIVATE ../plugin ../renderer)
target_link_libraries(preset_installer_test PRIVATE Qt6::Qml Qt6::Concurrent Qt6::Network)
add_test(NAME preset_installer COMMAND preset_installer_test)

if(MILKDROP_IMPORT_PRESETS)
    add_executable(widget_update_test widget_update_test.cpp
        ../plugin/updatepackage.cpp ../plugin/updaterelease.cpp ../plugin/widgetupdates.cpp ../plugin/widgetupdates.h)
    target_include_directories(widget_update_test PRIVATE ../plugin)
    target_link_libraries(widget_update_test PRIVATE Qt6::Core Qt6::Qml Qt6::Network Qt6::Concurrent LibArchive::LibArchive)
    add_test(NAME widget_update COMMAND widget_update_test)
endif()

add_executable(frame_protocol_test frame_protocol_test.cpp)
target_include_directories(frame_protocol_test PRIVATE ../renderer)
target_link_libraries(frame_protocol_test PRIVATE Qt6::Core)
add_test(NAME frame_protocol COMMAND frame_protocol_test)
