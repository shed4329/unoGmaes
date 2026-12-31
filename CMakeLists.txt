cmake_minimum_required(VERSION 3.16)
project(uno LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if (APPLE)
    list(APPEND CMAKE_PREFIX_PATH "/opt/homebrew/opt/sfml@2" "/usr/local/opt/sfml@2")
endif()

find_package(SFML 2.6 COMPONENTS graphics window system audio REQUIRED)

set(UNO_CORE
    src/Card.cpp
    src/Rules.cpp
    src/Deck.cpp
    src/Match.cpp
    src/Ai.cpp
    src/Save.cpp
    src/Log.cpp
)

add_executable(uno
    src/main.cpp
    src/App.cpp
    src/Assets.cpp
    src/Fireworks.cpp
    ${UNO_CORE}
)
target_include_directories(uno PRIVATE src)
target_link_libraries(uno PRIVATE sfml-graphics sfml-window sfml-system sfml-audio)

add_executable(uno_tests
    tests/test_match.cpp
    ${UNO_CORE}
)
target_include_directories(uno_tests PRIVATE src)

enable_testing()
add_test(NAME uno_tests COMMAND uno_tests)
set_tests_properties(uno_tests PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})

add_custom_command(TARGET uno POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/resources
            $<TARGET_FILE_DIR:uno>/resources
)
