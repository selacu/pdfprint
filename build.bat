@echo off
echo ========================================
echo PDFParser Build Script
echo ========================================
echo.

REM 检查是否在源代码目录
if not exist "CMakeLists.txt" (
    echo Error: Please run this script from the directory containing CMakeLists.txt
    exit /b 1
)

REM 创建构建目录
if not exist "build" (
    mkdir build
)

cd build

echo Checking for available build tools...
echo.

REM 检查是否有可用的编译器
where g++ >nul 2>nul
if %errorlevel% equ 0 (
    echo Found g++ compiler.
    echo Configuring for MinGW Makefiles...
    cmake -G "MinGW Makefiles" ..
    if %errorlevel% equ 0 (
        echo.
        echo Building project...
        cmake --build .
        if %errorlevel% equ 0 (
            echo.
            echo ========================================
            echo Build successful!
            echo Executable: build\bin\pdfparser.exe
            echo ========================================
            echo.
            echo Usage: pdfparser.exe ^<pdf_file^>
        ) else (
            echo Build failed!
            exit /b 1
        )
    ) else (
        echo CMake configuration failed!
        exit /b 1
    )
    exit /b 0
)

REM 检查是否在Visual Studio开发环境中
where cl >nul 2>nul
if %errorlevel% equ 0 (
    echo Found MSVC compiler.
    echo Configuring for NMake Makefiles...
    cmake -G "NMake Makefiles" ..
    if %errorlevel% equ 0 (
        echo.
        echo Building project...
        cmake --build .
        if %errorlevel% equ 0 (
            echo.
            echo ========================================
            echo Build successful!
            echo Executable: build\bin\pdfparser.exe
            echo ========================================
            echo.
            echo Usage: pdfparser.exe ^<pdf_file^>
        ) else (
            echo Build failed!
            exit /b 1
        )
    ) else (
        echo CMake configuration failed!
        exit /b 1
    )
    exit /b 0
)

REM 如果没有找到编译器，显示错误信息
echo.
echo ========================================
echo ERROR: No C++ compiler found!
echo ========================================
echo.
echo To build this project, you need one of the following:
echo.
echo Option 1: MinGW-w64 (Recommended for Windows)
echo   - Download from: https://www.mingw-w64.org/
echo   - Or use MSYS2: https://www.msys2.org/
echo   - After installation, add the bin directory to your PATH
echo   - Example: C:\mingw64\bin
echo.
echo Option 2: Visual Studio
echo   - Install Visual Studio 2019 or later
echo   - Include "Desktop development with C++" workload
echo   - Run this script from "Developer Command Prompt for Visual Studio"
echo.
echo Option 3: LLVM/Clang
echo   - Download LLVM from: https://releases.llvm.org/
echo   - Add clang++ to your PATH
echo.
echo ========================================
echo After installing a compiler, run this script again.
echo ========================================
echo.

pause
exit /b 1
