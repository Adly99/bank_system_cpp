@echo off
setlocal

set "PROJECT_ROOT=%~dp0"
if "%PROJECT_ROOT:~-1%"=="\" set "PROJECT_ROOT=%PROJECT_ROOT:~0,-1%"

set "BUILD_DIR=build"
set "CONFIG=Debug"
set "CPP_STANDARD=17"
set "GENERATOR=Ninja"
set "TOOLCHAIN_FILE=%PROJECT_ROOT%\cmake\toolchains\msvc-ninja.cmake"
set "CLEAN=0"
set "BUILD_DOCS=0"

if not "%~1"=="" set "BUILD_DIR=%~1"
if not "%~2"=="" set "CONFIG=%~2"
if not "%~3"=="" set "CPP_STANDARD=%~3"
if /I "%~4"=="clean" set "CLEAN=1"
if /I "%~4"=="docs" set "BUILD_DOCS=1"
if /I "%~5"=="clean" set "CLEAN=1"
if /I "%~5"=="docs" set "BUILD_DOCS=1"

if not "%CPP_STANDARD%"=="14" if not "%CPP_STANDARD%"=="17" (
    echo [ERROR] C++ standard must be 14 or 17.
    exit /b 1
)

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
set "VCVARS="
set "NINJA_EXE="

if exist "%VSWHERE%" (
    for /f "usebackq delims=" %%I in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do (
        set "VS_INSTALL=%%I"
    )
)

if defined VS_INSTALL (
    if exist "%VS_INSTALL%\VC\Auxiliary\Build\vcvars64.bat" (
        set "VCVARS=%VS_INSTALL%\VC\Auxiliary\Build\vcvars64.bat"
    )
    if exist "%VS_INSTALL%\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe" (
        set "NINJA_EXE=%VS_INSTALL%\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe"
    )
)

if not defined VCVARS if exist "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" (
    set "VCVARS=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
)

if not defined VCVARS if exist "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" (
    set "VCVARS=C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
)

if not defined NINJA_EXE if exist "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe" (
    set "NINJA_EXE=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe"
)

if not defined NINJA_EXE if exist "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe" (
    set "NINJA_EXE=C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe"
)

if not defined VCVARS (
    echo [ERROR] Unable to locate vcvars64.bat. Install Visual Studio Build Tools with C++ support.
    exit /b 1
)

if not defined NINJA_EXE (
    echo [ERROR] Unable to locate ninja.exe.
    exit /b 1
)

call "%VCVARS%" >nul
if errorlevel 1 (
    echo [ERROR] Failed to initialize the MSVC developer environment.
    exit /b 1
)

if "%CLEAN%"=="1" (
    if exist "%PROJECT_ROOT%\%BUILD_DIR%" rmdir /S /Q "%PROJECT_ROOT%\%BUILD_DIR%"
)

if not exist "%PROJECT_ROOT%\%BUILD_DIR%\CMakeCache.txt" (
    cmake -S "%PROJECT_ROOT%" ^
          -B "%PROJECT_ROOT%\%BUILD_DIR%" ^
          -G "%GENERATOR%" ^
          -DCMAKE_BUILD_TYPE=%CONFIG% ^
          -DBANK_SYSTEM_CXX_STANDARD=%CPP_STANDARD% ^
          -DCMAKE_EXPORT_COMPILE_COMMANDS=ON ^
          "-DCMAKE_TOOLCHAIN_FILE=%TOOLCHAIN_FILE%" ^
          "-DCMAKE_MAKE_PROGRAM=%NINJA_EXE%"
) else (
    cmake -S "%PROJECT_ROOT%" ^
          -B "%PROJECT_ROOT%\%BUILD_DIR%" ^
          -G "%GENERATOR%" ^
          -DCMAKE_BUILD_TYPE=%CONFIG% ^
          -DBANK_SYSTEM_CXX_STANDARD=%CPP_STANDARD% ^
          -DCMAKE_EXPORT_COMPILE_COMMANDS=ON ^
          "-DCMAKE_MAKE_PROGRAM=%NINJA_EXE%"
)
if errorlevel 1 exit /b 1

cmake --build "%PROJECT_ROOT%\%BUILD_DIR%" --config %CONFIG%
if errorlevel 1 exit /b 1

if "%BUILD_DOCS%"=="1" (
    cmake --build "%PROJECT_ROOT%\%BUILD_DIR%" --config %CONFIG% --target docs
    if errorlevel 1 exit /b 1
)

@REM if exist "%PROJECT_ROOT%\%BUILD_DIR%\compile_commands.json" (
@REM     copy /Y "%PROJECT_ROOT%\%BUILD_DIR%\compile_commands.json" "%PROJECT_ROOT%\compile_commands.json" >nul
@REM     echo Copied compile_commands.json to the project root.
@REM )

echo Build completed successfully.
exit /b 0
