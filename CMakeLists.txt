cmake_minimum_required(VERSION 3.14)

project(HuffmanCompression
    VERSION 1.0.0
    DESCRIPTION "Huffman Coding for Lossless Data Compression in C++17"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Core library shared by the CLI executable and the test suite
add_library(huffman_core STATIC
    src/HuffmanTree.cpp
    src/BitWriter.cpp
    src/BitReader.cpp
    src/HuffmanCodec.cpp
    src/FileManager.cpp
    src/Statistics.cpp
)

target_include_directories(huffman_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(huffman_core PRIVATE -Wall -Wextra -Wpedantic)
elseif(MSVC)
    target_compile_options(huffman_core PRIVATE /W4)
endif()

# Main CLI application executable
add_executable(huffman
    src/main.cpp
)

target_link_libraries(huffman PRIVATE huffman_core)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(huffman PRIVATE -Wall -Wextra -Wpedantic)
elseif(MSVC)
    target_compile_options(huffman PRIVATE /W4)
endif()

# Automated test executable
enable_testing()

add_executable(huffman_tests
    tests/test_main.cpp
    tests/test_huffman_tree.cpp
    tests/test_compression.cpp
    tests/test_decompression.cpp
    tests/test_edge_cases.cpp
    tests/test_statistics.cpp
)

target_link_libraries(huffman_tests PRIVATE huffman_core)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(huffman_tests PRIVATE -Wall -Wextra -Wpedantic)
elseif(MSVC)
    target_compile_options(huffman_tests PRIVATE /W4)
endif()

add_test(NAME HuffmanUnitAndIntegrationTests COMMAND huffman_tests)
