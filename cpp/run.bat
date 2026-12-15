@echo off
rem Kompiluje i uruchamia wersje C++ (Visual Studio 2022 Build Tools, C++17).
setlocal
cd /d "%~dp0"
call "%~dp0vcvars.bat" || exit /b 1
if not exist build\main mkdir build\main
cl /nologo /std:c++17 /EHsc /utf-8 /W4 /permissive- src\*.cpp /Fo:build\main\ /Fe:build\bank.exe
if errorlevel 1 exit /b 1
rem Konsola w UTF-8 dopiero tutaj: po chcp cmd źle czyta dalsze linie pliku z polskimi znakami.
chcp 65001 >nul
build\bank.exe
