# CMakeList.txt : Top-level CMake project file, do global configuration
# and include sub-projects here.
#
cmake_minimum_required (VERSION 3.29)

# Enable Hot Reload for MSVC compilers if supported.
if (POLICY CMP0141)
  cmake_policy(SET CMP0141 NEW)
  set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<AND:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>,$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>,$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>>")
endif()

project ("Framework")
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_LIST_DIR}/cmake") # Used for finding Vulkan
#list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_LIST_DIR}/doctest")

find_package(doctest CONFIG REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(glm REQUIRED)
find_package(assimp CONFIG REQUIRED)
find_package(Vulkan REQUIRED) # Make sure your system environment variables point to your install root
#find_package(Vulkan::SPIRV-Tools REQUIRED)
#find_package(slang CONFIG HINTS $ENV{VULKAN_SDK}/lib/cmake) # Get the slang that should be installed with Vulkan
find_program(SLANGC_EXECUTABLE NAMES slangc HINTS "$ENV{VULKAN_SDK}/Bin" REQUIRED) # This is how we call the slang compiler
find_program(SPIRV_VAL NAMES spirv-val spirv-val.exe HINTS "$ENV{VULKAN_SDK}/Bin" REQUIRED) # IF we need spirv validation this is it


# Add Our files
#set(Framework_HEADERS "${CMAKE_CURRENT_LIST_DIR}/Includes")



# Create a dummy interface library when C++ 20 module is disabled
add_library(VulkanCppModule INTERFACE)
#add_library(SPRIV_TOOLS STATIC Vulkan::SPIRV-Tools)
add_library(Vulkan::cppm ALIAS VulkanCppModule)
target_link_libraries(VulkanCppModule INTERFACE Vulkan::Vulkan)
target_compile_definitions(VulkanCppModule
	INTERFACE VULKAN_HPP_DISPATCH_LOADER_DYNAMIC=1 VULKAN_HPP_NO_STRUCT_CONSTRUCTORS=1
)

# Include sub-projects, ALWAYS set CXX standard or it all explodes
add_subdirectory("src")

target_include_directories(Framework PRIVATE "${CMAKE_CURRENT_LIST_DIR}/Includes")
if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET Framework PROPERTY CXX_STANDARD 20)
endif()


add_subdirectory("Slang Shaders")

# Note: Wont work under verion CMAKE version 3.13, though we should never be using that anyway
target_link_libraries("Framework" PRIVATE VulkanCppModule glfw glm::glm doctest::doctest assimp::assimp)

# Tests model obj file
configure_file(Assets/pyramid.obj src/assets/pyramid.obj COPYONLY)

set_target_properties(Framework PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:Framework>"
)
