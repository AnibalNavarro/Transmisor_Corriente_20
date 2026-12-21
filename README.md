# TC-20: transmisor de corriente alterna con salida Modbus RTU

Trabajo final de **Electrónica Industrial (501R)**, Facultad de Ingeniería del Ejército, UNDEF, 2026.

| | |
|---|---|
| **Docente** | Ing. Cristian Bruña |
| **Integrantes** | CT NAVARRO, Aníbal · CT TEJADA, Nicolás · Sr PUJOL, Santiago |
| **Estado** | Equipo construido y ensayado. Defensa: 22 de diciembre de 2026 |

<p align="center">
  <img src="gabinete/imagenes/gabinete_armado.png" alt="Modelo del TC-20 en su gabinete para riel DIN" width="420">
</p>

## Qué es

Un transmisor de campo que mide la corriente alterna eficaz de una carga monofásica de 0 a 20 A
con una pinza no invasiva (SCT013, 100 A : 50 mA), la digitaliza con el conversor A/D interno de un
STM32F411 y la publica cinco veces por segundo por Modbus RTU. Tiene pantalla local, un LED de estado,
un LED de alarma y un gabinete para riel DIN.

Responde a la arquitectura pedida por la cátedra: sensor, acondicionamiento, conversión en el propio
microcontrolador y salida a una red industrial, con un firmware por eventos, con máquina de estados
y sin ninguna tarea que bloquee.

## Resultados

| Qué | Valor |
|---|---|
| Diferencia con la pinza amperimétrica de referencia, a 9 A | 0,3 % a 0,4 % |
| Tiempo de cálculo por bloque de 200 ms | 187 µs (0,09 % del procesador) |
| Bloques de muestras perdidos en uso normal | 0 |
| Consultas Modbus en el ensayo | 461 respondidas, 0 dañadas |
| ENOB medido sobre el equipo completo | 7,6 bits |

El detalle, con lo que se cumplió y lo que no, está en el informe:
[`documentacion/informe_final/TC-20_Informe_final.docx`](documentacion/informe_final/TC-20_Informe_final.docx).

## Cómo funciona, en cuatro líneas

1. El temporizador TIM3 dispara el conversor a 8 kHz y el DMA guarda las muestras, sin usar el procesador.
2. Cada 1600 muestras (200 ms) una interrupción levanta un aviso. Las interrupciones no hacen nada más.
3. El programa principal da vueltas sin detenerse y atiende los avisos: calcula la corriente, contesta la red, actualiza la pantalla.
4. Una máquina de seis estados decide qué mostrar: inicio, autodiagnóstico, medición, alarma, configuración y falla.

<p align="center">
  <img src="documentacion/informe_final/imagenes/fig_maquina_estados.png" alt="Máquina de estados del TC-20" width="720">
</p>

## Cómo está organizado

| Carpeta | Contenido |
|---|---|
| [`firmware/`](firmware) | Código del STM32F411: proyecto de PlatformIO con libopencm3 |
| [`supervision/`](supervision) | Panel de supervisión en la PC: maestro Modbus y página local |
| [`hardware/`](hardware) | Proyecto de KiCad, capturas, fotos de la placa y simulación en Proteus |
| [`gabinete/`](gabinete) | Modelo del gabinete y archivos para imprimir |
| [`calculos/`](calculos) | Dimensionamiento y simulación numérica de la cadena analógica |
| [`ensayos/`](ensayos) | Planillas guardadas por el panel durante los ensayos |
| [`documentacion/`](documentacion) | Anteproyecto, informe final, presentación y material de la cátedra |
| [`compras/`](compras) | Lista de materiales |

## Cómo usarlo

**Grabar el firmware** (VS Code con la extensión PlatformIO y un ST-Link):

1. Abrir la carpeta `firmware` en VS Code.
2. Compilar: `Ctrl+Alt+B`.
3. Grabar: `Ctrl+Alt+U`.

**Abrir el panel de supervisión:**

1. Conectar el equipo a la PC y anotar el puerto serie.
2. Si no es `COM7`, cambiarlo al principio de `supervision/panel_tc20.py`.
3. Doble clic en `supervision/iniciar_panel.bat`. El panel se abre en `http://localhost:8020`.

<p align="center">
  <img src="documentacion/informe_final/imagenes/panel_supervision_principal.png" alt="Panel de supervisión" width="720">
</p>

## Red Modbus

9600 bps, 8N1, dirección 1. Funciones 03, 04 y 06.

| Registro | Tipo | Contenido |
|:---:|---|---|
| 0 | Medición (04) | Corriente eficaz × 100 |
| 1 | Medición (04) | Estado (0 a 5) |
| 2 | Medición (04) | Motivo de la falla |
| 3 | Medición (04) | Alarma |
| 4 a 9 | Medición (04) | Diagnóstico: nivel medio, ruido, tiempo de cálculo, bloques perdidos, versión, falla de prueba |
| 0 | Configuración (03 y 06) | Umbral de alarma × 100 |
| 1 | Configuración (03 y 06) | Orden de prueba de falla (1, 2 o 3) |
| 2 | Configuración (03 y 06) | Orden de reinicio (clave 0x5A5A) |

## Seguridad: leer antes de ensayar

- La pinza abraza **un solo conductor** (fase o neutro), nunca el cable completo.
- **Nunca desenchufar el plug del sensor con la pinza cerrada sobre un cable con corriente.**
  Orden correcto: sacar la pinza y después desenchufar. Para conectar: enchufar y después cerrar la pinza.
- Los ensayos con tensión de red se hacen con conductores aislados, sin partes energizadas accesibles, y de a dos personas.
