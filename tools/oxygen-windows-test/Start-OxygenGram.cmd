@echo off
setlocal
set "PROFILE=%LOCALAPPDATA%\OxygenGram-Test\profile"
if not exist "%PROFILE%" mkdir "%PROFILE%"
if not exist "%PROFILE%\" (
  echo Failed to create the isolated test profile.
  exit /b 1
)
if not exist "%~dp0bin\OxygenGram.exe" (
  echo Missing bin\OxygenGram.exe. Extract the entire ZIP first.
  exit /b 1
)
start "" "%~dp0bin\OxygenGram.exe" -workdir "%PROFILE%" -noupdate
