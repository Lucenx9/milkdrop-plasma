add_executable(audio_dsp_test audio_dsp_test.cpp ../plugin/audiodsp.cpp)
target_include_directories(audio_dsp_test PRIVATE ../plugin)
add_test(NAME audio_dsp COMMAND audio_dsp_test)

add_executable(preset_browser_test preset_browser_test.cpp ../plugin/presetbrowser.cpp ../plugin/presetcollection.cpp)
target_include_directories(preset_browser_test PRIVATE ../plugin)
target_link_libraries(preset_browser_test PRIVATE Qt6::Qml Qt6::Concurrent)
add_test(NAME preset_browser COMMAND preset_browser_test)
