# CMakeList.txt : CMake project for Framework, include source and define
# project specific logic here.
#
# CMake dependency management
include(FetchContent)

# Add source to this project's executable.
add_executable (Framework "Framework.cpp" "Framework.h" "CommonResources.h" "CommonResources.cpp" "Camera.h" "RenderCoreV2.hpp" "RenderCoreV2.cpp" "Mesh.cpp" "ModelLoader.cpp" "ModelLoader.h")

if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET Framework PROPERTY CXX_STANDARD 20)
endif()

# Flecs dependency
FetchContent_Declare(Flecs 
GIT_REPOSITORY https://github.com/SanderMertens/flecs.git 
GIT_TAG v4.2.0
)
# Configure Flecs
FetchContent_MakeAvailable(Flecs)
# Link Flecs
target_link_libraries(Framework PRIVATE flecs::flecs_static)

# Disable compiler caching for assimp
set(ASSIMP_BUILD_USE_CCACHE OFF CACHE BOOL "" FORCE)
# Disable assimps unit tests
set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
# Disable assimps installation since were already linking it with fetch contnet
set(ASSIMP_INSTALL OFF CACHE BOOL "" FORCE)
# Assimp dependency
FetchContent_Declare(Assimp
GIT_REPOSITORY https://github.com/assimp/assimp.git
GIT_TAG v6.0.6
)
# Configure Assimp
FetchContent_MakeAvailable(Assimp)
# Link Assimp
target_link_libraries(Framework PRIVATE assimp)
# Copy Assimp DLL to the executable directory
if(WIN32)
add_custom_command(TARGET Framework POST_BUILD
COMMAND ${CMAKE_COMMAND} -E copy_if_different
"$<TARGET_FILE:assimp>"
"$<TARGET_FILE_DIR:Framework>"
VERBATIM
)
endif()

configure_file(../Assets/cube.obj assets/cube.obj COPYONLY)
# TODO: Add tests and install targets if needed.