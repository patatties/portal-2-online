add_executable(p2o_tests test_main.cpp)
target_link_libraries(p2o_tests PRIVATE p2o_launcher_core)
add_test(NAME launcher_core COMMAND p2o_tests)

# The plugin must export CreateInterface and hand out ISERVERPLUGINCALLBACKS002.
add_executable(p2o_plugin_test test_plugin.cpp)
target_include_directories(p2o_plugin_test PRIVATE ${CMAKE_SOURCE_DIR}/plugin/src)
add_dependencies(p2o_plugin_test portal2_plugin)
add_test(NAME plugin_export COMMAND p2o_plugin_test $<TARGET_FILE:portal2_plugin>)
