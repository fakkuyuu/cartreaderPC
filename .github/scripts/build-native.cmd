@echo off
setlocal
if "%~1"=="" exit /b 2
set "VCENV=%~1"
if not exist "%VCENV%" exit /b 2
call "%VCENV%" >nul
if errorlevel 1 exit /b 1
for %%L in (gba_double_repair gba_native_rx) do (
    cl /nologo /std:c11 /W3 /O2 /MT /LD "%~dp0..\..\pc\%%L.c" /Fe:%%L.dll
    if errorlevel 1 exit /b 1
)
