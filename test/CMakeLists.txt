get_filename_component(CURRENT_DIR_NAME ${CMAKE_CURRENT_SOURCE_DIR} NAME)

project ("test")

include(${CMAKE_SOURCE_DIR}/cmake/slangshaders.cmake)

file(GLOB EXEC_SRC CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/${CURRENT_DIR_NAME}/src/*.cpp)
add_executable (${PROJECT_NAME} ${EXEC_SRC})
target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_SOURCE_DIR}/${CURRENT_DIR_NAME}/include)
target_link_libraries(${PROJECT_NAME} PRIVATE CovertEngine) 
if (WIN32)

    target_link_options(${PROJECT_NAME} PRIVATE
        "$<$<CONFIG:Debug>:/SUBSYSTEM:CONSOLE>"
        "$<$<CONFIG:Release>:/SUBSYSTEM:WINDOWS>"
    )
endif()

set_target_properties(${PROJECT_NAME} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/${PROJECT_NAME}"
)

# Usage:
# e.g SourceFile.slang|entryPoint1|entryPoint2
add_slang_shader_target(${PROJECT_NAME}
    SHADERS
    ${CMAKE_SOURCE_DIR}/${CURRENT_DIR_NAME}/assets/shaders/pbr_sphere.slang|vertMain|fragMain
    ${CMAKE_SOURCE_DIR}/${CURRENT_DIR_NAME}/assets/shaders/shader_vert.slang|vertMain
    ${CMAKE_SOURCE_DIR}/${CURRENT_DIR_NAME}/assets/shaders/shader_frag.slang|fragMain
    ${CMAKE_SOURCE_DIR}/${CURRENT_DIR_NAME}/assets/shaders/shader.slang|vertMain|fragMain
    ${CMAKE_SOURCE_DIR}/${CURRENT_DIR_NAME}/assets/shaders/shader_2.slang|vertMain|fragMain
)

# Copy assets to build directory after building (excluding shaders subfolder)
file(GLOB ASSET_ITEMS CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/${CURRENT_DIR_NAME}/assets/*)
foreach(ITEM ${ASSET_ITEMS})
    get_filename_component(ITEM_NAME ${ITEM} NAME)
    if(NOT ITEM_NAME STREQUAL "shaders")
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory ${ITEM} $<TARGET_FILE_DIR:${PROJECT_NAME}>/assets/${ITEM_NAME}
            COMMENT "Copying ${ITEM_NAME}"
        )
    endif()
endforeach()

install(TARGETS ${PROJECT_NAME} RUNTIME_DEPENDENCY_SET deps RUNTIME DESTINATION ${PROJECT_NAME})
install(DIRECTORY $<TARGET_FILE_DIR:${PROJECT_NAME}>/assets DESTINATION ${PROJECT_NAME})
install(RUNTIME_DEPENDENCY_SET deps DESTINATION ${PROJECT_NAME} PRE_EXCLUDE_REGEXES "api-ms-" "ext-ms-" POST_EXCLUDE_REGEXES ".*system32/.*")
