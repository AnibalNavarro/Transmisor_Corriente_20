#ifndef PANTALLA_H
#define PANTALLA_H

/*
 * PANTALLA
 *
 * Pantalla OLED de 128 x 64 puntos (controlador SSD1306).
 *
 * Se trabaja en dos tiempos:
 *
 *   1. DIBUJAR: las funciones pantalla_borrar(), pantalla_texto() y
 *      pantalla_entero() escriben en una "hoja" que esta en la memoria del
 *      micro. Es instantaneo y no toca la pantalla.
 *
 *   2. MOSTRAR: pantalla_mostrar() pide que la hoja se mande a la pantalla.
 *      El envio tarda unos 25 ms y va por interrupciones (ver puerto_i2c):
 *      el programa no se queda esperando.
 *
 * Si la pantalla no esta conectada no pasa nada: el modulo la vuelve a
 * buscar una vez por segundo.
 */

#include <stdbool.h>
#include <stdint.h>

#define PANTALLA_ANCHO           128U
#define PANTALLA_ALTO            64U

/* Cada caracter ocupa 6 x 8 puntos en tamano 1: entran 21 por renglon. */
#define PANTALLA_PASO_DE_LETRA   6U
#define PANTALLA_ALTO_DE_RENGLON 8U

void pantalla_iniciar(void);

/* Llamarla cada vez que llega el aviso AVISO_PASARON_100_MS. */
void pantalla_paso_de_tiempo(void);

/* Llamarla cada vez que llega el aviso AVISO_ENVIO_I2C_TERMINADO. */
void pantalla_envio_terminado(void);

/* true si la pantalla contesto y esta lista para mostrar. */
bool pantalla_conectada(void);

/* ---- Dibujar en la hoja. (x, y) es la esquina de arriba a la izquierda. ---- */

void pantalla_borrar(void);
void pantalla_punto(uint8_t x, uint8_t y);

/* "tamano" agranda la letra: 1 = 5 x 7 puntos, 2 = 10 x 14, 3 = 15 x 21. */
void pantalla_texto(uint8_t x, uint8_t y, uint8_t tamano, const char *texto);
void pantalla_entero(uint8_t x, uint8_t y, uint8_t tamano, int32_t valor);

/* Escribe un numero con coma. "valor" viene multiplicado por 10 tantas
 * veces como decimales tenga: pantalla_decimal(x, y, 3, 836, 2) escribe 8,36. */
void pantalla_decimal(uint8_t x, uint8_t y, uint8_t tamano, uint32_t valor, uint8_t decimales);

/* ---- Mostrar ---- */

/* Pide mandar la hoja a la pantalla. Si todavia se esta mandando la
 * anterior, esta se saltea: la proxima vez saldra la mas nueva. */
void pantalla_mostrar(void);

#endif
