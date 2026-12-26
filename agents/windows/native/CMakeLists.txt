cmake_minimum_required(VERSION 3.24)

project(sentinel_windows_agent VERSION 0.1.0 LANGUAGES CXX)

if(NOT WIN32)
    message(FATAL_ERROR "The SENTINEL-X native Windows agent must be configured on Windows.")
endif()

if(NOT MSVC)
    message(FATAL_ERROR "Use the supported MSVC toolchain from Visual Studio Build Tools.")
endif()

add_library(sentinel_event_contract STATIC src/event_contract.cpp)
target_include_directories(sentinel_event_contract PUBLIC include)
target_compile_features(sentinel_event_contract PUBLIC cxx_std_20)

add_executable(sentinel_windows_agent src/main.cpp)
target_link_libraries(sentinel_windows_agent PRIVATE sentinel_event_contract)
target_compile_definitions(sentinel_windows_agent PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)

if(MSVC)
    target_compile_options(sentinel_windows_agent PRIVATE /W4 /permissive- /EHsc)
endif()

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
