@echo off
setlocal EnableDelayedExpansion
rem Builds build\Calendar.exe with the MSVC toolchain (static CRT, no runtime dependencies).
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`""!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath"`) do set "VSDIR=%%i"
if not defined VSDIR (
  echo Visual Studio C++ tools not found.
  exit /b 1
)
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1 || exit /b 1
cd /d "%~dp0"
if not exist build mkdir build

rem Version: APP_VERSION if set (the release workflow passes the tag, e.g. v1.2.3), otherwise git describe
rem (1.2.3 on a tagged commit, 1.2.3-4-gabc1234 after it, -dirty with uncommitted changes), otherwise 0.0.0-dev.
if not defined APP_VERSION for /f "delims=" %%v in ('git describe --tags --match "v[0-9]*" --dirty 2^>nul') do set "APP_VERSION=%%v"
if not defined APP_VERSION set "APP_VERSION=0.0.0-dev"
if /i "!APP_VERSION:~0,1!"=="v" set "APP_VERSION=!APP_VERSION:~1!"
set "VMAJ=" & set "VMIN=" & set "VPAT="
for /f "tokens=1-3 delims=.-" %%a in ("!APP_VERSION!") do set "VMAJ=%%a" & set "VMIN=%%b" & set "VPAT=%%c"
for %%n in (VMAJ VMIN VPAT) do (
  if not defined %%n goto badversion
  for /f "delims=0123456789" %%x in ("!%%n!") do goto badversion
)
> build\version_gen.h (
  echo #define APP_VERSION "!APP_VERSION!"
  echo #define APP_VERSION_NUM !VMAJ!,!VMIN!,!VPAT!,0
)
echo Version !APP_VERSION!

rc /nologo /d APP_HAVE_VERSION_GEN /i build /fo build\calendar.res src\calendar.rc || exit /b 1
cl /nologo /std:c++17 /utf-8 /O2 /MT /W4 /EHsc /DUNICODE /D_UNICODE /DAPP_HAVE_VERSION_GEN /Ibuild src\calendar.cpp build\calendar.res /Fo:build\ /Fe:build\Calendar.exe /link /SUBSYSTEM:WINDOWS || exit /b 1
echo Built build\Calendar.exe
exit /b 0

:badversion
echo Version "%APP_VERSION%" must start with major.minor.patch numbers, e.g. v1.2.3.
exit /b 1
