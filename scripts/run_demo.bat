@echo off
setlocal

if not exist build\huffman.exe (
    call "%~dp0build.bat"
    if %errorlevel% neq 0 exit /b %errorlevel%
)

echo === Running Huffman Demo ===
build\huffman.exe demo
if %errorlevel% neq 0 exit /b %errorlevel%

echo.
echo === Analyzing examples\sample.txt ===
build\huffman.exe analyze examples\sample.txt
exit /b %errorlevel%
