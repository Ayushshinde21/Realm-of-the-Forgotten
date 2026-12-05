cmake_minimum_required(VERSION 3.16)
project(VeggieQuestCpp VERSION 1.0.0 LANGUAGES CXX)

option(VEGGIEQUEST_BUILD_GRAPHICS "Build the SFML graphical game" ON)
option(VEGGIEQUEST_BUILD_TESTS "Build the C++ core tests" ON)

add_library(veggiequest_core
    src/Player.cpp
    src/Enemy.cpp
    src/Level.cpp
    src/SaveSystem.cpp
)
target_include_directories(veggiequest_core PUBLIC include)
target_compile_features(veggiequest_core PUBLIC cxx_std_17)

if(MSVC)
    target_compile_options(veggiequest_core PRIVATE /W4 /permissive-)
else()
    target_compile_options(veggiequest_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(VEGGIEQUEST_BUILD_GRAPHICS)
    find_package(SFML 2.5 COMPONENTS graphics window system QUIET)
    if(SFML_FOUND)
        add_executable(veggiequest_cpp
            src/main.cpp
            src/Game.cpp
        )
        target_link_libraries(veggiequest_cpp PRIVATE veggiequest_core sfml-graphics sfml-window sfml-system)
        target_compile_features(veggiequest_cpp PRIVATE cxx_std_17)
        target_compile_definitions(veggiequest_cpp PRIVATE
            VEGGIEQUEST_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../assets"
        )
        if(MSVC)
            target_compile_options(veggiequest_cpp PRIVATE /W4 /permissive-)
        else()
            target_compile_options(veggiequest_cpp PRIVATE -Wall -Wextra -Wpedantic)
        endif()
    else()
        message(WARNING "SFML 2.5+ was not found. The C++ gameplay core and tests will still build; install SFML to build veggiequest_cpp.")
    endif()
endif()

if(VEGGIEQUEST_BUILD_TESTS)
    enable_testing()
    add_executable(veggiequest_core_tests tests/CoreTests.cpp)
    target_link_libraries(veggiequest_core_tests PRIVATE veggiequest_core)
    add_test(NAME veggiequest_core_tests COMMAND veggiequest_core_tests)
endif()
