@echo off
rem Kompiluje i uruchamia wersje Java (wymaga JDK 17 lub nowszego).
cd /d "%~dp0"
chcp 65001 >nul
if exist build\main rmdir /s /q build\main
javac -encoding UTF-8 -d build\main src\bank\*.java
if errorlevel 1 exit /b 1
java -Dstdout.encoding=UTF-8 -Dstdin.encoding=UTF-8 -cp build\main bank.Main
