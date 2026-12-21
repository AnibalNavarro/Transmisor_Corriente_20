#include <muestreo.h>

#include <avisos.h>
#include <parametros.h>
#include <patas.h>
#include <reloj.h>

#include <libopencm3/cm3/nvic.h>
#include <libopencm3/stm32/adc.h>
#include <libopencm3/stm32/dma.h>
#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/rcc.h>
#include <libopencm3/stm32/timer.h>

/* -------------------------------------------------------------------------- */
/* Recursos internos del micro que usa este modulo                            */
/* -------------------------------------------------------------------------- */

/* Timer que marca el ritmo. Cuelga de APB1 y recibe el doble: 96 MHz. */
#define RITMO_TIMER              TIM3
#define RITMO_TIMER_RELOJ        RCC_TIM3
#define RITMO_TIMER_REINICIO     RST_TIM3
#define RITMO_TIMER_HZ           (FRECUENCIA_APB1_HZ * 2UL)

/* Conversor analogico-digital. */
#define CONVERSOR                ADC1
#define CONVERSOR_RELOJ          RCC_ADC1

/* El DMA copia cada resultado del ADC a la memoria sin usar el programa.
 * El ADC1 esta cableado por dentro al flujo 0, canal 0, del DMA2. */
#define COPIADOR                 DMA2
#define COPIADOR_RELOJ           RCC_DMA2
#define COPIADOR_FLUJO           DMA_STREAM0
#define COPIADOR_CANAL           DMA_SxCR_CHSEL_0
#define COPIADOR_INTERRUPCION    NVIC_DMA2_STREAM0_IRQ

/* La frecuencia de muestreo tiene que dividir justo al reloj del timer. */
#if (RITMO_TIMER_HZ % MUESTREO_FRECUENCIA_HZ) != 0
#error "MUESTREO_FRECUENCIA_HZ no divide exacto a los 96 MHz del timer"
#endif

#define CANTIDAD_DE_BLOQUES      2U

/* -------------------------------------------------------------------------- */
/* Datos                                                                      */
/* -------------------------------------------------------------------------- */

/* Dos bloques seguidos en memoria. El DMA los llena uno atras del otro
 * y vuelve a empezar. */
static uint16_t muestras[CANTIDAD_DE_BLOQUES][MUESTREO_MUESTRAS_POR_BLOQUE];

static volatile uint8_t  indice_del_bloque_listo;
static volatile uint32_t bloques_perdidos;

/* -------------------------------------------------------------------------- */
/* Puesta en marcha, por partes                                               */
/* -------------------------------------------------------------------------- */

static void pata_iniciar(void)
{
    rcc_periph_clock_enable(ENTRADA_CORRIENTE_RELOJ_DEL_PUERTO);
    gpio_mode_setup(ENTRADA_CORRIENTE_PUERTO, GPIO_MODE_ANALOG, GPIO_PUPD_NONE,
                    ENTRADA_CORRIENTE_PATA);
}

static void copiador_iniciar(void)
{
    rcc_periph_clock_enable(COPIADOR_RELOJ);

    dma_stream_reset(COPIADOR, COPIADOR_FLUJO);
    dma_channel_select(COPIADOR, COPIADOR_FLUJO, COPIADOR_CANAL);

    /* Origen: el registro de resultado del ADC. Destino: el arreglo. */
    dma_set_transfer_mode(COPIADOR, COPIADOR_FLUJO, DMA_SxCR_DIR_PERIPHERAL_TO_MEM);
    dma_set_peripheral_address(COPIADOR, COPIADOR_FLUJO, (uint32_t)&ADC_DR(CONVERSOR));
    dma_set_memory_address(COPIADOR, COPIADOR_FLUJO, (uint32_t)muestras);
    dma_set_number_of_data(COPIADOR, COPIADOR_FLUJO,
                           CANTIDAD_DE_BLOQUES * MUESTREO_MUESTRAS_POR_BLOQUE);

    /* Cada dato ocupa 16 bits, el destino avanza de a uno y al llegar al
     * final vuelve a empezar (modo circular). */
    dma_set_peripheral_size(COPIADOR, COPIADOR_FLUJO, DMA_SxCR_PSIZE_16BIT);
    dma_set_memory_size(COPIADOR, COPIADOR_FLUJO, DMA_SxCR_MSIZE_16BIT);
    dma_enable_memory_increment_mode(COPIADOR, COPIADOR_FLUJO);
    dma_enable_circular_mode(COPIADOR, COPIADOR_FLUJO);
    dma_set_priority(COPIADOR, COPIADOR_FLUJO, DMA_SxCR_PL_HIGH);

    /* Dos interrupciones: al llegar a la mitad (primer bloque lleno)
     * y al llegar al final (segundo bloque lleno). */
    dma_enable_half_transfer_interrupt(COPIADOR, COPIADOR_FLUJO);
    dma_enable_transfer_complete_interrupt(COPIADOR, COPIADOR_FLUJO);
    nvic_enable_irq(COPIADOR_INTERRUPCION);

    dma_enable_stream(COPIADOR, COPIADOR_FLUJO);
}

static void conversor_iniciar(void)
{
    static uint8_t canales[1] = { ENTRADA_CORRIENTE_CANAL };

    rcc_periph_clock_enable(CONVERSOR_RELOJ);
    adc_power_off(CONVERSOR);

    /* Reloj del ADC: 96 MHz / 4 = 24 MHz (el maximo admitido es 36 MHz). */
    adc_set_clk_prescale(ADC_CCR_ADCPRE_BY4);
    adc_set_resolution(CONVERSOR, ADC_CR1_RES_12BIT);
    adc_set_right_aligned(CONVERSOR);

    /* Un solo canal, y una sola conversion por cada orden del timer. */
    adc_disable_scan_mode(CONVERSOR);
    adc_set_single_conversion_mode(CONVERSOR);
    adc_set_regular_sequence(CONVERSOR, 1, canales);

    /* Tiempo que el ADC "mira" la entrada antes de convertir: 84 ciclos.
     * Conversion completa: (84 + 12) / 24 MHz = 4 us, contra 125 us
     * que hay entre una muestra y la siguiente. */
    adc_set_sample_time(CONVERSOR, ENTRADA_CORRIENTE_CANAL, ADC_SMPR_SMP_84CYC);

    /* La orden de convertir la da el timer, no el programa. */
    adc_enable_external_trigger_regular(CONVERSOR, ADC_CR2_EXTSEL_TIM3_TRGO,
                                        ADC_CR2_EXTEN_RISING_EDGE);

    /* Cada resultado se le entrega al DMA, sin cortar nunca. */
    adc_enable_dma(CONVERSOR);
    adc_set_dma_continue(CONVERSOR);

    adc_power_on(CONVERSOR);
}

static void ritmo_iniciar(void)
{
    rcc_periph_clock_enable(RITMO_TIMER_RELOJ);
    rcc_periph_reset_pulse(RITMO_TIMER_REINICIO);

    /* Cuenta de 0 a 11999 a 96 MHz: da la vuelta 8000 veces por segundo. */
    timer_set_prescaler(RITMO_TIMER, 0);
    timer_set_period(RITMO_TIMER, (RITMO_TIMER_HZ / MUESTREO_FRECUENCIA_HZ) - 1UL);

    /* Cada vuelta genera la orden (TRGO) que dispara al ADC. */
    timer_set_master_mode(RITMO_TIMER, TIM_CR2_MMS_UPDATE);

    /* La primera orden sale 125 us despues de arrancar: el ADC necesita
     * 3 us para estabilizarse tras el encendido, asi que llega de sobra. */
    timer_enable_counter(RITMO_TIMER);
}

void muestreo_iniciar(void)
{
    pata_iniciar();
    copiador_iniciar();     /* primero el que recibe... */
    conversor_iniciar();    /* ...despues el que convierte... */
    ritmo_iniciar();        /* ...y al final el que da las ordenes */
}

/* -------------------------------------------------------------------------- */
/* Interrupcion: se lleno un bloque                                           */
/* -------------------------------------------------------------------------- */

static void bloque_completo(uint8_t indice)
{
    /* Si el aviso anterior sigue pendiente, el programa principal no llego
     * a leer ese bloque. Se cuenta para poder detectarlo. */
    if (avisos_hay(AVISO_BLOQUE_DE_MUESTRAS))
    {
        bloques_perdidos++;
    }

    indice_del_bloque_listo = indice;
    avisos_levantar(AVISO_BLOQUE_DE_MUESTRAS);
}

/* Esta funcion la llama el micro solo, cada 200 ms. */
void dma2_stream0_isr(void)
{
    if (dma_get_interrupt_flag(COPIADOR, COPIADOR_FLUJO, DMA_HTIF))
    {
        dma_clear_interrupt_flags(COPIADOR, COPIADOR_FLUJO, DMA_HTIF);
        bloque_completo(0U);
    }

    if (dma_get_interrupt_flag(COPIADOR, COPIADOR_FLUJO, DMA_TCIF))
    {
        dma_clear_interrupt_flags(COPIADOR, COPIADOR_FLUJO, DMA_TCIF);
        bloque_completo(1U);
    }
}

/* -------------------------------------------------------------------------- */
/* Consultas                                                                  */
/* -------------------------------------------------------------------------- */

const uint16_t *muestreo_bloque_listo(void)
{
    return muestras[indice_del_bloque_listo];
}

uint32_t muestreo_bloques_perdidos(void)
{
    return bloques_perdidos;
}
