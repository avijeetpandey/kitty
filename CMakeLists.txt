cmake_minimum_required(VERSION 3.16)
project(Kitty LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Library (shared by native, wasm, and tests)
add_library(kitty_lib STATIC
    src/Lexer.cpp
    src/Parser.cpp
    src/Interpreter.cpp
)
target_include_directories(kitty_lib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# --- Emscripten (WASM) target ---
if(EMSCRIPTEN)
    add_executable(kitty_wasm src/bindings.cpp)
    target_link_libraries(kitty_wasm PRIVATE kitty_lib)
    set_target_properties(kitty_wasm PROPERTIES
        SUFFIX ".js"
        OUTPUT_NAME "kitty"
        LINK_FLAGS "\
            -s WASM=1 \
            -s ASYNCIFY \
            -s EXPORTED_RUNTIME_METHODS=[\"ccall\",\"cwrap\"] \
            -s EXPORTED_FUNCTIONS=_main \
            --bind \
            -s ALLOW_MEMORY_GROWTH=1 \
            -s NO_EXIT_RUNTIME=1"
    )
    # Copy .wasm to same name for predictable loading
    add_custom_command(TARGET kitty_wasm POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:kitty_wasm>.wasm ${CMAKE_CURRENT_BINARY_DIR}/kitty.wasm
    )
else()
    # --- Native CLI ---
    add_executable(kitty src/main.cpp)
    target_link_libraries(kitty PRIVATE kitty_lib)

    # --- Tests (Catch2 + GTest for debugger) ---
    option(BUILD_TESTING "Build unit tests" ON)
    if(BUILD_TESTING)
        # Catch2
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

        # GTest for debugger tests
        FetchContent_Declare(
            Googletest
            GIT_REPOSITORY https://github.com/google/googletest.git
            GIT_TAG        v1.14.0
        )
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        FetchContent_MakeAvailable(Googletest)

        add_executable(debugger_tests tests/DebuggerTests.cpp)
        target_link_libraries(debugger_tests PRIVATE kitty_lib GTest::gtest_main)
        target_include_directories(debugger_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR}/src)

        include(CTest)
        enable_testing()
        add_test(NAME KittyTests COMMAND kitty_tests)
        add_test(NAME DebuggerTests COMMAND debugger_tests)
    endif()
endif()
