function(Compile_Slang output source entry stage)
    cmake_parse_arguments(SLANG "" "" "DEPENDS;DEFINES;OPTIONS" ${ARGN})
    get_filename_component(output_dir "${output}" DIRECTORY)
    set(dependencies ${source} ${SLANG_DEPENDS}
        "${PROJECT_SOURCE_DIR}/Includes/types.h"
        "${PROJECT_SOURCE_DIR}/Slang Shaders/shader.slang"
        "${PROJECT_SOURCE_DIR}/Includes/ShaderTypes.h")
    set(common_options
        -entry "${entry}" 
        -stage "${stage}"
        -fvk-use-c-layout 
        -matrix-layout-row-major
        -I "${CMAKE_CURRENT_SOURCE_DIR}"
        -I "${PROJECT_SOURCE_DIR}/Includes")
        #-I ${PROJECT_SOURCE_DIR}/Includes)
    foreach(define IN LISTS SLANG_DEFINES)
        list(APPEND common_options -D"${define}")
    endforeach()
    list(APPEND common_options ${SLANG_OPTIONS})
        set(options -capability spvDescriptorHeapEXT)
        if(stage STREQUAL "mesh" OR stage STREQUAL "amplification")
            list(APPEND options -capability spvMeshShadingEXT)
        endif()
        add_custom_command(
            OUTPUT "${output}"
            COMMAND "${CMAKE_COMMAND}" -E make_directory "${output_dir}"
            COMMAND "${SLANGC_EXECUTABLE}" "${source}" 
            -target spirv 
            -profile spirv_1_5
            -emit-spirv-directly 
            -fvk-use-entrypoint-name 
            ${common_options} 
            ${options} 
            -o "${output}"
            COMMAND "${SPIRV_VAL}" 
            --target-env vulkan1.4 
            --scalar-block-layout 
            "${output}"
            DEPENDS ${dependencies}
            VERBATIM
            COMMENT "Compiling and validating Slang ${stage} shader ${entry} to SPIR-V"
        )
endfunction()
