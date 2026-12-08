@echo off
setlocal

echo ========================================================
echo  Compilando Sistema de Delivery - Rutas Optimas Dijkstra
echo ========================================================
echo.

rem 1. Detectar instalacion de Visual Studio Build Tools / Community
set "VSINSTALL=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools"
if not exist "%VSINSTALL%\VC\Auxiliary\Build\vcvarsall.bat" (
    set "VSINSTALL=C:\Program Files\Microsoft Visual Studio\2022\Community"
)
if not exist "%VSINSTALL%\VC\Auxiliary\Build\vcvarsall.bat" (
    set "VSINSTALL=C:\Program Files\Microsoft Visual Studio\2022\Professional"
)
if not exist "%VSINSTALL%\VC\Auxiliary\Build\vcvarsall.bat" (
    set "VSINSTALL=C:\Program Files\Microsoft Visual Studio\2022\Enterprise"
)

if not exist "%VSINSTALL%\VC\Auxiliary\Build\vcvarsall.bat" (
    echo [ERROR] No se encontro vcvarsall.bat.
    echo Asegurate de tener instalado Visual Studio con el componente de C++.
    if "%1"=="" pause
    exit /b 1
)

echo [1/3] Configurando entorno MSVC x64...
call "%VSINSTALL%\VC\Auxiliary\Build\vcvarsall.bat" x64 > nul
if errorlevel 1 (
    echo [ERROR] Fallo la inicializacion del entorno MSVC.
    if "%1"=="" pause
    exit /b 1
)

echo [2/3] Compilando codigo fuente con optimizaciones C++17...
cl.exe /nologo /EHsc /std:c++17 /O2 /MD /I include /I raylib\raylib-6.0_win64_msvc16\include src\main.cpp src\Grafo.cpp src\Visualizador.cpp /Fe:SistemaDelivery.exe /link /LIBPATH:raylib\raylib-6.0_win64_msvc16\lib raylib.lib gdi32.lib user32.lib shell32.lib winmm.lib opengl32.lib /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup

if errorlevel 1 (
    echo.
    echo [ERROR] Ocurrio un error durante la compilacion.
    if "%1"=="" pause
    exit /b 1
)

rem Copiar raylib.dll si es necesario
if exist raylib\raylib-6.0_win64_msvc16\lib\raylib.dll (
    copy /Y raylib\raylib-6.0_win64_msvc16\lib\raylib.dll . > nul
)

echo.
echo [3/3] EXITO: Ejecutable generado correctamente: SistemaDelivery.exe
echo ========================================================
echo Para ejecutar la aplicacion escribe: SistemaDelivery.exe
echo ========================================================
echo.

if "%1"=="" (
    pause
)
exit /b 0
