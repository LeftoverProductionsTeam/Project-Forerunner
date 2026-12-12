@echo off
setlocal EnableExtensions DisableDelayedExpansion
title Forerunner - Private Extraction
pushd "%~dp0" || exit /b 1

if defined FORERUNNER_PYTHON goto launch
set "FORERUNNER_PYTHON=%USERPROFILE%\.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe"
if exist "%FORERUNNER_PYTHON%" goto launch
set "FORERUNNER_PYTHON=python.exe"

:launch
"%FORERUNNER_PYTHON%" tools\forerunner_playtest.py --private-extraction docs\forerunner\private-extraction.json
set "RESULT=%ERRORLEVEL%"
popd
if not "%RESULT%"=="0" pause
exit /b %RESULT%
