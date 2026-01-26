cmake_minimum_required(VERSION 3.10)
project(OpenGLScene LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Enable vcpkg toolchain
if(DEFINED ENV{VCPKG_ROOT})
    set(CMAKE_TOOLCHAIN_FILE "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake"
        CACHE STRING "Vcpkg toolchain file")
endif()


find_package(OpenGL REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(GLEW CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)

add_executable(scene
    src/main.cpp
)

add_library(stb INTERFACE)
target_include_directories(stb INTERFACE ${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/include)
target_link_libraries(scene PRIVATE stb)

find_package(tinyobjloader CONFIG REQUIRED)
target_link_libraries(scene PRIVATE tinyobjloader::tinyobjloader)

find_package(assimp CONFIG REQUIRED)

target_link_libraries(scene PRIVATE
    OpenGL::GL
    glfw
    GLEW::GLEW
    glm::glm
    assimp::assimp
)
