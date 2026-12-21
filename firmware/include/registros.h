#ifndef REGISTROS_H
#define REGISTROS_H

/*
 * REGISTROS
 *
 * Es la "vidriera" del TC-20: la tabla de numeros que el equipo principal
 * de la red puede leer o cambiar. Cada numero ocupa un casillero de 16 bits
 * (de 0 a 65535) y se identifica por su direccion.
 *
 * Hay dos tablas:
 *
 *   MEDICIONES (solo lectura). Las llena el TC-20 con cada bloque.
 *   CONFIGURACION (lectura y escritura). Las puede cambiar la red.
 *
 * Este modulo no sabe nada del bus: solo guarda y entrega numeros. Cuando la
 * red cambia el umbral levanta el aviso AVISO_CONFIGURACION_NUEVA; cuando
 * pide una prueba de falla, AVISO_PRUEBA_DE_FALLA; y cuando pide reiniciar
 * el equipo, AVISO_REINICIO.
 */

#include <calculo_corriente.h>

#include <stdbool.h>
#include <stdint.h>

/* ---- Tabla de MEDICIONES (funcion Modbus 04) ---- */
typedef enum
{
    MEDICION_CORRIENTE_CENTESIMAS = 0,   /* corriente eficaz x 100: 898 = 8,98 A */
    MEDICION_ESTADO,                     /* estado del equipo (ver maquina_estados.h) */
    MEDICION_FALLA,                      /* motivo de la falla; 0 = ninguna */
    MEDICION_ALARMA,                     /* 0 = normal, 1 = corriente sobre el umbral */
    MEDICION_NIVEL_MEDIO,                /* nivel medio de la senal, en cuentas del ADC */
    MEDICION_EFICAZ_DECIMAS,             /* valor eficaz del bloque x 10, en cuentas */
    MEDICION_DEMORA_DEL_CALCULO_US,      /* cuanto tardo el ultimo calculo, en microsegundos */
    MEDICION_BLOQUES_PERDIDOS,           /* bloques de muestras que no se llegaron a procesar */
    MEDICION_VERSION,                    /* version del firmware x 100 */
    MEDICION_PRUEBA_DE_FALLA,            /* 1 = la falla actual es una prueba pedida por la red */
    CANTIDAD_DE_MEDICIONES
} direccion_de_medicion_t;

/* ---- Tabla de CONFIGURACION (funciones Modbus 03 y 06) ---- */
typedef enum
{
    CONFIGURACION_UMBRAL_ALARMA_CENTESIMAS = 0,   /* umbral de alarma x 100: 500 = 5,00 A */
    CONFIGURACION_PRUEBA_DE_FALLA,                /* orden: escribir 1, 2 o 3 arranca esa prueba; 0 la corta */
    CONFIGURACION_REINICIO,                       /* orden: escribir CLAVE_DE_REINICIO reinicia el equipo */
    CANTIDAD_DE_CONFIGURACIONES
} direccion_de_configuracion_t;

/* Limites admitidos para el umbral de alarma: de 0,10 A a 25,00 A. */
#define UMBRAL_ALARMA_MINIMO_CENTESIMAS   10U
#define UMBRAL_ALARMA_MAXIMO_CENTESIMAS   2500U

/* Para reiniciar hay que escribir exactamente este numero. Asi una escritura
 * equivocada en ese casillero no reinicia el equipo. */
#define CLAVE_DE_REINICIO                 0x5A5AU     /* 23130 */

typedef enum
{
    ESCRITURA_BIEN = 0,
    ESCRITURA_DIRECCION_INEXISTENTE,
    ESCRITURA_VALOR_NO_ADMITIDO
} resultado_de_escritura_t;

void registros_iniciar(void);

/* ---- Lo que usa el propio TC-20 ---- */
void     registros_guardar_medicion(const medicion_t *medicion, uint32_t demora_del_calculo_us,
                                    uint32_t bloques_perdidos);
void     registros_guardar_estado(uint16_t estado, uint16_t falla, bool alarma, bool es_prueba);
uint32_t registros_umbral_de_alarma_ma(void);

/* Devuelve la prueba de falla que pidio la red y borra el pedido. */
uint16_t registros_tomar_prueba_pedida(void);

/* ---- Lo que usa la red. Devuelven false si la direccion no existe. ---- */
bool registros_leer_medicion(uint16_t direccion, uint16_t *valor);
bool registros_leer_configuracion(uint16_t direccion, uint16_t *valor);
resultado_de_escritura_t registros_escribir_configuracion(uint16_t direccion, uint16_t valor);

#endif
