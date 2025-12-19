cmake_minimum_required(VERSION 3.12.0)
project(cstest LANGUAGES C VERSION 2.0)

set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
add_subdirectory(imeglfw)

set(SOURCES
	src/main.c
	cs/controlscript.c
	cs/w_cseditor.c
)
set(CMAKE_VERBOSE_MAKEFILE ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_COMPILE_WARNING_AS_ERROR OFF)

set(CMAKE_BUILD_TYPE Debug)

add_executable(${PROJECT_NAME} ${SOURCES})

target_compile_definitions(${PROJECT_NAME} PUBLIC -DCIMGUI_DEFINE_ENUMS_AND_STRUCTS)
target_link_libraries(${PROJECT_NAME} PUBLIC imeglfw)
target_compile_options(${PROJECT_NAME} PUBLIC -Wno-initializer-overrides)

target_compile_definitions(${PROJECT_NAME} PUBLIC "-DDEBUG")
