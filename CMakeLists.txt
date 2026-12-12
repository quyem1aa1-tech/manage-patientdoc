cmake_minimum_required(VERSION 3.20)

project(bounded_heap_registry CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

# ==============================================================================
# ADD LIBRARY
# ==============================================================================

add_library(internal_core INTERFACE)
target_include_directories(internal_core INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/internal
)

add_library(api_public INTERFACE)
target_include_directories(api_public INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

add_library(warning_flags INTERFACE)
target_include_directories(warning_flags
                           INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(warning_flags INTERFACE cxx_std_20)
target_compile_options(
    warning_flags
    INTERFACE
        $<$<OR:$<CXX_COMPILER_ID:GNU>,$<CXX_COMPILER_ID:Clang>,$<CXX_COMPILER_ID:AppleClang>>:
        -Wall
        -Wextra
        -Wpedantic
        -Wconversion
        -Wshadow
        -fdiagnostics-color=always
        >
        $<$<CXX_COMPILER_ID:MSVC>:
        /W4
        /permissive-
        >)

# ==============================================================================
# APPS
# ==============================================================================

add_executable(patient_app apps/main.cpp)
target_link_libraries(patient_app PRIVATE warning_flags)

# ==============================================================================
# ADD SUBDIRECTORIES
# ==============================================================================

enable_testing()
add_subdirectory(tests)
add_subdirectory(modules)

# ==============================================================================
# External Dependencies
# ==============================================================================

include(FetchContent)

FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.18.0
)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)
