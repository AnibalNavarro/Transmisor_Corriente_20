#ifndef RELOJ_H
#define RELOJ_H

/*
 * RELOJ DEL MICROCONTROLADOR
 *
 * Pone el micro a trabajar a 96 MHz a partir del cristal de 25 MHz de la
 * Black Pill. El resto de los modulos usa estas frecuencias para sus cuentas.
 */

#define FRECUENCIA_CRISTAL_HZ    25000000UL
#define FRECUENCIA_NUCLEO_HZ     96000000UL   /* CPU, memoria y puertos */
#define FRECUENCIA_APB1_HZ       48000000UL   /* perifericos lentos: I2C1 */
#define FRECUENCIA_APB2_HZ       96000000UL   /* perifericos rapidos: ADC1, USART1 */

void reloj_iniciar(void);

#endif
