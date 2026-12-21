#include <calculo_corriente.h>

#include <parametros.h>

#include <math.h>

/* Amperes en el cable por cada cuenta eficaz del ADC:
 *
 *   tension por cuenta  = 3,3 V / 4096                 = 0,806 mV
 *   corriente en R1     = tension / 100 ohm
 *   corriente en cable  = corriente en R1 x 2000
 *
 *   => 0,806 mV / 100 ohm x 2000 = 16,1 mA por cuenta
 */
#define AMPERES_POR_CUENTA \
    ((ADC_TENSION_DE_REFERENCIA_V / ADC_CANTIDAD_DE_ESCALONES) / \
     SENSOR_RESISTENCIA_DE_CARGA_OHM * SENSOR_RELACION_DE_LA_PINZA * \
     CORRIENTE_AJUSTE_DE_CALIBRACION)

/* Margen para decidir que una muestra toco un extremo del ADC. */
#define CUENTAS_DE_MARGEN        4U
#define CUENTA_MAXIMA            4095U

/* Ultimos valores eficaces al cuadrado, para promediarlos. */
static float   cuadrados_recientes[CORRIENTE_BLOQUES_A_PROMEDIAR];
static uint8_t lugar_del_proximo;
static uint8_t cuadrados_guardados;

void calculo_corriente_iniciar(void)
{
    lugar_del_proximo = 0U;
    cuadrados_guardados = 0U;
}

void calculo_corriente_procesar(const uint16_t *bloque, medicion_t *medicion)
{
    const uint32_t cantidad = MUESTREO_MUESTRAS_POR_BLOQUE;

    uint32_t suma = 0U;                 /* 1600 x 4095 entra en 32 bits */
    uint64_t suma_de_cuadrados = 0U;    /* 1600 x 4095 x 4095 necesita 64 bits */
    uint16_t minimo = bloque[0];
    uint16_t maximo = bloque[0];

    /* Una sola pasada por las 1600 muestras, solo con numeros enteros. */
    for (uint32_t i = 0U; i < cantidad; i++)
    {
        const uint32_t muestra = bloque[i];

        suma += muestra;
        suma_de_cuadrados += (uint64_t)muestra * muestra;

        if (muestra < minimo) { minimo = (uint16_t)muestra; }
        if (muestra > maximo) { maximo = (uint16_t)muestra; }
    }

    /* Valor eficaz al cuadrado, sin el nivel medio:
     *
     *   promedio de los cuadrados - (promedio) al cuadrado
     *   = (N x suma de cuadrados - suma x suma) / (N x N)
     *
     * Se hace todo en enteros hasta la division para no perder precision. */
    const uint64_t numerador = ((uint64_t)cantidad * suma_de_cuadrados) -
                               ((uint64_t)suma * suma);
    const float eficaz_al_cuadrado = (float)numerador / ((float)cantidad * (float)cantidad);

    /* Promedio de los ultimos bloques. Se promedian los cuadrados, que es
     * la forma correcta de promediar valores eficaces. */
    cuadrados_recientes[lugar_del_proximo] = eficaz_al_cuadrado;
    lugar_del_proximo = (uint8_t)((lugar_del_proximo + 1U) % CORRIENTE_BLOQUES_A_PROMEDIAR);
    if (cuadrados_guardados < CORRIENTE_BLOQUES_A_PROMEDIAR)
    {
        cuadrados_guardados++;
    }

    float suma_de_recientes = 0.0f;
    for (uint8_t k = 0U; k < cuadrados_guardados; k++)
    {
        suma_de_recientes += cuadrados_recientes[k];
    }
    const float eficaz_promediado = sqrtf(suma_de_recientes / (float)cuadrados_guardados);

    /* Resultado. Se suma 0,5 antes de pasar a entero para redondear. */
    medicion->corriente_ma        = (uint32_t)((eficaz_promediado * AMPERES_POR_CUENTA * 1000.0f) + 0.5f);
    medicion->nivel_medio_cuentas = (uint16_t)((suma + (cantidad / 2U)) / cantidad);
    medicion->eficaz_centesimas   = (uint32_t)((sqrtf(eficaz_al_cuadrado) * 100.0f) + 0.5f);
    medicion->minimo_cuentas      = minimo;
    medicion->maximo_cuentas      = maximo;
    medicion->entrada_saturada    = (minimo <= CUENTAS_DE_MARGEN) ||
                                    (maximo >= (CUENTA_MAXIMA - CUENTAS_DE_MARGEN));
}
