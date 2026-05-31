get_filename_component(CURRENT_DIR_NAME ${CMAKE_CURRENT_SOURCE_DIR} NAME)

set(PARENT_DIR_NAME engine)

project (CovertEngine)

find_package(SDL3 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(SDL3_image CONFIG REQUIRED)
find_package(Vulkan REQUIRED)
find_package(Ktx CONFIG REQUIRED)
find_package(tinyobjloader CONFIG REQUIRED)
find_path(TINYGLTF_INCLUDE_DIRS "tiny_gltf.h")

file(GLOB_RECURSE ENGINE_SRC CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/${PARENT_DIR_NAME}/src/*.cpp ${CMAKE_SOURCE_DIR}/${PARENT_DIR_NAME}/external/*.cpp)
add_library(${PROJECT_NAME} STATIC ${ENGINE_SRC})
target_compile_definitions(${PROJECT_NAME} PUBLIC CE_PLATFORM_DESKTOP)
target_compile_definitions(${PROJECT_NAME} PUBLIC CE_GFX_VULKAN)
# target_compile_definitions(${PROJECT_NAME} PRIVATE CE_INTERNAL)
target_include_directories(${PROJECT_NAME} 
    PUBLIC ${CMAKE_SOURCE_DIR}/${PARENT_DIR_NAME}/include
    PRIVATE ${CMAKE_SOURCE_DIR}/${PARENT_DIR_NAME}/src
    PRIVATE ${TINYGLTF_INCLUDE_DIRS}
)
target_link_libraries(${PROJECT_NAME} PUBLIC glm::glm SDL3::SDL3 $<IF:$<TARGET_EXISTS:SDL3_image::SDL3_image-shared>,SDL3_image::SDL3_image-shared,SDL3_image::SDL3_image-static> Vulkan::Vulkan KTX::ktx tinyobjloader::tinyobjloader)