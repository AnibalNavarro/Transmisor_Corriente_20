#ifndef CALCULO_CORRIENTE_H
#define CALCULO_CORRIENTE_H

/*
 * CALCULO DE CORRIENTE
 *
 * Convierte un bloque de 1600 muestras en la corriente eficaz del cable.
 *
 * Las muestras son una senoide montada sobre un nivel fijo (los 1,65 V de
 * referencia, unas 2050 cuentas). Los pasos:
 *
 *   1. NIVEL MEDIO: el promedio de las muestras. Es ese nivel fijo.
 *   2. VALOR EFICAZ: cuanto se apartan las muestras del nivel medio
 *      (raiz del promedio de los apartamientos al cuadrado).
 *   3. PROMEDIO: se promedian los ultimos bloques para dar un numero estable.
 *   4. ESCALA: de cuentas del ADC a tension, y de tension a amperes.
 *
 * El bloque dura 200 ms, que son 10 ciclos enteros de 50 Hz. Por eso el
 * promedio de la parte alterna da cero y el nivel medio sale limpio.
 */

#include <stdbool.h>
#include <stdint.h>

typedef struct
{
    uint32_t corriente_ma;            /* corriente eficaz, en miliamperes */
    uint16_t nivel_medio_cuentas;     /* deberia rondar las 2050 cuentas */
    uint32_t eficaz_centesimas;       /* valor eficaz del bloque, en centesimas de cuenta */
    uint16_t minimo_cuentas;          /* muestra mas baja del bloque */
    uint16_t maximo_cuentas;          /* muestra mas alta del bloque */
    bool     entrada_saturada;        /* alguna muestra toco el piso o el techo del ADC */
} medicion_t;

void calculo_corriente_iniciar(void);

/* Procesa un bloque y deja el resultado en "medicion". */
void calculo_corriente_procesar(const uint16_t *bloque, medicion_t *medicion);

#endif
