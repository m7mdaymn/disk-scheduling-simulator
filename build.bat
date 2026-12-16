@echo off
rem Windows build with the Visual Studio C++ compiler (MSVC).
rem Usage:  build.bat          -> builds bin\disksim.exe and bin\disksim_tests.exe
rem         build.bat test     -> builds, then runs the unit tests
rem On Linux use `make` instead (see README.md).
setlocal enabledelayedexpansion
cd /d "%~dp0"

where cl >nul 2>nul
if errorlevel 1 (
    set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
    if not exist "!VSWHERE!" (
        echo Visual Studio C++ tools not found. Install "Desktop development with C++" or use make/g++.
        exit /b 1
    )
    for /f "usebackq delims=" %%i in (`"!VSWHERE!" -latest -property installationPath`) do set "VSDIR=%%i"
    call "!VSDIR!\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
)

if not exist bin mkdir bin
if not exist build mkdir build

set "LIB_SOURCES="
for /r src %%f in (*.cpp) do (
    if /i not "%%~nxf"=="main.cpp" set "LIB_SOURCES=!LIB_SOURCES! "%%f""
)
set "FLAGS=/nologo /std:c++17 /EHsc /W4 /O2 /utf-8 /Iinclude /Fobuild\ /Fdbuild\"

cl %FLAGS% %LIB_SOURCES% src\main.cpp /Fe:bin\disksim.exe
if errorlevel 1 exit /b 1
cl %FLAGS% %LIB_SOURCES% tests\TestMain.cpp tests\CoreTests.cpp tests\MlTests.cpp /Fe:bin\disksim_tests.exe
if errorlevel 1 exit /b 1

echo.
echo Built bin\disksim.exe and bin\disksim_tests.exe
if /i "%~1"=="test" bin\disksim_tests.exe
