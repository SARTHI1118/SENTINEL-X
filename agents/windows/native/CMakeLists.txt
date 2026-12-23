cmake_minimum_required(VERSION 3.24)

project(sentinel_windows_agent VERSION 0.1.0 LANGUAGES CXX)

if(NOT WIN32)
    message(FATAL_ERROR "The SENTINEL-X native Windows agent must be configured on Windows.")
endif()

if(NOT MSVC)
    message(FATAL_ERROR "Use the supported MSVC toolchain from Visual Studio Build Tools.")
endif()

add_executable(sentinel_windows_agent src/main.cpp)
target_include_directories(sentinel_windows_agent PRIVATE include)
target_compile_features(sentinel_windows_agent PRIVATE cxx_std_20)
target_compile_definitions(sentinel_windows_agent PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)

if(MSVC)
    target_compile_options(sentinel_windows_agent PRIVATE /W4 /permissive- /EHsc)
endif()

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
