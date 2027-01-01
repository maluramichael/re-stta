# Own engine on master (docs/engine.md, docs/engine/architektur.md): restta, restta_core, restta_tests.
# Windows: aus der Wurzel-CMakeLists eingebunden (Win32, xp_thunks, Subsystem 5.01).
# Linux/macOS: ebenfalls über die Wurzel (die übrigen Ziele dort sind Win32-only) oder direkt: cmake -S engine.
#
# Quellen werden je Modulordner eingesammelt, kein Paket muss diese Datei ändern (architektur.md, Abschnitt Bauen):
#   engine/<modul>/**/*.cpp          -> restta_core (reine Logik, ohne OpenGL und ohne Fenster)
#   engine/<modul>/**/gl_*.cpp       -> restta_gl   (einziger Ort mit OpenGL-Aufrufen, nur engine/render)
#   engine/tests/*.cpp               -> restta_tests (Grundlage, immer)
#   engine/tests/<modul>/*.cpp       -> restta_tests (Tests eines Moduls)
#   engine/tools/<modul>/<name>.cpp  -> eigene Exe restta_<name> (definiert restta_main, Fenster über restta_platform)
#   engine/launcher/                 -> restta-launcher (anvil::launcher_ui); restta_launcher.cpp auch für die Tests
# RESTTA_ONLY (Liste regulärer Ausdrücke auf den Pfad relativ zu engine/) schränkt Quellen, Tests und Werkzeuge ein;
# die Grundlage ist immer dabei. Damit baut ein Paket nur Grundlage und eigene Dateien, und halbfertige Dateien
# paralleler Pakete stören nicht. Beispiel: -DRESTTA_ONLY="^data/ini;^data/scan;^tests/data/"
cmake_minimum_required(VERSION 3.24)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  project(restta LANGUAGES C CXX)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
include(${CMAKE_CURRENT_LIST_DIR}/../cmake/anvil.cmake)

# Warnungen sind Fehler (Handbuch 26, Entscheidungen 13.48 und 13.68), immer und ohne Schalter, für alle Ziele dieses
# Ordners: restta, restta_core, restta_gl, restta_platform, restta_tests, die Werkzeuge und restta-launcher. Auch beim
# Bau nur der Engine (cmake -S engine) mit MSVC. GCC and Clang
# (RST-5803): -Wall -Wextra -Werror. Switched off:
# -Wmissing-field-initializers (aggregates name only what differs from the member defaults, MSVC does not warn either)
# and, GCC only, -Wstringop-overflow (false positives inside libstdc++ on vector push_back/insert, GCC 13).
if(MSVC)
  add_compile_options("$<$<COMPILE_LANGUAGE:C,CXX>:/W4;/WX>")
else()
  add_compile_options(-Wall -Wextra -Werror -Wno-missing-field-initializers
                      "$<$<COMPILE_LANG_AND_ID:CXX,GNU>:-Wno-stringop-overflow>")
  if(APPLE)
    # arm64 would fuse multiply and add, which rounds once less than the other platforms (docs/platforms.md).
    add_compile_options(-ffp-contract=off)
    # Names each library once for the linker, which warns about a repeated one.
    if(POLICY CMP0156)
      cmake_policy(SET CMP0156 NEW)
    endif()
  endif()
endif()
# Clang builds also stop at what only MSVC rejects (PLY-6664).
include(${CMAKE_CURRENT_LIST_DIR}/../cmake/ReWarnings.cmake)

set(RESTTA_ALL_MODULES core data assets gfx render audio video input world game game_data config nav ai mission mods ui app)
set(RESTTA_ONLY "" CACHE STRING "Nur Dateien, deren Pfad relativ zu engine/ auf einen dieser Ausdrücke passt (leer: alle)")
# Grundlage (Welle 1), immer dabei. data/scan.cpp seit Welle 3: einziger Leser für Zahlen nach den Regeln der
# Original-CRT, von Parsern in mehreren Modulen genutzt (architektur.md 9).
# core/debug_commands.cpp und core/debug_script.cpp seit Welle 9: der Abarbeiter der Debug-Skripte hält die
# Ablaufsteuerung (repeat, while, if), wer den einen baut, braucht den anderen.
set(_restta_base core/log.cpp core/files.cpp core/text.cpp core/math.cpp data/scan.cpp platform/input_state.cpp
    core/debug_commands.cpp core/debug_script.cpp
    platform/win32_system.cpp platform/posix.cpp tests/main.cpp tests/test_files.cpp tests/test_readers.cpp
    tests/test_math.cpp tests/test_schnittstellen.cpp)

function(restta_keep out_var)
  set(_kept)
  foreach(f ${ARGN})
    file(RELATIVE_PATH _rel ${CMAKE_CURRENT_SOURCE_DIR} ${f})
    set(_ok OFF)
    if(NOT RESTTA_ONLY OR _rel IN_LIST _restta_base)
      set(_ok ON)
    else()
      foreach(rx ${RESTTA_ONLY})
        if(_rel MATCHES "${rx}")
          set(_ok ON)
        endif()
      endforeach()
    endif()
    if(_ok)
      list(APPEND _kept ${f})
    endif()
  endforeach()
  set(${out_var} ${_kept} PARENT_SCOPE)
endfunction()

set(_restta_core_src platform/input_state.cpp)
set(_restta_gl_src)
set(_restta_test_src)
set(_restta_tools)
file(GLOB _t CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cpp)
restta_keep(_t ${_t})
list(APPEND _restta_test_src ${_t})
foreach(m ${RESTTA_ALL_MODULES})
  file(GLOB_RECURSE _src CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/${m}/*.cpp)
  restta_keep(_src ${_src})
  foreach(f ${_src})
    get_filename_component(_n ${f} NAME)
    if(_n MATCHES "^gl_")
      list(APPEND _restta_gl_src ${f})
    else()
      list(APPEND _restta_core_src ${f})
    endif()
  endforeach()
  file(GLOB _t CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tests/${m}/*.cpp)
  restta_keep(_t ${_t})
  list(APPEND _restta_test_src ${_t})
  file(GLOB _t CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tools/${m}/*.cpp)
  restta_keep(_t ${_t})
  list(APPEND _restta_tools ${_t})
endforeach()

# Kern: Log, Dateischicht, Leser, Mathematik, alle Module ohne OpenGL, dazu der systemnahe Teil der Plattform
# (Zeit, Dateien). Kein Fenster, kein Ton: läuft überall, auch für die Tests.
# Systemnahe Plattformdateien ohne Fenster: platform/win32_system*.cpp bzw. platform/posix*.cpp (z.B. ein späteres
# platform/win32_system_registry.cpp), damit auch sie ohne Änderung dieser Datei dazukommen.
if(WIN32)
  file(GLOB _p CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/platform/win32_system*.cpp)
else()
  file(GLOB _p CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/platform/posix*.cpp)
endif()
restta_keep(_p ${_p})
list(APPEND _restta_core_src ${_p})
add_library(restta_core STATIC ${_restta_core_src})
set(RESTTA_VERSION "dev" CACHE STRING "Version shown in the startup log, installer and launcher")
set(_restta_system "${CMAKE_SYSTEM_NAME}")
if(APPLE)
  set(_restta_system "macOS")
endif()
set_source_files_properties(app/startup_log.cpp PROPERTIES COMPILE_DEFINITIONS
  "RESTTA_VERSION=\"${RESTTA_VERSION}\";RESTTA_SYSTEM=\"${_restta_system}\"")
# Gemeinsamer Code der Nachbauten (anvil, cmake/anvil.cmake, Handbuch 27). Nur die plattformfreien Header re/scale.h und re/background.h
# gehören in Engine-Code außerhalb von engine/platform; re/mem_limit.h nur in Tests unter _WIN32.
target_include_directories(restta_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(restta_core PUBLIC anvil::core)
# Lua-Host der Mods (mods/mod_scripts.cpp, mods/mod_set.cpp). Die Lua-Lizenz steht in NOTICE.
target_link_libraries(restta_core PRIVATE anvil::lua)
if(MSVC)
  target_compile_definitions(restta_core PUBLIC _CRT_SECURE_NO_WARNINGS WIN32_LEAN_AND_MEAN NOMINMAX)
  target_compile_options(restta_core PUBLIC /utf-8)
endif()

# Tests: eigener Runner, keine externen Pakete.
add_executable(restta_tests ${_restta_test_src})
# Installer der Engine (#5470): src/setup/test_patchcore.c läuft auch als Fall von restta_tests
# (tests/app/test_installer.cpp), damit progress/features.txt ihn zählt.
if(WIN32)
  target_sources(restta_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../src/setup/test_patchcore.c)
  set_source_files_properties(${CMAKE_CURRENT_SOURCE_DIR}/../src/setup/test_patchcore.c
    PROPERTIES COMPILE_DEFINITIONS "main=patchcore_selftest")
endif()
target_include_directories(restta_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests)
target_link_libraries(restta_tests PRIVATE restta_core)
if(WIN32)
  if(TARGET xp_thunks)
    target_link_libraries(restta_tests PRIVATE xp_thunks)
  endif()
  target_link_options(restta_tests PRIVATE /SUBSYSTEM:CONSOLE,5.01)
endif()
enable_testing()
add_test(NAME restta_tests COMMAND restta_tests)

# Plattform mit Fenster, Eingabe, Ton und Einstieg (WinMain bzw. main ruft restta_main), dazu OpenGL.
set(_restta_have_window OFF)
if(WIN32)
  add_library(restta_platform STATIC platform/win32.cpp platform/win32_messages.cpp platform/audio.cpp)
  target_link_libraries(restta_platform PUBLIC restta_core opengl32 winmm anvil::win32)
  set(_restta_gl_lib opengl32)
  set(_restta_have_window ON)
else()
  find_package(SDL2 CONFIG QUIET)
  if(NOT SDL2_FOUND)
    find_package(PkgConfig QUIET)
    if(PKG_CONFIG_FOUND)
      pkg_check_modules(SDL2_PC QUIET IMPORTED_TARGET sdl2)
    endif()
  endif()
  find_package(OpenGL QUIET)
  if((SDL2_FOUND OR SDL2_PC_FOUND) AND OPENGL_FOUND)
    add_library(restta_platform STATIC platform/sdl2.cpp platform/audio.cpp)
    if(TARGET SDL2::SDL2)
      target_link_libraries(restta_platform PUBLIC SDL2::SDL2)
    else()
      target_link_libraries(restta_platform PUBLIC PkgConfig::SDL2_PC)
    endif()
    target_link_libraries(restta_platform PUBLIC restta_core OpenGL::GL anvil::sdl)
    set(_restta_gl_lib OpenGL::GL)
    set(_restta_have_window ON)
  else()
    message(WARNING "restta wird nicht gebaut: SDL2 oder OpenGL fehlt (Ubuntu: sudo apt install libsdl2-dev "
                    "libgl-dev; macOS: brew install sdl2). restta_core und restta_tests entstehen trotzdem.")
  endif()
endif()

if(_restta_have_window)
  # OpenGL-Teil des Renderers (Dateien gl_*.cpp). Nur restta und die Werkzeuge binden ihn, nie die Tests.
  set(_restta_gfx_libs restta_platform)
  if(_restta_gl_src)
    add_library(restta_gl STATIC ${_restta_gl_src})
    target_link_libraries(restta_gl PUBLIC restta_core ${_restta_gl_lib})
    set(_restta_gfx_libs restta_gl restta_platform)
    # restta_core ruft seinerseits den Renderer in restta_gl (Canvas, Debug-Befehle). MSVC und ld64 lösen den Kreis
    # selbst auf, GNU ld liest jede Bibliothek nur einmal und braucht die Gruppe.
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
      set(_restta_gfx_libs "$<LINK_GROUP:RESCAN,restta_gl,restta_core>" restta_platform)
    endif()
  endif()

  if(WIN32)
    add_executable(restta WIN32 main.cpp)
  else()
    add_executable(restta main.cpp)
  endif()
  target_link_libraries(restta PRIVATE ${_restta_gfx_libs})

  # Werkzeuge: je Datei eine Exe mit eigenem restta_main, z.B. tools/render/gltest.cpp -> restta_gltest.
  foreach(f ${_restta_tools})
    get_filename_component(_n ${f} NAME_WE)
    if(WIN32)
      add_executable(restta_${_n} WIN32 ${f})
    else()
      add_executable(restta_${_n} ${f})
    endif()
    target_link_libraries(restta_${_n} PRIVATE ${_restta_gfx_libs})
    list(APPEND _restta_tool_targets restta_${_n})
  endforeach()

  foreach(t restta ${_restta_tool_targets})
    if(WIN32)
      if(TARGET xp_thunks)
        target_link_libraries(${t} PRIVATE xp_thunks)
      endif()
      target_link_options(${t} PRIVATE /SUBSYSTEM:WINDOWS,5.01)
    endif()
  endforeach()
endif()

# restta-launcher (Handbuch 11, design "Big Box"): the core and the widgets come from anvil, engine/launcher only
# describes the controls of this game. The library is there for restta_tests on every system.
set(_l ${CMAKE_CURRENT_SOURCE_DIR}/launcher/restta_launcher.cpp)
restta_keep(_l ${_l})
if(_l)
  add_library(restta_launcher_model STATIC ${_l})
  target_include_directories(restta_launcher_model PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/launcher)
  target_compile_definitions(restta_launcher_model PRIVATE RESTTA_VERSION="${RESTTA_VERSION}")
  target_link_libraries(restta_launcher_model PUBLIC anvil::launcher_ui restta_core)
  anvil_embed(restta_launcher_model restta_title launcher/art/title.png)
  anvil_embed(restta_launcher_model restta_lettering launcher/art/lettering.png)
  anvil_embed(restta_launcher_model restta_spine launcher/art/spine.png)
  anvil_embed(restta_launcher_model restta_icon launcher/art/icon.png)
  target_link_libraries(restta_tests PRIVATE restta_launcher_model)
  if(_restta_have_window)
    if(WIN32)
      add_executable(restta-launcher WIN32 launcher/main.cpp launcher/launcher.rc)
      if(TARGET xp_thunks)
        target_link_libraries(restta-launcher PRIVATE xp_thunks)
      endif()
      target_link_options(restta-launcher PRIVATE /SUBSYSTEM:WINDOWS,5.01)
    else()
      add_executable(restta-launcher launcher/main.cpp)
    endif()
    target_link_libraries(restta-launcher PRIVATE restta_launcher_model)
    list(APPEND _restta_tool_targets restta-launcher)
  endif()
endif()

# Windows gives the ANSI functions of these programs UTF-8, so game and user folders with any name work. Windows before
# 10 1903 ignores it: there restta-launcher refuses a folder outside the code page (RST-5969).
if(MSVC)
  foreach(t restta restta_tests restta-launcher)
    if(TARGET ${t})
      target_sources(${t} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/platform/utf8.manifest)
    endif()
  endforeach()
endif()

foreach(t restta restta_tests ${_restta_tool_targets})
  if(TARGET ${t})
    re_reserve_windows_names(${t})
  endif()
endforeach()

# Exe und Tests direkt unter build/<Konfiguration> wie die übrigen Ziele (build/Release/restta.exe). In den
# Prüf-Builds (RE_CHECK) gilt der Ordner aus cmake/ReCheck.cmake.
foreach(t restta restta_tests ${_restta_tool_targets})
  if(TARGET ${t} AND NOT RE_CHECK)
    set_target_properties(${t} PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
  endif()
endforeach()
