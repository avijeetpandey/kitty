cmake_minimum_required(VERSION 3.16)
project(Kitty LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Library (shared by main and tests)
add_library(kitty_lib STATIC
    src/Lexer.cpp
    src/Parser.cpp
    src/Interpreter.cpp
)
target_include_directories(kitty_lib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# Main executable
add_executable(kitty src/main.cpp)
target_link_libraries(kitty PRIVATE kitty_lib)

# Tests (optional)
option(BUILD_TESTING "Build unit tests" ON)
if(BUILD_TESTING)
    include(FetchContent)
    FetchContent_Declare(
        Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG        v3.5.2
    )
    set(FETCHCONTENT_QUIET OFF)
    FetchContent_MakeAvailable(Catch2)

    add_executable(kitty_tests tests/test_kitty.cpp)
    target_link_libraries(kitty_tests PRIVATE kitty_lib Catch2::Catch2WithMain)
    target_include_directories(kitty_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR}/src)

    include(CTest)
    enable_testing()
    add_test(NAME KittyTests COMMAND kitty_tests)
endif()
