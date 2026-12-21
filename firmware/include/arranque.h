#ifndef ARRANQUE_H
#define ARRANQUE_H

/*
 * ARRANQUE
 *
 * Enciende todos los modulos, en el orden correcto. Es lo primero que
 * llama el programa principal.
 */

void arrancar_todo(void);

/* Reinicia el micro, igual que apretar el boton NRST: el programa empieza
 * de nuevo desde el principio. No vuelve. */
void reiniciar_equipo(void);

#endif
