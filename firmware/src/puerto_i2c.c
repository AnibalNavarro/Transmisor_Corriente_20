#include <puerto_i2c.h>

#include <avisos.h>
#include <patas.h>
#include <reloj.h>

#include <libopencm3/cm3/nvic.h>
#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/i2c.h>
#include <libopencm3/stm32/rcc.h>

/* -------------------------------------------------------------------------- */
/* Recursos internos del micro que usa este modulo                            */
/* -------------------------------------------------------------------------- */

#define PUERTO                   I2C1
#define PUERTO_RELOJ             RCC_I2C1
#define PUERTO_REINICIO          RST_I2C1

/* El I2C1 cuelga de APB1: 48 MHz. */
#define PUERTO_RELOJ_MHZ         (FRECUENCIA_APB1_HZ / 1000000UL)

/* Velocidad: 400 000 bits por segundo (modo rapido).
 *   Periodo = 3 x DIVISOR / 48 MHz = 2,5 us  ->  DIVISOR = 40
 *   Tiempo de subida maximo: 300 ns x 48 MHz + 1 = 15 */
#define PUERTO_DIVISOR           40U
#define PUERTO_TIEMPO_DE_SUBIDA  15U

#define ERRORES_DEL_PUERTO       (I2C_SR1_AF | I2C_SR1_BERR | I2C_SR1_ARLO | I2C_SR1_OVR)
#define TODAS_LAS_INTERRUPCIONES (I2C_CR2_ITEVTEN | I2C_CR2_ITBUFEN | I2C_CR2_ITERREN)

/* -------------------------------------------------------------------------- */
/* Datos del envio en curso                                                   */
/* -------------------------------------------------------------------------- */

static volatile bool           ocupado;
static volatile bool           ultimo_envio_bien;
static volatile uint8_t        direccion_destino;
static const uint8_t *volatile proximo_byte;
static volatile uint16_t       bytes_que_faltan;

/* -------------------------------------------------------------------------- */
/* Puesta en marcha                                                           */
/* -------------------------------------------------------------------------- */

static void configurar_el_puerto(void)
{
    rcc_periph_reset_pulse(PUERTO_REINICIO);

    i2c_peripheral_disable(PUERTO);
    i2c_set_clock_frequency(PUERTO, PUERTO_RELOJ_MHZ);
    i2c_set_fast_mode(PUERTO);
    i2c_set_ccr(PUERTO, PUERTO_DIVISOR);
    i2c_set_trise(PUERTO, PUERTO_TIEMPO_DE_SUBIDA);
    i2c_peripheral_enable(PUERTO);
}

void puerto_i2c_iniciar(void)
{
    rcc_periph_clock_enable(PANTALLA_RELOJ_DEL_PUERTO);
    rcc_periph_clock_enable(PUERTO_RELOJ);

    /* En I2C las patas nunca empujan hacia arriba: solo tiran a masa o
     * sueltan (colector abierto). Las resistencias las suben a 3,3 V. */
    gpio_set_output_options(PANTALLA_PUERTO, GPIO_OTYPE_OD, GPIO_OSPEED_25MHZ, PANTALLA_PATAS);
    gpio_set_af(PANTALLA_PUERTO, PANTALLA_FUNCION_DE_LAS_PATAS, PANTALLA_PATAS);
    gpio_mode_setup(PANTALLA_PUERTO, GPIO_MODE_AF, GPIO_PUPD_PULLUP, PANTALLA_PATAS);

    configurar_el_puerto();

    nvic_enable_irq(NVIC_I2C1_EV_IRQ);
    nvic_enable_irq(NVIC_I2C1_ER_IRQ);

    ocupado = false;
    ultimo_envio_bien = false;
}

void puerto_i2c_reiniciar(void)
{
    i2c_disable_interrupt(PUERTO, TODAS_LAS_INTERRUPCIONES);
    configurar_el_puerto();

    ocupado = false;
    ultimo_envio_bien = false;
}

/* -------------------------------------------------------------------------- */
/* Envio                                                                      */
/* -------------------------------------------------------------------------- */

bool puerto_i2c_libre(void)
{
    /* Ademas de no tener un envio en curso, hay que esperar a que el micro
     * termine de generar la senal de fin del envio anterior. */
    return (!ocupado) && ((I2C_CR1(PUERTO) & I2C_CR1_STOP) == 0U);
}

bool puerto_i2c_enviar(uint8_t direccion, const uint8_t *datos, uint16_t cantidad)
{
    if ((!puerto_i2c_libre()) || (cantidad == 0U))
    {
        return false;
    }

    ocupado = true;
    direccion_destino = direccion;
    proximo_byte = datos;
    bytes_que_faltan = cantidad;

    /* A partir de aca sigue todo en las interrupciones. */
    i2c_enable_interrupt(PUERTO, TODAS_LAS_INTERRUPCIONES);
    i2c_send_start(PUERTO);

    return true;
}

bool puerto_i2c_ultimo_envio_bien(void)
{
    return ultimo_envio_bien;
}

static void terminar_envio(bool salio_bien)
{
    i2c_disable_interrupt(PUERTO, TODAS_LAS_INTERRUPCIONES);
    i2c_send_stop(PUERTO);

    ultimo_envio_bien = salio_bien;
    ocupado = false;
    avisos_levantar(AVISO_ENVIO_I2C_TERMINADO);
}

/* -------------------------------------------------------------------------- */
/* Interrupciones                                                             */
/* -------------------------------------------------------------------------- */

/*
 * El micro la llama en cada paso del envio. Los pasos, en orden:
 *
 *   1. Salio la senal de comienzo   -> se manda la direccion de la pantalla.
 *   2. La pantalla contesto         -> se confirma y empiezan los datos.
 *   3. Hay lugar para otro byte     -> se entrega el siguiente.
 *   4. No quedan bytes y ya salio
 *      el ultimo                    -> senal de fin y aviso.
 */
void i2c1_ev_isr(void)
{
    const uint32_t estado = I2C_SR1(PUERTO);

    if (estado & I2C_SR1_SB)                                    /* paso 1 */
    {
        i2c_send_7bit_address(PUERTO, direccion_destino, I2C_WRITE);
        return;
    }

    if (estado & I2C_SR1_ADDR)                                  /* paso 2 */
    {
        (void)I2C_SR2(PUERTO);      /* leer este registro confirma el paso */
        return;
    }

    if ((bytes_que_faltan == 0U) && (estado & I2C_SR1_BTF))     /* paso 4 */
    {
        terminar_envio(true);
        return;
    }

    if (estado & I2C_SR1_TxE)                                   /* paso 3 */
    {
        if (bytes_que_faltan > 0U)
        {
            i2c_send_data(PUERTO, *proximo_byte);
            proximo_byte++;
            bytes_que_faltan--;
        }
        else
        {
            /* Ya se entrego el ultimo byte pero todavia esta saliendo.
             * Se apaga este pedido y se espera el aviso de "salio todo". */
            i2c_disable_interrupt(PUERTO, I2C_CR2_ITBUFEN);
        }
    }
}

/* El micro la llama si algo salio mal: por ejemplo, la pantalla no contesto
 * porque esta desconectada. */
void i2c1_er_isr(void)
{
    I2C_SR1(PUERTO) &= ~ERRORES_DEL_PUERTO;
    terminar_envio(false);
}
