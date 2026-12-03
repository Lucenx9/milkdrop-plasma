add_executable(audio_dsp_test audio_dsp_test.cpp ../plugin/audiodsp.cpp)
target_include_directories(audio_dsp_test PRIVATE ../plugin)
add_test(NAME audio_dsp COMMAND audio_dsp_test)
