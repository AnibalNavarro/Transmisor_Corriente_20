#ifndef MODBUS_H
#define MODBUS_H

/*
 * MODBUS
 *
 * Idioma de la red. El equipo principal (la computadora o un PLC) manda una
 * pregunta y el TC-20, que es un equipo secundario, la contesta. El TC-20
 * nunca habla por su cuenta.
 *
 * Una pregunta tiene esta forma:
 *
 *   [direccion] [funcion] [datos...] [control: 2 bytes]
 *
 *   direccion: a que equipo va dirigida.
 *   funcion:   que se le pide. El TC-20 entiende tres:
 *                03 = leer la tabla de configuracion
 *                04 = leer la tabla de mediciones
 *                06 = escribir un casillero de configuracion
 *   control:   una cuenta hecha con todos los bytes anteriores (CRC). Si un
 *              byte llego cambiado, la cuenta no coincide y se descarta.
 *
 * Este modulo solo interpreta y arma mensajes. No toca el puerto.
 */

#include <stdint.h>

#define MODBUS_BYTES_POR_TRAMA   256U

/* Recibe una pregunta y arma la respuesta. Devuelve cuantos bytes tiene la
 * respuesta, o 0 si no hay que contestar (mensaje danado o para otro equipo). */
uint16_t modbus_responder(const uint8_t *pregunta, uint16_t cantidad, uint8_t *respuesta);

/* Contadores para control. */
uint32_t modbus_preguntas_contestadas(void);
uint32_t modbus_mensajes_descartados(void);

#endif
