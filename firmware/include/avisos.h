#ifndef AVISOS_H
#define AVISOS_H

/*
 * AVISOS
 *
 * Un aviso es una bandera que dice "paso algo y hay que atenderlo".
 * Lo levanta una interrupcion, que tarda lo minimo posible, y lo toma el
 * programa principal, que hace el trabajo cuando le llega el turno.
 *
 * Asi ninguna tarea espera a otra: el programa principal solo mira si hay
 * avisos pendientes y sigue.
 */

#include <stdbool.h>
#include <stdint.h>

typedef enum
{
    AVISO_BLOQUE_DE_MUESTRAS  = (1U << 0),   /* hay 1600 muestras nuevas */
    AVISO_PASARON_100_MS      = (1U << 1),   /* lo levanta el reloj, 10 veces por segundo */
    AVISO_ENVIO_I2C_TERMINADO = (1U << 2),   /* termino un envio a la pantalla */
    AVISO_TRAMA_MODBUS        = (1U << 3),   /* llego un mensaje completo por el bus */
    AVISO_CONFIGURACION_NUEVA = (1U << 4),   /* la red cambio un valor de configuracion */
    AVISO_PRUEBA_DE_FALLA     = (1U << 5),   /* la red pidio una prueba de falla */
    AVISO_REINICIO            = (1U << 6)    /* la red pidio reiniciar el equipo */
} aviso_t;

/* Deja el aviso pendiente. Se puede llamar desde una interrupcion. */
void avisos_levantar(aviso_t aviso);

/* Dice si el aviso esta pendiente, sin tocarlo. */
bool avisos_hay(aviso_t aviso);

/* Si el aviso esta pendiente lo baja y devuelve true. Si no, devuelve false. */
bool avisos_tomar(aviso_t aviso);

#endif
