cmake_minimum_required(VERSION 3.20)
project(pocket_apa_simulator C CXX)
get_filename_component(sdk "${CMAKE_CURRENT_LIST_DIR}/../../esp32" ABSOLUTE)
set(BUILD_TESTING OFF)
add_subdirectory("${sdk}/simulator" muse)
include("../ui/product.cmake")
pocket_add_face(muse_simulator "${sdk}/simulator/src/main.c")
set_property(SOURCE "${sdk}/components/muse/muse_ui.c" TARGET_DIRECTORY muse_simulator
    APPEND PROPERTY COMPILE_OPTIONS "-include" "${CMAKE_CURRENT_LIST_DIR}/wifi_face.h")
target_compile_definitions(muse_simulator PRIVATE POCKET_DESKTOP=1)
if(NOT EXISTS "${POCKET_RUST_ARCHIVE}")
    message(FATAL_ERROR "Run tools/pocket-apa/simulate.sh to build the host Rust library first")
endif()
target_link_libraries(muse_simulator PRIVATE "${POCKET_RUST_ARCHIVE}")
# Feed the existing Space key and scenario input into the mock when requested.
set_property(SOURCE "${sdk}/simulator/src/main.c" TARGET_DIRECTORY muse_simulator
    APPEND PROPERTY COMPILE_DEFINITIONS muse_state_set_mode=pocket_preview_set_mode)
target_sources(muse_simulator PRIVATE "${CMAKE_CURRENT_LIST_DIR}/live.c")
