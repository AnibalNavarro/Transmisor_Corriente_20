#include <leds.h>

#include <patas.h>

void leds_iniciar(void)
{
    /* Un puerto no funciona hasta que se le habilita su reloj. */
    rcc_periph_clock_enable(LEDS_RELOJ_DEL_PUERTO);

    /* Primero se deja el nivel en bajo y despues se pasan a salida,
     * para que los LED arranquen apagados. */
    gpio_clear(LEDS_PUERTO, LEDS_PATAS);
    gpio_mode_setup(LEDS_PUERTO, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, LEDS_PATAS);
}

void led_verde_encender(void) { gpio_set(LEDS_PUERTO, LED_VERDE_PATA); }
void led_verde_apagar(void)   { gpio_clear(LEDS_PUERTO, LED_VERDE_PATA); }
void led_verde_alternar(void) { gpio_toggle(LEDS_PUERTO, LED_VERDE_PATA); }

void led_rojo_encender(void)  { gpio_set(LEDS_PUERTO, LED_ROJO_PATA); }
void led_rojo_apagar(void)    { gpio_clear(LEDS_PUERTO, LED_ROJO_PATA); }
void led_rojo_alternar(void)  { gpio_toggle(LEDS_PUERTO, LED_ROJO_PATA); }
