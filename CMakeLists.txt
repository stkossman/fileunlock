cmake_minimum_required(VERSION 3.25)
project(FileUnlock VERSION 0.1.0 LANGUAGES CXX)

if(NOT WIN32 OR NOT CMAKE_CXX_COMPILER_ID STREQUAL "MSVC"
   OR NOT CMAKE_CXX_COMPILER_ARCHITECTURE_ID STREQUAL "x64")
    message(FATAL_ERROR "FileUnlock requires MSVC targeting Windows x64.")
endif()

add_library(fileunlock_core STATIC src/core/version.cpp)
target_include_directories(fileunlock_core PUBLIC include)
target_compile_definitions(fileunlock_core PRIVATE FILEUNLOCK_VERSION="${PROJECT_VERSION}")

add_executable(fileunlock_cli src/cli/main.cpp)
target_link_libraries(fileunlock_cli PRIVATE fileunlock_core)

foreach(target IN ITEMS fileunlock_core fileunlock_cli)
    set_target_properties(${target} PROPERTIES
        CXX_STANDARD 23
        CXX_STANDARD_REQUIRED YES
        CXX_EXTENSIONS NO
        MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
    )
    target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8)
    target_compile_definitions(${target} PRIVATE UNICODE _UNICODE)
endforeach()

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
