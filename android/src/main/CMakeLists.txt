cmake_minimum_required(VERSION 3.18.1)

project(http_proxy VERSION 1.0.0 LANGUAGES C)

# Add the shared library
add_library(http_proxy SHARED
    ../../../src/proxy_android.c
)

# Include the header directory
target_include_directories(http_proxy PRIVATE
    ../../../src
)

# Find and link the log library (for Android logging if needed)
find_library(log-lib log)

# Link libraries
target_link_libraries(http_proxy
    ${log-lib}
)

# Set C standard
set_target_properties(http_proxy PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
)

