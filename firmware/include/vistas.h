#ifndef VISTAS_H
#define VISTAS_H

/*
 * VISTAS
 *
 * Decide que se dibuja en la pantalla segun el estado del equipo: la
 * presentacion al encender, la corriente mientras mide, el aviso de cambio
 * de configuracion o el motivo de una falla.
 *
 * Este modulo arma el dibujo. Como se manda a la pantalla es cosa del
 * modulo "pantalla".
 */

#include <calculo_corriente.h>

#include <stdint.h>

void vistas_dibujar(const medicion_t *medicion, uint32_t demora_del_calculo_us);

#endif
