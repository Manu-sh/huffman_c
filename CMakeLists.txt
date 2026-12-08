cmake_minimum_required(VERSION 3.17)

project(huffman_c C)
set(CMAKE_C_STANDARD 11)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
    #set(CMAKE_BUILD_TYPE Release)
    set(CMAKE_BUILD_TYPE Debug)
endif()

set(INC_PATH  ${PROJECT_SOURCE_DIR}/include)
set(SRC_PATH  ${PROJECT_SOURCE_DIR}/src)

# equivalent of: strip --strip-all
set(CMAKE_C_FLAGS_RELEASE "${CMAKE_C_FLAGS_RELEASE} -s")
add_link_options($<$<CONFIG:RELEASE>:-s>)

add_executable(${PROJECT_NAME} main.c)


include(FetchContent)
FetchContent_Declare(
  data_structures
  GIT_REPOSITORY https://github.com/Manu-sh/data_structures.git
  SOURCE_SUBDIR  "no-cmake-here"
  GIT_TAG        origin/dev
)
FetchContent_MakeAvailable(data_structures)
target_include_directories(${PROJECT_NAME} PRIVATE "${data_structures_SOURCE_DIR}/include")


target_include_directories(${PROJECT_NAME} PUBLIC ${INC_PATH})
target_compile_definitions(${PROJECT_NAME} PUBLIC -D_DEFAULT_SOURCE) # required to enable htole32() macro

option(ENABLE_ASAN "Enable AddressSanitizer" OFF)
if(ENABLE_ASAN)
    # Flag per il compilatore
    target_compile_options(${PROJECT_NAME} PRIVATE -fsanitize=address,undefined,null,alignment,leak,pointer-compare,pointer-subtract,unreachable)

    # Flag per il linker
    target_link_options(${PROJECT_NAME} PRIVATE -fsanitize=address,undefined,null,alignment,leak,pointer-compare,pointer-subtract,unreachable)
endif()


if(CMAKE_BUILD_TYPE STREQUAL "Debug")

  target_compile_definitions(${PROJECT_NAME} PRIVATE -DDEBUG)
  target_compile_options(${PROJECT_NAME}
      PRIVATE
        -Wall -Wextra -Wno-unused-function -pedantic -pipe
        -ftrapv -fstack-protector-all -fstack-protector-strong
        -fno-strict-aliasing -fno-omit-frame-pointer
        -O0 -g3
  )

  message("Config build type: ${CMAKE_BUILD_TYPE}")
  add_subdirectory(tests)

elseif(CMAKE_BUILD_TYPE STREQUAL "Release")

  target_compile_definitions(${PROJECT_NAME} PRIVATE -DNDEBUG)
  target_compile_options(${PROJECT_NAME}
      PRIVATE
          -std=c11 -pedantic -Wall -Wextra -Wno-unused-function -pipe
          -Ofast -ffast-math -funroll-loops -march=native -mtune=native
          -funswitch-loops -ftree-vectorize -fivopts -fmodulo-sched -flto
          -fno-builtin-memcpy
  )
endif()
