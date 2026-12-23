cmake_minimum_required(VERSION 3.20)

project(ChessEngine
    VERSION 7.1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

# 1. Coeur metier (Chess::Core)
add_library(chess_core STATIC
    src/Board.cpp
    src/MoveGenerator.cpp
    src/Engine.cpp
)

add_library(Chess::Core ALIAS chess_core)

target_include_directories(chess_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# 2. Client Console (CLI)
add_executable(chess_engine
    src/main.cpp
    src/Client.cpp
)

target_link_libraries(chess_engine PRIVATE Chess::Core)

# 3. Module UCI isole (Chess::Uci + executable chess_uci)
option(BUILD_UCI "Activer la compilation du module UCI (CuteChess / Arena)" ON)

if(BUILD_UCI)
    add_library(chess_uci_lib STATIC
        src/UciClient.cpp
    )

    add_library(Chess::Uci ALIAS chess_uci_lib)

    target_include_directories(chess_uci_lib PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )

    target_link_libraries(chess_uci_lib PUBLIC
        Chess::Core
    )

    add_executable(chess_uci
        src/uci_main.cpp
    )

    target_link_libraries(chess_uci PRIVATE
        Chess::Uci
    )

    if(MSVC)
        target_compile_options(chess_uci_lib PRIVATE /W4 /permissive-)
        target_compile_options(chess_uci PRIVATE /W4 /permissive-)
    else()
        target_compile_options(chess_uci_lib PRIVATE -Wall -Wextra -Wpedantic)
        target_compile_options(chess_uci PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endif()

# 4. Interface Graphique (SFML)
option(BUILD_GUI "Activer la compilation de l'interface graphique SFML" ON)

if(BUILD_GUI)
    set(SFML_BUILD_AUDIO OFF CACHE BOOL "" FORCE)
    set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

    FetchContent_Declare(
        SFML
        GIT_REPOSITORY https://github.com/SFML/SFML.git
        GIT_TAG        2.6.2
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(SFML)

    add_executable(chess_gui
        src/gui_main.cpp
        src/GuiClient.cpp
    )

    target_link_libraries(chess_gui PRIVATE
        Chess::Core
        sfml-graphics
        sfml-window
        sfml-system
    )

    if(MSVC)
        target_compile_options(chess_gui PRIVATE /W4 /permissive-)
    else()
        target_compile_options(chess_gui PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endif()

# 5. Warnings
if(MSVC)
    target_compile_options(chess_core PRIVATE /W4 /permissive-)
    target_compile_options(chess_engine PRIVATE /W4 /permissive-)
else()
    target_compile_options(chess_core PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(chess_engine PRIVATE -Wall -Wextra -Wpedantic)
endif()

# 6. Tests Unitaires
option(BUILD_TESTS "Activer la compilation des tests unitaires" ON)

if(BUILD_TESTS)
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

    if(BUILD_UCI)
        target_sources(unit_tests PRIVATE
            tests/test_uci.cpp
        )
        target_link_libraries(unit_tests PRIVATE
            Chess::Uci
        )
    endif()

    if(BUILD_GUI)
        target_sources(unit_tests PRIVATE
            tests/test_guiclient.cpp
            src/GuiClient.cpp
        )
        target_link_libraries(unit_tests PRIVATE
            sfml-graphics
            sfml-window
            sfml-system
        )
    endif()

    include(GoogleTest)
    gtest_discover_tests(unit_tests)
endif()