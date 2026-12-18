@echo off
setlocal EnableDelayedExpansion
rem Builds and runs build\tests.exe (unit tests for the date, fiscal and parsing code).
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`""!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath"`) do set "VSDIR=%%i"
if not defined VSDIR (
  echo Visual Studio C++ tools not found.
  exit /b 1
)
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1 || exit /b 1
cd /d "%~dp0"
if not exist build mkdir build
cl /nologo /std:c++17 /utf-8 /Od /MT /W4 /EHsc /DUNICODE /D_UNICODE tests\tests.cpp /Fo:build\ /Fe:build\tests.exe /link /SUBSYSTEM:CONSOLE || exit /b 1
build\tests.exe
