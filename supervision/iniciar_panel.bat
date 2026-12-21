@echo off
rem Arranca el panel de supervision del TC-20 (doble clic, o desde la terminal).
rem Usa el Python que trae PlatformIO, que ya tiene el paquete del puerto serie.
rem Si no lo encuentra, usa el Python del sistema.
rem Para usar otro puerto:  iniciar_panel.bat COM5

cd /d "%~dp0"
set "PYTHON_DE_PLATFORMIO=%USERPROFILE%\.platformio\penv\Scripts\python.exe"

if exist "%PYTHON_DE_PLATFORMIO%" (
    "%PYTHON_DE_PLATFORMIO%" panel_tc20.py %*
) else (
    python panel_tc20.py %*
)

pause
