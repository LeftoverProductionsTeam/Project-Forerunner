@echo off
setlocal EnableExtensions DisableDelayedExpansion
title Forerunner - Private Extraction
pushd "%~dp0" || exit /b 1

if defined FORERUNNER_PYTHON goto launch
set "FORERUNNER_PYTHON=%USERPROFILE%\.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe"
if exist "%FORERUNNER_PYTHON%" goto launch
set "FORERUNNER_PYTHON=python.exe"

:launch
if "%~1"=="" goto pinned
title Forerunner - Private Spark Playtest
"%FORERUNNER_PYTHON%" tools\forerunner_playtest.py --private-extraction docs\forerunner\private-extraction.json --spark-map "%~f1"
goto done
:pinned
"%FORERUNNER_PYTHON%" tools\forerunner_playtest.py --private-extraction docs\forerunner\private-extraction.json
:done
set "RESULT=%ERRORLEVEL%"
popd
if not "%RESULT%"=="0" pause
exit /b %RESULT%
