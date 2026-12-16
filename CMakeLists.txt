cmake_minimum_required(VERSION 3.10.0)

project(raycast-engine VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

find_package(SDL2 REQUIRED)

add_executable(${PROJECT_NAME})

target_sources(${PROJECT_NAME}
    PRIVATE 
        src/main.c
        src/input.c
        src/map.c
        src/player.c
        src/raycast.c
        src/renderer.c
        src/texture.c
        src/column.c
)

target_include_directories(${PROJECT_NAME}
    PRIVATE
        include
        ${SDL2_INCLUDE_DIRS}
)

target_link_libraries(${PROJECT_NAME} 
    PRIVATE 
        ${SDL2_LIBRARIES}
)

if (CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_link_libraries(${PROJECT_NAME} PRIVATE m)
endif()
