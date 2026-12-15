@echo off
rem Kompiluje kod i testy, a potem uruchamia testy Catch2.
rem Przy pierwszym uruchomieniu pobiera Catch2 (jeden plik catch.hpp) z GitHuba.
setlocal enabledelayedexpansion
cd /d "%~dp0"
call "%~dp0vcvars.bat" || exit /b 1
if not exist lib\catch.hpp (
    if not exist lib mkdir lib
    echo Pobieranie Catch2...
    curl -fsSL -o lib\catch.hpp https://github.com/catchorg/Catch2/releases/download/v2.13.10/catch.hpp
    if errorlevel 1 exit /b 1
)
if not exist build\test mkdir build\test
set FLAGS=/nologo /std:c++17 /EHsc /utf-8 /W4 /permissive- /Isrc /Ilib
rem Funkcja main z Catch2 kompiluje się długo, więc robimy to tylko raz.
if not exist build\test\catch_main.obj (
    cl %FLAGS% /c test\catch_main.cpp /Fo:build\test\catch_main.obj
    if errorlevel 1 exit /b 1
)
set SOURCES=
for %%f in (src\*.cpp) do if /i not "%%~nxf"=="main.cpp" set SOURCES=!SOURCES! %%f
cl %FLAGS% !SOURCES! test\test_bank.cpp build\test\catch_main.obj /Fo:build\test\ /Fe:build\tests.exe
if errorlevel 1 exit /b 1
rem Konsola w UTF-8 dopiero tutaj: po chcp cmd źle czyta dalsze linie pliku z polskimi znakami.
chcp 65001 >nul
build\tests.exe %*
