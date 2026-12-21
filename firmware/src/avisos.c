#include <avisos.h>

#include <libopencm3/cm3/cortex.h>

/* Cada bit es un aviso distinto. */
static volatile uint32_t avisos_pendientes;

/*
 * Cambiar un bit son tres pasos: leer, modificar y escribir. Si una
 * interrupcion cae en el medio, un aviso se puede perder. Por eso se
 * frenan las interrupciones durante esos tres pasos (menos de 1 us) y se
 * las deja como estaban.
 */

void avisos_levantar(aviso_t aviso)
{
    const uint32_t estado_anterior = cm_mask_interrupts(1U);
    avisos_pendientes |= (uint32_t)aviso;
    cm_mask_interrupts(estado_anterior);
}

bool avisos_hay(aviso_t aviso)
{
    return (avisos_pendientes & (uint32_t)aviso) != 0U;
}

bool avisos_tomar(aviso_t aviso)
{
    bool estaba_pendiente;

    const uint32_t estado_anterior = cm_mask_interrupts(1U);
    estaba_pendiente = (avisos_pendientes & (uint32_t)aviso) != 0U;
    avisos_pendientes &= ~(uint32_t)aviso;
    cm_mask_interrupts(estado_anterior);

    return estaba_pendiente;
}
