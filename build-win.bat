@echo off
chcp 65001 >nul
setlocal
cd /d "%~dp0"

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
set "VSPATH="
if exist "%VSWHERE%" for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSPATH=%%i"

if not defined VSPATH (
  echo Visual Studio with the C++ workload was not found.
  where winget >nul 2>nul
  if errorlevel 1 (
    echo Install Visual Studio Build Tools: https://visualstudio.microsoft.com/downloads/ ^(workload "Desktop development with C++"^), then run the script again.
    goto :fail
  )
  choice /m "Install Visual Studio Build Tools through winget now (several GB)"
  if errorlevel 2 goto :fail
  winget install --id Microsoft.VisualStudio.2022.BuildTools -e --override "--passive --wait --add Microsoft.VisualStudio.Workload.VCTools --add Microsoft.VisualStudio.Component.VC.CMake.Project --includeRecommended"
  if errorlevel 1 goto :fail
  for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSPATH=%%i"
  if not defined VSPATH goto :fail
)

call "%VSPATH%\VC\Auxiliary\Build\vcvars32.bat"
if errorlevel 1 goto :fail

set /p BASE=<rcr\version\VERSION
set /p BUILD=<rcr\version\BUILD
set "VER=%BASE%.%BUILD%"
if not exist build-cmake\rcr_gen mkdir build-cmake\rcr_gen
>build-cmake\rcr_gen\rcr_build.h echo #define RCR_VERSION "%VER%"

cmake -G Ninja -B build-win -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTS=OFF -DCMAKE_CXX_FLAGS="/EHsc /Zc:strictStrings- /D_USE_MATH_DEFINES" -DCMAKE_SHARED_LINKER_FLAGS=/MAP -DCMAKE_MSVC_DEBUG_INFORMATION_FORMAT=Embedded -DCMAKE_POLICY_DEFAULT_CMP0141=NEW
if errorlevel 1 goto :fail
cmake --build build-win
if errorlevel 1 goto :fail

if not exist rcreforged\dlls\ (mkdir rcreforged\dlls || goto :fail)
if not exist rcreforged\cl_dlls\ (mkdir rcreforged\cl_dlls || goto :fail)
copy /y build-win\bin\hl.dll rcreforged\dlls\ >nul || goto :fail
copy /y build-win\bin\rcbot.dll rcreforged\dlls\ >nul || goto :fail
copy /y build-win\bin\SDL2.dll rcreforged\dlls\ >nul || goto :fail
copy /y build-win\bin\vgui.dll rcreforged\dlls\ >nul || goto :fail
copy /y build-win\bin\client.dll rcreforged\cl_dlls\ >nul || goto :fail

echo.
echo Done: hl.dll, rcbot.dll and client.dll were copied into the rcreforged folder.
echo Put the rcreforged folder next to valve in the Half-Life directory and launch the game with -game rcreforged.
if not defined RCR_NOPAUSE pause
exit /b 0

:fail
echo.
echo Build failed.
if not defined RCR_NOPAUSE pause
exit /b 1
