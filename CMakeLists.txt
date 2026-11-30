cmake_minimum_required(VERSION 3.25)
project(FileUnlock VERSION 0.1.0 LANGUAGES CXX)

if(NOT WIN32 OR NOT CMAKE_CXX_COMPILER_ID STREQUAL "MSVC"
   OR NOT CMAKE_CXX_COMPILER_ARCHITECTURE_ID STREQUAL "x64")
    message(FATAL_ERROR "FileUnlock requires MSVC targeting Windows x64.")
endif()

add_library(fileunlock_core STATIC
    src/core/version.cpp
    src/windows/restart_manager_scanner.cpp
)
target_include_directories(fileunlock_core PUBLIC include)
target_compile_features(fileunlock_core PUBLIC cxx_std_23)
target_compile_definitions(fileunlock_core PRIVATE FILEUNLOCK_VERSION="${PROJECT_VERSION}")
target_link_libraries(fileunlock_core PRIVATE Rstrtmgr)

add_executable(fileunlock_cli src/cli/main.cpp)
target_link_libraries(fileunlock_cli PRIVATE fileunlock_core)

function(fileunlock_configure_target target)
    set_target_properties(${target} PROPERTIES
        CXX_STANDARD 23
        CXX_STANDARD_REQUIRED YES
        CXX_EXTENSIONS NO
        MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
    )
    target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8)
    target_compile_definitions(${target} PRIVATE UNICODE _UNICODE)
endfunction()

fileunlock_configure_target(fileunlock_core)
fileunlock_configure_target(fileunlock_cli)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
