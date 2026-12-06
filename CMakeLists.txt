cmake_minimum_required(VERSION 3.28)
project(BingoGame LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 3.1.0
    GIT_SHALLOW ON
    EXCLUDE_FROM_ALL
    SYSTEM)
FetchContent_MakeAvailable(SFML)

# Game rules: no SFML, so they can be unit tested on their own.
add_library(bingo_core STATIC
    src/core/Board.cpp
    src/core/Game.cpp
    src/core/GameCodec.cpp
    src/core/ComputerPlayer.cpp)
target_include_directories(bingo_core PUBLIC src)

add_executable(main
    src/main.cpp
    src/net/Protocol.cpp
    src/net/Discovery.cpp
    src/net/Session.cpp
    src/storage/Paths.cpp
    src/storage/Settings.cpp
    src/storage/SaveFile.cpp
    src/storage/Records.cpp
    src/audio/Synth.cpp
    src/audio/Tracks.cpp
    src/audio/MusicLibrary.cpp
    src/audio/AudioManager.cpp
    src/ui/App.cpp
    src/ui/Background.cpp
    src/ui/Confetti.cpp
    src/ui/ChatBox.cpp
    src/ui/OnlineMatch.cpp
    src/ui/Draw.cpp
    src/ui/Widgets.cpp
    src/ui/screens/MainMenuScreen.cpp
    src/ui/screens/SetupScreen.cpp
    src/ui/screens/PlayScreen.cpp
    src/ui/screens/HistoryScreen.cpp
    src/ui/screens/HighScoreScreen.cpp
    src/ui/screens/HowToPlayScreen.cpp
    src/ui/screens/SettingsScreen.cpp
    src/ui/screens/MusicLibraryScreen.cpp
    src/ui/screens/OnlineMenuScreen.cpp
    src/ui/screens/HostScreen.cpp
    src/ui/screens/JoinScreen.cpp)

find_package(Threads REQUIRED)   # background connect in src/net
target_link_libraries(main PRIVATE bingo_core SFML::Graphics SFML::Audio SFML::Network Threads::Threads)

# Last-resort asset location when running straight from the build folder.
target_compile_definitions(main PRIVATE BINGO_SOURCE_ASSET_DIR="${CMAKE_SOURCE_DIR}/assets")

# Bundle assets next to the executable so the game runs from any folder.
# A separate target, so new music files are copied on every build.
add_custom_target(copy_assets ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:main>/assets)
add_dependencies(main copy_assets)

if(WIN32)
    # Hide the console window in release builds.
    set_target_properties(main PROPERTIES WIN32_EXECUTABLE $<CONFIG:Release>)
    target_link_options(main PRIVATE $<$<CONFIG:Release>:/ENTRY:mainCRTStartup>)
endif()

# Unit tests: cmake -B build -DBINGO_BUILD_TESTS=ON, then ctest --test-dir build
option(BINGO_BUILD_TESTS "Build the unit tests" OFF)
if(BINGO_BUILD_TESTS)
    enable_testing()
    add_executable(bingo_tests
        tests/test_main.cpp
        tests/BoardTests.cpp
        tests/GameTests.cpp
        tests/ComputerPlayerTests.cpp
        tests/ProtocolTests.cpp
        src/net/Protocol.cpp)
    target_link_libraries(bingo_tests PRIVATE bingo_core SFML::Network)
    target_include_directories(bingo_tests PRIVATE src)
    add_test(NAME bingo_tests COMMAND bingo_tests)
endif()

set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT main)
