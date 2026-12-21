#include <maquina_estados.h>

#include <leds.h>
#include <parametros.h>
#include <prueba_de_fallas.h>
#include <registros.h>

/* -------------------------------------------------------------------------- */
/* Datos                                                                      */
/* -------------------------------------------------------------------------- */

static estado_del_equipo_t estado;
static falla_t             falla;
static bool                falla_es_prueba;     /* la falla actual la provoco una prueba */

static uint16_t pasos_en_el_estado;     /* tiempo en el estado actual, de a 100 ms */
static uint16_t bloques_en_el_estado;   /* mediciones recibidas en el estado actual */
static uint16_t bloques_sanos_seguidos;
static uint32_t bloques_perdidos_vistos;
static uint16_t reloj_de_los_leds;      /* cuenta de a 100 ms, para los parpadeos */

/* -------------------------------------------------------------------------- */
/* Cambio de estado                                                           */
/* -------------------------------------------------------------------------- */

static void publicar(void)
{
    registros_guardar_estado((uint16_t)estado, (uint16_t)falla, estado == ESTADO_ALARMA, falla_es_prueba);
}

/* Unico lugar donde cambia el estado. */
static void pasar_a(estado_del_equipo_t nuevo)
{
    estado = nuevo;
    pasos_en_el_estado = 0U;
    bloques_en_el_estado = 0U;
    bloques_sanos_seguidos = 0U;
    publicar();
}

static void pasar_a_falla(falla_t motivo)
{
    falla = motivo;
    falla_es_prueba = prueba_de_fallas_activa();
    pasar_a(ESTADO_FALLA);
}

/* -------------------------------------------------------------------------- */
/* Control de la medicion                                                     */
/* -------------------------------------------------------------------------- */

/* Dice si la medicion tiene algun problema que la vuelva no confiable. */
static falla_t revisar(const medicion_t *medicion, uint32_t bloques_perdidos)
{
    if (bloques_perdidos != bloques_perdidos_vistos)
    {
        bloques_perdidos_vistos = bloques_perdidos;
        return FALLA_BLOQUE_PERDIDO;
    }

    if ((medicion->nivel_medio_cuentas < REFERENCIA_MINIMA_CUENTAS) ||
        (medicion->nivel_medio_cuentas > REFERENCIA_MAXIMA_CUENTAS))
    {
        return FALLA_REFERENCIA;
    }

    if (medicion->entrada_saturada)
    {
        return FALLA_SENAL_FUERA_DE_RANGO;
    }

    return FALLA_NINGUNA;
}

/* -------------------------------------------------------------------------- */
/* LEDs: cada estado tiene su forma de mostrarse                              */
/* -------------------------------------------------------------------------- */

static void actualizar_leds(void)
{
    const bool medio_segundo = ((reloj_de_los_leds / 5U) % 2U) == 0U;   /* 1 parpadeo por segundo */
    const bool rapido        = ((reloj_de_los_leds / 2U) % 2U) == 0U;   /* 2,5 por segundo */

    bool verde = false;
    bool rojo = false;

    switch (estado)
    {
        case ESTADO_INICIO:
        case ESTADO_AUTODIAGNOSTICO:
            verde = true;               /* los dos encendidos: prueba de lamparas */
            rojo = true;
            break;

        case ESTADO_MEDICION:
            verde = medio_segundo;      /* latido: el equipo esta vivo */
            break;

        case ESTADO_ALARMA:
            verde = medio_segundo;
            rojo = true;                /* rojo fijo */
            break;

        case ESTADO_CONFIGURACION:
            verde = true;               /* verde fijo mientras dura el aviso */
            break;

        case ESTADO_FALLA:
        default:
            rojo = rapido;              /* rojo parpadeando rapido */
            break;
    }

    if (verde) { led_verde_encender(); } else { led_verde_apagar(); }
    if (rojo)  { led_rojo_encender();  } else { led_rojo_apagar();  }
}

/* -------------------------------------------------------------------------- */
/* Puesta en marcha                                                           */
/* -------------------------------------------------------------------------- */

void maquina_estados_iniciar(void)
{
    falla = FALLA_NINGUNA;
    falla_es_prueba = false;
    bloques_perdidos_vistos = 0U;
    reloj_de_los_leds = 0U;
    pasar_a(ESTADO_INICIO);
    actualizar_leds();
}

/* -------------------------------------------------------------------------- */
/* Evento: hay una medicion nueva                                             */
/* -------------------------------------------------------------------------- */

void maquina_estados_medicion_nueva(const medicion_t *medicion, uint32_t bloques_perdidos)
{
    const falla_t  problema = revisar(medicion, bloques_perdidos);
    const uint32_t umbral_ma = registros_umbral_de_alarma_ma();
    const uint32_t umbral_de_salida_ma =
        (umbral_ma * (100UL - ALARMA_HISTERESIS_PORCENTAJE)) / 100UL;

    if (bloques_en_el_estado < 65535U)
    {
        bloques_en_el_estado++;
    }

    switch (estado)
    {
        case ESTADO_INICIO:
            /* Todavia se esta mostrando la presentacion: no se decide nada. */
            break;

        case ESTADO_AUTODIAGNOSTICO:
            if (problema != FALLA_NINGUNA)
            {
                pasar_a_falla(problema);
            }
            else if (bloques_en_el_estado >= AUTODIAGNOSTICO_BLOQUES)
            {
                pasar_a(ESTADO_MEDICION);
            }
            break;

        case ESTADO_MEDICION:
            if (problema != FALLA_NINGUNA)
            {
                pasar_a_falla(problema);
            }
            else if (medicion->corriente_ma > umbral_ma)
            {
                pasar_a(ESTADO_ALARMA);
            }
            break;

        case ESTADO_ALARMA:
            if (problema != FALLA_NINGUNA)
            {
                pasar_a_falla(problema);
            }
            else if (medicion->corriente_ma < umbral_de_salida_ma)
            {
                pasar_a(ESTADO_MEDICION);
            }
            break;

        case ESTADO_CONFIGURACION:
            /* Se sigue midiendo; solo se vigila que no haya problemas. */
            if (problema != FALLA_NINGUNA)
            {
                pasar_a_falla(problema);
            }
            break;

        case ESTADO_FALLA:
        default:
            if (problema != FALLA_NINGUNA)
            {
                falla = problema;               /* sigue fallando: se empieza a contar de nuevo */
                falla_es_prueba = prueba_de_fallas_activa();
                bloques_sanos_seguidos = 0U;
                publicar();
            }
            else
            {
                bloques_sanos_seguidos++;
                if (bloques_sanos_seguidos >= FALLA_BLOQUES_SANOS_PARA_SALIR)
                {
                    falla = FALLA_NINGUNA;
                    falla_es_prueba = false;
                    pasar_a(ESTADO_AUTODIAGNOSTICO);
                }
            }
            break;
    }
}

/* -------------------------------------------------------------------------- */
/* Evento: pasaron 100 ms                                                     */
/* -------------------------------------------------------------------------- */

void maquina_estados_paso_de_tiempo(void)
{
    reloj_de_los_leds++;

    if (pasos_en_el_estado < 65535U)
    {
        pasos_en_el_estado++;
    }

    switch (estado)
    {
        case ESTADO_INICIO:
            if (pasos_en_el_estado >= PRESENTACION_PASOS)
            {
                pasar_a(ESTADO_AUTODIAGNOSTICO);
            }
            break;

        case ESTADO_CONFIGURACION:
            if (pasos_en_el_estado >= CONFIGURACION_PASOS)
            {
                /* Vuelve a medir. Si la corriente supera el umbral nuevo,
                 * la proxima medicion lo lleva a ALARMA. */
                pasar_a(ESTADO_MEDICION);
            }
            break;

        default:
            break;      /* en los demas estados el tiempo solo mueve los LED */
    }

    actualizar_leds();
}

/* -------------------------------------------------------------------------- */
/* Evento: la red cambio la configuracion                                     */
/* -------------------------------------------------------------------------- */

void maquina_estados_configuracion_nueva(void)
{
    /* Solo se avisa del cambio si el equipo estaba funcionando normalmente.
     * En los demas estados el valor nuevo queda guardado igual. */
    if ((estado == ESTADO_MEDICION) || (estado == ESTADO_ALARMA) ||
        (estado == ESTADO_CONFIGURACION))
    {
        pasar_a(ESTADO_CONFIGURACION);
    }
}

/* -------------------------------------------------------------------------- */
/* Consultas                                                                  */
/* -------------------------------------------------------------------------- */

estado_del_equipo_t maquina_estados_actual(void)
{
    return estado;
}

falla_t maquina_estados_falla(void)
{
    return falla;
}

bool maquina_estados_falla_es_prueba(void)
{
    return falla_es_prueba;
}
