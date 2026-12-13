add_library(portal2_plugin SHARED
  src/plugin.cpp
  src/features.cpp
  src/plugin.rc
)
set_target_properties(portal2_plugin PROPERTIES OUTPUT_NAME "portal2-online" PREFIX "")
target_include_directories(portal2_plugin PRIVATE src ${CMAKE_BINARY_DIR}/generated)

# The engine reads addons\portal2-online.vdf; ship it next to the DLL in the build output.
add_custom_command(TARGET portal2_plugin POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
          ${CMAKE_CURRENT_SOURCE_DIR}/addons/portal2-online.vdf
          $<TARGET_FILE_DIR:portal2_plugin>/portal2-online.vdf)
