cmake_minimum_required(VERSION 3.17)
set(CMAKE_C_STANDARD 11)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

set(TEST_BIN ${PROJECT_NAME}_test)
add_executable(${TEST_BIN} ${PROJECT_NAME}_test.c)

target_include_directories(${TEST_BIN} PRIVATE ${INC_PATH})
target_include_directories(${TEST_BIN} PRIVATE "${data_structures_SOURCE_DIR}/include")

target_compile_definitions(${PROJECT_NAME} PRIVATE -DDEBUG)
target_compile_options(${PROJECT_NAME}
    PRIVATE
        -std=c11 -pedantic -pipe -Wall -Wextra -Wno-unused-function
        -ftrapv -fstack-protector-all -fstack-protector-strong
        -fno-strict-aliasing -fno-omit-frame-pointer
        -O0 -DDEBUG -g3
)
