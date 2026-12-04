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
    # The release workflow runs this test against the installed package on each distribution.
    add_executable(release_package_test release_package_test.cpp)
    target_compile_options(release_package_test PRIVATE -fPIC)
    target_include_directories(release_package_test PRIVATE ../renderer)
    target_link_libraries(release_package_test PRIVATE Qt6::Qml)

    add_executable(widget_update_test widget_update_test.cpp
        ../plugin/updatepackage.cpp ../plugin/updaterelease.cpp ../plugin/widgetupdates.cpp ../plugin/widgetupdates.h)
    target_compile_options(widget_update_test PRIVATE -fPIC)
    target_include_directories(widget_update_test PRIVATE ../plugin)
    target_link_libraries(widget_update_test PRIVATE Qt6::Core Qt6::Qml Qt6::Network Qt6::Concurrent LibArchive::LibArchive KF6::CoreAddons)
    add_test(NAME widget_update COMMAND widget_update_test)
endif()

add_executable(frame_protocol_test frame_protocol_test.cpp)
target_include_directories(frame_protocol_test PRIVATE ../renderer)
target_link_libraries(frame_protocol_test PRIVATE Qt6::Core)
add_test(NAME frame_protocol COMMAND frame_protocol_test)

# Use the same relative imports as the installed widget.
set(scene_test_dir "${CMAKE_CURRENT_BINARY_DIR}/scenes")
file(MAKE_DIRECTORY "${scene_test_dir}/ui/engine" "${scene_test_dir}/ui/presets")
file(CREATE_LINK "${PROJECT_BINARY_DIR}/qml" "${scene_test_dir}/qml" SYMBOLIC)
foreach(source IN ITEMS engine/MusicDirector.qml engine/MusicScenes.js presets/Presets.js)
    configure_file("../package/contents/ui/${source}" "${scene_test_dir}/ui/${source}" COPYONLY)
endforeach()
configure_file(music_scenes_test.qml "${scene_test_dir}/scene_test.qml" COPYONLY)
add_executable(music_scenes_test music_scenes_test.cpp)
target_link_libraries(music_scenes_test PRIVATE Qt6::Qml)
add_dependencies(music_scenes_test milkdropaudio)
add_test(NAME music_scenes COMMAND music_scenes_test "${scene_test_dir}/scene_test.qml")
set_tests_properties(music_scenes PROPERTIES TIMEOUT 20)
