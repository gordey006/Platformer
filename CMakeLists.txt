cmake_minimum_required(VERSION 3.20)

project(Platformer VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Поиск исходного файла
if(EXISTS "${CMAKE_SOURCE_DIR}/src/main.cpp")
    set(GAME_SOURCE "${CMAKE_SOURCE_DIR}/src/main.cpp")
elseif(EXISTS "${CMAKE_SOURCE_DIR}/main.cpp")
    set(GAME_SOURCE "${CMAKE_SOURCE_DIR}/main.cpp")
else()
    message(FATAL_ERROR "main.cpp not found. Put it in the project root or src/")
endif()

# Зависимости
find_package(OpenGL REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(GLEW REQUIRED)
find_package(glm CONFIG REQUIRED)

# Исполняемый файл
add_executable(Platformer "${GAME_SOURCE}")

target_link_libraries(Platformer PRIVATE
    OpenGL::GL
    glfw
    GLEW::GLEW
    glm::glm
)

# Предупреждения компилятора
if(MSVC)
    target_compile_options(Platformer PRIVATE /W4)
else()
    target_compile_options(Platformer PRIVATE -Wall -Wextra)
endif()

# Копирование шейдеров рядом с exe после сборки
add_custom_command(TARGET Platformer POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_SOURCE_DIR}/shaders"
    "$<TARGET_FILE_DIR:Platformer>/shaders"
)
