#ifndef PUERTO_I2C_H
#define PUERTO_I2C_H

/*
 * PUERTO I2C
 *
 * Manda bytes a la pantalla por dos cables: SCL (reloj) y SDA (datos).
 *
 * El envio NO bloquea. puerto_i2c_enviar() solo lo pone en marcha y vuelve
 * enseguida. Despues, cada vez que el micro termina de mandar un byte,
 * una interrupcion le entrega el siguiente. Al terminar, bien o mal, se
 * levanta el aviso AVISO_ENVIO_I2C_TERMINADO.
 */

#include <stdbool.h>
#include <stdint.h>

void puerto_i2c_iniciar(void);

/* true si se puede empezar un envio nuevo. */
bool puerto_i2c_libre(void);

/* Empieza a mandar "cantidad" bytes al dispositivo de esa direccion.
 * Devuelve false, sin hacer nada, si el puerto esta ocupado.
 * Los datos no se copian: tienen que seguir en su lugar hasta que termine. */
bool puerto_i2c_enviar(uint8_t direccion, const uint8_t *datos, uint16_t cantidad);

/* true si el ultimo envio llego completo y el dispositivo lo recibio. */
bool puerto_i2c_ultimo_envio_bien(void);

/* Corta un envio que quedo trabado y deja el puerto como recien iniciado. */
void puerto_i2c_reiniciar(void);

#endif
