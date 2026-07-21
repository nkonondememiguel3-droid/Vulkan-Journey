cmake_minimum_required (VERSION 3.20)

# Activez Rechargement à chaud pour les compilateurs MSVC si cela est pris en charge.
if (POLICY CMP0141)
  cmake_policy(SET CMP0141 NEW)
  set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<AND:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>,$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>,$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>>")
endif()

project ("vulkan_journey")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# inclure opengl
find_package(OpenGL REQUIRED)

# find vulkan library.
find_package(Vulkan REQUIRED)

include(FetchContent)

# fetch the glfw3 library.
FetchContent_Declare(
	glfw 
	GIT_REPOSITORY https://github.com/glfw/glfw
	GIT_TAG 3.4
)

set(GLFW_BUILD_DOCS OFF CACHE INTERNAL "")
set(GLFW_BUILD_TESTS OFF CACHE INTERNAL "")
set(GLFW_BUILD_EXAMPLES OFF CACHE INTERNAL "")
FetchContent_MakeAvailable(glfw)

# fetch glm library.
FetchContent_Declare(
	glm
	GIT_REPOSITORY https://github.com/g-truc/glm.git
	GIT_TAG 1.0.1
)
FetchContent_MakeAvailable(glm)

# Ajoutez une source à l'exécutable de ce projet.
add_executable (vulkan_journey "main_window.cpp" "main_window.h" "main.cpp")

if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET vulkan_journey PROPERTY CXX_STANDARD 20)
endif()

# include the externals directories.
add_subdirectory(externals)

target_link_libraries(${PROJECT_NAME} PRIVATE glad linmath tinyobjloader glfw OpenGL::GL glm::glm-header-only Vulkan::Vulkan)
