# TC-20 — Transmisor de corriente alterna con salida Modbus RTU

Trabajo final de **Electrónica Industrial (501R)** — Facultad de Ingeniería del Ejército, UNDEF, 2026.

| | |
|---|---|
| **Docente** | Ing. Cristian Bruña |
| **Integrantes** | CT NAVARRO, Aníbal · CT TEJADA, Nicolás · Sr PUJOL, Santiago |
| **Estado** | Anteproyecto aprobado. Entrega final: diciembre de 2026 |

## Qué es

Un transmisor de campo que mide la corriente alterna eficaz de una carga monofásica de 0 a 20 A
con una pinza no invasiva (SCT-013-000), la digitaliza con el conversor A/D interno de un
STM32F411 y la publica 5 veces por segundo por Modbus RTU sobre RS-485.

El documento de referencia es el anteproyecto aprobado:
[`documentacion/anteproyecto/TC-20_anteproyecto.pdf`](documentacion/anteproyecto/TC-20_anteproyecto.pdf).

## Cómo está organizado

| Carpeta | Responde a | Contenido |
|---|---|---|
| `documentacion/` | ¿Qué entregamos? | Anteproyecto, informe final, hojas de datos, material de la cátedra |
| `calculos/` | ¿Por qué cada valor es el que es? | Script de dimensionamiento: Rb, filtro, muestreo, tiempos |
| `hardware/` | ¿Qué se construye? | Esquemático y placa en KiCad |
| `firmware/` | ¿Qué se programa? | Código del STM32F411 |
| `ensayos/` | ¿Cómo demostramos que funciona? | Mediciones, capturas de osciloscopio, datos crudos |
| `gabinete/` | ¿Dónde va montado? | Modelos 3D para imprimir |
| `compras/` | ¿Qué hay y qué falta? | Lista de materiales con su estado |

Cada carpeta tiene su propio `README.md` que explica qué va adentro.

## Herramientas

- **Firmware:** VS Code con la extensión oficial *STM32 VS Code Extension* de ST
  (incluye el configurador gráfico STM32CubeMX).
- **Hardware:** KiCad.
- **Cálculos:** Python con numpy.
- **Documentación:** LaTeX (las fuentes del anteproyecto están en `documentacion/anteproyecto/fuentes/`).

## Reglas de trabajo

1. **Un cambio, un commit, con un mensaje que diga qué y por qué.**
   Bien: `filtro: R3 y R4 pasan a 10 k porque están en stock`. Mal: `cambios`.
2. **Antes de empezar a trabajar, bajar lo último** (*Pull* / *Fetch origin*). Antes de irse, subir lo hecho (*Push*).
3. **No se suben archivos generados** (compilados del firmware, temporales de KiCad y LaTeX). El `.gitignore` ya los excluye.
4. **Si cambia un valor de diseño, se cambia primero en `calculos/`**, se vuelve a correr el script y recién después se toca el esquemático o el firmware.

## ⚠ Seguridad — leer antes de ensayar

- La pinza abraza **un solo conductor** (fase o neutro), nunca el cable completo.
- **Nunca desenchufar el plug del sensor con la pinza cerrada sobre un cable con corriente:**
  el secundario queda abierto y desarrolla tensiones elevadas.
  Orden correcto: **sacar la pinza → desenchufar**. Para conectar: **enchufar → cerrar la pinza**.
- Los ensayos con red de 220 V se hacen con el prolongador de ensayo en caja cerrada y de a dos personas.
