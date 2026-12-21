idf_component_register(SRCS "muse_status.c" INCLUDE_DIRS "include" PRIV_REQUIRES muse)

if(NOT CONFIG_IDF_TARGET_ESP32S31)
    message(FATAL_ERROR "The Pocket APA Rust ABI has been checked only for ESP32-S31")
endif()
get_filename_component(crate "${COMPONENT_DIR}/../../.." ABSOLUTE)
set(triple riscv32imafc-unknown-none-elf)
set(cargo_dir "${CMAKE_BINARY_DIR}/cargo")
set(archive "${cargo_dir}/${triple}/release/libpocket_apa.a")
find_program(CARGO cargo REQUIRED)
file(GLOB_RECURSE rust_sources CONFIGURE_DEPENDS "${crate}/src/*.rs")
add_custom_command(OUTPUT "${archive}"
    COMMAND "${CMAKE_COMMAND}" -E env "CARGO_TARGET_DIR=${cargo_dir}"
            "${CARGO}" build --lib --target "${triple}" --release --locked --offline
    WORKING_DIRECTORY "${crate}"
    DEPENDS ${rust_sources} "${crate}/Cargo.toml" "${crate}/Cargo.lock" "${crate}/rust-toolchain.toml"
    VERBATIM)
add_custom_target(pocket_rust_build DEPENDS "${archive}")
add_prebuilt_library(pocket_rust "${archive}")
add_dependencies(pocket_rust pocket_rust_build)
target_link_libraries(${COMPONENT_LIB} PRIVATE pocket_rust)
