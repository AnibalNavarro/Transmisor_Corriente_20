#ifndef LETRAS_H
#define LETRAS_H

/*
 * LETRAS
 *
 * Tabla con el dibujo de cada caracter que se puede mostrar en la pantalla:
 * del espacio (codigo 32) a la tilde (codigo 126).
 *
 * Cada caracter mide 5 puntos de ancho por 7 de alto y se guarda como
 * 5 columnas. En cada columna, el bit 0 es el punto de arriba.
 */

#include <stdint.h>

#define LETRA_ANCHO              5U
#define LETRA_ALTO               7U
#define LETRA_PRIMER_CARACTER    32      /* espacio */
#define LETRA_ULTIMO_CARACTER    126     /* ~ */

/* Devuelve las 5 columnas del caracter. Si no esta en la tabla, devuelve
 * las del signo de pregunta. */
const uint8_t *letras_columnas(char caracter);

#endif
