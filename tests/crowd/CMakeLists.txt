# Tests der Absturz-Korrekturen für große Horden (#3989): echter Code aus src/, Attrappen für alles Gerufene, keine
# Spieldaten. Je Test <name>.cpp und <name>.parts.
function(add_crowd_test name)
    set(dir ${CMAKE_CURRENT_BINARY_DIR}/${name}_gen)
    set(gen ${dir}/extract.h)
    set(sources)
    file(STRINGS ${name}.parts lines)
    foreach(line IN LISTS lines)
        string(REGEX REPLACE "\\|.*" "" rel "${line}")
        if(rel MATCHES "^=")
            continue()
        endif()
        list(APPEND sources ${CMAKE_SOURCE_DIR}/${rel})
    endforeach()
    add_custom_command(
        OUTPUT ${gen}
        COMMAND ${CMAKE_COMMAND} -DSRC=${CMAKE_SOURCE_DIR} -DPARTS=${CMAKE_CURRENT_SOURCE_DIR}/${name}.parts
                -DOUT=${gen} -P ${CMAKE_CURRENT_SOURCE_DIR}/extract.cmake
        DEPENDS ${sources} ${name}.parts extract.cmake
        VERBATIM)
    add_executable(${name} ${name}.cpp ${gen})
    target_include_directories(${name} PRIVATE ${dir})
    target_compile_options(${name} PRIVATE /wd4100)
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES TIMEOUT 30)
endfunction()

add_crowd_test(crowd_spawn)
add_crowd_test(crowd_neighbour)
add_crowd_test(crowd_path)
add_crowd_test(crowd_batch)
add_crowd_test(crowd_targets)
add_crowd_test(crowd_lock)
