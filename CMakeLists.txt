cmake_minimum_required(VERSION 3.15)
project(AllocatorLab VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

configure_file(version.h.in ${CMAKE_CURRENT_BINARY_DIR}/version.h @ONLY)

add_executable(allocator_lab main.cpp)
target_include_directories(allocator_lab PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_BINARY_DIR}
)

if(MSVC)
    target_compile_options(allocator_lab PRIVATE /W4 /WX- /wd4244 /wd4996)
else()
    target_compile_options(allocator_lab PRIVATE -Wall -Wextra -Wpedantic -Wno-unused-parameter)
endif()

set_target_properties(allocator_lab PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
    RUNTIME_OUTPUT_DIRECTORY_DEBUG ${CMAKE_BINARY_DIR}/bin
    RUNTIME_OUTPUT_DIRECTORY_RELEASE ${CMAKE_BINARY_DIR}/bin
)

install(TARGETS allocator_lab RUNTIME DESTINATION bin)