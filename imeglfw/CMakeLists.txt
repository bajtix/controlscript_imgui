cmake_minimum_required(VERSION 3.11)

project(imeglfw)

if(WIN32) # to mingw work as all the others
	set(CMAKE_SHARED_LIBRARY_PREFIX "")
endif(WIN32)

#run in build dir
set (CMAKE_INSTALL_PREFIX ${CMAKE_CURRENT_BINARY_DIR})

set (CMAKE_CXX_STANDARD 11)
set(BAKENDS_FOLDER ${CMAKE_CURRENT_SOURCE_DIR}/cimgui/imgui/backends/)

if (EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/cimgui/imgui/imgui_tables.cpp)
	set(TABLES_SOURCE ${CMAKE_CURRENT_SOURCE_DIR}/cimgui/imgui/imgui_tables.cpp)
else()
	set(TABLES_SOURCE "")
endif()

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/cimgui/imgui/)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/cimgui/)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/cimplot/)
add_definitions("-DIMGUI_USER_CONFIG=\"../cimconfig.h\"")
add_definitions("-DIMGUI_DISABLE_OBSOLETE_FUNCTIONS=1")


set(IMGUI_SOURCES
	${CMAKE_CURRENT_SOURCE_DIR}/cimgui/cimgui.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/cimgui/imgui/imgui.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/cimgui/imgui/imgui_draw.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/cimgui/imgui/imgui_demo.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/cimgui/imgui/imgui_widgets.cpp
	${TABLES_SOURCE}
	${CMAKE_CURRENT_SOURCE_DIR}/cimplot/cimplot.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/cimplot/implot/implot.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/cimplot/implot/implot_demo.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/cimplot/implot/implot_items.cpp

	${CMAKE_CURRENT_SOURCE_DIR}/imguifiledialog/ImGuiFileDialog.cpp
	${CMAKE_CURRENT_SOURCE_DIR}/imguifiledialog/ImGuiFileDialog.h
	${CMAKE_CURRENT_SOURCE_DIR}/imguifiledialog/ImGuiFileDialogConfig.h

	${CMAKE_CURRENT_SOURCE_DIR}/tinyfiledialogs/tinyfiledialogs.c
)

set(IMGUI_LIBRARIES )


add_compile_definitions("IMGUI_IMPL_OPENGL_LOADER_GL3W")

# optional adding freetype
option(IMGUI_FREETYPE "add Freetype2" OFF)

if(IMGUI_FREETYPE)
	message("building with freetype")
	FIND_PACKAGE(freetype REQUIRED PATHS ${FREETYPE_PATH})
	list(APPEND IMGUI_LIBRARIES freetype)
	list(APPEND IMGUI_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/cimgui/imgui/misc/freetype/imgui_freetype.cpp)
	#add_definitions("-DCIMGUI_FREETYPE=1")
	add_definitions("-DIMGUI_ENABLE_FREETYPE=1")
	add_definitions("-DIMGUI_ENABLE_STB_TRUETYPE=1")
endif(IMGUI_FREETYPE)

# opengl3
list(APPEND IMGUI_SOURCES ${BAKENDS_FOLDER}imgui_impl_opengl3.cpp)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/cimgui/imgui/examples/libs/gl3w)
if(WIN32)
       list(APPEND IMGUI_LIBRARIES opengl32)
else(WIN32) # Unix
       list(APPEND IMGUI_LIBRARIES GL)
endif(WIN32)

# GLFW
list(APPEND IMGUI_SOURCES ${BAKENDS_FOLDER}imgui_impl_glfw.cpp)

set(GLFW_VERSION 3.4)
include(FetchContent)
	FetchContent_Declare(
    glfw
    URL https://github.com/glfw/glfw/archive/refs/tags/${GLFW_VERSION}.tar.gz)
	#GIT_REPOSITORY https://github.com/glfw/glfw )

FetchContent_GetProperties(glfw)
if (NOT glfw_POPULATED)
	set(FETCHCONTENT_QUIET NO)
    FetchContent_Populate(glfw)
	set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
	set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
	set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
	if (NOT STATIC_BUILD)
	set(BUILD_SHARED_LIBS ON CACHE BOOL "" FORCE)
	endif()
	add_subdirectory(${glfw_SOURCE_DIR} ${glfw_BINARY_DIR} EXCLUDE_FROM_ALL)
endif()

#if dynamic glfw then install
install(TARGETS glfw RUNTIME DESTINATION ${CMAKE_CURRENT_BINARY_DIR}
					LIBRARY DESTINATION ${CMAKE_CURRENT_BINARY_DIR}
)
#FIND_PACKAGE(glfw3 PATHS "C:/LuaGL/gitsources/BUILDS/GLFW/install" REQUIRED)


if (NOT STATIC_BUILD)
  add_library(imeglfw SHARED ${IMGUI_SOURCES})
else()
  add_library(imeglfw STATIC ${IMGUI_SOURCES})
endif()

if (WIN32)
    target_compile_definitions(imeglfw PUBLIC "-DIMGUI_IMPL_API=extern \"C\" __declspec\(dllexport\)")
	target_compile_definitions(imeglfw PUBLIC "-DIGFD_API=__declspec\(dllexport\)")
else(WIN32)
    target_compile_definitions(imeglfw PUBLIC "-DIMGUI_IMPL_API=extern \"C\" ")
endif(WIN32)

target_link_libraries(imeglfw ${IMGUI_LIBRARIES} glfw)

set(IMEGLFW_INCLUDE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/include)
make_directory(${IMEGLFW_INCLUDE_DIRS})

target_include_directories(imeglfw PUBLIC ${IMEGLFW_INCLUDE_DIRS})
target_compile_definitions(imeglfw PUBLIC -DCIMGUI_USE_OPENGL3 -DCIMGUI_USE_GLFW)

configure_file(${CMAKE_CURRENT_SOURCE_DIR}/cimgui/cimgui.h ${IMEGLFW_INCLUDE_DIRS}/cimgui.h COPYONLY)
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/cimgui/cimgui_impl.h ${IMEGLFW_INCLUDE_DIRS}/cimgui_impl.h COPYONLY)
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/cimplot/cimplot.h ${IMEGLFW_INCLUDE_DIRS}/cimplot.h COPYONLY)
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/imguifiledialog/ImGuiFileDialog.h ${IMEGLFW_INCLUDE_DIRS}/ImGuiFileDialog.h COPYONLY)
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/imguifiledialog/ImGuiFileDialogConfig.h ${IMEGLFW_INCLUDE_DIRS}/ImGuiFileDialogConfig.h COPYONLY)
configure_file(${CMAKE_CURRENT_SOURCE_DIR}/tinyfiledialogs/tinyfiledialogs.h ${IMEGLFW_INCLUDE_DIRS}/tinyfiledialogs.h COPYONLY)
