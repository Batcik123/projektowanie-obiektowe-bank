@echo off
rem Kompiluje kod i testy, a potem uruchamia testy JUnit 5.
rem Przy pierwszym uruchomieniu pobiera JUnit (jeden plik .jar) z Maven Central.
cd /d "%~dp0"
chcp 65001 >nul
set JUNIT=lib\junit.jar
set JUNIT_URL=https://repo1.maven.org/maven2/org/junit/platform/junit-platform-console-standalone/1.11.4/junit-platform-console-standalone-1.11.4.jar
if not exist %JUNIT% (
    if not exist lib mkdir lib
    echo Pobieranie JUnit...
    curl -fsSL -o %JUNIT% %JUNIT_URL%
    if errorlevel 1 exit /b 1
)
if exist build\test rmdir /s /q build\test
javac -encoding UTF-8 -d build\test -cp %JUNIT% src\bank\*.java test\bank\*.java
if errorlevel 1 exit /b 1
java -Dstdout.encoding=UTF-8 -jar %JUNIT% execute --class-path build\test --select-package bank --details=tree
