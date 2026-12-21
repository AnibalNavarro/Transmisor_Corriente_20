# Panel de supervisión

Programa para la PC que hace de **maestro Modbus** del TC-20 y lo muestra en el navegador.
Cumple, en pequeño, el papel del nivel de supervisión de una planta.

## Cómo abrirlo

1. Conectar el equipo a la PC.
2. Si el puerto no es `COM7`, cambiar `PUERTO` al principio de `panel_tc20.py`.
3. Doble clic en `iniciar_panel.bat`.
4. Se abre `http://localhost:8020`. Para cerrarlo, cerrar la ventana negra.

Usa el Python que instala PlatformIO, así que no hace falta instalar nada más.

## Archivos

| Archivo | Qué hace |
|---|---|
| `iniciar_panel.bat` | Arranca el panel |
| `panel_tc20.py` | Consulta al TC-20 cada 0,5 s y publica la página |
| `pagina.html` | Pantalla principal: corriente, máquina de estados, gráfico, umbral, diagnóstico y comunicación |
| `pruebas.html` | Pruebas de falla y reinicio del equipo |
| `planilla_excel.py` | Arma la planilla del botón «Guardar datos» |

Las planillas se guardan en `../ensayos/datos_del_panel`.
