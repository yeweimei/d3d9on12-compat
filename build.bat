@echo off
setlocal enabledelayedexpansion
rem Build a 32-bit (x86) d3d9.dll shim. Requires Visual Studio Build Tools with the C++ x86 toolset.
set "VCVARS="
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if exist "%VSWHERE%" (
  for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -find VC\Auxiliary\Build\vcvars32.bat`) do set "VCVARS=%%i"
)
if not defined VCVARS (
  echo Could not locate vcvars32.bat. Install Visual Studio Build Tools with the C++ x86 toolset.
  exit /b 1
)
call "%VCVARS%" >nul
if errorlevel 1 exit /b 1
cd /d "%~dp0"
if not exist "bin\x86" mkdir "bin\x86"
cl /nologo /LD /O2 /MT /EHsc /W4 /D_CRT_SECURE_NO_WARNINGS src\d3d9_compat.cpp /link /DEF:src\d3d9_compat.def /OUT:bin\x86\d3d9.dll /IMPLIB:bin\x86\d3d9_compat.lib
if errorlevel 1 exit /b 1
echo Built bin\x86\d3d9.dll
