#ifndef MUESTREO_H
#define MUESTREO_H

/*
 * MUESTREO
 *
 * Junta las muestras de la corriente. Todo lo hace el micro por hardware:
 *
 *   TIMER (8000 veces por segundo)
 *     -> le ordena al ADC que convierta
 *        -> el DMA guarda el resultado en memoria
 *
 * El programa no interviene en cada muestra. Recien cuando hay un bloque
 * de 1600 muestras completo, una interrupcion levanta el aviso
 * AVISO_BLOQUE_DE_MUESTRAS.
 *
 * Hay lugar para dos bloques: mientras el programa principal lee uno,
 * el micro va llenando el otro. Hay 200 ms para leer cada bloque.
 */

#include <stdint.h>

void muestreo_iniciar(void);

/* Devuelve el ultimo bloque completo: MUESTREO_MUESTRAS_POR_BLOQUE valores
 * de 0 a 4095. Llamarla despues de tomar el aviso. */
const uint16_t *muestreo_bloque_listo(void);

/* Bloques que llegaron cuando el anterior todavia no se habia leido.
 * Si todo anda bien, vale siempre cero. */
uint32_t muestreo_bloques_perdidos(void);

#endif
