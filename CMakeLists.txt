cmake_minimum_required(VERSION 3.20)

project(ChessEngine
    VERSION 1.0.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(chess_core STATIC
    src/Board.cpp
    src/MoveGenerator.cpp
    src/Engine.cpp
)

add_library(Chess::Core ALIAS chess_core)

target_include_directories(chess_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

add_executable(chess_engine
    src/main.cpp
    src/Client.cpp
)

target_link_libraries(chess_engine PRIVATE Chess::Core)

# Warnings
if(MSVC)
    target_compile_options(chess_core PRIVATE /W4 /permissive-)
    target_compile_options(chess_engine PRIVATE /W4 /permissive-)
else()
    target_compile_options(chess_core PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(chess_engine PRIVATE -Wall -Wextra -Wpedantic)
endif()

# GoogleTest + CTest
option(BUILD_TESTS "Activer la compilation des tests unitaires" ON)

if(BUILD_TESTS)
    include(FetchContent)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG        v1.15.2
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    enable_testing()

    add_executable(unit_tests
        tests/test_board.cpp
        tests/test_movegenerator.cpp
        tests/test_engine.cpp
        tests/test_client.cpp
    )

    target_link_libraries(unit_tests PRIVATE
        Chess::Core
        GTest::gtest_main
    )

    include(GoogleTest)
    gtest_discover_tests(unit_tests)
endif()