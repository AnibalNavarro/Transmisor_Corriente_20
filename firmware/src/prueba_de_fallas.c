#include <prueba_de_fallas.h>

#include <parametros.h>
#include <tiempo.h>

static prueba_t prueba_en_marcha;
static uint16_t bloques_que_faltan;
static bool     ultima_medicion_alterada;
static bool     hubo_un_bloqueo_de_prueba;   /* falta avisarle a la proxima medicion */

void prueba_de_fallas_iniciar(void)
{
    prueba_en_marcha = PRUEBA_NINGUNA;
    bloques_que_faltan = 0U;
    ultima_medicion_alterada = false;
    hubo_un_bloqueo_de_prueba = false;
}

/* PRUEBA DE LA FALLA 3: traba el programa a proposito.
 *
 * Es la unica funcion de todo el firmware que se queda esperando, y solo
 * corre cuando la red lo ordena. Mientras dura, el programa principal no
 * atiende ningun aviso. El reloj y el muestreo siguen, porque trabajan por
 * interrupciones: por eso el tiempo avanza y los bloques siguen llegando. */
static void trabar_el_programa(void)
{
    const uint32_t comienzo = tiempo_milisegundos();

    while ((tiempo_milisegundos() - comienzo) < PRUEBA_DE_BLOQUEO_MS)
    {
        /* no hace nada: deja pasar el tiempo */
    }
}

void prueba_de_fallas_pedir(prueba_t prueba)
{
    if (prueba == PRUEBA_DE_BLOQUEO)
    {
        trabar_el_programa();
        hubo_un_bloqueo_de_prueba = true;   /* la proxima medicion sabra que fue una prueba */
        return;
    }

    prueba_en_marcha = prueba;
    bloques_que_faltan = (prueba == PRUEBA_NINGUNA) ? 0U : PRUEBA_DE_FALLA_BLOQUES;
}

void prueba_de_fallas_aplicar(medicion_t *medicion)
{
    ultima_medicion_alterada = false;

    /* Despues de un bloqueo de prueba la medicion no se toca: alcanza con
     * avisar que el bloque perdido que se va a detectar ahora fue provocado. */
    if (hubo_un_bloqueo_de_prueba)
    {
        hubo_un_bloqueo_de_prueba = false;
        ultima_medicion_alterada = true;
    }

    if (bloques_que_faltan == 0U)
    {
        return;                         /* no hay prueba: la medicion queda como esta */
    }

    switch (prueba_en_marcha)
    {
        case PRUEBA_DE_REFERENCIA:
            /* Como si la referencia se hubiera ido a masa: la senal queda
             * apoyada en el piso del ADC. */
            medicion->nivel_medio_cuentas = 0U;
            ultima_medicion_alterada = true;
            break;

        case PRUEBA_DE_SENAL:
            /* Como si una corriente demasiado grande hubiera recortado la onda. */
            medicion->maximo_cuentas = 4095U;
            medicion->entrada_saturada = true;
            ultima_medicion_alterada = true;
            break;

        case PRUEBA_NINGUNA:
        case PRUEBA_DE_BLOQUEO:         /* esta no altera la medicion: ver trabar_el_programa */
        case CANTIDAD_DE_PRUEBAS:
        default:
            break;
    }

    bloques_que_faltan--;
    if (bloques_que_faltan == 0U)
    {
        prueba_en_marcha = PRUEBA_NINGUNA;
    }
}

bool prueba_de_fallas_activa(void)
{
    return ultima_medicion_alterada;
}
