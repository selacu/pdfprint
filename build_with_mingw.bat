@echo off
echo ========================================
echo PDFParser Build Script (MinGW)
echo ========================================
echo.

REM 检查是否在源代码目录
if not exist "CMakeLists.txt" (
    echo Error: Please run this script from the directory containing CMakeLists.txt
    exit /b 1
)

REM 检查MinGW g++
where g++ >nul 2>nul
if %errorlevel% neq 0 (
    echo Error: g++ not found in PATH!
    echo.
    echo Please ensure MinGW-w64 is installed and added to your PATH.
    echo Common installation paths:
    echo   - C:\mingw64\bin
    echo   - C:\msys64\mingw64\bin
    echo.
    echo To add to PATH temporarily:
    echo   set PATH=C:\mingw64\bin;%%PATH%%
    echo.
    pause
    exit /b 1
)

echo MinGW g++ found at:
where g++
echo.

REM 检查MinGW make (mingw32-make)
where mingw32-make >nul 2>nul
if %errorlevel% neq 0 (
    echo Error: mingw32-make not found in PATH!
    echo.
    echo Please ensure MinGW-w64 is properly installed.
    pause
    exit /b 1
)

echo MinGW make found at:
where mingw32-make
echo.

REM 创建构建目录
if not exist "build_mingw" (
    mkdir build_mingw
)

cd build_mingw

echo Configuring CMake for MinGW...
echo.

cmake -G "MinGW Makefiles" ..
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
echo Executable: build_mingw\bin\pdfparser.exe
echo.
echo Usage:
echo   bin\pdfparser.exe ^<pdf_file^>
echo.
echo Example:
echo   bin\pdfparser.exe C:\Documents\example.pdf
echo.

pause
