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

add_executable(fileunlock_test_file_holder file_holder.cpp)
fileunlock_configure_target(fileunlock_test_file_holder)

add_executable(fileunlock_scanner_tests scanner_tests.cpp)
fileunlock_configure_target(fileunlock_scanner_tests)
target_link_libraries(fileunlock_scanner_tests PRIVATE fileunlock_core)
add_dependencies(fileunlock_scanner_tests fileunlock_test_file_holder)

add_test(NAME scanner_paths COMMAND fileunlock_scanner_tests paths)
add_test(NAME scanner_process COMMAND fileunlock_scanner_tests process
    "$<TARGET_FILE:fileunlock_test_file_holder>")
set_tests_properties(scanner_paths scanner_process PROPERTIES TIMEOUT 90)
