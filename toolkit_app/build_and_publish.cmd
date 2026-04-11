@echo off
setlocal
cd /d "%~dp0"
powershell -ExecutionPolicy Bypass -File "%~dp0build_toolkit.ps1"
set EXIT_CODE=%ERRORLEVEL%
if not "%EXIT_CODE%"=="0" (
  echo.
  echo Build/publish failed with exit code %EXIT_CODE%.
  exit /b %EXIT_CODE%
)
echo.
echo Build/publish finished.
exit /b 0
