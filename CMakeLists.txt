# CMakeLists.txt for standalone busybox cat
#
# Usage:
#   mkdir build && cd build
#   cmake ..
#   make
#
# Or for a release build:
#   cmake -DCMAKE_BUILD_TYPE=Release ..
#   make

cmake_minimum_required(VERSION 3.10)
project(busybox_cat
    VERSION 1.0.0
    DESCRIPTION "Standalone BusyBox cat implementation"
    LANGUAGES C
)

# Set C standard
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Compiler flags
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra)
    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        add_compile_options(-O2)
    endif()
endif()

# Source files
set(SOURCES
    src/cat.c
    src/libbb.c
)

# Header files
set(HEADERS
    src/libbb.h
)

# Create the executable
add_executable(cat ${SOURCES} ${HEADERS})

# Include directories
target_include_directories(cat PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

# Installation
include(GNUInstallDirs)
install(TARGETS cat
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# Optional: Create a symlink as busybox-cat to avoid conflicts
install(CODE "
    execute_process(
        COMMAND ${CMAKE_COMMAND} -E create_symlink
        ${CMAKE_INSTALL_FULL_BINDIR}/cat
        ${CMAKE_INSTALL_FULL_BINDIR}/busybox-cat
    )
")

# Testing
enable_testing()

# Test: basic cat functionality
add_test(NAME test_basic_cat
    COMMAND sh -c "echo 'hello' | $<TARGET_FILE:cat>"
)

# Test: cat -n
add_test(NAME test_cat_numbered
    COMMAND sh -c "echo -e 'a\\nb\\nc' | $<TARGET_FILE:cat> -n | grep '1'"
)

# Test: cat -v
add_test(NAME test_cat_visible
    COMMAND sh -c "printf 'a\\x01b' | $<TARGET_FILE:cat> -v | grep '\\^A'"
)
