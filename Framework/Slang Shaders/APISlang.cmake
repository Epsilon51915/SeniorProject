function(NoGraphicsAPI_compile_slang output source entry stage)
    cmake_parse_arguments(SLANG "" "" "DEPENDS;DEFINES;OPTIONS" ${ARGN})
    get_filename_component(output_dir "${output}" DIRECTORY)
    set(dependencies ${source} ${SLANG_DEPENDS}
        ${PROJECT_SOURCE_DIR}/include/NoGraphicsAPI/types.h
        ${PROJECT_SOURCE_DIR}/include/NoGraphicsAPI/shader.slang
        ${PROJECT_SOURCE_DIR}/utility/include/NoGraphicsAPIUtility/shader_types.h)
    set(common_options
        -entry ${entry} -stage ${stage}
        -fvk-use-c-layout -matrix-layout-row-major
        -I ${CMAKE_CURRENT_SOURCE_DIR}
        -I ${PROJECT_SOURCE_DIR}/include
        -I ${PROJECT_SOURCE_DIR}/utility/include)
    foreach(define IN LISTS SLANG_DEFINES)
        list(APPEND common_options -D${define})
    endforeach()
    list(APPEND common_options ${SLANG_OPTIONS})
    if(APPLE)
        add_custom_command(
            OUTPUT ${output}
            BYPRODUCTS ${output}.metal ${output}.air
            COMMAND ${CMAKE_COMMAND} -E make_directory ${output_dir}
            COMMAND ${NOGRAPHICSAPI_SLANGC} ${source} -target metal -DNOGRAPHICSAPI_METAL
                ${common_options} -o ${output}.metal
            COMMAND ${NOGRAPHICSAPI_XCRUN} -sdk ${NOGRAPHICSAPI_METAL_SDK} metal -std=metal4.0
                -target ${NOGRAPHICSAPI_METAL_TARGET} -c ${output}.metal -o ${output}.air
            COMMAND ${NOGRAPHICSAPI_XCRUN} -sdk ${NOGRAPHICSAPI_METAL_SDK} metallib ${output}.air -o ${output}
            DEPENDS ${dependencies}
            VERBATIM
            COMMENT "Compiling Slang ${stage} shader ${entry} to metallib"
        )
    else()
        set(options -capability spvDescriptorHeapEXT)
        if(stage STREQUAL "mesh" OR stage STREQUAL "amplification")
            list(APPEND options -capability spvMeshShadingEXT)
        endif()
        add_custom_command(
            OUTPUT ${output}
            COMMAND ${CMAKE_COMMAND} -E make_directory ${output_dir}
            COMMAND ${NOGRAPHICSAPI_SLANGC} ${source} -target spirv -profile spirv_1_5
                -emit-spirv-directly -fvk-use-entrypoint-name ${common_options} ${options} -o ${output}
            COMMAND ${NOGRAPHICSAPI_SPIRV_VAL} --target-env vulkan1.4 --scalar-block-layout ${output}
            DEPENDS ${dependencies}
            VERBATIM
            COMMENT "Compiling and validating Slang ${stage} shader ${entry} to SPIR-V"
        )
    endif()
endfunction()
