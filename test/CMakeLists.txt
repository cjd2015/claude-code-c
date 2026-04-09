cmake_minimum_required(VERSION 3.20)
project(codegen_test C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Add executable
add_executable(test_codegen_c test_codegen_c.c)

# Include directories
target_include_directories(test_codegen_c PRIVATE
    ${CMAKE_SOURCE_DIR}/../include
    ${CMAKE_SOURCE_DIR}/../generated
)

# Link with the main library
target_link_libraries(test_codegen_c
    ${CMAKE_SOURCE_DIR}/../build/Debug/claude-code-c.lib
)

# Copy the test file to build directory
file(COPY test_codegen_c.c DESTINATION ${CMAKE_BINARY_DIR})