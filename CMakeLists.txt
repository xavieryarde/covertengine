# CMakeList.txt : CMake project for CovertEngine, include source and define
# project specific logic here.
#
cmake_minimum_required (VERSION 3.21)

# Enable Hot Reload for MSVC compilers if supported.
if (POLICY CMP0141)
  cmake_policy(SET CMP0141 NEW)
  set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<AND:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>,$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>,$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>>")
endif()

project ("CovertEngine")

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

find_package(SDL3 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(SDL3_image CONFIG REQUIRED)
find_package(Vulkan REQUIRED)
find_package(Ktx CONFIG REQUIRED)
find_package(tinyobjloader CONFIG REQUIRED)
find_path(TINYGLTF_INCLUDE_DIRS "tiny_gltf.h")

# Engine Library
file(GLOB ENGINE_SRC ${CMAKE_SOURCE_DIR}/covertengine/src/*.cpp)
add_library(Engine STATIC ${ENGINE_SRC})
target_include_directories(Engine PUBLIC ${CMAKE_SOURCE_DIR}/covertengine/include ${TINYGLTF_INCLUDE_DIRS})
target_link_libraries(Engine PUBLIC glm::glm SDL3::SDL3 $<IF:$<TARGET_EXISTS:SDL3_image::SDL3_image-shared>,SDL3_image::SDL3_image-shared,SDL3_image::SDL3_image-static> Vulkan::Vulkan KTX::ktx tinyobjloader::tinyobjloader)

# Game Executable
file(GLOB GAME_SRC ${CMAKE_SOURCE_DIR}/game/src/*.cpp)
add_executable (${PROJECT_NAME} ${GAME_SRC})
target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_SOURCE_DIR}/game/include)
target_link_libraries(${PROJECT_NAME} PRIVATE CovertEngine) 

if (WIN32)
    target_link_options(${PROJECT_NAME} PRIVATE
        "$<$<CONFIG:Debug>:/SUBSYSTEM:CONSOLE>"
        "$<$<CONFIG:Release>:/SUBSYSTEM:WINDOWS>"
    )
endif()

# Find Slangc executable path
find_program(SLANGC_EXECUTABLE NAMES slangc)

if (SLANGC_EXECUTABLE)
    message(STATUS "Found slangc: ${SLANGC_EXECUTABLE}")
else ()
    message(STATUS "slangc not found")
endif ()

function(add_slang_shader_target TARGET)
    cmake_parse_arguments(SHADER "" "" "SHADERS" ${ARGN})
    
    set(SHADERS_DIR "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/assets/shaders")
    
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
        
        # shader_vert.slang -> shader_vert.spv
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
            VERBATIM
        )
        
        list(APPEND SHADER_OUTPUTS "${OUTPUT_FILE}")
    endforeach()
    
    add_custom_target(${TARGET}_shaders ALL DEPENDS ${SHADER_OUTPUTS})
    add_dependencies(${TARGET} ${TARGET}_shaders)
endfunction()

# Usage:
# e.g SourceFile.slang|entryPoint1|entryPoint2
add_slang_shader_target(${PROJECT_NAME}
    SHADERS
   
)

# Copy assets to build directory after building (excluding shaders subfolder)
file(GLOB ASSET_ITEMS ${CMAKE_SOURCE_DIR}/assets/*)
foreach(ITEM ${ASSET_ITEMS})
    get_filename_component(ITEM_NAME ${ITEM} NAME)
    if(NOT ITEM_NAME STREQUAL "shaders")
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory ${ITEM} $<TARGET_FILE_DIR:${PROJECT_NAME}>/assets/${ITEM_NAME}
            COMMENT "Copying ${ITEM_NAME}"
        )
    endif()
endforeach()

# adds exe and other necessary files to install dir
set(GAME "A Broken World")
install(TARGETS ${PROJECT_NAME} RUNTIME_DEPENDENCY_SET deps RUNTIME DESTINATION ${GAME})
install(DIRECTORY $<TARGET_FILE_DIR:${PROJECT_NAME}>/assets DESTINATION ${GAME})
install(RUNTIME_DEPENDENCY_SET deps DESTINATION ${GAME} PRE_EXCLUDE_REGEXES "api-ms-" "ext-ms-" POST_EXCLUDE_REGEXES ".*system32/.*")
