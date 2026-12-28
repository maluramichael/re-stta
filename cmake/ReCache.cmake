# Compile cache for MSVC builds: a new work tree or check folder only compiles what no other one has compiled before.
# ccache is fetched once, on a fixed version and checksum, into .local/ of the main work tree; the cache is ccache's
# own per-user folder (%LOCALAPPDATA%/ccache, or CCACHE_DIR). Nothing of the machine is set up. -DRE_CCACHE=OFF builds
# without it.
# Include after project() and before the first target.
# base_dir makes ccache pass relative paths to cl, which is what makes one work tree's object good for another: also
# __FILE__ is relative then, so code never finds repository files through it (engine/tests: test::repo_dir).
option(RE_CCACHE "Compile with ccache, shared by the work trees of the clone (MSVC only)" ON)
if(NOT MSVC)
  return()
endif()

if(CMAKE_GENERATOR MATCHES "Visual Studio")
  # One cl call per source file, side by side across all projects (a /MP in the environment variable CL would stop
  # ccache): half of the logical cores, the machine is used for other work too, at least 4 for the runners of the CI.
  cmake_host_system_information(RESULT _cores QUERY NUMBER_OF_LOGICAL_CORES)
  math(EXPR _jobs "${_cores} / 2")
  if(_jobs LESS 4)
    set(_jobs 4)
  endif()
  set(CMAKE_VS_GLOBALS "UseMultiToolTask=true" "EnforceProcessCountAcrossBuilds=true" "CL_MPCount=${_jobs}")
endif()

if(NOT RE_CCACHE)
  return()
endif()

set(_version 4.14.4)
set(_name ccache-${_version}-windows-x86_64)
set(_sha256 e3084bd3660319dd27d561edb95e33a926b11ca1617985ea50ed8a2ec24fe80e)

set(_tree "${CMAKE_SOURCE_DIR}")
find_package(Git QUIET)
if(GIT_FOUND)
  execute_process(COMMAND "${GIT_EXECUTABLE}" rev-parse --path-format=absolute --git-common-dir
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}" OUTPUT_VARIABLE _git_dir RESULT_VARIABLE _result
    OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
  if(_result EQUAL 0)
    get_filename_component(_tree "${_git_dir}" DIRECTORY)
  endif()
endif()

set(_ccache "${_tree}/.local/tools/${_name}/ccache.exe")
if(NOT EXISTS "${_ccache}")
  set(_zip "${CMAKE_BINARY_DIR}/${_name}.zip")
  file(DOWNLOAD https://github.com/ccache/ccache/releases/download/v${_version}/${_name}.zip "${_zip}"
    STATUS _status TIMEOUT 120)
  list(GET _status 0 _code)
  if(NOT _code EQUAL 0)
    message(WARNING "ccache not downloaded (${_status}): building without compile cache")
    return()
  endif()
  file(SHA256 "${_zip}" _got)
  if(NOT _got STREQUAL _sha256)
    message(FATAL_ERROR "${_zip} has checksum ${_got}, expected ${_sha256}: not the published ccache ${_version}")
  endif()
  file(ARCHIVE_EXTRACT INPUT "${_zip}" DESTINATION "${CMAKE_BINARY_DIR}/ccache-unpacked")
  file(MAKE_DIRECTORY "${_tree}/.local/tools")
  # Fails if another work tree was faster, then theirs is there.
  file(RENAME "${CMAKE_BINARY_DIR}/ccache-unpacked/${_name}" "${_tree}/.local/tools/${_name}" RESULT _renamed)
endif()

# ccache reads this from the folder it compiles in or a parent: no environment variables needed.
file(WRITE "${CMAKE_BINARY_DIR}/ccache.conf" "base_dir = ${CMAKE_SOURCE_DIR}\nhash_dir = false\n")

if(CMAKE_GENERATOR MATCHES "Visual Studio")
  # MSBuild takes no launcher: ccache stands in as cl.exe and finds the real one in PATH.
  file(COPY_FILE "${_ccache}" "${CMAKE_BINARY_DIR}/cl.exe" ONLY_IF_DIFFERENT)
  list(APPEND CMAKE_VS_GLOBALS "CLToolExe=cl.exe" "CLToolPath=${CMAKE_BINARY_DIR}" "TrackFileAccess=false")
else()
  set(CMAKE_C_COMPILER_LAUNCHER "${_ccache}")
  set(CMAKE_CXX_COMPILER_LAUNCHER "${_ccache}")
endif()
message(STATUS "Compile cache: ${_ccache}")
