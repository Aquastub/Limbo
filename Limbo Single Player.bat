@echo off
setlocal EnableExtensions
title Limbo - Single Player Edition (Phase 1)

rem Phase 1 is the standalone launch/injection bootstrap. The offline API layer is a later milestone.
rem Keep the existing Play Limbo.bat untouched; this entry point never starts Node.js or a backend.

set "LIMBO=%~dp0"
for %%i in ("%LIMBO%..") do set "ROOT=%%~fi"
set "GAME=%ROOT%\Fortnite (2252016-3240987)"
set "BIN=%GAME%\FortniteGame\Binaries\Win32"
set "INJECTOR=%LIMBO%out\injector.exe"
set "DLL=%LIMBO%out\gameserver.dll"
set "OUT=%LIMBO%out"

echo.
echo  LIMBO - SINGLE PLAYER EDITION
echo  Phase 1: standalone launcher and automatic DLL injection
echo.

if not exist "%BIN%\FortniteLauncher.exe" (
  echo [ERROR] OT6.5 was not found at:
  echo         "%GAME%"
  goto fail
)
if not exist "%INJECTOR%" (
  echo [ERROR] Missing "%INJECTOR%"
  echo         Build Limbo with build.bat or install a matching release.
  goto fail
)
if not exist "%DLL%" (
  echo [ERROR] Missing "%DLL%"
  echo         Build Limbo with build.bat or install a matching release.
  goto fail
)

if not exist "%OUT%" mkdir "%OUT%"
tasklist /fi "imagename eq FortniteClient-Win64-Shipping.exe" | findstr /i "FortniteClient" >nul && (
  echo [ERROR] The OT6.5 client is already running. Close it before launching Limbo.
  goto fail
)

echo  [1/2] Starting the OT6.5 client...
start "OT6.5 - Limbo Single Player" /D "%BIN%" "%BIN%\FortniteLauncher.exe" -epicapp=Fortnite -epicenv=Prod -epicportal -epiclocale=en-us -skippatchcheck

echo.
echo  [2/2] Waiting for the OT6.5 process and injecting gameserver.dll...
"%INJECTOR%" --wait 60 "%DLL%"
if errorlevel 1 (
  echo.
  echo [ERROR] Automatic injection failed. Check "%OUT%\injector.log".
  goto fail
)

echo.
echo  [OK] Limbo was injected into the OT6.5 client.
echo  Injector log: "%OUT%\injector.log"
echo.
echo  PHASE 1 LIMITATION:
echo  This launcher does not start a backend, and the in-process offline API
echo  implementation is not complete yet. Backend-dependent profile, mission,
echo  inventory and reward operations will not work offline at this stage.
echo  The existing Play Limbo.bat remains available for the current backend mode.
echo.
pause
exit /b 0

:fail
echo.
pause
exit /b 1
