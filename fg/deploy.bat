@echo off
rem Copy Qt runtime DLLs next to fg.exe so it can run by double-click.
rem Usage: deploy.bat [Release^|Debug]   (default Release)
setlocal
set "CFG=%~1"
if "%CFG%"=="" set "CFG=Release"
set "QTDIR=D:\Qt\6.8.3\msvc2022_64"
set "EXE=%~dp0x64\%CFG%\fg.exe"
if not exist "%EXE%" (
  echo [deploy] not found: "%EXE%"
  echo [deploy] please build %CFG%^|x64 in Visual Studio first.
  pause
  exit /b 1
)
if /i "%CFG%"=="Debug" (
  "%QTDIR%\bin\windeployqt.exe" --debug --no-translations --no-system-d3d-compiler --no-opengl-sw "%EXE%"
) else (
  "%QTDIR%\bin\windeployqt.exe" --release --no-translations --no-system-d3d-compiler --no-opengl-sw "%EXE%"
)
echo [deploy] done: Qt DLLs copied next to "%EXE%"
pause
