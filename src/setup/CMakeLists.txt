# restta-setup.exe: Setup und Launcher (docs/installer.md). C ohne C-Laufzeit wie im Community-Patch 0.2.0,
# damit das Setup unter XP startet (die re-stta-Dateien laufen dort seit #3248, tools/xp_check.py prüft das).
set(RESTTA_VERSION "dev" CACHE STRING "Versionsnummer in Setup, Launcher und Apps-Eintrag")
# Entwurf #4031: Standard AUS. Das Setup enthält dann keine Deltas und keine Spieltexte, es nimmt nur den Nvidia-Stand des
# Spielers (die Dateien des Spielers werden nie nachgebaut, nur gelesen). AN: wie 0.3.2 (1.0 und 1.1 über Deltas).
option(RESTTA_SETUP_WITH_DELTAS "Deltas des Community-Patches und Zusatztexte ins Setup legen (1.0 und 1.1 -> Nvidia-Stand)" OFF)
set(RESTTA_SETUP_DELTAS "D:/development/projects/re/stta-community-patch/build/package/data" CACHE PATH
    "Deltas (*.dlt) des Community-Patches für 1.0 und 1.1 auf den Nvidia-Stand (tools/build.ps1 dort), nur lesen")
set(RESTTA_SETUP_LOCALE "${STTA_GAME_DIR}/stta-re-locale.txt" CACHE FILEPATH
    "stta-re-locale.txt von tools/gen_locale_extra.py (nicht im Repo: Spieltexte); fehlt sie, liest das Setup die Texte aus der Exe des Spielers")

# Payload als RCDATA ab ID 2000. Name = Dateiname im Spielordner, *.dlt sind Deltas. payload.h ordnet Namen zu.
# RCDATA 1999: Zuordnung der Zusatztexte, das Setup liest die Texte damit aus der Exe des Spielers (setup.c locale_file).
set(payload_h "/* Erzeugt von src/setup/CMakeLists.txt */\nstatic const struct { const wchar_t *name; int id; } payload[] = {\n")
set(payload_rc "")
if(RESTTA_SETUP_WITH_DELTAS)
    set(payload_rc "1999 RCDATA \"${PROJECT_SOURCE_DIR}/tools/locale_extra_map.txt\"\n")
endif()
set(id 2000)
macro(payload_add name src)
    string(APPEND payload_h "    { L\"${name}\", ${id} },\n")
    string(APPEND payload_rc "${id} RCDATA \"${src}\"\n")
    math(EXPR id "${id} + 1")
endmacro()
payload_add("StarshipTroopers.exe" "$<TARGET_FILE:stta>")
payload_add("stta-re.dll" "$<TARGET_FILE:stta_re>")
payload_add("D3D.dll" "$<TARGET_FILE:d3d>")
# Lizenz und NOTICE liegen jedem Installationsordner bei (Apache-2.0, Abschnitt 4).
payload_add("re-stta-LICENSE.txt" "${PROJECT_SOURCE_DIR}/LICENSE")
payload_add("re-stta-NOTICE.txt" "${PROJECT_SOURCE_DIR}/NOTICE")
if(RESTTA_SETUP_WITH_DELTAS AND EXISTS "${RESTTA_SETUP_LOCALE}")
    payload_add("stta-re-locale.txt" "${RESTTA_SETUP_LOCALE}")
elseif(RESTTA_SETUP_WITH_DELTAS)
    message(STATUS "${RESTTA_SETUP_LOCALE} fehlt: das Setup liest die Zusatztexte aus der Exe des Spielers (1.0 alle, 1.1 ein Teil)")
endif()
if(RESTTA_SETUP_WITH_DELTAS)
    file(GLOB deltas "${RESTTA_SETUP_DELTAS}/*.dlt")
else()
    set(deltas "")
endif()
list(SORT deltas)
if(RESTTA_SETUP_WITH_DELTAS AND NOT deltas)
    message(WARNING "keine Deltas in ${RESTTA_SETUP_DELTAS}: Setup nur für Installationen mit Nvidia-Patch")
endif()
foreach(d ${deltas})
    get_filename_component(name "${d}" NAME)
    payload_add("${name}" "${d}")
endforeach()
# dgVoodoo2 für Windows 7 und neuer (setup.c: is_win7). Laut Readme von dgVoodoo 2.87.6 ("Redistribution rights")
# darf ein Spiel oder Mod einzelne, unveränderte Komponenten mitliefern: DDraw.dll und D3DImm.dll aus MS/x86 des
# Original-Zips, dazu unsere eigene dgVoodoo.conf. Die DLLs liegen nicht im Repo.
set(RESTTA_SETUP_DGVOODOO "D:/development/projects/re/stta-community-patch/work/dgvoodoo/zip/MS/x86" CACHE PATH
    "MS/x86 aus dgVoodoo2_87_6.zip (DDraw.dll, D3DImm.dll, unverändert), nur lesen")
if(EXISTS "${RESTTA_SETUP_DGVOODOO}/DDraw.dll" AND EXISTS "${RESTTA_SETUP_DGVOODOO}/D3DImm.dll")
    payload_add("DDraw.dll" "${RESTTA_SETUP_DGVOODOO}/DDraw.dll")
    payload_add("D3DImm.dll" "${RESTTA_SETUP_DGVOODOO}/D3DImm.dll")
    payload_add("dgVoodoo.conf" "${CMAKE_CURRENT_SOURCE_DIR}/dgVoodoo.conf")
else()
    message(WARNING "dgVoodoo fehlt in ${RESTTA_SETUP_DGVOODOO}: Setup ohne Wrapper, unter Windows 10/11 startet das Spiel dann nicht")
endif()
string(APPEND payload_h "};\n")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/payload.h" "${payload_h}")
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/payload-$<CONFIG>.rc" CONTENT "${payload_rc}")

# XP mit VS 2022: eigener Einsprungpunkt statt CRT-Start, Subsystem 5.01, kein SSE2 (wie im Community-Patch).
function(restta_xp target entry subsystem)
    target_compile_options(${target} PRIVATE /GS- /arch:IA32)
    target_compile_definitions(${target} PRIVATE WIN32_LEAN_AND_MEAN _WIN32_WINNT=0x0501)
    target_link_options(${target} PRIVATE /ENTRY:${entry} /SUBSYSTEM:${subsystem},5.01 /NODEFAULTLIB
        libcmt.lib libvcruntime.lib)
endfunction()

add_executable(restta_setup WIN32 setup.c setup.rc "${CMAKE_CURRENT_BINARY_DIR}/payload-$<CONFIG>.rc")
add_dependencies(restta_setup stta stta_re d3d)
set_target_properties(restta_setup PROPERTIES OUTPUT_NAME restta-setup)
target_include_directories(restta_setup PRIVATE "${CMAKE_CURRENT_BINARY_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_definitions(restta_setup PRIVATE RESTTA_VERSION="${RESTTA_VERSION}")
if(RESTTA_SETUP_WITH_DELTAS)
    target_compile_definitions(restta_setup PRIVATE RESTTA_WITH_DELTAS)
endif()
target_link_libraries(restta_setup PRIVATE kernel32 user32 gdi32 shell32 ole32 advapi32 comctl32 uuid)
restta_xp(restta_setup entry WINDOWS)
target_link_options(restta_setup PRIVATE /MANIFEST:NO)   # eigenes Manifest steckt in setup.rc

add_executable(test_patchcore test_patchcore.c)
target_link_libraries(test_patchcore PRIVATE advapi32 user32)
add_test(NAME patchcore COMMAND test_patchcore)
