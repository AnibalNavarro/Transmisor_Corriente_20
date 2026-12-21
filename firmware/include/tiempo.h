#ifndef TIEMPO_H
#define TIEMPO_H

/*
 * BASE DE TIEMPO
 *
 * Un contador interno del micro (SysTick) interrumpe 1000 veces por segundo
 * y suma 1 a una cuenta de milisegundos. Con esa cuenta el programa sabe
 * cuanto tiempo paso SIN quedarse esperando: mira la hora y sigue.
 *
 * Cada 100 ms levanta ademas el aviso AVISO_PASARON_100_MS.
 *
 * Tambien da acceso a un segundo contador (DWT) que cuenta los ciclos del
 * micro. Sirve para medir cuanto tarda cada tarea.
 */

#include <stdint.h>

void tiempo_iniciar(void);

/* Milisegundos transcurridos desde el arranque. */
uint32_t tiempo_milisegundos(void);

/* Ciclos de reloj transcurridos. A 96 MHz, 96 ciclos son 1 microsegundo. */
uint32_t tiempo_ciclos(void);

#endif
