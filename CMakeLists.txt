cmake_minimum_required(VERSION 3.20)

# Portal 2 Online: launcher + server plugin. Portal 2 on Windows is 32-bit,
# so everything here must be built for Win32 (x86).
project(portal2_online VERSION 0.1.0 LANGUAGES CXX RC)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
  message(FATAL_ERROR "Portal 2 is 32-bit: configure with -A Win32 (Visual Studio) or an x86 toolchain.")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Static CRT: no Visual C++ redistributable needed next to the game.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# Version string for the main menu / logs (AGENTS 5.3):
#   release builds: "0.1.0", other builds: "0.1.0-dev+<hash>".
option(P2O_RELEASE "Build as a tagged release (no -dev suffix)" OFF)
find_package(Git QUIET)
set(P2O_GIT_HASH "nogit")
if(GIT_FOUND)
  execute_process(COMMAND ${GIT_EXECUTABLE} rev-parse --short HEAD
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    OUTPUT_VARIABLE _hash OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
  if(_hash)
    set(P2O_GIT_HASH ${_hash})
  endif()
endif()
if(P2O_RELEASE)
  set(P2O_VERSION_STRING "${PROJECT_VERSION}")
else()
  set(P2O_VERSION_STRING "${PROJECT_VERSION}-dev+${P2O_GIT_HASH}")
endif()
configure_file(common/version.h.in ${CMAKE_BINARY_DIR}/generated/version.h @ONLY)

add_compile_definitions(UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
if(MSVC)
  add_compile_options(/W4 /utf-8)
endif()

add_subdirectory(launcher)
add_subdirectory(plugin)

enable_testing()
add_subdirectory(tests)
