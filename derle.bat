@echo off
rem TurkceKarakter.exe'yi derler.
rem "x64 Native Tools Command Prompt for VS" icinde calistirilirsa dogrudan derler;
rem degilse Visual Studio / Build Tools kurulumunu vswhere ile kendisi bulur.
setlocal
cd /d "%~dp0"

where cl.exe >nul 2>nul
if not errorlevel 1 goto derle

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (echo Visual Studio Build Tools bulunamadi. & exit /b 1)
set "VCVARS="
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VCVARS=%%i\VC\Auxiliary\Build\vcvars64.bat"
if not defined VCVARS (echo C++ derleyicisi kurulu degil. & exit /b 1)
if not exist "%VCVARS%" (echo vcvars64.bat bulunamadi & exit /b 1)
call "%VCVARS%" >nul 2>nul

:derle
cl /nologo /utf-8 /O1 /GS- /W4 /Zl TurkceKarakter.c /link /SUBSYSTEM:WINDOWS /ENTRY:Giris /NODEFAULTLIB /MANIFEST:EMBED kernel32.lib user32.lib gdi32.lib shell32.lib advapi32.lib
if errorlevel 1 exit /b 1
del /q TurkceKarakter.obj 2>nul
echo.
echo === Ice aktarilan DLL'ler ===
dumpbin /nologo /imports TurkceKarakter.exe | findstr /i "\.dll"
