@echo off
chcp 65001 >nul
setlocal EnableDelayedExpansion

set "REPO=https://github.com/TAPOKSYS/rocket-crowbar-reforged"
set "TAG=v0.2.179-alpha"
set "ZIP=rcreforged-0.2.179-alpha.zip"

echo Rocket Crowbar Reforged: install
echo.

set "HL="
for /f "tokens=2,*" %%a in ('reg query "HKCU\Software\Valve\Steam" /v SteamPath 2^>nul ^| find "SteamPath"') do set "STEAM=%%b"
if defined STEAM (
  set "STEAM=!STEAM:/=\!"
  if exist "!STEAM!\steamapps\common\Half-Life\valve" set "HL=!STEAM!\steamapps\common\Half-Life"
  if not defined HL for /f "usebackq tokens=1,2 delims=	 " %%a in ("!STEAM!\steamapps\libraryfolders.vdf") do (
    if /i "%%~a"=="path" (
      set "P=%%~b"
      set "P=!P:\\=\!"
      if exist "!P!\steamapps\common\Half-Life\valve" set "HL=!P!\steamapps\common\Half-Life"
    )
  )
)
if defined HL (
  echo Found Half-Life: !HL!
) else (
  set /p "HL=Half-Life folder not found. Enter the path (the folder that contains valve): "
)
if not exist "!HL!\valve" (
  echo There is no valve folder in "!HL!". Install Half-Life first.
  goto :fail
)

echo.
echo   1 - install the ready build (fast)
echo   2 - build from source (needs Visual Studio; the script can install it)
choice /c 12 /n /m "Choice: "
set "MODE=%errorlevel%"

set "WORK=%TEMP%\rcr-install"
if exist "%WORK%" rmdir /s /q "%WORK%"
mkdir "%WORK%"

if "%MODE%"=="1" (
  echo Downloading %ZIP% ...
  curl -L --fail -o "%WORK%\mod.zip" "%REPO%/releases/download/%TAG%/%ZIP%" || goto :fail
  tar -xf "%WORK%\mod.zip" -C "!HL!" || goto :fail
) else (
  echo Downloading source ...
  curl -L --fail -o "%WORK%\src.zip" "%REPO%/archive/refs/heads/main.zip" || goto :fail
  tar -xf "%WORK%\src.zip" -C "%WORK%" || goto :fail
  for /d %%d in ("%WORK%\*") do set "SRC=%%d"
  set "RCR_NOPAUSE=1"
  call "!SRC!\build-win.bat" || goto :fail
  xcopy /e /i /y "!SRC!\rcreforged" "!HL!\rcreforged" >nul || goto :fail
)

echo.
echo Done. The mod is installed in !HL!\rcreforged
echo Launch: Steam - Half-Life properties - launch options: -game rcreforged
echo (or a shortcut: hl.exe -game rcreforged)
pause
exit /b 0

:fail
echo.
echo Installation failed.
pause
exit /b 1
