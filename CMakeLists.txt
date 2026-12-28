cmake_minimum_required(VERSION 3.20)
project(satchkv LANGUAGES CXX)

find_package(ZLIB REQUIRED)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_compile_options(-Wall -Wextra -Wpedantic -Wconversion)

add_executable(satchkv src/main.cpp)
add_library(satchkv_core src/store.cpp src/parser.cpp src/logfile.cpp)
target_link_libraries(satchkv_core PRIVATE ZLIB::ZLIB)
target_include_directories(satchkv_core PUBLIC src)
target_link_libraries(satchkv PRIVATE satchkv_core)

enable_testing()
add_executable(store_test tests/store_test.cpp)
target_link_libraries(store_test PRIVATE satchkv_core)
add_test(NAME store_test COMMAND store_test)

add_executable(parser_test tests/parser_test.cpp)
target_link_libraries(parser_test PRIVATE satchkv_core)
add_test(NAME parser_test COMMAND parser_test)

if(UNIX)
    add_executable(partial_write_test tests/partial_write_test.cpp)
    target_link_libraries(partial_write_test PRIVATE satchkv_core)
    add_test(NAME partial_write_test COMMAND partial_write_test)
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND NOT BUILD_SHARED_LIBS)
    add_executable(fsync_test tests/fsync_test.cpp)
    target_link_libraries(fsync_test PRIVATE satchkv_core)
    target_link_options(fsync_test PRIVATE "LINKER:--wrap=fsync")
    add_test(NAME fsync_test COMMAND fsync_test)
endif()
