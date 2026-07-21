cmake_minimum_required(VERSION 3.10)
project(externallib LANGUAGES C CXX)

# the glad library
add_library(glad STATIC glad/src/gl.c)
target_include_directories(glad PUBLIC glad/include)

# the linmath library
add_library(linmath INTERFACE)
target_include_directories(linmath INTERFACE 
	$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/linmath>
	$<INSTALL_INTERFACE:linmath>
)

# the tinyobjload library
add_library(tinyobjloader INTERFACE)
target_include_directories(linmath INTERFACE 
	$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/tinyloader>
	$<INSTALL_INTERFACE:tinyloader>
)
