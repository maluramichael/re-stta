cmake_minimum_required(VERSION 3.24)
project(re_stta LANGUAGES CXX)

# Das Spiel ist 32 Bit und liegt fest bei 0x400000: alles hier muss Win32 sein.
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
  message(FATAL_ERROR "Nur Win32: cmake -A Win32 (siehe CLAUDE.md)")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
add_compile_options(/W4 /permissive- /utf-8)
add_compile_definitions(NOMINMAX)

set(STTA_GAME_DIR "D:/Games/stta/restta" CACHE PATH "Spielordner (Nvidia-Stand), in den stta.exe und stta-re.dll kopiert werden")

add_library(re_core STATIC src/re/hook.cpp src/re/log.cpp)
target_include_directories(re_core PUBLIC src/re)

# Nachbauten: jede Datei unter src/re/game registriert ihre Funktionen per RE_HOOK.
file(GLOB RE_GAME_SOURCES CONFIGURE_DEPENDS src/re/game/*.cpp)
add_library(stta_re SHARED src/re/dllmain.cpp ${RE_GAME_SOURCES})
target_link_libraries(stta_re PRIVATE re_core)
set_target_properties(stta_re PROPERTIES OUTPUT_NAME stta-re)

add_executable(stta src/launcher/launcher.cpp)
target_link_options(stta PRIVATE /SUBSYSTEM:WINDOWS)

add_executable(re_tests tests/tests.cpp)
target_link_libraries(re_tests PRIVATE re_core)
enable_testing()
add_test(NAME re_tests COMMAND re_tests)

install(TARGETS stta stta_re RUNTIME DESTINATION "${STTA_GAME_DIR}")
