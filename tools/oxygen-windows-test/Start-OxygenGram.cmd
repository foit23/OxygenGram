@echo off
setlocal
set "PROFILE=%LOCALAPPDATA%\OxygenGram-Test\profile"
if not exist "%PROFILE%" mkdir "%PROFILE%"
if not exist "%PROFILE%\" (
  echo Failed to create the isolated test profile.
  exit /b 1
)
if not exist "%~dp0bin\Telegram.exe" (
  echo Missing bin\Telegram.exe. Extract the entire ZIP first.
  exit /b 1
)
start "" "%~dp0bin\Telegram.exe" -workdir "%PROFILE%" -noupdate
