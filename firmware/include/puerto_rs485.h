#ifndef PUERTO_RS485_H
#define PUERTO_RS485_H

/*
 * PUERTO RS-485
 *
 * Recibe y manda mensajes ("tramas") por el bus. Nada bloquea:
 *
 *   RECIBIR: cada byte que llega dispara una interrupcion que lo guarda.
 *            Un timer mide el silencio del bus: cuando pasa el tiempo de
 *            3,5 bytes sin que llegue nada, el mensaje termino y se levanta
 *            el aviso AVISO_TRAMA_MODBUS.
 *
 *   MANDAR:  se habilita el transmisor del modulo MAX485 y cada byte sale
 *            por interrupcion. Cuando sale el ultimo, el modulo vuelve solo
 *            a escuchar.
 *
 * Este modulo no sabe nada de Modbus: solo mueve bytes.
 */

#include <stdbool.h>
#include <stdint.h>

#define RS485_BYTES_POR_TRAMA    256U    /* tamano maximo de un mensaje Modbus */

void puerto_rs485_iniciar(void);

/* Mensaje recibido. Llamarla despues de tomar el aviso AVISO_TRAMA_MODBUS.
 * Deja en "cantidad" cuantos bytes tiene. */
const uint8_t *puerto_rs485_trama_recibida(uint16_t *cantidad);

/* true si mientras llegaba el mensaje hubo un error de linea o no entro. */
bool puerto_rs485_trama_danada(void);

/* Descarta el mensaje recibido y vuelve a escuchar. */
void puerto_rs485_escuchar_de_nuevo(void);

/* Empieza a mandar un mensaje y vuelve enseguida. Los datos se copian.
 * Devuelve false si todavia se esta mandando el anterior. */
bool puerto_rs485_enviar(const uint8_t *datos, uint16_t cantidad);

/* Dice si todavia esta saliendo un mensaje por el bus. */
bool puerto_rs485_transmitiendo(void);

/* Bytes que llegaron por el bus desde el arranque. Sirve para diagnostico:
 * si no sube, no esta llegando nada. */
uint32_t puerto_rs485_bytes_recibidos(void);

#endif
