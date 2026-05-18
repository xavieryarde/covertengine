find_program(SLANGC_EXECUTABLE NAMES slangc)

if (NOT SLANGC_EXECUTABLE)
    message(FATAL_ERROR "slangc not found in PATH")
endif()

function(add_slang_shader_target TARGET)
    cmake_parse_arguments(SHADER "" "" "SHADERS" ${ARGN})

    set(SHADERS_DIR "${CMAKE_BINARY_DIR}/bin/${PROJECT_NAME}/assets/shaders")
    file(MAKE_DIRECTORY "${SHADERS_DIR}")

    set(SHADER_OUTPUTS "")

    foreach(SHADER_DEF ${SHADER_SHADERS})
        string(REPLACE "|" ";" SHADER_PARTS ${SHADER_DEF})
        list(GET SHADER_PARTS 0 SOURCE)
        list(SUBLIST SHADER_PARTS 1 -1 ENTRIES)

        set(ENTRY_ARGS "")
        foreach(ENTRY ${ENTRIES})
            list(APPEND ENTRY_ARGS -entry ${ENTRY})
        endforeach()

        get_filename_component(SHADER_NAME ${SOURCE} NAME_WE)
        set(OUTPUT_FILE "${SHADERS_DIR}/${SHADER_NAME}.spv")

        add_custom_command(
            OUTPUT "${OUTPUT_FILE}"
            COMMAND "${SLANGC_EXECUTABLE}" "${SOURCE}"
                    -target spirv
                    -profile spirv_1_4
                    -emit-spirv-directly
                    -fvk-use-entrypoint-name
                    ${ENTRY_ARGS}
                    -o "${OUTPUT_FILE}"
            DEPENDS "${SOURCE}"
            COMMENT "Compiling ${SHADER_NAME}.slang"
        )

        list(APPEND SHADER_OUTPUTS "${OUTPUT_FILE}")
    endforeach()

    add_custom_target(${TARGET}_shaders ALL
        DEPENDS ${SHADER_OUTPUTS}
    )

    add_dependencies(${TARGET} ${TARGET}_shaders)
endfunction()
