@echo off
rem Builds CAFENOVA and starts it. If Qt is in another folder, change the two lines below.
setlocal
cd /d "%~dp0"
set "QT=C:\Qt\6.12.1\mingw_64"
set "MINGW=C:\Qt\Tools\mingw1510_64\bin"
set "PATH=%MINGW%;%QT%\bin;%PATH%;C:\Program Files\CMake\bin"

cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="%QT%"
if errorlevel 1 goto failed
cmake --build build --parallel 4
if errorlevel 1 goto failed
if not defined NOPAUSE start "" build\CAFENOVA.exe
exit /b 0

:failed
echo The build did not finish. Read the message above.
if not defined NOPAUSE pause
exit /b 1
