# restta-setup.exe: Setup und Deinstallation (docs/installer.md). C ohne C-Laufzeit wie im Community-Patch 0.2.0,
# damit das Setup unter XP startet (die Engine läuft dort auch, tools/xp_check.py prüft das).
# Payload als RCDATA ab ID 2000. Name = Dateiname im Spielordner, payload.h ordnet Namen zu.
set(payload_h "/* Erzeugt von src/setup/CMakeLists.txt */\nstatic const struct { const wchar_t *name; int id; } payload[] = {\n")
set(payload_rc "")
set(id 2000)
macro(payload_add name src)
    string(APPEND payload_h "    { L\"${name}\", ${id} },\n")
    string(APPEND payload_rc "${id} RCDATA \"${src}\"\n")
    math(EXPR id "${id} + 1")
endmacro()
# Die Engine liegt zweimal im Spielordner, aber nur einmal im Setup: restta.exe (die startet der Launcher) und
# StarshipTroopers.exe (alte Verknüpfungen der CD-Installation starten damit die Engine).
payload_add("restta.exe" "$<TARGET_FILE:restta>")
math(EXPR engine_id "${id} - 1")
string(APPEND payload_h "    { L\"StarshipTroopers.exe\", ${engine_id} },\n")
payload_add("restta-launcher.exe" "$<TARGET_FILE:restta-launcher>")
# Lizenz und NOTICE liegen jedem Installationsordner bei (Apache-2.0, Abschnitt 4).
payload_add("re-stta-LICENSE.txt" "${PROJECT_SOURCE_DIR}/LICENSE")
payload_add("re-stta-NOTICE.txt" "${PROJECT_SOURCE_DIR}/NOTICE")
# Licence of the launcher's font Archivo (anvil, OFL 1.1): it has to ship with the launcher.
payload_add("re-stta-OFL.txt" "${anvil_SOURCE_DIR}/third_party/archivo/OFL.txt")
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
add_dependencies(restta_setup restta restta-launcher)
set_target_properties(restta_setup PROPERTIES OUTPUT_NAME restta-setup)
target_include_directories(restta_setup PRIVATE "${CMAKE_CURRENT_BINARY_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_definitions(restta_setup PRIVATE RESTTA_VERSION="${RESTTA_VERSION}")
target_link_libraries(restta_setup PRIVATE kernel32 user32 gdi32 shell32 ole32 advapi32 comctl32 uuid)
restta_xp(restta_setup entry WINDOWS)
target_link_options(restta_setup PRIVATE /MANIFEST:NO)   # eigenes Manifest steckt in setup.rc

add_executable(test_patchcore test_patchcore.c)
target_link_libraries(test_patchcore PRIVATE advapi32 user32)
add_test(NAME patchcore COMMAND test_patchcore)
