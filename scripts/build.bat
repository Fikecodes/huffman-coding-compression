@echo off
setlocal

where cmake >nul 2>&1
if %errorlevel% equ 0 (
    echo [BUILD] Configuring with CMake...
    cmake -S . -B build
    if %errorlevel% neq 0 exit /b %errorlevel%
    echo [BUILD] Building targets...
    cmake --build build
    exit /b %errorlevel%
)

set "CXX_COMPILER="
where g++ >nul 2>&1
if %errorlevel% equ 0 (
    set "CXX_COMPILER=g++"
) else if exist "C:\Program Files (x86)\Dev-Cpp\MinGW64\bin\g++.exe" (
    set "CXX_COMPILER=C:\Program Files (x86)\Dev-Cpp\MinGW64\bin\g++.exe"
)

if "%CXX_COMPILER%"=="" (
    echo Error: Neither cmake nor g++ was found on PATH.
    exit /b 1
)

if not exist build mkdir build

echo [BUILD] Compiling with "%CXX_COMPILER%"...
"%CXX_COMPILER%" -std=c++14 -O2 -Wall -Wextra -Wpedantic -Iinclude ^
    src\main.cpp src\HuffmanTree.cpp src\BitWriter.cpp src\BitReader.cpp ^
    src\HuffmanCodec.cpp src\FileManager.cpp src\Statistics.cpp ^
    -o build\huffman.exe
if %errorlevel% neq 0 exit /b %errorlevel%

"%CXX_COMPILER%" -std=c++14 -O2 -Wall -Wextra -Wpedantic -Iinclude ^
    tests\test_main.cpp tests\test_huffman_tree.cpp tests\test_compression.cpp ^
    tests\test_decompression.cpp tests\test_edge_cases.cpp tests\test_statistics.cpp ^
    src\HuffmanTree.cpp src\BitWriter.cpp src\BitReader.cpp ^
    src\HuffmanCodec.cpp src\FileManager.cpp src\Statistics.cpp ^
    -o build\huffman_tests.exe
if %errorlevel% neq 0 exit /b %errorlevel%

echo [BUILD] Build succeeded: build\huffman.exe and build\huffman_tests.exe
exit /b 0
