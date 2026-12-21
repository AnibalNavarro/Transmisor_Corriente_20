#ifndef MAQUINA_ESTADOS_H
#define MAQUINA_ESTADOS_H

/*
 * MAQUINA DE ESTADOS
 *
 * El TC-20 esta siempre en uno, y solo uno, de estos seis estados. Lo que
 * hace con cada evento depende del estado en el que esta.
 *
 *   INICIO ----(pasa 1,5 s)----------------------------> AUTODIAGNOSTICO
 *   AUTODIAGNOSTICO --(5 bloques sanos)-----------------> MEDICION
 *   AUTODIAGNOSTICO --(un bloque con problema)----------> FALLA
 *   MEDICION ---(corriente mayor que el umbral)---------> ALARMA
 *   ALARMA -----(corriente 5 % por debajo del umbral)---> MEDICION
 *   MEDICION o ALARMA --(la red cambia el umbral)-------> CONFIGURACION
 *   CONFIGURACION --(pasan 2 s)-------------------------> MEDICION
 *   MEDICION, ALARMA o CONFIGURACION --(problema)-------> FALLA
 *   FALLA ------(10 bloques sanos seguidos)-------------> AUTODIAGNOSTICO
 *
 * Los eventos son tres y llegan desde el programa principal:
 *
 *   - Hay una medicion nueva     (cada 200 ms, con cada bloque de muestras)
 *   - Paso el tiempo             (cada 100 ms, por el reloj)
 *   - Cambio la configuracion    (cuando la red escribe un valor)
 *
 * La maquina maneja los dos LED y publica su estado en la tabla de
 * registros, para que lo vea la red.
 */

#include <calculo_corriente.h>

#include <stdbool.h>
#include <stdint.h>

typedef enum
{
    ESTADO_INICIO = 0,          /* recien encendido: pantalla de presentacion */
    ESTADO_AUTODIAGNOSTICO,     /* comprueba que la senal sea razonable */
    ESTADO_MEDICION,            /* funcionamiento normal */
    ESTADO_ALARMA,              /* la corriente supero el umbral */
    ESTADO_CONFIGURACION,       /* la red acaba de cambiar el umbral */
    ESTADO_FALLA                /* la medicion no es confiable */
} estado_del_equipo_t;

typedef enum
{
    FALLA_NINGUNA = 0,
    FALLA_REFERENCIA,           /* el nivel medio no esta cerca de la mitad del ADC */
    FALLA_SENAL_FUERA_DE_RANGO, /* la senal toco el piso o el techo del ADC */
    FALLA_BLOQUE_PERDIDO        /* el programa no llego a procesar un bloque */
} falla_t;

void maquina_estados_iniciar(void);

/* ---- Eventos ---- */
void maquina_estados_medicion_nueva(const medicion_t *medicion, uint32_t bloques_perdidos);
void maquina_estados_paso_de_tiempo(void);
void maquina_estados_configuracion_nueva(void);

/* ---- Consultas ---- */
estado_del_equipo_t maquina_estados_actual(void);
falla_t             maquina_estados_falla(void);

/* Dice si la falla actual la provoco una prueba pedida por la red. */
bool                maquina_estados_falla_es_prueba(void);

#endif
