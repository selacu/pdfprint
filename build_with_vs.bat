@echo off
echo ========================================
echo PDFParser Build Script (Visual Studio)
echo ========================================
echo.

REM 检查是否在源代码目录
if not exist "CMakeLists.txt" (
    echo Error: Please run this script from the directory containing CMakeLists.txt
    exit /b 1
)

REM 检查是否在Visual Studio开发环境中
where cl >nul 2>nul
if %errorlevel% neq 0 (
    echo Error: MSVC compiler not found!
    echo.
    echo This script must be run from "Developer Command Prompt for Visual Studio".
    echo.
    echo Instructions:
    echo   1. Open Start Menu
    echo   2. Search for "Developer Command Prompt for VS 2022" (or your version)
    echo   3. Run it
    echo   4. Navigate to this directory: cd /d %cd%
    echo   5. Run this script again: build_with_vs.bat
    echo.
    pause
    exit /b 1
)

echo Visual Studio Developer Command Prompt detected.
echo.
echo MSVC compiler found at:
where cl
echo.

REM 创建构建目录
if not exist "build_vs" (
    mkdir build_vs
)

cd build_vs

echo Configuring CMake for Visual Studio NMake...
echo.

cmake -G "NMake Makefiles" ..
if %errorlevel% neq 0 (
    echo.
    echo CMake configuration failed!
    pause
    exit /b 1
)

echo.
echo Building project...
echo.

cmake --build .
if %errorlevel% neq 0 (
    echo.
    echo Build failed!
    pause
    exit /b 1
)

echo.
echo ========================================
echo Build successful!
echo ========================================
echo.
echo Executable: build_vs\bin\pdfparser.exe
echo.
echo Usage:
echo   bin\pdfparser.exe ^<pdf_file^>
echo.
echo Example:
echo   bin\pdfparser.exe C:\Documents\example.pdf
echo.

pause
