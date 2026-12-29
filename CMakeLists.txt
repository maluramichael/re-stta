cmake_minimum_required(VERSION 3.24)
# Debug information inside the object files (/Z7): the compile cache cannot keep objects that share a .pdb (/Zi).
if(POLICY CMP0141)
  cmake_policy(SET CMP0141 NEW)
  set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<$<CONFIG:Debug,RelWithDebInfo>:Embedded>")
endif()
project(re_stta LANGUAGES C CXX)

# Außerhalb von Windows gibt es nur die eigene Engine (docs/engine.md, Abschnitt Grundlage); alles Weitere hier ist Win32.
if(NOT WIN32)
  add_subdirectory(engine) # anvil holt engine/ selbst (cmake/anvil.cmake)
  return()
endif()

# Das Spiel ist 32 Bit und liegt fest bei 0x400000: alles hier muss Win32 sein.
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
  message(FATAL_ERROR "Nur Win32: cmake -A Win32 (siehe docs/building.md)")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
add_compile_options("$<$<COMPILE_LANGUAGE:C,CXX>:/utf-8>")
# Ohne threadsichere Initialisierung lokaler Statics (#3248): die braucht implizites TLS, und das richtet Windows XP
# für per LoadLibrary geladene DLLs nicht ein (stta-re.dll; D3D.dll im Image-Betrieb).
add_compile_options("$<$<COMPILE_LANGUAGE:CXX>:/Zc:threadSafeInit->")
add_compile_definitions(NOMINMAX)
# Prüf-Builds für tools/check.py (RE_CHECK=asan|leak, Handbuch 26): nach den eigenen Einstellungen, vor allen Zielen.
# Der Wächter oben (32 Bit) lässt sie durch, check.py baut mit vcvarsall x86.
include(cmake/ReCheck.cmake)
# Before the first target, anvil's too.
include(cmake/ReCache.cmake)
# Nach den eigenen Einstellungen, vor /W4 /WX: anvil setzt seine Warnungen selbst.
include(cmake/anvil.cmake)
# Warnungen sind Fehler (Handbuch 1 und 26, Entscheidung 13.68): jedes Ziel, auch der Nachbau, ohne Schalter.
add_compile_options("$<$<COMPILE_LANGUAGE:C,CXX>:/W4;/WX>" "$<$<COMPILE_LANGUAGE:CXX>:/permissive->")

# Windows XP (#3248): Thunks für die Vista-Importe der VS-2022-Laufzeit, in stta.exe, stta-re.dll und D3D.dll.
# Subsystem 5.01 setzt jedes Ziel selbst; tools/xp_check.py prüft das Ergebnis.
enable_language(ASM_MASM)
add_library(xp_thunks OBJECT src/xp/xp_thunks.c src/xp/xp_imp.asm)
set_source_files_properties(src/xp/xp_imp.asm PROPERTIES COMPILE_OPTIONS /safeseh)

# No default: a folder of this machine comes from -DSTTA_GAME_DIR, the environment or the git-ignored .local/paths.env
# (line STTA_GAME_DIR=folder, also read from the main working tree of a worktree). Without it nothing is installed
# into a game folder.
set(STTA_GAME_DIR "" CACHE PATH "Spielordner (Nvidia-Stand), in den stta.exe und stta-re.dll kopiert werden")
if(NOT STTA_GAME_DIR AND DEFINED ENV{STTA_GAME_DIR})
  file(TO_CMAKE_PATH "$ENV{STTA_GAME_DIR}" STTA_GAME_DIR)
endif()
if(NOT STTA_GAME_DIR)
  find_package(Git QUIET)
  execute_process(COMMAND "${GIT_EXECUTABLE}" rev-parse --path-format=absolute --git-common-dir
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}" OUTPUT_VARIABLE _git_dir OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
  get_filename_component(_main_tree "${_git_dir}" DIRECTORY)
  foreach(_root "${CMAKE_SOURCE_DIR}" "${_main_tree}")
    if(NOT STTA_GAME_DIR AND EXISTS "${_root}/.local/paths.env")
      file(STRINGS "${_root}/.local/paths.env" _line REGEX "^STTA_GAME_DIR=")
      string(REGEX REPLACE "^STTA_GAME_DIR=" "" _line "${_line}")
      file(TO_CMAKE_PATH "${_line}" STTA_GAME_DIR)
    endif()
  endforeach()
endif()
if(NOT STTA_GAME_DIR)
  message(STATUS "STTA_GAME_DIR not set (environment or .local/paths.env): cmake --install copies nothing into a game folder")
endif()

add_library(re_core STATIC src/re/hook.cpp src/re/log.cpp)
target_include_directories(re_core PUBLIC src/re)

# Nachbauten: jede Datei unter src/re/game registriert ihre Funktionen per RE_HOOK.
file(GLOB RE_GAME_SOURCES CONFIGURE_DEPENDS src/re/game/*.cpp)
add_library(stta_re SHARED src/re/dllmain.cpp src/re/image.cpp ${RE_GAME_SOURCES})
target_link_libraries(stta_re PRIVATE re_core xp_thunks)
target_link_options(stta_re PRIVATE /SUBSYSTEM:WINDOWS,5.01)
set_target_properties(stta_re PROPERTIES OUTPUT_NAME stta-re)
# C4100 (Parameter nicht benutzt): ein Nachbau hat die Signatur des Originals, auch wo dieses ein Argument nicht liest.
target_compile_options(stta_re PRIVATE /wd4100)
# Die Nachbauten rufen strcpy und strcat, wo das Original sie ruft; die _s-Fassungen verhalten sich anders.
target_compile_definitions(stta_re PRIVATE _CRT_SECURE_NO_WARNINGS)

add_executable(stta src/launcher/launcher.cpp)
# Feste Basis außerhalb 0x400000..0x871000 (Wirt des eigenen Images, #3175, gemessen mit reserve_probe).
# DEP und SafeSEH aus wie bei der Original-Exe (Linker 6): Die SEH-Handler des Images liegen in privatem Speicher.
# Kein Manifest wie beim Original: Das Spiel schreibt nach HKLM\Software\BTS und braucht dafür die
# UAC-Registry-Virtualisierung (Werte im VirtualStore), die ein Manifest mit requestedExecutionLevel abschaltet.
target_link_libraries(stta PRIVATE xp_thunks)
target_link_options(stta PRIVATE /SUBSYSTEM:WINDOWS,5.01 /BASE:0x20000000 /DYNAMICBASE:NO /FIXED /NXCOMPAT:NO /SAFESEH:NO
                    /MANIFEST:NO)

add_executable(re_tests tests/tests.cpp)
# anvil::core: tests.cpp nutzt die Speichergrenze der Engine-Tests (re/mem_limit.h) und re/leak_check.h.
target_link_libraries(re_tests PRIVATE re_core anvil::core)
enable_testing()
add_test(NAME re_tests COMMAND re_tests)
add_subdirectory(tests/crowd)

# Own engine on master (#3251, docs/engine.md): restta.exe, restta_tests, Plattformcode nur in engine/platform.
add_subdirectory(engine)

# Probe für SPPD_Configure (ruft das Spiel nie): Aufruf mit dem Spielordner, siehe Kopf der Datei.
add_executable(d3d_configure_probe tests/d3d_configure_probe.cpp)

if(STTA_GAME_DIR)
  install(TARGETS stta stta_re RUNTIME DESTINATION "${STTA_GAME_DIR}")
endif()

# Eigene D3D.dll: nachgebaute Exporte in src/d3d, alle übrigen leitet d3d.def an D3D_orig.dll weiter
# (tools/gen_d3d_def.py). Vor der Installation muss tools/setup_d3d.py die Original-DLL als D3D_orig.dll sichern.
file(GLOB D3D_SOURCES CONFIGURE_DEPENDS src/d3d/*.cpp src/d3d/game/*.cpp)
add_library(d3d SHARED ${D3D_SOURCES} src/d3d/d3d.def)
set_target_properties(d3d PROPERTIES OUTPUT_NAME D3D)
target_link_libraries(d3d PRIVATE xp_thunks)
target_link_options(d3d PRIVATE /SUBSYSTEM:WINDOWS,5.01)
if(STTA_GAME_DIR)
  install(CODE "if(NOT EXISTS \"${STTA_GAME_DIR}/D3D_orig.dll\")
    message(FATAL_ERROR \"D3D_orig.dll fehlt in ${STTA_GAME_DIR}: erst uv run --no-project python -I tools/setup_d3d.py\")
  endif()")
  install(TARGETS d3d RUNTIME DESTINATION "${STTA_GAME_DIR}")
endif()

# Setup für Spieler (docs/installer.md), bettet Engine und Launcher ein.
add_subdirectory(src/setup)
# Optionaler lokaler Schritt nach jeder Installation (nicht eingecheckt), etwa eine eigene Spielfassung nachziehen.
if(EXISTS "${CMAKE_SOURCE_DIR}/.local/update-play.ps1")
  install(CODE "execute_process(COMMAND pwsh -NoProfile -File \"${CMAKE_SOURCE_DIR}/.local/update-play.ps1\"
    -Setup \"$<TARGET_FILE:restta_setup>\")")
endif()

# Messung zu #3175 (docs/architektur.md, Schritt 3): Bereich der Original-Exe im eigenen Prozess belegen.
# Eigene Basis außerhalb 0x400000..0x871000, ohne ASLR.
add_executable(reserve_probe tools/reserve_probe.cpp)
target_link_libraries(reserve_probe PRIVATE xp_thunks)  # auch auf dem XP-Testrechner (XP SP3) messbar
target_link_options(reserve_probe PRIVATE /SUBSYSTEM:CONSOLE,5.01 /BASE:0x20000000 /DYNAMICBASE:NO /FIXED)
