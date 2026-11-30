set(cli_smoke_test
    "${CMAKE_COMMAND}"
    "-DCLI=$<TARGET_FILE:fileunlock_cli>"
)
set(cli_usage "Usage: fileunlock_cli [--help | --version]")

add_test(NAME cli_startup COMMAND ${cli_smoke_test}
    "-DEXPECTED_OUTPUT=${cli_usage}" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli_smoke.cmake")
add_test(NAME cli_help COMMAND ${cli_smoke_test}
    "-DOPTION=--help" "-DEXPECTED_OUTPUT=${cli_usage}" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli_smoke.cmake")
add_test(NAME cli_version COMMAND ${cli_smoke_test}
    "-DOPTION=--version" "-DEXPECTED_OUTPUT=FileUnlock ${PROJECT_VERSION}" -P "${CMAKE_CURRENT_SOURCE_DIR}/cli_smoke.cmake")
