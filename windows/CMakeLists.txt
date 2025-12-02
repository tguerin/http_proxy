# The Flutter tooling requires that developers have a version of Visual Studio
# installed that includes CMake 3.14 or later. You should not increase this
# version, as doing so will cause the plugin to fail to compile for some
# customers of the plugin.
cmake_minimum_required(VERSION 3.14)

# Project-level configuration.
set(PROJECT_NAME "http_proxy")
project(${PROJECT_NAME} LANGUAGES C CXX)

# Define the plugin library target.
add_library(${PROJECT_NAME}_plugin SHARED
  "../src/proxy_windows.c"
)

# Include headers
target_include_directories(${PROJECT_NAME}_plugin PRIVATE
  "../src"
)

# Apply standard settings for the plugin.
set_target_properties(${PROJECT_NAME}_plugin PROPERTIES
  CXX_VISIBILITY_PRESET hidden
  C_VISIBILITY_PRESET hidden
  OUTPUT_NAME "http_proxy_plugin"
)

# Link against Windows libraries
target_link_libraries(${PROJECT_NAME}_plugin PRIVATE
  winhttp
)

# Symbols are exported by default on Windows.
target_compile_definitions(${PROJECT_NAME}_plugin PRIVATE FLUTTER_PLUGIN_IMPL)

# Set C standard
set_property(TARGET ${PROJECT_NAME}_plugin PROPERTY C_STANDARD 11)

