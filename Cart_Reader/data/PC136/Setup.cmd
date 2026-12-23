@echo off
setlocal
pushd "%~dp0" || exit /b 1
set "tool=%TEMP%\PC136Setup-%RANDOM%-%RANDOM%.exe"
set "compiler=%SystemRoot%\Microsoft.NET\Framework\v4.0.30319\csc.exe"
if exist "%tool%" goto failed
if not exist "%compiler%" goto failed
"%compiler%" /nologo /optimize+ /target:exe /out:"%tool%" Builder.cs Identity.cs Known.cs Portable.cs Program.cs Result.cs
if errorlevel 1 goto failed
set "action=--install"
if /i "%~1"=="--restore" set "action=--restore"
for %%I in ("..\..\..\..\..") do "%tool%" %action% "%%~fI"
set "status=%errorlevel%"
del "%tool%"
goto done
:failed
echo Setup failed. Windows .NET Framework 4.5 or newer is required.
set "status=1"
:done
popd
if /i not "%~2"=="--quiet" pause
exit /b %status%
