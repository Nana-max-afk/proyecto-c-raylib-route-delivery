@echo off
title Sistema de Delivery y Rutas Optimas - Dijkstra Raylib
if not exist "SistemaDelivery.exe" (
    echo El ejecutable SistemaDelivery.exe no existe. Ejecuta primero build.bat.
    pause
    exit /b 1
)
SistemaDelivery.exe
if errorlevel 1 (
    echo.
    echo La aplicacion cerro con codigo de error %errorlevel%.
    pause
)
