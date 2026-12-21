#include <reloj.h>

#include <libopencm3/stm32/rcc.h>

void reloj_iniciar(void)
{
    /*
     * libopencm3 trae una tabla con configuraciones ya calculadas.
     * Se elige la del cristal de 25 MHz con salida de 96 MHz:
     *   25 MHz / 25 = 1 MHz  ->  x 192 = 192 MHz  ->  / 2 = 96 MHz
     */
    rcc_clock_setup_pll(&rcc_hse_25mhz_3v3[RCC_CLOCK_3V3_96MHZ]);
}
