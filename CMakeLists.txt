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
)
FetchContent_MakeAvailable(data_structures)
target_include_directories(${PROJECT_NAME} PRIVATE "${data_structures_SOURCE_DIR}/include")


target_include_directories(${PROJECT_NAME} PUBLIC ${INC_PATH})

option(ENABLE_ASAN "Enable AddressSanitizer" OFF)
if(ENABLE_ASAN)
    # Flag per il compilatore
    target_compile_options(${PROJECT_NAME} PRIVATE -fsanitize=address,undefined,null,alignment,leak,pointer-compare,pointer-subtract,unreachable)

    # Flag per il linker
    target_link_options(${PROJECT_NAME} PRIVATE -fsanitize=address,undefined,null,alignment,leak,pointer-compare,pointer-subtract,unreachable)
endif()



if(CMAKE_BUILD_TYPE STREQUAL "Debug")
  target_compile_options(${PROJECT_NAME}
      PRIVATE
        -Wall -Wextra -Wno-unused-function -pedantic -pipe
        -ftrapv -fstack-protector-all -fstack-protector-strong
        -fno-strict-aliasing
        -g3 -fno-omit-frame-pointer
        -O0
        -DDEBUG
  )

  # yay -S --noconfirm doctest
  include(CTest)
  if(BUILD_TESTING)
      message("Config build type: ${CMAKE_BUILD_TYPE}")
      #add_subdirectory(tests)

      set(TEST_BIN test_c)
      add_executable(${TEST_BIN} tests/test.c)
      target_include_directories(${TEST_BIN} PUBLIC ${INC_PATH})
      target_include_directories(${TEST_BIN} PRIVATE "${data_structures_SOURCE_DIR}/include")

      add_test(
              NAME ${TEST_BIN}
              COMMAND ${EXECUTABLE_OUTPUT_PATH}/${TEST_BIN} --exit=true --force-colors=true -s
      )
  endif()

elseif(CMAKE_BUILD_TYPE STREQUAL "Release")
  target_compile_options(${PROJECT_NAME}
      PRIVATE
          -std=c11
          -pedantic -Wall -Wextra -Wno-unused-function -pipe
          -fno-builtin-memcpy
          -DNDEBUG
          -Ofast -ffast-math -funroll-loops -march=native -mtune=native
          -funswitch-loops -ftree-vectorize -fivopts -fmodulo-sched -flto
  )
endif()
