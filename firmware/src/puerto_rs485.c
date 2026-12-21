#include <puerto_rs485.h>

#include <avisos.h>
#include <parametros.h>
#include <patas.h>
#include <reloj.h>

#include <libopencm3/cm3/nvic.h>
#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/rcc.h>
#include <libopencm3/stm32/timer.h>
#include <libopencm3/stm32/usart.h>

#include <string.h>

/* -------------------------------------------------------------------------- */
/* Recursos internos del micro que usa este modulo                            */
/* -------------------------------------------------------------------------- */

#define PUERTO                   USART1
#define PUERTO_RELOJ             RCC_USART1
#define PUERTO_INTERRUPCION      NVIC_USART1_IRQ

/* Timer que mide el silencio del bus. Cuenta de a 1 microsegundo. */
#define SILENCIO_TIMER           TIM4
#define SILENCIO_TIMER_RELOJ     RCC_TIM4
#define SILENCIO_TIMER_REINICIO  RST_TIM4
#define SILENCIO_INTERRUPCION    NVIC_TIM4_IRQ
#define SILENCIO_TIMER_HZ        (FRECUENCIA_APB1_HZ * 2UL)
#define SILENCIO_CUENTAS_POR_US  (SILENCIO_TIMER_HZ / 1000000UL)

/* Fin de mensaje segun la norma Modbus: 3,5 veces lo que dura un byte.
 * Un byte son 11 bits en la linea. A 9600 baudios: 3,5 x 11 / 9600 = 4,0 ms.
 * Para velocidades altas la norma fija un minimo de 1,75 ms. */
#define SILENCIO_CALCULADO_US    ((35UL * 11UL * 100000UL) / MODBUS_VELOCIDAD_BAUDIOS)
#define SILENCIO_MINIMO_US       1750UL
#define SILENCIO_US              ((SILENCIO_CALCULADO_US > SILENCIO_MINIMO_US) ? \
                                   SILENCIO_CALCULADO_US : SILENCIO_MINIMO_US)

/* -------------------------------------------------------------------------- */
/* Datos                                                                      */
/* -------------------------------------------------------------------------- */

static uint8_t           recibido[RS485_BYTES_POR_TRAMA];
static volatile uint16_t bytes_recibidos;
static volatile bool     trama_completa;     /* hay un mensaje esperando ser atendido */
static volatile bool     trama_danada;
static volatile uint32_t total_de_bytes_recibidos;

static uint8_t           a_mandar[RS485_BYTES_POR_TRAMA];
static volatile uint16_t bytes_a_mandar;
static volatile uint16_t proximo_a_mandar;
static volatile bool     transmitiendo;

/* -------------------------------------------------------------------------- */
/* Sentido del modulo MAX485                                                  */
/* -------------------------------------------------------------------------- */

static void modulo_a_escuchar(void)
{
    gpio_clear(RS485_HABILITA_TRANSMISION_PUERTO, RS485_HABILITA_TRANSMISION_PATA);
    gpio_clear(RS485_HABILITA_RECEPCION_PUERTO, RS485_HABILITA_RECEPCION_PATA);
}

static void modulo_a_transmitir(void)
{
    gpio_set(RS485_HABILITA_RECEPCION_PUERTO, RS485_HABILITA_RECEPCION_PATA);
    gpio_set(RS485_HABILITA_TRANSMISION_PUERTO, RS485_HABILITA_TRANSMISION_PATA);
}

/* -------------------------------------------------------------------------- */
/* Puesta en marcha                                                           */
/* -------------------------------------------------------------------------- */

static void patas_iniciar(void)
{
    rcc_periph_clock_enable(RS485_DATOS_RELOJ_DEL_PUERTO);
    rcc_periph_clock_enable(RS485_HABILITA_TRANSMISION_RELOJ);
    rcc_periph_clock_enable(RS485_HABILITA_RECEPCION_RELOJ);

    /* Primero el nivel (escuchar) y despues se pasan a salida, para no
     * ocupar el bus ni un instante al encender. */
    modulo_a_escuchar();
    gpio_mode_setup(RS485_HABILITA_TRANSMISION_PUERTO, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE,
                    RS485_HABILITA_TRANSMISION_PATA);
    gpio_mode_setup(RS485_HABILITA_RECEPCION_PUERTO, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE,
                    RS485_HABILITA_RECEPCION_PATA);

    /* La entrada lleva resistencia a positivo: mientras se transmite, el
     * modulo suelta esa linea y no tiene que quedar flotando. */
    gpio_set_af(RS485_DATOS_PUERTO, RS485_FUNCION_DE_LAS_PATAS, RS485_DATOS_PATAS);
    gpio_mode_setup(RS485_DATOS_PUERTO, GPIO_MODE_AF, GPIO_PUPD_PULLUP, RS485_DATOS_PATAS);
}

static void silencio_iniciar(void)
{
    rcc_periph_clock_enable(SILENCIO_TIMER_RELOJ);
    rcc_periph_reset_pulse(SILENCIO_TIMER_REINICIO);

    timer_set_prescaler(SILENCIO_TIMER, SILENCIO_CUENTAS_POR_US - 1UL);
    timer_set_period(SILENCIO_TIMER, SILENCIO_US - 1UL);

    /* Una sola pasada: cuenta hasta el final, avisa y se detiene. */
    timer_one_shot_mode(SILENCIO_TIMER);

    /* Hace efectivo el divisor y borra el aviso que eso genera. */
    timer_generate_event(SILENCIO_TIMER, TIM_EGR_UG);
    timer_clear_flag(SILENCIO_TIMER, TIM_SR_UIF);

    timer_enable_irq(SILENCIO_TIMER, TIM_DIER_UIE);
    nvic_enable_irq(SILENCIO_INTERRUPCION);
}

static void silencio_empezar_de_cero(void)
{
    timer_set_counter(SILENCIO_TIMER, 0);
    timer_enable_counter(SILENCIO_TIMER);
}

void puerto_rs485_iniciar(void)
{
    patas_iniciar();
    silencio_iniciar();

    rcc_periph_clock_enable(PUERTO_RELOJ);
    usart_set_baudrate(PUERTO, MODBUS_VELOCIDAD_BAUDIOS);
    usart_set_databits(PUERTO, 8);
    usart_set_stopbits(PUERTO, USART_STOPBITS_1);
    usart_set_parity(PUERTO, USART_PARITY_NONE);
    usart_set_flow_control(PUERTO, USART_FLOWCONTROL_NONE);
    usart_set_mode(PUERTO, USART_MODE_TX_RX);

    bytes_recibidos = 0U;
    trama_completa = false;
    trama_danada = false;
    transmitiendo = false;

    usart_enable_rx_interrupt(PUERTO);
    nvic_enable_irq(PUERTO_INTERRUPCION);
    usart_enable(PUERTO);
}

/* -------------------------------------------------------------------------- */
/* Recepcion                                                                  */
/* -------------------------------------------------------------------------- */

const uint8_t *puerto_rs485_trama_recibida(uint16_t *cantidad)
{
    *cantidad = bytes_recibidos;
    return recibido;
}

bool puerto_rs485_trama_danada(void)
{
    return trama_danada;
}

void puerto_rs485_escuchar_de_nuevo(void)
{
    bytes_recibidos = 0U;
    trama_danada = false;
    trama_completa = false;
}

bool puerto_rs485_transmitiendo(void)
{
    return transmitiendo;
}

uint32_t puerto_rs485_bytes_recibidos(void)
{
    return total_de_bytes_recibidos;
}

/* -------------------------------------------------------------------------- */
/* Transmision                                                                */
/* -------------------------------------------------------------------------- */

bool puerto_rs485_enviar(const uint8_t *datos, uint16_t cantidad)
{
    if (transmitiendo || (cantidad == 0U) || (cantidad > RS485_BYTES_POR_TRAMA))
    {
        return false;
    }

    memcpy(a_mandar, datos, cantidad);
    bytes_a_mandar = cantidad;
    proximo_a_mandar = 0U;
    transmitiendo = true;

    modulo_a_transmitir();

    /* A partir de aca sigue todo en la interrupcion: el micro avisa cada
     * vez que tiene lugar para otro byte. */
    usart_enable_tx_interrupt(PUERTO);

    return true;
}

/* -------------------------------------------------------------------------- */
/* Interrupciones                                                             */
/* -------------------------------------------------------------------------- */

/* El micro la llama por tres motivos distintos. */
void usart1_isr(void)
{
    const uint32_t estado = USART_SR(PUERTO);
    const uint32_t habilitadas = USART_CR1(PUERTO);

    /* 1. Llego un byte (o hubo un error de linea). Leer el dato lo confirma. */
    if (estado & (USART_SR_RXNE | USART_SR_ORE | USART_SR_FE | USART_SR_NE))
    {
        const uint8_t byte = (uint8_t)usart_recv(PUERTO);

        total_de_bytes_recibidos++;

        /* Mientras se transmite, o hay un mensaje sin atender, no se guarda. */
        if ((!transmitiendo) && (!trama_completa))
        {
            if (estado & (USART_SR_ORE | USART_SR_FE | USART_SR_NE))
            {
                trama_danada = true;
            }

            if (bytes_recibidos < RS485_BYTES_POR_TRAMA)
            {
                recibido[bytes_recibidos] = byte;
                bytes_recibidos++;
            }
            else
            {
                trama_danada = true;        /* mensaje mas largo que lo permitido */
            }

            silencio_empezar_de_cero();
        }
    }

    /* 2. Hay lugar para mandar otro byte. */
    if ((habilitadas & USART_CR1_TXEIE) && (estado & USART_SR_TXE))
    {
        if (proximo_a_mandar < bytes_a_mandar)
        {
            usart_send(PUERTO, a_mandar[proximo_a_mandar]);
            proximo_a_mandar++;
        }
        else
        {
            /* Ya se entrego el ultimo, pero todavia esta saliendo por el
             * cable. Se pide el aviso de "termino de salir". */
            usart_disable_tx_interrupt(PUERTO);
            USART_CR1(PUERTO) |= USART_CR1_TCIE;
        }
    }

    /* 3. Termino de salir el ultimo byte: recien ahora se suelta el bus. */
    if ((habilitadas & USART_CR1_TCIE) && (estado & USART_SR_TC))
    {
        USART_CR1(PUERTO) &= ~USART_CR1_TCIE;
        modulo_a_escuchar();
        transmitiendo = false;
    }
}

/* El micro la llama cuando el bus estuvo en silencio el tiempo de 3,5 bytes:
 * el mensaje que estaba llegando termino. */
void tim4_isr(void)
{
    if (timer_get_flag(SILENCIO_TIMER, TIM_SR_UIF))
    {
        timer_clear_flag(SILENCIO_TIMER, TIM_SR_UIF);

        if ((bytes_recibidos > 0U) && (!trama_completa))
        {
            trama_completa = true;
            avisos_levantar(AVISO_TRAMA_MODBUS);
        }
    }
}
