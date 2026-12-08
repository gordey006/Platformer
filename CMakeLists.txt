cmake_minimum_required(VERSION 3.20)

project(CubeJumper3D)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_PREFIX_PATH "C:/msys64/ucrt64")

find_package(OpenGL REQUIRED)
find_package(glfw3 CONFIG REQUIRED)

find_path(GLEW_INCLUDE_DIR GL/glew.h
    PATHS "C:/msys64/ucrt64/include"
    REQUIRED
)

find_library(GLEW_LIBRARY glew32
    PATHS "C:/msys64/ucrt64/lib"
    REQUIRED
)

add_executable(CubeJumper3D
    src/main.cpp
)

target_include_directories(CubeJumper3D PRIVATE
    ${GLEW_INCLUDE_DIR}
)

target_compile_definitions(CubeJumper3D PRIVATE
    SHADER_DIR="${CMAKE_SOURCE_DIR}/shaders"
)

target_link_libraries(CubeJumper3D
    PRIVATE
    glfw
    ${GLEW_LIBRARY}
    OpenGL::GL
)
