execute_process(
    COMMAND "${CLI}" ${OPTION}
    RESULT_VARIABLE result
    OUTPUT_VARIABLE output
    ERROR_VARIABLE error_output
    OUTPUT_STRIP_TRAILING_WHITESPACE
)

if(NOT result STREQUAL "0" OR NOT error_output STREQUAL "")
    message(FATAL_ERROR "FileUnlock ${OPTION} returned '${result}'.\n${error_output}")
endif()

string(REGEX MATCH "^[^\r\n]+" first_line "${output}")
if(NOT first_line STREQUAL EXPECTED_OUTPUT)
    message(FATAL_ERROR "Expected '${EXPECTED_OUTPUT}' as the first line, got:\n${output}")
endif()
