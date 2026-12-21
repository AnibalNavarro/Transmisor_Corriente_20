#ifndef PATAS_H
#define PATAS_H

/*
 * PATAS DEL MICROCONTROLADOR
 *
 * Todas las patas que usa el TC-20 se declaran aca y en ningun otro lado.
 * Si alguna vez cambia una conexion de la placa, se cambia en este archivo.
 *
 * Referencia: hardware/TC-20_hardware_definitivo.pdf
 */

#include <libopencm3/stm32/adc.h>
#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/rcc.h>

/* ========================================================================== */
/* 1. LEDS                                                                    */
/* ========================================================================== */

/* Los dos LED estan en el puerto B y encienden con la pata en alto.
 * Verificado en la placa el 20/12: el verde responde a PB12 y el rojo a PB13. */
#define LEDS_RELOJ_DEL_PUERTO    RCC_GPIOB
#define LEDS_PUERTO              GPIOB
#define LED_VERDE_PATA           GPIO12      /* PB12 -> resistencia de 100 ohm -> LED verde */
#define LED_ROJO_PATA            GPIO13      /* PB13 -> resistencia de 220 ohm -> LED rojo */
#define LEDS_PATAS               (LED_VERDE_PATA | LED_ROJO_PATA)

/* ========================================================================== */
/* 2. ENTRADA DE CORRIENTE                                                    */
/* ========================================================================== */

/* Salida del filtro, despues de R6. Entra al canal 1 del conversor ADC1. */
#define ENTRADA_CORRIENTE_RELOJ_DEL_PUERTO   RCC_GPIOA
#define ENTRADA_CORRIENTE_PUERTO             GPIOA
#define ENTRADA_CORRIENTE_PATA               GPIO1          /* PA1 */
#define ENTRADA_CORRIENTE_CANAL              ADC_CHANNEL1   /* ADC1_IN1 */

/* ========================================================================== */
/* 3. PANTALLA (I2C1)                                                         */
/* ========================================================================== */

/* Conector J2: pin 3 = SCL (reloj), pin 4 = SDA (datos). */
#define PANTALLA_RELOJ_DEL_PUERTO            RCC_GPIOB
#define PANTALLA_PUERTO                      GPIOB
#define PANTALLA_SCL_PATA                    GPIO6          /* PB6 */
#define PANTALLA_SDA_PATA                    GPIO7          /* PB7 */
#define PANTALLA_PATAS                       (PANTALLA_SCL_PATA | PANTALLA_SDA_PATA)
#define PANTALLA_FUNCION_DE_LAS_PATAS        GPIO_AF4       /* I2C1 */

/* ========================================================================== */
/* 4. PUERTO RS-485 (USART1 + modulo MAX485)                                  */
/* ========================================================================== */

/* Conector J4 segun el plano: pin 1 = RO, pin 2 = RE, pin 3 = DE, pin 4 = DI.
 * En la placa rev. A el conector quedo girado respecto del modulo: los pines
 * del modulo caen en orden DI, DE, RE, RO. Por eso RO y DI se cruzan con dos
 * cables, y PA8 llega a RE y PB15 a DE. Esto ultimo no cambia nada, porque
 * las dos patas se manejan siempre juntas y al mismo nivel. */

/* Datos: PA9 transmite (va a DI) y PA10 recibe (viene de RO). */
#define RS485_DATOS_RELOJ_DEL_PUERTO         RCC_GPIOA
#define RS485_DATOS_PUERTO                   GPIOA
#define RS485_TRANSMITE_PATA                 GPIO9          /* PA9  = USART1_TX */
#define RS485_RECIBE_PATA                    GPIO10         /* PA10 = USART1_RX */
#define RS485_DATOS_PATAS                    (RS485_TRANSMITE_PATA | RS485_RECIBE_PATA)
#define RS485_FUNCION_DE_LAS_PATAS           GPIO_AF7       /* USART1 */

/* Sentido del modulo MAX485. Para recibir: las dos en bajo.
 * Para transmitir: las dos en alto. */
#define RS485_HABILITA_TRANSMISION_RELOJ     RCC_GPIOA
#define RS485_HABILITA_TRANSMISION_PUERTO    GPIOA
#define RS485_HABILITA_TRANSMISION_PATA      GPIO8          /* PA8  (en el plano: DE) */

#define RS485_HABILITA_RECEPCION_RELOJ       RCC_GPIOB
#define RS485_HABILITA_RECEPCION_PUERTO      GPIOB
#define RS485_HABILITA_RECEPCION_PATA        GPIO15         /* PB15 (en el plano: RE) */

#endif
