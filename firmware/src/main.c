/*
 * TC-20 - Transmisor de corriente alterna de 0 a 20 A
 * Electronica Industrial (501R) - FIE/UNDEF
 *
 * PROGRAMA PRINCIPAL
 *
 * Logica: el programa nunca se queda esperando. Da vueltas preguntando si
 * hay algun aviso pendiente y, si lo hay, hace el trabajo y sigue.
 * (La unica excepcion es una prueba pedida por la red: prueba_de_fallas.h.)
 *
 *   Aviso                        Quien lo levanta          Que se hace
 *   ---------------------------  ------------------------  ----------------------
 *   AVISO_BLOQUE_DE_MUESTRAS     el muestreo, cada 200 ms  calcular la corriente
 *   AVISO_TRAMA_MODBUS           el puerto RS-485          contestar por la red
 *   AVISO_CONFIGURACION_NUEVA    la tabla de registros     avisar a la maquina
 *   AVISO_PRUEBA_DE_FALLA        la tabla de registros     arrancar la prueba pedida
 *   AVISO_REINICIO               la tabla de registros     reiniciar el equipo
 *   AVISO_PASARON_100_MS         el reloj                  tiempos y parpadeos
 *   AVISO_ENVIO_I2C_TERMINADO    el puerto de la pantalla  seguir con la pantalla
 */

#include <arranque.h>
#include <avisos.h>
#include <calculo_corriente.h>
#include <maquina_estados.h>
#include <modbus.h>
#include <muestreo.h>
#include <pantalla.h>
#include <prueba_de_fallas.h>
#include <puerto_rs485.h>
#include <registros.h>
#include <reloj.h>
#include <tiempo.h>
#include <vistas.h>

#include <stdint.h>

#define CICLOS_POR_MICROSEGUNDO  (FRECUENCIA_NUCLEO_HZ / 1000000UL)

/* Hay 1600 muestras nuevas: se calcula la corriente, se publica, se le avisa
 * a la maquina de estados y se redibuja la pantalla. */
static void atender_bloque_de_muestras(void)
{
    medicion_t medicion;

    /* Se mide cuanto tarda el calculo, en ciclos del micro. */
    const uint32_t ciclos_al_empezar = tiempo_ciclos();
    calculo_corriente_procesar(muestreo_bloque_listo(), &medicion);
    const uint32_t demora_us = (tiempo_ciclos() - ciclos_al_empezar) / CICLOS_POR_MICROSEGUNDO;

    /* Si la red pidio una prueba de falla, aca se altera la medicion. */
    prueba_de_fallas_aplicar(&medicion);

    const uint32_t bloques_perdidos = muestreo_bloques_perdidos();

    registros_guardar_medicion(&medicion, demora_us, bloques_perdidos);
    maquina_estados_medicion_nueva(&medicion, bloques_perdidos);
    vistas_dibujar(&medicion, demora_us);
}

/* Llego una pregunta por la red: se interpreta y se contesta. */
static void atender_trama_modbus(void)
{
    static uint8_t respuesta[MODBUS_BYTES_POR_TRAMA];

    uint16_t       cantidad;
    const uint8_t *pregunta = puerto_rs485_trama_recibida(&cantidad);
    uint16_t       largo_de_la_respuesta = 0U;

    if (!puerto_rs485_trama_danada())
    {
        largo_de_la_respuesta = modbus_responder(pregunta, cantidad, respuesta);
    }

    /* Ya se uso la pregunta: se vuelve a escuchar el bus. */
    puerto_rs485_escuchar_de_nuevo();

    if (largo_de_la_respuesta > 0U)
    {
        puerto_rs485_enviar(respuesta, largo_de_la_respuesta);
    }
}

int main(void)
{
    arrancar_todo();

    while (1)
    {
        if (avisos_tomar(AVISO_TRAMA_MODBUS))
        {
            atender_trama_modbus();
        }

        if (avisos_tomar(AVISO_CONFIGURACION_NUEVA))
        {
            maquina_estados_configuracion_nueva();
        }

        if (avisos_tomar(AVISO_PRUEBA_DE_FALLA))
        {
            /* Unica excepcion a "nunca esperar": la prueba de la falla 3 traba
             * el programa a proposito (ver prueba_de_fallas.h). */
            prueba_de_fallas_pedir((prueba_t)registros_tomar_prueba_pedida());
        }

        /* La red pidio reiniciar. No se espera: en cada vuelta se mira si ya
         * termino de salir la respuesta por el bus, y recien ahi se reinicia. */
        if (avisos_hay(AVISO_REINICIO) && (!puerto_rs485_transmitiendo()))
        {
            reiniciar_equipo();
        }

        if (avisos_tomar(AVISO_BLOQUE_DE_MUESTRAS))
        {
            atender_bloque_de_muestras();
        }

        if (avisos_tomar(AVISO_PASARON_100_MS))
        {
            maquina_estados_paso_de_tiempo();
            pantalla_paso_de_tiempo();
        }

        if (avisos_tomar(AVISO_ENVIO_I2C_TERMINADO))
        {
            pantalla_envio_terminado();
        }
    }

    return 0;
}
