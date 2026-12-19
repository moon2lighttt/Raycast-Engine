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

enable_testing()
add_executable(test_collision
    tests/test_collision.c
    src/map.c
    src/player.c
    src/raycast.c
)
target_include_directories(test_collision PRIVATE include)
if (CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_link_libraries(test_collision PRIVATE m)
endif()
add_test(NAME barrel_collision
    COMMAND test_collision "${CMAKE_CURRENT_SOURCE_DIR}/tests/maps/barrels.map"
)

# Detect target architecture
set(RAYCAST_ARCH "${CMAKE_SYSTEM_PROCESSOR}")

if(APPLE AND CMAKE_OSX_ARCHITECTURES)
    set(RAYCAST_ARCH "${CMAKE_OSX_ARCHITECTURES}")
endif()

# Enable assembly optimizations on supported platforms
option(RAYCAST_USE_ASM "Use ASM when supported" ON)

if(RAYCAST_USE_ASM
   AND CMAKE_SYSTEM_NAME MATCHES "^(Linux|Darwin)$"
   AND RAYCAST_ARCH MATCHES "^(x86_64|amd64|AMD64)$"
   AND CMAKE_SIZEOF_VOID_P EQUAL 8)

    enable_language(ASM)

    target_sources(${PROJECT_NAME}
        PRIVATE
            asm/column_x86_64.S
    )

    target_compile_definitions(${PROJECT_NAME}
        PRIVATE
            RAYCAST_USE_ASM
    )

    # Column rendering benchmark
    add_executable(bench_column
        tests/bench_column.c
        src/column.c
        asm/column_x86_64.S
    )

    target_include_directories(bench_column
        PRIVATE include
    )

    target_compile_definitions(bench_column
        PRIVATE RAYCAST_USE_ASM
    )

    add_test(
        NAME column_equivalence
        COMMAND bench_column --check
    )

    message(STATUS "Wall columns: C + x86-64 ASM")

else()

    message(STATUS "Wall columns: C")

endif()
