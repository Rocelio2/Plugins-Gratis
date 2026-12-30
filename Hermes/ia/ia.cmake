# La red DeepFilterNet3, dentro del propio programa. Se compila con Rust y se enlaza con target_link_libraries(... hermes_ia)
find_program(CARGO cargo REQUIRED)
set(IA_LIB ${CMAKE_BINARY_DIR}/ia/x86_64-pc-windows-msvc/release/hermes_ia.lib)
if(EXISTS ${CMAKE_CURRENT_LIST_DIR}/Cargo.lock)
    set(IA_FIJA --locked)
endif()
add_custom_command(OUTPUT ${IA_LIB}
    COMMAND ${CMAKE_COMMAND} -E env "RUSTFLAGS=-C target-feature=+crt-static" ${CARGO} build --release ${IA_FIJA}
            --target x86_64-pc-windows-msvc --manifest-path ${CMAKE_CURRENT_LIST_DIR}/Cargo.toml --target-dir ${CMAKE_BINARY_DIR}/ia
    DEPENDS ${CMAKE_CURRENT_LIST_DIR}/Cargo.toml ${CMAKE_CURRENT_LIST_DIR}/src/lib.rs
    VERBATIM)
add_custom_target(hermes_ia_obra DEPENDS ${IA_LIB})
add_library(hermes_ia STATIC IMPORTED GLOBAL)
set_target_properties(hermes_ia PROPERTIES IMPORTED_LOCATION ${IA_LIB}
    INTERFACE_LINK_LIBRARIES "ws2_32;userenv;ntdll;bcrypt;advapi32;dbghelp;synchronization")
add_dependencies(hermes_ia hermes_ia_obra)
