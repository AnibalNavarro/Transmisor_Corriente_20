#ifndef PARAMETROS_H
#define PARAMETROS_H

/*
 * PARAMETROS AJUSTABLES
 *
 * Todo numero que se pueda querer cambiar (tiempos, umbrales, direcciones)
 * se declara aca y en ningun otro lado.
 */

/* ========================================================================== */
/* 1. MUESTREO                                                                */
/* ========================================================================== */

/* Muestras por segundo que toma el ADC. */
#define MUESTREO_FRECUENCIA_HZ            8000UL

/* Muestras que forman un bloque: 1600 a 8000 Hz son 200 ms,
 * es decir 10 ciclos completos de la red de 50 Hz. */
#define MUESTREO_MUESTRAS_POR_BLOQUE      1600U

/* ========================================================================== */
/* 2. PANTALLA                                                                */
/* ========================================================================== */

/* Direccion de la pantalla en el bus I2C. La mas comun es 0x3C; algunas
 * vienen en 0x3D. */
#define PANTALLA_DIRECCION_I2C            0x3CU

/* Poner en 1 si la imagen se ve cabeza abajo. */
#define PANTALLA_GIRADA_180_GRADOS        0

/* ========================================================================== */
/* 3. MEDICION DE CORRIENTE                                                   */
/* ========================================================================== */

/* Pinza SCT013 de 100 A : 50 mA: por cada 2000 A en el cable entrega 1 A. */
#define SENSOR_RELACION_DE_LA_PINZA       2000.0f

/* R1: convierte la corriente de la pinza en tension. */
#define SENSOR_RESISTENCIA_DE_CARGA_OHM   100.0f

/* Conversor: 4096 escalones (12 bits) repartidos en 3,3 V. */
#define ADC_TENSION_DE_REFERENCIA_V       3.3f
#define ADC_CANTIDAD_DE_ESCALONES         4096.0f

/* Ajuste fino contra la pinza amperimetrica de referencia.
 *   nuevo valor = valor actual x (lectura de la pinza / lectura del TC-20) */
#define CORRIENTE_AJUSTE_DE_CALIBRACION   1.108f

/* Bloques de 200 ms que se promedian para mostrar la corriente.
 * 5 bloques = 1 segundo: numero estable, respuesta en 1 s. */
#define CORRIENTE_BLOQUES_A_PROMEDIAR     5U

/* ========================================================================== */
/* 4. ALARMA                                                                  */
/* ========================================================================== */

/* Umbral de alarma con el que arranca el equipo, en miliamperes.
 * 5000 = 5 A (valor comodo para probar con una pava). Despues se puede
 * cambiar por la red sin volver a grabar. */
#define ALARMA_CORRIENTE_MA               5000UL

/* Para salir de la alarma la corriente tiene que bajar este porcentaje por
 * debajo del umbral. Evita que la alarma entre y salga cuando la corriente
 * esta justo en el limite. */
#define ALARMA_HISTERESIS_PORCENTAJE      5UL

/* ========================================================================== */
/* 5. AUTODIAGNOSTICO Y FALLAS                                                */
/* ========================================================================== */

/* El nivel medio de la senal tiene que rondar la mitad del ADC (2048).
 * Fuera de estos limites, la referencia de 1,65 V esta mal: falla. */
#define REFERENCIA_MINIMA_CUENTAS         1843U     /* 2048 - 10 % */
#define REFERENCIA_MAXIMA_CUENTAS         2253U     /* 2048 + 10 % */

/* Bloques seguidos sin problemas que hacen falta para dar por bueno el
 * autodiagnostico. Cada bloque dura 200 ms: 25 bloques = 5 segundos. */
#define AUTODIAGNOSTICO_BLOQUES           25U

/* Bloques seguidos sin problemas para salir de una falla (25 = 5 segundos). */
#define FALLA_BLOQUES_SANOS_PARA_SALIR    25U

/* Cuantos bloques dura una prueba de falla pedida por la red (10 = 2 segundos).
 * Despues la medicion vuelve a ser la real y el equipo se recupera solo. */
#define PRUEBA_DE_FALLA_BLOQUES           10U

/* Cuanto tiempo se traba el programa, a proposito, en la prueba de la falla 3
 * (bloque sin procesar). Tiene que superar los 400 ms para que seguro se
 * pierda al menos un bloque: llegan cada 200 ms. */
#define PRUEBA_DE_BLOQUEO_MS              500UL

/* Tiempos de pantalla, en pasos de 100 ms. */
#define PRESENTACION_PASOS                50U       /* pantalla de inicio: 5 s */
#define CONFIGURACION_PASOS               50U       /* aviso de cambio: 5 s */

/* ========================================================================== */
/* 6. RED MODBUS                                                              */
/* ========================================================================== */

/* Numero del TC-20 en la red (de 1 a 247). El equipo principal lo usa para
 * dirigirle las preguntas. */
#define MODBUS_DIRECCION                  1U

/* Velocidad del bus. Formato fijo: 8 bits de datos, sin paridad, 1 bit de
 * parada. La computadora tiene que estar configurada igual. */
#define MODBUS_VELOCIDAD_BAUDIOS          9600UL

/* Numero de version que el TC-20 informa por la red (100 = version 1.00). */
#define VERSION_DEL_FIRMWARE              112U

#endif
