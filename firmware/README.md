# Firmware

Microcontrolador: **STM32F411CEU6** (placa WeAct Black Pill), a 96 MHz.
Herramientas: **VS Code + PlatformIO + libopencm3**. No se usa ningún generador de código.

- Compilar: `Ctrl+Alt+B`
- Grabar con el ST-Link: `Ctrl+Alt+U`

Versión actual: **1,12**.

## La regla que no se negocia

**Nada bloquea.** Las interrupciones solo levantan un aviso (un bit) y el programa principal
los atiende de a uno. No hay ninguna función de demora ni ningún `while` esperando a un periférico.

La única excepción es `trabar_el_programa()`, en `prueba_de_fallas.c`: traba el programa 500 ms
a propósito, solo cuando la red lo ordena, para demostrar qué pasa cuando una tarea bloquea.

## Dónde está cada cosa

Todo lo que puede necesitar un ajuste está en `include/parametros.h`.
Toda la asignación de patas está en `include/patas.h`.

| Módulo | Qué hace |
|---|---|
| `main` | Arranca el equipo y atiende los avisos |
| `parametros`, `patas` | Valores ajustables y asignación de patas |
| `arranque`, `reloj`, `tiempo` | Puesta en marcha, reloj de 96 MHz y base de tiempo de 100 ms |
| `avisos` | Los avisos que las interrupciones le dejan al programa principal |
| `muestreo` | TIM3, ADC1 y DMA: entrega bloques de 1600 muestras cada 200 ms |
| `calculo_corriente` | Valor eficaz, nivel medio, mínimo y máximo de cada bloque |
| `maquina_estados` | Los seis estados, las fallas y los LED |
| `puerto_rs485`, `modbus`, `registros` | Recepción y envío de tramas, protocolo y tabla de registros |
| `puerto_i2c`, `pantalla`, `letras`, `vistas` | Envío por I²C, pantalla, tipografía y contenido de cada vista |
| `prueba_de_fallas` | Pruebas de falla pedidas por la red |
| `leds` | Manejo de los dos LED |

## Patas usadas

| Función | Pata |
|---|---|
| Medición de corriente | PA1 (ADC1, canal 1) |
| Pantalla | PB6 (SCL) y PB7 (SDA) |
| Red | PA9 (TX), PA10 (RX), PA8 y PB15 (sentido del módulo MAX485) |
| LED verde y LED rojo | PB12 y PB13 |
