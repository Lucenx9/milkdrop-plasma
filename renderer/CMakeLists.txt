include(FetchContent)
find_program(CARGO_EXECUTABLE cargo REQUIRED)

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()
FetchContent_Declare(lactea
    URL https://codeload.github.com/M0Rf30/lactea/tar.gz/refs/tags/v0.2.3
    URL_HASH SHA256=5acd2411944f5f44a7bee74d6dd51181dd27f512d3f48b7ff3ca1ccf9ff045e3)
FetchContent_MakeAvailable(lactea)

set(lactea_target_dir "${CMAKE_CURRENT_BINARY_DIR}/cargo")
set(lactea_library "${lactea_target_dir}/release/liblactea_capi.a")
add_custom_target(lactea_build
    COMMAND "${CARGO_EXECUTABLE}" build --release --locked -p lactea-capi
            --target-dir "${lactea_target_dir}"
    WORKING_DIRECTORY "${lactea_SOURCE_DIR}"
    BYPRODUCTS "${lactea_library}"
    COMMENT "Build the Lactea preset engine")
add_library(lactea_capi STATIC IMPORTED)
set_target_properties(lactea_capi PROPERTIES IMPORTED_LOCATION "${lactea_library}")
add_dependencies(lactea_capi lactea_build)

find_package(Threads REQUIRED)
add_executable(milkdrop-preset-renderer main.cpp renderer.cpp collectionimport.cpp presetarchive.cpp embeddedzip.cpp)
# Qt on Arch protects its data symbols. Access them through the global offset table.
target_compile_options(milkdrop-preset-renderer PRIVATE -fPIC)
target_include_directories(milkdrop-preset-renderer PRIVATE "${PROJECT_SOURCE_DIR}/plugin" "${lactea_SOURCE_DIR}/crates/lactea-capi/include")
target_link_libraries(milkdrop-preset-renderer PRIVATE Qt6::Core LibArchive::LibArchive lactea_capi Threads::Threads ${CMAKE_DL_LIBS})
install(TARGETS milkdrop-preset-renderer RUNTIME DESTINATION "${plasmoid_contents}/bin")
install(FILES "${lactea_SOURCE_DIR}/LICENSE-MIT" "${lactea_SOURCE_DIR}/THIRD_PARTY_NOTICES.md"
        DESTINATION "${plasmoid_contents}/licenses/lactea")
