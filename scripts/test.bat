@echo off
setlocal

if not exist build\huffman_tests.exe (
    call "%~dp0build.bat"
    if %errorlevel% neq 0 exit /b %errorlevel%
)

where ctest >nul 2>&1
if %errorlevel% equ 0 if exist build\CTestTestfile.cmake (
    ctest --test-dir build --output-on-failure
    exit /b %errorlevel%
)

build\huffman_tests.exe
exit /b %errorlevel%
