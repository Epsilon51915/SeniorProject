message(STATUS "Reading lower CMakeLists in: ${CMAKE_CURRENT_LIST_DIR}")
include("APISlang.cmake")
#add_subdirectory("shaders")

# Set Shader vars
set(shader ${CMAKE_CURRENT_LIST_DIR}/CubeShader.slang)
set(shader_dir ${CMAKE_CURRENT_BINARY_DIR}/shaders)
set(vertex_code ${shader_dir}/cube.vert.spv)
set(fragment_code ${shader_dir}/cube.frag.spv)


#COMMENT ("ATTEMPTING TO COMPILE SHADERS")
Compile_Slang(${vertex_code} ${shader} vertexMain vertex
    DEPENDS "${PROJECT_SOURCE_DIR}/Includes/RootPointer.h")
Compile_Slang(${fragment_code} ${shader} fragmentMain fragment
    DEPENDS "${PROJECT_SOURCE_DIR}/Includes/RootPointer.h")

add_custom_target(CubeShaders ALL DEPENDS "${vertex_code}" "${fragment_code}")
if(TARGET Framework)
  add_dependencies(Framework CubeShaders)
  add_custom_command(TARGET CubeShaders POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E copy_if_different
          "${vertex_code}"
          "${fragment_code}"
          "$<TARGET_FILE_DIR:Framework>"
      COMMENT "Copying compiled SPIR-V shaders to Framework output directory"
  )
endif()