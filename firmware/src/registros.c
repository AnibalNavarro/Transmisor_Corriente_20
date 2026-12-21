#include <registros.h>

#include <avisos.h>
#include <parametros.h>
#include <prueba_de_fallas.h>

static uint16_t mediciones[CANTIDAD_DE_MEDICIONES];
static uint16_t configuraciones[CANTIDAD_DE_CONFIGURACIONES];

/* Pasa un numero de 32 bits a un casillero de 16, sin dejar que se
 * de vuelta si es demasiado grande. */
static uint16_t acotar_a_16_bits(uint32_t valor)
{
    return (valor > 65535UL) ? (uint16_t)65535U : (uint16_t)valor;
}

void registros_iniciar(void)
{
    for (uint16_t i = 0U; i < CANTIDAD_DE_MEDICIONES; i++)
    {
        mediciones[i] = 0U;
    }

    mediciones[MEDICION_VERSION] = VERSION_DEL_FIRMWARE;
    configuraciones[CONFIGURACION_UMBRAL_ALARMA_CENTESIMAS] =
        acotar_a_16_bits(ALARMA_CORRIENTE_MA / 10UL);
    configuraciones[CONFIGURACION_PRUEBA_DE_FALLA] = 0U;
    configuraciones[CONFIGURACION_REINICIO] = 0U;
}

void registros_guardar_medicion(const medicion_t *medicion, uint32_t demora_del_calculo_us,
                                uint32_t bloques_perdidos)
{
    mediciones[MEDICION_CORRIENTE_CENTESIMAS]  = acotar_a_16_bits((medicion->corriente_ma + 5UL) / 10UL);
    mediciones[MEDICION_NIVEL_MEDIO]           = medicion->nivel_medio_cuentas;
    mediciones[MEDICION_EFICAZ_DECIMAS]        = acotar_a_16_bits((medicion->eficaz_centesimas + 5UL) / 10UL);
    mediciones[MEDICION_DEMORA_DEL_CALCULO_US] = acotar_a_16_bits(demora_del_calculo_us);
    mediciones[MEDICION_BLOQUES_PERDIDOS]      = acotar_a_16_bits(bloques_perdidos);
}

void registros_guardar_estado(uint16_t estado, uint16_t falla, bool alarma, bool es_prueba)
{
    mediciones[MEDICION_ESTADO] = estado;
    mediciones[MEDICION_FALLA]  = falla;
    mediciones[MEDICION_ALARMA] = alarma ? 1U : 0U;
    mediciones[MEDICION_PRUEBA_DE_FALLA] = es_prueba ? 1U : 0U;
}

uint16_t registros_tomar_prueba_pedida(void)
{
    const uint16_t pedida = configuraciones[CONFIGURACION_PRUEBA_DE_FALLA];

    configuraciones[CONFIGURACION_PRUEBA_DE_FALLA] = 0U;    /* es una orden: se usa una sola vez */
    return pedida;
}

uint32_t registros_umbral_de_alarma_ma(void)
{
    return (uint32_t)configuraciones[CONFIGURACION_UMBRAL_ALARMA_CENTESIMAS] * 10UL;
}

bool registros_leer_medicion(uint16_t direccion, uint16_t *valor)
{
    if (direccion >= CANTIDAD_DE_MEDICIONES)
    {
        return false;
    }

    *valor = mediciones[direccion];
    return true;
}

bool registros_leer_configuracion(uint16_t direccion, uint16_t *valor)
{
    if (direccion >= CANTIDAD_DE_CONFIGURACIONES)
    {
        return false;
    }

    *valor = configuraciones[direccion];
    return true;
}

resultado_de_escritura_t registros_escribir_configuracion(uint16_t direccion, uint16_t valor)
{
    if (direccion >= CANTIDAD_DE_CONFIGURACIONES)
    {
        return ESCRITURA_DIRECCION_INEXISTENTE;
    }

    if (direccion == CONFIGURACION_UMBRAL_ALARMA_CENTESIMAS)
    {
        if ((valor < UMBRAL_ALARMA_MINIMO_CENTESIMAS) || (valor > UMBRAL_ALARMA_MAXIMO_CENTESIMAS))
        {
            return ESCRITURA_VALOR_NO_ADMITIDO;
        }
    }

    if (direccion == CONFIGURACION_PRUEBA_DE_FALLA)
    {
        if (valor >= (uint16_t)CANTIDAD_DE_PRUEBAS)
        {
            return ESCRITURA_VALOR_NO_ADMITIDO;
        }

        configuraciones[direccion] = valor;
        avisos_levantar(AVISO_PRUEBA_DE_FALLA);
        return ESCRITURA_BIEN;
    }

    if (direccion == CONFIGURACION_REINICIO)
    {
        if (valor != CLAVE_DE_REINICIO)
        {
            return ESCRITURA_VALOR_NO_ADMITIDO;
        }

        avisos_levantar(AVISO_REINICIO);    /* el casillero no guarda nada: siempre se lee 0 */
        return ESCRITURA_BIEN;
    }

    configuraciones[direccion] = valor;
    avisos_levantar(AVISO_CONFIGURACION_NUEVA);
    return ESCRITURA_BIEN;
}
