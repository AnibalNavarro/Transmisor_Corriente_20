#ifndef LEDS_H
#define LEDS_H

/*
 * LEDS
 *
 * LED verde (D5): estado del equipo.
 * LED rojo  (D4): alarma.
 */

void leds_iniciar(void);

void led_verde_encender(void);
void led_verde_apagar(void);
void led_verde_alternar(void);

void led_rojo_encender(void);
void led_rojo_apagar(void);
void led_rojo_alternar(void);

#endif
