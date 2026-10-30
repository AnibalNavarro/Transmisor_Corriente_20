# Firmware

Herramienta: **VS Code + STM32 VS Code Extension** (ST).
Microcontrolador: **STM32F411CEU6** (placa WeAct Black Pill).

El proyecto todavía no está creado. La estructura interna se decide en grupo al generarlo.

## Propuesta de módulos (a confirmar)

| Módulo | Qué hace |
|---|---|
| `adquisicion` | Configura TIM2 a 8 kHz, ADC disparado por timer y DMA con doble buffer |
| `calculo_rms` | Filtro de continua y valor eficaz sobre ventanas de 10 ciclos de red |
| `cola_eventos` | Cola circular donde las interrupciones dejan los eventos |
| `maquina_estados` | Los 7 estados y sus transiciones (ver anteproyecto, sección 11) |
| `comunicacion_modbus` | Esclavo Modbus RTU sobre USART + MAX485 |
| `interfaz_display` | Lectura local en el OLED por I²C |
| `vigilancia` | Temporizador de vigilancia (IWDG) |

## Regla que no se negocia

**Nada bloqueante:** sin `HAL_Delay()`, sin `while` esperando una bandera, sin consultas
cíclicas a periféricos. Las interrupciones solo encolan eventos. Bloquear es causal de
desaprobación.
