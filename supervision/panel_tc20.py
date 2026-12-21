"""
PANEL DE SUPERVISION DEL TC-20
==============================

Este programa hace de "estacion de supervision": es el MAESTRO de la red
Modbus y el TC-20 es el ESCLAVO.

Hace dos trabajos a la vez, cada uno en su propio hilo:

  1. HACIA EL TC-20: cada medio segundo le pregunta por el puerto serie
     (Modbus RTU) las mediciones y el umbral de alarma, y guarda lo que
     contesta.

  2. HACIA LA PERSONA: publica una pagina web en esta misma computadora
     (no sale a internet). El navegador le pide los datos guardados y los
     dibuja: corriente, estado, grafico, eventos.

    TC-20  <-- Modbus RTU -->  este programa  <-- pagina web -->  navegador

Como se usa (desde la terminal, parado en esta carpeta):

    python panel_tc20.py            usa el puerto de PUERTO, mas abajo
    python panel_tc20.py COM5       usa otro puerto sin tocar el archivo

El boton "Guardar datos" de la pagina escribe una planilla de Excel en la
carpeta CARPETA_DE_DATOS (la arma el modulo planilla_excel.py).

Para cerrarlo: Ctrl + C en la terminal.
"""

import json
import os
import queue
import sys
import threading
import time
import webbrowser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

import planilla_excel                   # arma el archivo de Excel (esta en esta misma carpeta)

try:
    import serial                       # paquete "pyserial": maneja el puerto serie
except ImportError:
    print("Falta el paquete del puerto serie. Instalalo con:  python -m pip install pyserial")
    sys.exit(1)


# =============================================================================
# 1. PARAMETROS (lo que se puede cambiar a mano)
# =============================================================================

PUERTO = "COM7"                 # puerto del adaptador (Administrador de dispositivos)
VELOCIDAD = 9600                # baudios; igual a MODBUS_VELOCIDAD_BAUDIOS del firmware
DIRECCION = 1                   # numero del TC-20 en la red; igual a MODBUS_DIRECCION

PERIODO_DE_CONSULTA_S = 0.5     # cada cuanto se le pregunta al TC-20
ESPERA_DE_RESPUESTA_S = 0.3     # cuanto se espera la respuesta antes de darla por perdida
CONSULTAS_PERDIDAS_PARA_AVISAR = 3   # seguidas, para mostrar "sin comunicacion"

PUERTO_DE_LA_PAGINA = 8020      # la pagina queda en http://localhost:8020
SEGUNDOS_DEL_GRAFICO = 180      # cuanto tiempo de historia guarda el grafico
EVENTOS_GUARDADOS = 60          # cuantos renglones guarda el registro de eventos

UMBRAL_MINIMO_A = 0.10          # limites que acepta el TC-20 (registros.c)
UMBRAL_MAXIMO_A = 25.00

# Carpeta donde el boton "Guardar datos" deja las planillas de Excel.
# Esta escrita a partir de la carpeta de este programa: ".." es "subir un nivel".
CARPETA_DE_DATOS = os.path.join("..", "ensayos", "datos_del_panel")
MEDICIONES_GUARDADAS = 100000   # tope de renglones en memoria (unas 14 horas)


# =============================================================================
# 2. TABLA DE CASILLEROS DEL TC-20 (tiene que coincidir con registros.h)
# =============================================================================

FUNCION_LEER_CONFIGURACION = 3      # Modbus 03: leer casilleros de configuracion
FUNCION_LEER_MEDICIONES = 4         # Modbus 04: leer casilleros de medicion
FUNCION_ESCRIBIR_CONFIGURACION = 6  # Modbus 06: escribir un casillero de configuracion

CANTIDAD_DE_MEDICIONES = 10
# Orden de los casilleros de medicion, desde el 0:
(MEDICION_CORRIENTE_CENTESIMAS, MEDICION_ESTADO, MEDICION_FALLA, MEDICION_ALARMA,
 MEDICION_NIVEL_MEDIO, MEDICION_EFICAZ_DECIMAS, MEDICION_DEMORA_DEL_CALCULO_US,
 MEDICION_BLOQUES_PERDIDOS, MEDICION_VERSION, MEDICION_PRUEBA_DE_FALLA) = range(CANTIDAD_DE_MEDICIONES)
MEDICIONES_DEL_FIRMWARE_1_00 = 9    # la version 1,00 no tenia el casillero de prueba

CONFIGURACION_UMBRAL_CENTESIMAS = 0
CONFIGURACION_PRUEBA_DE_FALLA = 1   # escribir 1, 2 o 3 arranca esa prueba de falla; 0 la corta
PRUEBAS_DE_FALLA = {0: "ninguna (cortar la prueba)",
                    1: "falla 1, referencia de 1,65 V",
                    2: "falla 2, señal fuera del rango del ADC",
                    3: "falla 3, bloque sin procesar (traba el programa medio segundo)"}
CONFIGURACION_REINICIO = 2          # escribir CLAVE_DE_REINICIO reinicia el TC-20
CLAVE_DE_REINICIO = 0x5A5A          # igual a CLAVE_DE_REINICIO de registros.h

NOMBRES_DE_ESTADO = ["INICIO", "AUTODIAGNOSTICO", "MEDICION", "ALARMA", "CONFIGURACION", "FALLA"]
# Como se escribe cada estado en el registro de eventos de la pagina.
ESTADO_CON_ACENTOS = {"AUTODIAGNOSTICO": "AUTODIAGNÓSTICO", "MEDICION": "MEDICIÓN",
                      "CONFIGURACION": "CONFIGURACIÓN"}
NOMBRES_DE_FALLA = ["Ninguna",
                    "Referencia de 1,65 V fuera de rango",
                    "Señal fuera del rango del ADC",
                    "Bloque de muestras sin procesar"]
MOTIVOS_DE_RECHAZO = {1: "función no admitida", 2: "casillero inexistente", 3: "valor fuera de rango"}


# =============================================================================
# 3. MODBUS RTU: armar preguntas y revisar respuestas
# =============================================================================

class SinRespuesta(Exception):
    """El TC-20 no contesto dentro del tiempo de espera."""


class RespuestaDanada(Exception):
    """Llego algo, pero incompleto o con el control de errores mal."""


class PedidoRechazado(Exception):
    """El TC-20 contesto que no puede hacer lo pedido (respuesta de excepcion)."""


def control_de_errores(mensaje):
    """Calcula el CRC-16 de Modbus. Son los dos ultimos bytes de cada mensaje."""
    control = 0xFFFF
    for byte in mensaje:
        control ^= byte
        for _ in range(8):
            if control & 1:
                control = (control >> 1) ^ 0xA001
            else:
                control >>= 1
    return bytes([control & 0xFF, control >> 8])        # primero el byte bajo


def armar_pregunta(funcion, casillero, dato):
    """Las tres funciones que usamos tienen la misma forma: 6 bytes + control.

    "dato" es la cantidad de casilleros (al leer) o el valor (al escribir).
    """
    cuerpo = bytes([DIRECCION, funcion,
                    casillero >> 8, casillero & 0xFF,
                    dato >> 8, dato & 0xFF])
    return cuerpo + control_de_errores(cuerpo)


def en_hexadecimal(mensaje):
    return " ".join("%02X" % byte for byte in mensaje)


def preguntar(puerto, pregunta, largo_esperado, estado):
    """Manda una pregunta y devuelve la respuesta ya revisada.

    Si algo sale mal levanta SinRespuesta, RespuestaDanada o PedidoRechazado.
    """
    puerto.reset_input_buffer()                 # descarta restos de antes
    puerto.write(pregunta)
    estado.anotar_pregunta(pregunta)

    # Una respuesta de excepcion mide 5 bytes: se leen esos primero para
    # saber si hay que seguir esperando el resto.
    respuesta = puerto.read(5)
    if len(respuesta) == 0:
        raise SinRespuesta()
    if len(respuesta) == 5 and not (respuesta[1] & 0x80):
        respuesta += puerto.read(largo_esperado - 5)
    estado.anotar_respuesta(respuesta)

    time.sleep(0.01)                            # silencio entre mensajes (minimo 4 ms a 9600)

    if len(respuesta) < 5 or control_de_errores(respuesta[:-2]) != respuesta[-2:]:
        raise RespuestaDanada()
    if respuesta[0] != DIRECCION:
        raise RespuestaDanada()
    if respuesta[1] & 0x80:
        raise PedidoRechazado(MOTIVOS_DE_RECHAZO.get(respuesta[2], "motivo %d" % respuesta[2]))
    if len(respuesta) != largo_esperado or respuesta[1] != pregunta[1]:
        raise RespuestaDanada()
    return respuesta


def leer_casilleros(puerto, funcion, primero, cantidad, estado):
    """Devuelve una lista con los valores (cada casillero son 2 bytes, alto primero)."""
    pregunta = armar_pregunta(funcion, primero, cantidad)
    respuesta = preguntar(puerto, pregunta, 5 + 2 * cantidad, estado)
    datos = respuesta[3:-2]
    return [(datos[2 * k] << 8) | datos[2 * k + 1] for k in range(cantidad)]


def escribir_casillero(puerto, casillero, valor, estado):
    """Si sale bien, el TC-20 contesta repitiendo la misma pregunta."""
    pregunta = armar_pregunta(FUNCION_ESCRIBIR_CONFIGURACION, casillero, valor)
    respuesta = preguntar(puerto, pregunta, 8, estado)
    if respuesta != pregunta:
        raise RespuestaDanada()


# =============================================================================
# 4. LO QUE SE SABE DEL TC-20 (lo comparten los dos hilos)
# =============================================================================

def con_coma(numero, decimales):
    return ("%.*f" % (decimales, numero)).replace(".", ",")


class EstadoDelPanel:
    """Guarda la ultima informacion. El candado evita que un hilo lea a medias
    lo que el otro esta escribiendo."""

    def __init__(self, nombre_del_puerto):
        self.candado = threading.Lock()
        self.puerto = nombre_del_puerto
        self.puerto_abierto = None      # None: todavia no se intento abrir
        self.en_linea = False
        self.respondidas = 0
        self.sin_respuesta = 0
        self.danadas = 0
        self.perdidas_seguidas = 0
        self.ultima_pregunta = ""
        self.ultima_respuesta = ""
        self.mostrar_esta_consulta = False
        self.mediciones_a_pedir = CANTIDAD_DE_MEDICIONES    # baja a 9 si el firmware es el 1,00
        self.medicion = None            # diccionario con la ultima medicion
        self.estado_desde = time.time() # cuando entro al estado actual (visto desde el panel)
        self.umbral_a = None
        self.historia = []              # pares [segundo, corriente] para el grafico
        self.registro = []              # un renglon por consulta, para la planilla de Excel
        self.eventos = []               # los mas nuevos primero

    # ---- anotaciones que hace el hilo del Modbus ----

    def anotar_pregunta(self, pregunta):
        # En la pagina se muestra la consulta de mediciones, que es la mas completa.
        with self.candado:
            self.mostrar_esta_consulta = (pregunta[1] == FUNCION_LEER_MEDICIONES)
            if self.mostrar_esta_consulta:
                self.ultima_pregunta = en_hexadecimal(pregunta)
                self.ultima_respuesta = ""

    def anotar_respuesta(self, respuesta):
        with self.candado:
            if self.mostrar_esta_consulta:
                self.ultima_respuesta = en_hexadecimal(respuesta)

    def anotar_evento(self, texto, clase="normal"):
        with self.candado:
            self._evento(texto, clase)

    def _evento(self, texto, clase):
        self.eventos.insert(0, {"hora": time.strftime("%H:%M:%S"), "texto": texto, "clase": clase})
        del self.eventos[EVENTOS_GUARDADOS:]

    def anotar_puerto(self, abierto):
        with self.candado:
            if abierto != self.puerto_abierto:
                self.puerto_abierto = abierto
                if abierto:
                    self._evento("Puerto %s abierto" % self.puerto, "normal")
                else:
                    self.en_linea = False
                    self._evento("No se puede usar el puerto %s" % self.puerto, "aviso")

    def anotar_consulta_buena(self, mediciones, umbral_centesimas):
        """Traduce los casilleros a unidades y detecta cambios para el registro."""
        nueva = {
            "corriente_a": mediciones[MEDICION_CORRIENTE_CENTESIMAS] / 100.0,
            "estado": mediciones[MEDICION_ESTADO],
            "falla": mediciones[MEDICION_FALLA],
            "alarma": mediciones[MEDICION_ALARMA] != 0,
            "nivel_medio_cuentas": mediciones[MEDICION_NIVEL_MEDIO],
            "eficaz_cuentas": mediciones[MEDICION_EFICAZ_DECIMAS] / 10.0,
            "demora_del_calculo_us": mediciones[MEDICION_DEMORA_DEL_CALCULO_US],
            "bloques_perdidos": mediciones[MEDICION_BLOQUES_PERDIDOS],
            "version": mediciones[MEDICION_VERSION] / 100.0,
            # la falla actual es una prueba pedida por la red (el firmware 1,00 no lo informa)
            "prueba": len(mediciones) > MEDICION_PRUEBA_DE_FALLA and mediciones[MEDICION_PRUEBA_DE_FALLA] != 0,
        }
        nueva["estado_nombre"] = nombre_de(NOMBRES_DE_ESTADO, nueva["estado"])
        nueva["falla_nombre"] = nombre_de(NOMBRES_DE_FALLA, nueva["falla"])
        umbral_a = umbral_centesimas / 100.0

        with self.candado:
            self.respondidas += 1
            self.perdidas_seguidas = 0
            if not self.en_linea:
                self.en_linea = True
                self._evento("TC-20 en línea (dirección %d)" % DIRECCION, "normal")

            anterior = self.medicion
            if anterior is None or anterior["estado"] != nueva["estado"]:
                clase = {"ALARMA": "alarma", "FALLA": "falla"}.get(nueva["estado_nombre"], "normal")
                texto = "Estado: %s" % ESTADO_CON_ACENTOS.get(nueva["estado_nombre"], nueva["estado_nombre"])
                if nueva["estado_nombre"] == "ALARMA":
                    texto += " (%s A)" % con_coma(nueva["corriente_a"], 2)
                if nueva["estado_nombre"] == "FALLA":
                    texto += " - %s" % nueva["falla_nombre"]
                    if nueva["prueba"]:
                        texto += " (prueba)"
                self._evento(texto, clase)
                self.estado_desde = time.time()
            if self.umbral_a is not None and abs(self.umbral_a - umbral_a) > 0.001:
                self._evento("Umbral de alarma: %s A" % con_coma(umbral_a, 2), "normal")

            self.medicion = nueva
            self.umbral_a = umbral_a
            self._punto_del_grafico(nueva["corriente_a"])

            renglon = dict(nueva)                   # copia de la medicion, con lo que falta
            renglon["segundo"] = time.time()
            renglon["umbral_a"] = umbral_a
            renglon["estado"] = ESTADO_CON_ACENTOS.get(nueva["estado_nombre"], nueva["estado_nombre"])
            renglon["falla"] = nueva["falla_nombre"]
            self.registro.append(renglon)
            del self.registro[:-MEDICIONES_GUARDADAS]

    def anotar_consulta_mala(self, danada):
        with self.candado:
            if danada:
                self.danadas += 1
            else:
                self.sin_respuesta += 1
            self.perdidas_seguidas += 1
            if self.en_linea and self.perdidas_seguidas >= CONSULTAS_PERDIDAS_PARA_AVISAR:
                self.en_linea = False
                self._evento("Sin comunicación con el TC-20", "aviso")
            self._punto_del_grafico(None)       # hueco en el grafico

    def _punto_del_grafico(self, corriente):
        ahora = time.time()
        self.historia.append([round(ahora, 2), corriente])
        while self.historia and self.historia[0][0] < ahora - SEGUNDOS_DEL_GRAFICO:
            self.historia.pop(0)

    def para_la_planilla(self):
        """Copia de todo lo necesario para escribir el archivo de Excel."""
        with self.candado:
            datos_del_ensayo = {
                "red": "%s · %d 8N1 · dirección %d" % (self.puerto, VELOCIDAD, DIRECCION),
                "version": con_coma(self.medicion["version"], 2) if self.medicion else "",
                "periodo_de_consulta_s": PERIODO_DE_CONSULTA_S,
                "estados": [ESTADO_CON_ACENTOS.get(nombre, nombre) for nombre in NOMBRES_DE_ESTADO],
                "respondidas": self.respondidas,
                "sin_respuesta": self.sin_respuesta,
                "danadas": self.danadas,
            }
            return datos_del_ensayo, list(self.registro), list(self.eventos)

    # ---- lo que pide el navegador ----

    def para_la_pagina(self):
        with self.candado:
            return {
                "ahora": round(time.time(), 2),
                "segundos_del_grafico": SEGUNDOS_DEL_GRAFICO,
                "comunicacion": {
                    "puerto": self.puerto,
                    "velocidad": VELOCIDAD,
                    "direccion": DIRECCION,
                    "puerto_abierto": bool(self.puerto_abierto),
                    "en_linea": self.en_linea,
                    "respondidas": self.respondidas,
                    "sin_respuesta": self.sin_respuesta,
                    "danadas": self.danadas,
                    "ultima_pregunta": self.ultima_pregunta,
                    "ultima_respuesta": self.ultima_respuesta,
                },
                "medicion": self.medicion,
                "segundos_en_el_estado": int(time.time() - self.estado_desde),
                "umbral_a": self.umbral_a,
                "umbral_minimo_a": UMBRAL_MINIMO_A,
                "umbral_maximo_a": UMBRAL_MAXIMO_A,
                "historia": list(self.historia),
                "mediciones_guardadas": len(self.registro),
                "eventos": list(self.eventos),
            }


def nombre_de(lista, numero):
    return lista[numero] if 0 <= numero < len(lista) else "Desconocido (%d)" % numero


# =============================================================================
# 5. HILO DEL MODBUS: el unico que toca el puerto serie
# =============================================================================
#
# La pagina no escribe en el puerto por su cuenta: deja el pedido en una cola
# y este hilo lo atiende entre dos consultas. Asi nunca hay dos mensajes
# mezclados en el cable.
#
# Cada pedido es una escritura de un casillero de configuracion (funcion 06):
# un umbral nuevo o una prueba de falla.

pedidos_de_escritura = queue.Queue()


def hilo_del_modbus(estado):
    puerto = None
    while True:
        comienzo = time.time()

        # --- abrir el puerto si todavia no esta abierto ---
        if puerto is None:
            try:
                puerto = serial.Serial(estado.puerto, VELOCIDAD, timeout=ESPERA_DE_RESPUESTA_S)
                estado.anotar_puerto(True)
            except serial.SerialException:
                estado.anotar_puerto(False)
                rechazar_pedidos("El puerto %s no está disponible" % estado.puerto)
                time.sleep(2.0)
                continue

        try:
            # --- primero, una escritura si la pagina la pidio ---
            try:
                pedido = pedidos_de_escritura.get_nowait()
            except queue.Empty:
                pedido = None
            if pedido is not None:
                atender_pedido_de_escritura(puerto, pedido, estado)

            # --- despues, la consulta de siempre ---
            try:
                mediciones = leer_casilleros(puerto, FUNCION_LEER_MEDICIONES, 0,
                                             estado.mediciones_a_pedir, estado)
            except PedidoRechazado:
                # El firmware 1,00 tiene un casillero menos: se le piden 9.
                if estado.mediciones_a_pedir == MEDICIONES_DEL_FIRMWARE_1_00:
                    raise
                estado.mediciones_a_pedir = MEDICIONES_DEL_FIRMWARE_1_00
                estado.anotar_evento("El firmware del TC-20 es anterior: no tiene prueba de fallas", "aviso")
                continue
            configuracion = leer_casilleros(puerto, FUNCION_LEER_CONFIGURACION,
                                            CONFIGURACION_UMBRAL_CENTESIMAS, 1, estado)
            estado.anotar_consulta_buena(mediciones, configuracion[0])

        except SinRespuesta:
            estado.anotar_consulta_mala(danada=False)
        except (RespuestaDanada, PedidoRechazado):
            estado.anotar_consulta_mala(danada=True)
        except (serial.SerialException, OSError):
            # Se desenchufo el adaptador: se cierra y se vuelve a intentar.
            try:
                puerto.close()
            except Exception:
                pass
            puerto = None
            estado.anotar_puerto(False)

        restante = PERIODO_DE_CONSULTA_S - (time.time() - comienzo)
        if restante > 0:
            time.sleep(restante)


def atender_pedido_de_escritura(puerto, pedido, estado):
    try:
        escribir_casillero(puerto, pedido["casillero"], pedido["valor"], estado)
        pedido["resultado"] = (True, pedido["texto_si_sale_bien"])
        estado.anotar_evento(pedido["evento"])
    except SinRespuesta:
        pedido["resultado"] = (False, "El TC-20 no contestó")
    except RespuestaDanada:
        pedido["resultado"] = (False, "La respuesta llegó dañada")
    except PedidoRechazado as rechazo:
        pedido["resultado"] = (False, "El TC-20 lo rechazó: %s" % rechazo)
    finally:
        pedido["listo"].set()


def pedir_escritura(casillero, valor, texto_si_sale_bien, evento):
    """Deja el pedido en la cola y espera a que el hilo del Modbus lo atienda."""
    pedido = {"casillero": casillero, "valor": valor, "texto_si_sale_bien": texto_si_sale_bien,
              "evento": evento, "listo": threading.Event(), "resultado": None}
    pedidos_de_escritura.put(pedido)
    if not pedido["listo"].wait(timeout=3.0):
        return False, "El panel no pudo enviar el pedido"
    return pedido["resultado"]


def rechazar_pedidos(motivo):
    while True:
        try:
            pedido = pedidos_de_escritura.get_nowait()
        except queue.Empty:
            return
        pedido["resultado"] = (False, motivo)
        pedido["listo"].set()


# =============================================================================
# 6. HILO DE LA PAGINA: atiende al navegador
# =============================================================================

CARPETA = os.path.dirname(os.path.abspath(__file__))


def guardar_datos(estado):
    """Escribe la planilla de Excel con todo lo medido desde que se abrio el panel."""
    datos_del_ensayo, renglones, eventos = estado.para_la_planilla()
    if not renglones:
        return False, "Todavía no hay mediciones para guardar"

    carpeta = os.path.normpath(os.path.join(CARPETA, CARPETA_DE_DATOS))
    nombre = time.strftime("tc20_datos_%Y%m%d_%H%M%S.xlsx")
    try:
        os.makedirs(carpeta, exist_ok=True)
        planilla_excel.escribir_planilla(os.path.join(carpeta, nombre), datos_del_ensayo, renglones, eventos)
    except Exception as problema:       # cualquier problema se le muestra a la persona
        return False, "No se pudo guardar en %s: %s" % (carpeta, problema)

    lugar = os.path.join(os.path.normpath(CARPETA_DE_DATOS).replace(".." + os.sep, ""), nombre)
    estado.anotar_evento("Datos guardados: %s" % nombre)
    return True, "Guardado en %s (%d mediciones)" % (lugar, len(renglones))


def crear_atencion(estado):
    class Atencion(BaseHTTPRequestHandler):

        def do_GET(self):
            if self.path == "/datos":
                self.responder(200, "application/json", json.dumps(estado.para_la_pagina()).encode("utf-8"))
            elif self.path in ("/", "/index.html"):
                self.responder_archivo("pagina.html")
            elif self.path == "/pruebas":
                self.responder_archivo("pruebas.html")
            elif self.path == "/favicon.ico":
                self.responder(204, "image/x-icon", b"")        # el navegador pide un icono: no hay
            else:
                self.responder(404, "text/plain; charset=utf-8", b"No existe")

        def do_POST(self):
            if self.path == "/umbral":
                bien, mensaje = self.pedir_umbral()
            elif self.path == "/prueba":
                bien, mensaje = self.pedir_prueba()
            elif self.path == "/reiniciar":
                bien, mensaje = pedir_escritura(
                    CONFIGURACION_REINICIO, CLAVE_DE_REINICIO,
                    "El TC-20 aceptó la orden y se está reiniciando",
                    "Reinicio del equipo pedido desde el panel")
            elif self.path == "/guardar":
                bien, mensaje = guardar_datos(estado)
            else:
                self.responder(404, "text/plain; charset=utf-8", b"No existe")
                return
            self.responder(200, "application/json",
                           json.dumps({"bien": bien, "mensaje": mensaje}).encode("utf-8"))

        def leer_numero(self, nombre):
            """Saca un numero del pedido de la pagina. Devuelve None si no es un numero."""
            try:
                largo = int(self.headers.get("Content-Length", "0"))
                return float(json.loads(self.rfile.read(largo).decode("utf-8"))[nombre])
            except (ValueError, KeyError, TypeError):
                return None

        def pedir_umbral(self):
            amperes = self.leer_numero("amperes")
            if amperes is None:
                return False, "El valor no es un número"
            if not (UMBRAL_MINIMO_A <= amperes <= UMBRAL_MAXIMO_A):
                return False, "El umbral tiene que estar entre %s y %s A" % (
                    con_coma(UMBRAL_MINIMO_A, 2), con_coma(UMBRAL_MAXIMO_A, 2))
            return pedir_escritura(
                CONFIGURACION_UMBRAL_CENTESIMAS, int(round(amperes * 100)),
                "El TC-20 aceptó el umbral de %s A" % con_coma(amperes, 2),
                "Umbral enviado desde el panel: %s A" % con_coma(amperes, 2))

        def pedir_prueba(self):
            falla = self.leer_numero("falla")
            if falla not in PRUEBAS_DE_FALLA:
                return False, "Esa prueba no existe"
            falla = int(falla)
            if falla == 0:
                return pedir_escritura(CONFIGURACION_PRUEBA_DE_FALLA, 0,
                                       "Prueba cortada", "Prueba de falla cortada desde el panel")
            return pedir_escritura(
                CONFIGURACION_PRUEBA_DE_FALLA, falla,
                "El TC-20 aceptó la prueba de la falla %d" % falla,
                "Prueba pedida desde el panel: %s" % PRUEBAS_DE_FALLA[falla])

        def responder_archivo(self, nombre):
            with open(os.path.join(CARPETA, nombre), "rb") as archivo:
                self.responder(200, "text/html; charset=utf-8", archivo.read())

        def responder(self, codigo, tipo, cuerpo):
            self.send_response(codigo)
            self.send_header("Content-Type", tipo)
            self.send_header("Content-Length", str(len(cuerpo)))
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            self.wfile.write(cuerpo)

        def log_message(self, formato, *argumentos):
            pass                                # sin renglones de registro en la terminal

    return Atencion


# =============================================================================
# 7. ARRANQUE
# =============================================================================

def main():
    nombre_del_puerto = sys.argv[1] if len(sys.argv) > 1 else PUERTO
    abrir_navegador = "--sin-navegador" not in sys.argv
    if nombre_del_puerto.startswith("--"):
        nombre_del_puerto = PUERTO

    estado = EstadoDelPanel(nombre_del_puerto)
    threading.Thread(target=hilo_del_modbus, args=(estado,), daemon=True).start()

    direccion_de_la_pagina = "http://localhost:%d" % PUERTO_DE_LA_PAGINA
    try:
        servidor = ThreadingHTTPServer(("127.0.0.1", PUERTO_DE_LA_PAGINA), crear_atencion(estado))
    except OSError:
        print("  Ya hay otra copia del panel abierta. Cerrala (Ctrl + C) y volve a probar.")
        print("  Si no la encontras, la pagina sigue estando en %s" % direccion_de_la_pagina)
        return

    print("")
    print("  Panel de supervision del TC-20")
    print("  Puerto serie: %s, %d baudios, direccion Modbus %d" % (nombre_del_puerto, VELOCIDAD, DIRECCION))
    print("  Pagina:       %s" % direccion_de_la_pagina)
    print("  Para cerrar:  Ctrl + C")
    print("")

    if abrir_navegador:
        threading.Timer(0.8, webbrowser.open, args=(direccion_de_la_pagina,)).start()
    try:
        servidor.serve_forever()
    except KeyboardInterrupt:
        print("  Panel cerrado.")


if __name__ == "__main__":
    main()
