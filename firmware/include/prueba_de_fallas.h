#ifndef PRUEBA_DE_FALLAS_H
#define PRUEBA_DE_FALLAS_H

/*
 * PRUEBA DE FALLAS
 *
 * Sirve para comprobar, sin abrir el gabinete, que el equipo reacciona bien
 * ante una falla. La pide la red escribiendo el casillero de configuracion
 * CONFIGURACION_PRUEBA_DE_FALLA (ver registros.h).
 *
 * Logica: la prueba NO cambia el estado del equipo a mano. Provoca la causa
 * y deja que el equipo la descubra por el camino de siempre:
 *
 *   Fallas 1 y 2: durante unos pocos bloques altera la medicion que sale del
 *                 calculo, como si el problema hubiera ocurrido.
 *   Falla 3:      traba el programa a proposito durante medio segundo. El
 *                 muestreo sigue solo, llegan bloques que nadie atiende y el
 *                 contador de bloques perdidos sube de verdad.
 *
 * A partir de ahi todo trabaja igual que con una falla real: el control la
 * detecta, la maquina de estados pasa a FALLA, cambian la pantalla y los
 * LED, la red lo informa y, cuando la medicion vuelve a estar sana, el
 * equipo se recupera solo.
 *
 * ATENCION: la prueba de la falla 3 es el unico lugar de todo el firmware
 * donde el programa se queda esperando. Esta hecho a proposito, para
 * demostrar que el equipo detecta un bloqueo, y solo corre cuando la red lo
 * ordena. El funcionamiento normal nunca pasa por ahi.
 *
 * Mientras dura, el equipo avisa que es una prueba: lo muestra en la
 * pantalla y en el casillero MEDICION_PRUEBA_DE_FALLA.
 */

#include <calculo_corriente.h>

#include <stdbool.h>
#include <stdint.h>

typedef enum
{
    PRUEBA_NINGUNA = 0,
    PRUEBA_DE_REFERENCIA,       /* simula que la referencia de 1,65 V se cayo a 0 V */
    PRUEBA_DE_SENAL,            /* simula que la senal toco el techo del ADC */
    PRUEBA_DE_BLOQUEO,          /* traba el programa para que se pierdan bloques de verdad */
    CANTIDAD_DE_PRUEBAS
} prueba_t;

void prueba_de_fallas_iniciar(void);

/* Arranca una prueba. Con PRUEBA_NINGUNA corta la que este en marcha.
 * Con PRUEBA_DE_BLOQUEO no vuelve hasta que pasa PRUEBA_DE_BLOQUEO_MS. */
void prueba_de_fallas_pedir(prueba_t prueba);

/* Se llama con cada medicion nueva, antes de usarla. Si hay una prueba en
 * marcha la altera; si no, no la toca. */
void prueba_de_fallas_aplicar(medicion_t *medicion);

/* Dice si la ultima medicion fue alterada por una prueba, o si es la primera
 * despues de un bloqueo de prueba. */
bool prueba_de_fallas_activa(void);

#endif
