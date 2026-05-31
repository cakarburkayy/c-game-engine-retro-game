@echo off
echo ========================================
echo Building Vis Soldat with CMake (Clean Build)
echo ========================================
echo.

REM Check CMake
where cmake >nul 2>&1
if %errorlevel% neq 0 (
    echo [ERROR] CMake not found in PATH!
    pause
    exit /b 1
)

echo [OK] CMake found
echo.

REM Check Raylib
if not exist "raylib\src\rcore.c" (
    echo [ERROR] Raylib not found!
    pause
    exit /b 1
)

echo [OK] Raylib found
echo.

REM Clean build directory
echo [INFO] Cleaning build directory...
if exist "build" (
    echo Removing old build files...
    rmdir /s /q build
)

REM Create fresh build directory
mkdir build
cd build

echo [INFO] Running CMake...
REM Set UTF-8 encoding for console
chcp 65001 >nul 2>&1
REM Use MinGW Makefiles with UTF-8 support
REM Set CMAKE to use short paths to avoid encoding issues
set CMAKE_GENERATOR=MinGW Makefiles
cmake .. -DCMAKE_BUILD_TYPE=Release -G "%CMAKE_GENERATOR%" -DCMAKE_CXX_FLAGS="-finput-charset=UTF-8 -fexec-charset=UTF-8" -DCMAKE_C_FLAGS="-finput-charset=UTF-8 -fexec-charset=UTF-8"

if %errorlevel% neq 0 (
    echo.
    echo [ERROR] CMake configuration failed!
    echo.
    pause
    exit /b %errorlevel%
)

echo.
echo [INFO] Building project...
REM Use single-threaded build to avoid path encoding issues
cmake --build . --config Release

if %errorlevel% neq 0 (
    echo.
    echo [ERROR] Build failed!
    echo.
    echo Try running: cmake --build . --config Release
    echo.
    pause
    exit /b %errorlevel%
)

echo.
echo ========================================
echo [SUCCESS] BUILD COMPLETE!
echo ========================================
echo.
if exist "bin\VisSoldat.exe" (
    echo Executable: build\bin\VisSoldat.exe
    dir "bin\VisSoldat.exe" | findstr "VisSoldat.exe"
) else (
    echo [WARNING] Executable not found in expected location
    echo Searching...
    dir /s /b VisSoldat.exe 2>nul
)
echo.
cd ..
pause

