#include <modbus.h>

#include <parametros.h>
#include <registros.h>

#include <stdbool.h>

/* Funciones que entiende el TC-20. */
#define FUNCION_LEER_CONFIGURACION       0x03U
#define FUNCION_LEER_MEDICIONES          0x04U
#define FUNCION_ESCRIBIR_CONFIGURACION   0x06U

/* Motivos para contestar "no puedo" (respuestas de excepcion de la norma). */
#define MOTIVO_FUNCION_DESCONOCIDA       0x01U
#define MOTIVO_DIRECCION_INEXISTENTE     0x02U
#define MOTIVO_VALOR_NO_ADMITIDO         0x03U

/* Las tres preguntas que se atienden miden lo mismo: 8 bytes. */
#define BYTES_DE_UNA_PREGUNTA            8U
#define BYTES_MINIMOS_DE_UN_MENSAJE      4U

/* Casilleros que se pueden pedir de una sola vez. */
#define CASILLEROS_POR_PREGUNTA          32U

static uint32_t contestadas;
static uint32_t descartados;

/* -------------------------------------------------------------------------- */
/* Control de errores (CRC-16 de Modbus)                                      */
/* -------------------------------------------------------------------------- */

static uint16_t calcular_control(const uint8_t *bytes, uint16_t cantidad)
{
    uint16_t control = 0xFFFFU;

    for (uint16_t i = 0U; i < cantidad; i++)
    {
        control ^= bytes[i];

        for (uint8_t bit = 0U; bit < 8U; bit++)
        {
            if (control & 0x0001U)
            {
                control = (uint16_t)((control >> 1) ^ 0xA001U);
            }
            else
            {
                control >>= 1;
            }
        }
    }

    return control;
}

/* Agrega el control al final del mensaje (primero el byte bajo) y devuelve
 * el largo total. */
static uint16_t cerrar_mensaje(uint8_t *mensaje, uint16_t cantidad)
{
    const uint16_t control = calcular_control(mensaje, cantidad);

    mensaje[cantidad] = (uint8_t)(control & 0xFFU);
    mensaje[cantidad + 1U] = (uint8_t)(control >> 8);

    return (uint16_t)(cantidad + 2U);
}

/* Junta dos bytes en un numero de 16 bits. En Modbus va primero el alto. */
static uint16_t numero_de_16_bits(const uint8_t *bytes)
{
    return (uint16_t)(((uint16_t)bytes[0] << 8) | bytes[1]);
}

/* -------------------------------------------------------------------------- */
/* Respuestas                                                                 */
/* -------------------------------------------------------------------------- */

static uint16_t responder_no_puedo(uint8_t funcion, uint8_t motivo, uint8_t *respuesta)
{
    respuesta[0] = MODBUS_DIRECCION;
    respuesta[1] = (uint8_t)(funcion | 0x80U);      /* la funcion con el bit alto = "no puedo" */
    respuesta[2] = motivo;

    return cerrar_mensaje(respuesta, 3U);
}

static uint16_t responder_lectura(uint8_t funcion, const uint8_t *pregunta, uint8_t *respuesta)
{
    const uint16_t primera = numero_de_16_bits(&pregunta[2]);
    const uint16_t cuantos = numero_de_16_bits(&pregunta[4]);

    if ((cuantos == 0U) || (cuantos > CASILLEROS_POR_PREGUNTA))
    {
        return responder_no_puedo(funcion, MOTIVO_VALOR_NO_ADMITIDO, respuesta);
    }

    respuesta[0] = MODBUS_DIRECCION;
    respuesta[1] = funcion;
    respuesta[2] = (uint8_t)(cuantos * 2U);         /* cuantos bytes de datos siguen */

    for (uint16_t i = 0U; i < cuantos; i++)
    {
        uint16_t valor = 0U;
        const uint16_t direccion = (uint16_t)(primera + i);
        const bool existe = (funcion == FUNCION_LEER_MEDICIONES)
                                ? registros_leer_medicion(direccion, &valor)
                                : registros_leer_configuracion(direccion, &valor);

        if ((!existe) || (direccion < primera))
        {
            return responder_no_puedo(funcion, MOTIVO_DIRECCION_INEXISTENTE, respuesta);
        }

        respuesta[3U + (2U * i)] = (uint8_t)(valor >> 8);
        respuesta[4U + (2U * i)] = (uint8_t)(valor & 0xFFU);
    }

    return cerrar_mensaje(respuesta, (uint16_t)(3U + (2U * cuantos)));
}

static uint16_t responder_escritura(const uint8_t *pregunta, uint8_t *respuesta)
{
    const uint16_t direccion = numero_de_16_bits(&pregunta[2]);
    const uint16_t valor = numero_de_16_bits(&pregunta[4]);

    switch (registros_escribir_configuracion(direccion, valor))
    {
        case ESCRITURA_BIEN:
            /* La norma pide contestar repitiendo la pregunta. */
            for (uint16_t i = 0U; i < BYTES_DE_UNA_PREGUNTA; i++)
            {
                respuesta[i] = pregunta[i];
            }
            return BYTES_DE_UNA_PREGUNTA;

        case ESCRITURA_DIRECCION_INEXISTENTE:
            return responder_no_puedo(FUNCION_ESCRIBIR_CONFIGURACION, MOTIVO_DIRECCION_INEXISTENTE, respuesta);

        case ESCRITURA_VALOR_NO_ADMITIDO:
        default:
            return responder_no_puedo(FUNCION_ESCRIBIR_CONFIGURACION, MOTIVO_VALOR_NO_ADMITIDO, respuesta);
    }
}

/* -------------------------------------------------------------------------- */
/* Entrada del modulo                                                         */
/* -------------------------------------------------------------------------- */

uint16_t modbus_responder(const uint8_t *pregunta, uint16_t cantidad, uint8_t *respuesta)
{
    uint16_t largo_de_la_respuesta;

    /* 1. Mensaje demasiado corto o con el control equivocado: llego danado.
     *    No se contesta nada; el equipo principal va a repetir la pregunta. */
    if (cantidad < BYTES_MINIMOS_DE_UN_MENSAJE)
    {
        descartados++;
        return 0U;
    }

    const uint16_t control_recibido =
        (uint16_t)(pregunta[cantidad - 2U] | ((uint16_t)pregunta[cantidad - 1U] << 8));

    if (calcular_control(pregunta, (uint16_t)(cantidad - 2U)) != control_recibido)
    {
        descartados++;
        return 0U;
    }

    /* 2. Mensaje sano pero para otro equipo de la red: se ignora en silencio. */
    if (pregunta[0] != MODBUS_DIRECCION)
    {
        return 0U;
    }

    /* 3. Es para el TC-20: se atiende segun la funcion pedida. */
    const uint8_t funcion = pregunta[1];

    switch (funcion)
    {
        case FUNCION_LEER_CONFIGURACION:
        case FUNCION_LEER_MEDICIONES:
            largo_de_la_respuesta = (cantidad == BYTES_DE_UNA_PREGUNTA)
                ? responder_lectura(funcion, pregunta, respuesta)
                : responder_no_puedo(funcion, MOTIVO_VALOR_NO_ADMITIDO, respuesta);
            break;

        case FUNCION_ESCRIBIR_CONFIGURACION:
            largo_de_la_respuesta = (cantidad == BYTES_DE_UNA_PREGUNTA)
                ? responder_escritura(pregunta, respuesta)
                : responder_no_puedo(funcion, MOTIVO_VALOR_NO_ADMITIDO, respuesta);
            break;

        default:
            largo_de_la_respuesta = responder_no_puedo(funcion, MOTIVO_FUNCION_DESCONOCIDA, respuesta);
            break;
    }

    contestadas++;
    return largo_de_la_respuesta;
}

uint32_t modbus_preguntas_contestadas(void)
{
    return contestadas;
}

uint32_t modbus_mensajes_descartados(void)
{
    return descartados;
}
