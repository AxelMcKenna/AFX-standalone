cmake_minimum_required(VERSION 3.25)
project(AFXStandalone VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
if(NOT EXISTS "${CMAKE_SOURCE_DIR}/engine/CMakeLists.txt")
  message(FATAL_ERROR "The engine is missing. Run: git submodule update --init")
endif()

find_package(PkgConfig REQUIRED)
find_package(Threads REQUIRED)
find_package(SDL3 REQUIRED)
pkg_check_modules(JACK REQUIRED IMPORTED_TARGET jack)
pkg_check_modules(ALSA REQUIRED IMPORTED_TARGET alsa)
pkg_check_modules(FONT REQUIRED IMPORTED_TARGET freetype2 fontconfig)

add_subdirectory(engine EXCLUDE_FROM_ALL)
# The engine headers have existing warnings that would hide new ones.
set_target_properties(rmx_core PROPERTIES SYSTEM ON)

add_library(deck_core STATIC app/Control.cpp app/Routes.cpp)
target_include_directories(deck_core PUBLIC app)
target_link_libraries(deck_core PUBLIC afx::engine)

add_library(deck_audio STATIC app/AudioHost.cpp)
target_link_libraries(deck_audio PUBLIC deck_core PkgConfig::JACK Threads::Threads)

add_executable(afx-deck app/main.cpp app/Window.cpp app/BrowseInput.cpp)
target_link_libraries(afx-deck PRIVATE deck_audio SDL3::SDL3 PkgConfig::ALSA PkgConfig::FONT)

add_executable(afx-router app/router.cpp)
target_link_libraries(afx-router PRIVATE deck_core PkgConfig::JACK Threads::Threads)

enable_testing()
add_executable(control_test tests/control_test.cpp)
target_link_libraries(control_test PRIVATE deck_core)
add_test(NAME control COMMAND control_test)
add_executable(routes_test tests/routes_test.cpp)
target_link_libraries(routes_test PRIVATE deck_core)
add_test(NAME routes COMMAND routes_test)
add_executable(audio_test tests/audio_test.cpp)
target_link_libraries(audio_test PRIVATE deck_audio)
add_test(NAME audio COMMAND ${CMAKE_SOURCE_DIR}/tests/with_jack.sh $<TARGET_FILE:audio_test>)

foreach(target deck_core deck_audio afx-deck afx-router control_test routes_test audio_test)
  target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
endforeach()
