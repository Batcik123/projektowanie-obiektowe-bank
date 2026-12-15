@echo off
rem Ustawia kompilator MSVC (cl), jeśli nie jest jeszcze dostępny w tym oknie.
where cl >nul 2>nul && exit /b 0
set VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe
if not exist "%VSWHERE%" (
    echo Nie znaleziono Visual Studio. Zainstaluj Visual Studio 2022 Build Tools z C++.
    exit /b 1
)
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set VSDIR=%%i
rem vcvars64.bat sam szuka vswhere.exe w PATH.
set "PATH=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer;%PATH%"
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul
