# Core logic as a library so the tests can link it without WinMain.
add_library(p2o_launcher_core STATIC
  src/steam_locator.cpp
  src/vdf.cpp
  src/config.cpp
  src/options.cpp
  src/paths.cpp
)
target_include_directories(p2o_launcher_core PUBLIC src ${CMAKE_BINARY_DIR}/generated)
target_link_libraries(p2o_launcher_core PUBLIC shell32 ole32 advapi32)

# The TwoFly entry: launcher/portal-2.exe
add_executable(portal2_launcher WIN32 src/main.cpp src/launcher.rc)
set_target_properties(portal2_launcher PROPERTIES OUTPUT_NAME "portal-2")
target_link_libraries(portal2_launcher PRIVATE p2o_launcher_core user32)
if(MSVC)
  # The DPI-aware manifest comes from launcher.rc; do not let the linker add another one.
  target_link_options(portal2_launcher PRIVATE /MANIFEST:NO)
endif()
