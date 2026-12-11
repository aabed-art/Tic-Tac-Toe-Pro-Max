@echo off
setlocal
cd /d "%~dp0"

set "CMAKE=C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
set "EXE=build\Debug\xo_windows_demo.exe"

if not exist "%EXE%" (
  echo [build] Configuring...
  "%CMAKE%" -S . -B build -G "Visual Studio 17 2022" -A x64
  if errorlevel 1 goto :err

  echo [build] Building xo_windows_demo...
  "%CMAKE%" --build build --config Debug --target xo_windows_demo
  if errorlevel 1 goto :err
)

echo [run] %EXE%
start "" "%EXE%"
goto :eof

:err
echo.
echo Build failed.
pause
exit /b 1
