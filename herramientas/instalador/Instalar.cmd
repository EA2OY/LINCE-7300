@echo off
rem SPDX-License-Identifier: GPL-2.0-only
rem Se puede arrastrar encima el 7300_143.zip o el 7300_143.dat de Icom
if not exist "%~dp0instalar.ps1" (
  echo Primero descomprime el ZIP entero en una carpeta y abre Instalar.cmd desde alli.
  echo.
  pause
  exit /b 1
)
if "%~1"=="" (
  powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0instalar.ps1"
) else (
  powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0instalar.ps1" -Firmware "%~1"
)
echo.
pause
