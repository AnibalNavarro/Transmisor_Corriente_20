#include <vistas.h>

#include <maquina_estados.h>
#include <modbus.h>
#include <pantalla.h>
#include <parametros.h>
#include <registros.h>

#include <string.h>

/* Renglones de la pantalla (coordenada vertical de cada uno). */
#define RENGLON_TITULO           0U
#define RENGLON_DATO_1           40U
#define RENGLON_DATO_2           48U
#define RENGLON_DATO_3           56U

/* Escribe un texto pegado al borde derecho. */
static void texto_a_la_derecha(uint8_t y, const char *texto)
{
    const uint16_t ancho = (uint16_t)(strlen(texto) * PANTALLA_PASO_DE_LETRA);
    const uint8_t  x = (ancho < PANTALLA_ANCHO) ? (uint8_t)(PANTALLA_ANCHO - ancho) : 0U;

    pantalla_texto(x, y, 1, texto);
}

/* Primer renglon, igual en todas las vistas: nombre a la izquierda y
 * estado a la derecha. */
static void titulo(const char *nombre_del_estado)
{
    pantalla_texto(0, RENGLON_TITULO, 1, "TC-20");
    texto_a_la_derecha(RENGLON_TITULO, nombre_del_estado);
}

/* -------------------------------------------------------------------------- */
/* Una funcion por vista                                                      */
/* -------------------------------------------------------------------------- */

static void vista_de_presentacion(void)
{
    pantalla_texto(20, 4, 3, "TC-20");
    pantalla_texto(25, 32, 1, "Transmisor de");
    pantalla_texto(16, 42, 1, "corriente 0-20 A");
    pantalla_texto(25, 56, 1, "Version");
    pantalla_decimal(73, 56, 1, VERSION_DEL_FIRMWARE, 2);
}

static void vista_de_autodiagnostico(void)
{
    titulo("AUTODIAG.");
    pantalla_texto(0, 22, 1, "Comprobando la senal");
    pantalla_texto(0, 34, 1, "de entrada...");
}

static void vista_de_medicion(const medicion_t *medicion, uint32_t demora_del_calculo_us,
                              const char *nombre_del_estado)
{
    titulo(nombre_del_estado);

    /* Corriente en amperes con dos decimales: de miliamperes a centesimas. */
    pantalla_decimal(0, 12, 3, (medicion->corriente_ma + 5U) / 10U, 2);
    pantalla_texto(104, 19, 2, "A");

    pantalla_texto(0, RENGLON_DATO_1, 1, "Umbral:");
    pantalla_decimal(48, RENGLON_DATO_1, 1, registros_umbral_de_alarma_ma() / 10U, 2);
    pantalla_texto(84, RENGLON_DATO_1, 1, "A");

    pantalla_texto(0, RENGLON_DATO_2, 1, "Modbus:");
    pantalla_entero(48, RENGLON_DATO_2, 1, (int32_t)modbus_preguntas_contestadas());

    pantalla_texto(0, RENGLON_DATO_3, 1, "Calculo:");
    pantalla_entero(54, RENGLON_DATO_3, 1, (int32_t)demora_del_calculo_us);
    pantalla_texto(84, RENGLON_DATO_3, 1, "us");
}

static void vista_de_configuracion(void)
{
    titulo("CONFIG.");
    pantalla_texto(0, 14, 1, "Umbral de alarma:");
    pantalla_decimal(0, 28, 2, registros_umbral_de_alarma_ma() / 10U, 2);
    pantalla_texto(72, 28, 2, "A");
    pantalla_texto(0, RENGLON_DATO_3, 1, "Cambiado por la red");
}

static void vista_de_falla(const medicion_t *medicion)
{
    /* Si la falla es una prueba pedida por la red, se avisa en el titulo. */
    titulo(maquina_estados_falla_es_prueba() ? "PRUEBA" : "FALLA");
    pantalla_texto(0, 12, 2, "FALLA");
    pantalla_entero(72, 12, 2, (int32_t)maquina_estados_falla());

    switch (maquina_estados_falla())
    {
        case FALLA_REFERENCIA:
            pantalla_texto(0, 32, 1, "Referencia de 1,65 V");
            pantalla_texto(0, 42, 1, "fuera de rango");
            break;

        case FALLA_SENAL_FUERA_DE_RANGO:
            pantalla_texto(0, 32, 1, "Senal fuera del");
            pantalla_texto(0, 42, 1, "rango del ADC");
            break;

        case FALLA_BLOQUE_PERDIDO:
            pantalla_texto(0, 32, 1, "Bloque de muestras");
            pantalla_texto(0, 42, 1, "sin procesar");
            break;

        case FALLA_NINGUNA:
        default:
            pantalla_texto(0, 32, 1, "Recuperando...");
            break;
    }

    pantalla_texto(0, RENGLON_DATO_3, 1, "Nivel medio:");
    pantalla_entero(78, RENGLON_DATO_3, 1, medicion->nivel_medio_cuentas);
}

/* -------------------------------------------------------------------------- */
/* Entrada del modulo                                                         */
/* -------------------------------------------------------------------------- */

void vistas_dibujar(const medicion_t *medicion, uint32_t demora_del_calculo_us)
{
    pantalla_borrar();

    switch (maquina_estados_actual())
    {
        case ESTADO_INICIO:
            vista_de_presentacion();
            break;

        case ESTADO_AUTODIAGNOSTICO:
            vista_de_autodiagnostico();
            break;

        case ESTADO_MEDICION:
            vista_de_medicion(medicion, demora_del_calculo_us, "MIDIENDO");
            break;

        case ESTADO_ALARMA:
            vista_de_medicion(medicion, demora_del_calculo_us, "ALARMA");
            break;

        case ESTADO_CONFIGURACION:
            vista_de_configuracion();
            break;

        case ESTADO_FALLA:
        default:
            vista_de_falla(medicion);
            break;
    }

    pantalla_mostrar();
}
