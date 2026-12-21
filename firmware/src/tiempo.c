#include <tiempo.h>

#include <avisos.h>
#include <reloj.h>

#include <libopencm3/cm3/dwt.h>
#include <libopencm3/cm3/nvic.h>
#include <libopencm3/cm3/systick.h>

#define INTERRUPCIONES_POR_SEGUNDO   1000UL
#define MILISEGUNDOS_ENTRE_AVISOS     100UL

/* "volatile": la cambia una interrupcion, asi que siempre se relee. */
static volatile uint32_t milisegundos;

void tiempo_iniciar(void)
{
    systick_set_frequency(INTERRUPCIONES_POR_SEGUNDO, FRECUENCIA_NUCLEO_HZ);
    systick_counter_enable();
    systick_interrupt_enable();

    dwt_enable_cycle_counter();
}

/* Esta funcion la llama el micro solo, una vez por milisegundo. */
void sys_tick_handler(void)
{
    milisegundos++;

    /* Evento disparado por timer: cada 100 ms deja un aviso para las
     * tareas que se hacen cada tanto y no dependen de las muestras. */
    if ((milisegundos % MILISEGUNDOS_ENTRE_AVISOS) == 0U)
    {
        avisos_levantar(AVISO_PASARON_100_MS);
    }
}

uint32_t tiempo_milisegundos(void)
{
    return milisegundos;
}

uint32_t tiempo_ciclos(void)
{
    return dwt_read_cycle_counter();
}
