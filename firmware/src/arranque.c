#include <arranque.h>

#include <calculo_corriente.h>
#include <leds.h>
#include <maquina_estados.h>
#include <muestreo.h>
#include <pantalla.h>
#include <prueba_de_fallas.h>
#include <puerto_i2c.h>
#include <puerto_rs485.h>
#include <registros.h>
#include <reloj.h>
#include <tiempo.h>

#include <libopencm3/cm3/scb.h>

void arrancar_todo(void)
{
    reloj_iniciar();     /* primero: todos los demas dependen de la frecuencia */
    tiempo_iniciar();
    leds_iniciar();
    puerto_i2c_iniciar();
    pantalla_iniciar();
    calculo_corriente_iniciar();
    registros_iniciar();
    prueba_de_fallas_iniciar();
    maquina_estados_iniciar();
    puerto_rs485_iniciar();
    muestreo_iniciar();  /* ultimo: a partir de aca empiezan a llegar muestras */
}

void reiniciar_equipo(void)
{
    scb_reset_system();     /* le pide al propio micro que se reinicie */
}
