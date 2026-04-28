@echo off
echo ========================================
echo PDFParser Environment Check
echo ========================================
echo.

echo Checking build tools...
echo.

set FOUND_COMPILER=0

REM 检查CMake
echo [1/4] Checking CMake...
where cmake >nul 2>nul
if %errorlevel% equ 0 (
    echo   [OK] CMake found at:
    where cmake
    cmake --version | findstr "version"
    set FOUND_CMAKE=1
) else (
    echo   [MISSING] CMake not found in PATH
    set FOUND_CMAKE=0
)
echo.

REM 检查g++ (MinGW)
echo [2/4] Checking MinGW g++...
where g++ >nul 2>nul
if %errorlevel% equ 0 (
    echo   [OK] g++ found at:
    where g++
    g++ --version | findstr "version"
    set FOUND_COMPILER=1
) else (
    echo   [MISSING] g++ not found in PATH
)
echo.

REM 检查mingw32-make
echo [3/4] Checking MinGW make...
where mingw32-make >nul 2>nul
if %errorlevel% equ 0 (
    echo   [OK] mingw32-make found at:
    where mingw32-make
) else (
    echo   [MISSING] mingw32-make not found in PATH
)
echo.

REM 检查MSVC cl
echo [4/4] Checking MSVC cl.exe...
where cl >nul 2>nul
if %errorlevel% equ 0 (
    echo   [OK] cl.exe found at:
    where cl
    set FOUND_COMPILER=1
) else (
    echo   [INFO] cl.exe not found (run from Developer Command Prompt for VS)
)
echo.

echo ========================================
echo Summary
echo ========================================
echo.

if %FOUND_CMAKE% equ 1 (
    if %FOUND_COMPILER% equ 1 (
        echo [SUCCESS] Your environment is ready!
        echo.
        echo Available build options:
        echo   1. Run 'build.bat' for automatic detection
        if exist "g++" (
            echo   2. Run 'build_with_mingw.bat' for MinGW build
        )
        echo   3. If using Visual Studio, run from Developer Command Prompt
        echo      then use 'build_with_vs.bat'
        echo.
    ) else (
        echo [INCOMPLETE] CMake found, but no C++ compiler found.
        echo.
        echo Please install one of the following:
        echo.
        echo Option A: MinGW-w64 (Recommended)
        echo   - Download: https://www.mingw-w64.org/
        echo   - Or use MSYS2: https://www.msys2.org/
        echo   - After install, add bin directory to PATH
        echo     Example: set PATH=C:\mingw64\bin;%%PATH%%
        echo.
        echo Option B: Visual Studio
        echo   - Install Visual Studio 2019+ with C++ workload
        echo   - Run from "Developer Command Prompt for Visual Studio"
        echo.
    )
) else (
    echo [ERROR] CMake not found in PATH.
    echo.
    echo Please install CMake from: https://cmake.org/download/
    echo Or ensure it's added to your system PATH.
    echo.
)

echo ========================================
echo.

pause
