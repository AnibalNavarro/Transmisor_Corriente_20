# GABINETE DEL TC-20 PARA RIEL DIN - piezas para imprimir (CadQuery)
#
# Todo a presion, sin tornillos. Cinco piezas:
#   caja            se imprime con la espalda en la cama
#   tapa            se imprime con el frente en la cama (textos grabados hacia abajo)
#   traba_riel      entra deslizando por la espalda de la caja; se imprime de costado
#   traba_pantalla  plaquita que sostiene la pantalla contra la tapa
#   soporte         tramo de riel con base, para apoyar el equipo en la mesa
#
# Ejes del conjunto armado: X ancho (visto de frente), Z alto, Y fondo
# (y = 0 es la cara de adelante de la tapa; y = FONDO es la espalda).
#
# Las medidas de arriba son las que se tocan si cambia algo de la placa.
import cadquery as cq

FUENTE = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"

# ---------------------------------------------------------------- medidas
PARED = 1.6                 # paredes laterales (4 pasadas de la boquilla de 0,4)
TAPA = 2.0                  # espesor del frente
ESPALDA = 2.0               # espesor de la espalda
PLACA_X, PLACA_Z, PLACA_E = 87.0, 72.0, 1.6     # placa real, medida por Anibal
HOLGURA = 0.6               # entre el borde de la placa y la pared
FONDO = 50.5                # del frente a la espalda (35 mm libres sobre la placa)
LIBRE_DEBAJO = 9.6          # entre la placa y la espalda (lo soldado sobresale 7 mm)

INT_X, INT_Z = PLACA_X + 2 * HOLGURA, PLACA_Z + 2 * HOLGURA
EXT_X, EXT_Z = INT_X + 2 * PARED, INT_Z + 2 * PARED
Y_BOCA = TAPA                               # plano donde apoya la tapa
Y_ESPALDA_INT = FONDO - ESPALDA
Y_PLACA_ATRAS = Y_ESPALDA_INT - LIBRE_DEBAJO
Y_PLACA = Y_PLACA_ATRAS - PLACA_E           # cara de los componentes
LIBRE_ARRIBA = Y_PLACA - Y_BOCA             # lugar entre la placa y la tapa
X_IZQ = -PLACA_X / 2
Z_ARRIBA = EXT_Z - PARED - HOLGURA          # borde de arriba de la placa
Z_ABAJO = PARED + HOLGURA

# aberturas (px = mm desde el borde izquierdo de la placa, py = desde el de arriba,
# h = altura sobre la cara de la placa)
USB_PX, USB_ANCHO, USB_ALTO, USB_H = 72.0, 14.0, 8.0, 14.4      # 15 mm del borde derecho; 16 mm medidos hasta arriba del conector
STLINK_PX, STLINK_ANCHO, STLINK_ALTO, STLINK_H = 72.0, 14.0, 6.0, 14.0
BUS_PY0, BUS_PY1, BUS_H0, BUS_H1 = 41.0, 54.0, 9.0, 23.0
PINZA_PX, PINZA_H, PINZA_AGUJERO = 45.0, 20.0, 5.6              # rosca de 5,2 mm

# tapa
JUEGO_TAPA = 0.15           # entre el borde interno de la tapa y la pared
BORDE_TAPA = 5.0            # cuanto entra el borde en la caja
RESALTE = 0.35              # lo que sobresale cada resalte que hace clic
VIDRIO_X, VIDRIO_Z = 24.5, 16.2
VENTANA_X, VENTANA_Z = VIDRIO_X + 0.4, VIDRIO_Z + 0.4
PLAQUITA_X, PLAQUITA_Z = 25.5, 25.0             # plaquita azul de la pantalla
PANTALLA_PY_ARRIBA = 18.0                       # borde de arriba de la plaquita
VIDRIO_BAJO_EL_BORDE = 5.0                      # del borde de la plaquita al vidrio (estimado)
PANTALLA_LUGAR_ATRAS = 3.6                      # lugar para la plaquita y lo soldado atras
ALTOS_DE_LA_TRABA = (2.0, 2.3, 2.6)             # tres trabas: se usa la que entra justa
LED_AGUJERO = 5.1                               # LED de 5 mm, a presion
LED_X, LED_PY = 18.0, 64.0
GRABADO = 0.6

# riel DIN de 35 mm
Z_RIEL = EXT_Z / 2
SUBIR_PARA_COLGAR = 2.0     # cuanto hay que levantar el equipo para engancharlo

Z_VIDRIO = Z_ARRIBA - (PANTALLA_PY_ARRIBA + VIDRIO_BAJO_EL_BORDE + VIDRIO_Z / 2)
Z_PLAQUITA_ARRIBA = Z_ARRIBA - PANTALLA_PY_ARRIBA
Z_PLAQUITA_ABAJO = Z_PLAQUITA_ARRIBA - PLAQUITA_Z
Z_LED = Z_ARRIBA - LED_PY


def bloque(x0, x1, y0, y1, z0, z1):
    return cq.Workplane("XY").box(x1 - x0, y1 - y0, z1 - z0, centered=False).translate((x0, y0, z0))


def en_placa(px0, px1, py0, py1, h0, h1):
    """Bloque dado en coordenadas de la placa."""
    return bloque(X_IZQ + px0, X_IZQ + px1, Y_PLACA - h1, Y_PLACA - h0, Z_ARRIBA - py1, Z_ARRIBA - py0)


def texto(s, x, z, alto, y0, y1):
    """Texto de frente, ocupando de y0 a y1."""
    return (cq.Workplane("XZ", origin=(x, y1, z))
            .text(s, alto, y1 - y0, halign="center", valign="center", fontPath=FUENTE))


ROTULOS = [("TC-20", 0.0, EXT_Z - 12.5, 10.5),
           ("0-20 A  ·  MODBUS RTU", 0.0, 27.6, 5.5),
           ("ESTADO", -LED_X, Z_LED + 8.2, 5.5),
           ("ALARMA", LED_X, Z_LED + 8.2, 5.5)]


def perfil(puntos, x0, x1):
    """Perfil dibujado en (y, z) y estirado de x0 a x1."""
    return cq.Workplane("YZ").polyline(puntos).close().extrude(x1 - x0).translate((x0, 0, 0))


# ------------------------------------------------------------------ caja
def caja():
    c = bloque(-EXT_X / 2, EXT_X / 2, Y_BOCA, FONDO, 0, EXT_Z).edges("|Y").fillet(3.0)
    c = c.cut(bloque(-INT_X / 2, INT_X / 2, Y_BOCA - 1, Y_ESPALDA_INT, PARED, EXT_Z - PARED))

    # apoyos de la placa en las cuatro esquinas
    for sx in (-1, 1):
        for z0 in (PARED, EXT_Z - PARED - 4.6):
            x0 = sx * INT_X / 2
            c = c.union(bloque(min(x0, x0 - sx * 4.6), max(x0, x0 - sx * 4.6),
                               Y_PLACA_ATRAS, Y_ESPALDA_INT, z0, z0 + 4.6))

    # refuerzo de la espalda y guia en cola de milano (horizontal) para la traba del riel
    c = c.union(bloque(-INT_X / 2, 23.0, Y_ESPALDA_INT - 2.0, Y_ESPALDA_INT, Z_RIEL - 12.0, Z_RIEL + 12.0))
    c = c.cut(perfil([(FONDO + 0.01, Z_RIEL - 6.1), (FONDO + 0.01, Z_RIEL + 6.1),
                      (FONDO - 2.6, Z_RIEL + 8.7), (FONDO - 2.6, Z_RIEL - 8.7)], -EXT_X / 2 - 1.0, 20.2))

    # aberturas
    xu = X_IZQ + USB_PX
    c = c.cut(bloque(xu - USB_ANCHO / 2, xu + USB_ANCHO / 2, Y_PLACA - USB_H - USB_ALTO / 2,
                     Y_PLACA - USB_H + USB_ALTO / 2, EXT_Z - PARED - 1, EXT_Z + 1))
    xs = X_IZQ + STLINK_PX
    c = c.cut(bloque(xs - STLINK_ANCHO / 2, xs + STLINK_ANCHO / 2, Y_PLACA - STLINK_H - STLINK_ALTO / 2,
                     Y_PLACA - STLINK_H + STLINK_ALTO / 2, -1, PARED + 1))
    c = c.cut(bloque(-EXT_X / 2 - 1, -INT_X / 2 + 1, Y_PLACA - BUS_H1, Y_PLACA - BUS_H0,
                     Z_ARRIBA - BUS_PY1, Z_ARRIBA - BUS_PY0))
    c = c.cut(cq.Workplane("XY").circle(PINZA_AGUJERO / 2).extrude(PARED + 2)
              .translate((X_IZQ + PINZA_PX, Y_PLACA - PINZA_H, -1)))

    # ranuras donde hacen clic los resaltes de la tapa
    for sx in (-1, 1):
        for zc in (14.0, EXT_Z - 14.0):
            c = c.cut(cq.Workplane("XY").circle(0.5).extrude(10.0)
                      .translate((sx * INT_X / 2, Y_BOCA + 3.5, zc - 5.0)))

    # muesca para sacar la tapa con un destornillador
    c = c.cut(bloque(-5.0, 5.0, Y_BOCA - 0.1, Y_BOCA + 1.2, -1.0, 0.9))
    return c


# ------------------------------------------------------------------ tapa
X_GUIA = PLAQUITA_X / 2 + 0.55                  # cara interna de las guias de la pantalla
Y_TRABA = TAPA + PANTALLA_LUGAR_ATRAS           # cara de la traba que mira a la plaquita


def tapa():
    t = bloque(-EXT_X / 2, EXT_X / 2, 0, TAPA, 0, EXT_Z).edges("|Y").fillet(3.0)

    # borde que entra en la caja
    xb = INT_X / 2 - JUEGO_TAPA
    zb0, zb1 = PARED + JUEGO_TAPA, EXT_Z - PARED - JUEGO_TAPA
    borde = bloque(-xb, xb, TAPA, TAPA + BORDE_TAPA, zb0, zb1).cut(
        bloque(-xb + 1.2, xb - 1.2, TAPA - 1, TAPA + BORDE_TAPA + 1, zb0 + 1.2, zb1 - 1.2))
    t = t.union(borde)

    # resaltes que hacen clic
    for sx in (-1, 1):
        for zc in (14.0, EXT_Z - 14.0):
            t = t.union(cq.Workplane("XY").circle(0.5).extrude(8.5)
                        .translate((sx * (xb + RESALTE - 0.5), TAPA + 3.5, zc - 4.25)))

    # columnas que aprietan la placa contra los apoyos de la caja
    for sx in (-1, 1):
        for z0 in (zb0, zb1 - 5.0):
            x0 = sx * xb
            t = t.union(bloque(min(x0, x0 - sx * 4.0), max(x0, x0 - sx * 4.0),
                               TAPA, Y_PLACA - 0.2, z0, z0 + 5.0))

    # ventana de la pantalla
    t = t.cut(bloque(-VENTANA_X / 2, VENTANA_X / 2, -1, TAPA + 1, Z_VIDRIO - VENTANA_Z / 2, Z_VIDRIO + VENTANA_Z / 2))

    # guias de la traba de la pantalla (cola de milano: se imprime sin soporte)
    z0, z1 = Z_PLAQUITA_ABAJO, Z_PLAQUITA_ABAJO + 20.0
    y_cuna, y_tope = Y_TRABA + 0.05, Y_TRABA + 1.9
    for sx in (-1, 1):
        t = t.union(bloque(min(sx * X_GUIA, sx * (X_GUIA + 2.0)), max(sx * X_GUIA, sx * (X_GUIA + 2.0)), TAPA, y_tope, z0, z1))
        t = t.union(cq.Workplane("XY").polyline([(sx * X_GUIA, y_cuna), (sx * (X_GUIA - 1.0), y_cuna + 1.0),
                                                 (sx * (X_GUIA - 1.0), y_tope), (sx * X_GUIA, y_tope)]).close()
                    .extrude(z1 - z0).translate((0, 0, z0)))

    # agujeros de los LED
    for sx in (-1, 1):
        t = t.cut(cq.Workplane("XZ").circle(LED_AGUJERO / 2).extrude(-(TAPA + 2)).translate((sx * LED_X, -1, Z_LED)))

    # textos grabados
    for s, x, z, alto in ROTULOS:
        t = t.cut(texto(s, x, z, alto, -0.3, GRABADO))
    return t


def pintura_de_los_textos():
    """Solo para el dibujo: el fondo de las letras pintado de negro."""
    p = None
    for s, x, z, alto in ROTULOS:
        r = texto(s, x, z, alto, GRABADO - 0.25, GRABADO)
        p = r if p is None else p.union(r)
    return p


def traba_pantalla(numero=1):
    """Plaquita que entra de abajo hacia arriba y aprieta la pantalla contra la tapa.
    Hay tres, con patines de distinto alto: se usa la que entra justa."""
    alto = ALTOS_DE_LA_TRABA[numero - 1]
    z0 = Z_PLAQUITA_ABAJO
    m = X_GUIA - 0.2
    p = (cq.Workplane("XY").polyline([(-m, Y_TRABA), (m, Y_TRABA), (m - 1.0, Y_TRABA + 1.0), (-m + 1.0, Y_TRABA + 1.0)]).close()
         .extrude(19.8 + 4.0).translate((0, 0, z0 - 4.0)))
    p = p.union(bloque(-(X_GUIA + 2.0), X_GUIA + 2.0, Y_TRABA, Y_TRABA + 1.0, z0 - 4.0, z0 - 0.4))      # tope y agarre
    for sx in (-1, 1):                                                                                  # patines
        p = p.union(bloque(min(sx * 10.9, sx * 12.6), max(sx * 10.9, sx * 12.6), Y_TRABA - alto, Y_TRABA, z0 + 1.0, z0 + 19.0))
    for i in range(numero):                                                                             # marcas: 1, 2 o 3
        p = p.cut(bloque(-4.0 + 3.0 * i, -2.8 + 3.0 * i, Y_TRABA - 1, Y_TRABA + 2, z0 - 4.5, z0 - 2.8))
    return p


# ------------------------------------------------------------ traba del riel
ANCHO_TRABA = 40.0


def traba_riel():
    A = ANCHO_TRABA / 2
    z_arr, z_aba = Z_RIEL + 17.5, Z_RIEL - 17.5
    techo = z_arr + 0.1
    piso = z_aba - SUBIR_PARA_COLGAR
    ya, yb, yc = FONDO + 3.0, FONDO + 4.8, FONDO + 7.3
    t = bloque(-A, A, FONDO, ya, piso - 4.0, techo + 4.5)
    t = t.union(perfil([(FONDO + 0.01, Z_RIEL - 5.8), (FONDO + 0.01, Z_RIEL + 5.8),
                        (FONDO - 2.3, Z_RIEL + 8.1), (FONDO - 2.3, Z_RIEL - 8.1)], -A, A))
    t = t.union(bloque(-A, A, ya, yc, techo, techo + 4.5)).union(bloque(-A, A, yb, yc, techo - 1.5, techo))
    t = t.union(bloque(-A, A, ya, yc, piso - 4.0, piso)).union(bloque(-A, A, yb, yc, piso, piso + SUBIR_PARA_COLGAR + 1.0))
    return t


# ------------------------------------------------- tramo de riel con base
def soporte():
    A = 25.0
    y0 = FONDO + 3.0                            # cara de adelante del riel
    z_arr, z_aba = Z_RIEL + 17.5, Z_RIEL - 17.5
    s = bloque(-A, A, y0, y0 + 1.2, z_arr - 4.5, z_arr).union(bloque(-A, A, y0, y0 + 1.2, z_aba, z_aba + 4.5))
    s = s.union(bloque(-A, A, y0, y0 + 7.5, z_arr - 4.5, z_arr - 3.3)).union(bloque(-A, A, y0, y0 + 7.5, z_aba + 3.3, z_aba + 4.5))
    s = s.union(bloque(-A, A, y0 + 6.3, y0 + 7.5, z_aba + 3.3, z_arr - 3.3))
    s = s.union(bloque(-A, A, y0 + 7.5, y0 + 10.5, -50.0, z_arr + 3.0))       # respaldo
    s = s.union(bloque(-A, A, -12.0, y0 + 48.0, -53.0, -50.0))               # pie
    return s


# ------------------------------- lo que va adentro (solo para dibujar y revisar)
def contenido():
    c = {}
    c["placa"] = bloque(X_IZQ, X_IZQ + PLACA_X, Y_PLACA, Y_PLACA_ATRAS, Z_ABAJO, Z_ARRIBA)
    c["soldaduras"] = en_placa(6, 82, 4.5, 60, -PLACA_E - 7.0, -PLACA_E)
    c["micro"] = en_placa(61.6, 82.4, 2.6, 55.4, 11.0, 12.6).union(en_placa(63.3, 65.9, 4, 54, 0, 11)).union(
        en_placa(78.1, 80.7, 4, 54, 0, 11)).union(en_placa(66, 78, 20, 30, 12.6, 14.2))
    c["usb"] = en_placa(67.5, 76.5, 1.0, 8.5, 12.8, 16.0)
    c["programador"] = en_placa(66.6, 76.8, 56.0, 72.0, 12.6, 15.2)
    c["modulo"] = en_placa(14.0, 58.5, 40.0, 54.5, 10.1, 11.7).union(en_placa(14.7, 17.3, 42, 53, 0, 10.1)).union(
        en_placa(55.2, 57.8, 42, 53, 0, 10.1))
    c["bornera"] = en_placa(17.0, 26.5, 41.5, 53.0, 11.7, 21.7)
    c["integrado"] = en_placa(36.2, 43.8, 26.0, 33.6, 0, 8.0)
    c["capacitor"] = en_placa(8.5, 13.5, 12.5, 17.5, 0, 12.0)
    c["fichas"] = en_placa(52.7, 55.3, 4.0, 17.0, 0, 22.5).union(en_placa(31.0, 39.0, 57.0, 62.0, 0, 22.5))
    # lo que cuelga de la tapa
    c["plaquita"] = bloque(-PLAQUITA_X / 2, PLAQUITA_X / 2, TAPA, TAPA + 1.2, Z_PLAQUITA_ABAJO, Z_PLAQUITA_ARRIBA).union(
        bloque(-9.0, 9.0, TAPA + 1.2, TAPA + 3.4, Z_PLAQUITA_ABAJO + 2.0, Z_PLAQUITA_ARRIBA - 5.0))
    c["vidrio"] = bloque(-VIDRIO_X / 2, VIDRIO_X / 2, 0.4, TAPA, Z_VIDRIO - VIDRIO_Z / 2, Z_VIDRIO + VIDRIO_Z / 2)
    c["ficha_pantalla"] = bloque(-5.1, 5.1, TAPA + 1.2, TAPA + 23.7, Z_PLAQUITA_ARRIBA - 3.8, Z_PLAQUITA_ARRIBA - 1.2)
    for nombre, sx in (("led_verde", -1), ("led_rojo", 1)):
        c[nombre] = cq.Workplane("XZ").circle(2.5).extrude(-10.6).translate((sx * LED_X, -2.0, Z_LED))
        c["ficha_" + nombre] = bloque(sx * LED_X - 1.3, sx * LED_X + 1.3, 8.6, 28.6, Z_LED - 2.6, Z_LED + 2.6)
    c["conector_pinza"] = cq.Workplane("XY").circle(4.0).extrude(17.0).translate((X_IZQ + PINZA_PX, Y_PLACA - PINZA_H, PARED)).union(
        cq.Workplane("XY").circle(2.6).extrude(PARED + 4.0).translate((X_IZQ + PINZA_PX, Y_PLACA - PINZA_H, -4.0)))
    return c


PIEZAS = {"caja": caja, "tapa": tapa, "traba_riel": traba_riel, "traba_pantalla": traba_pantalla, "soporte": soporte}


# ------------------------------------------------ piezas acostadas para imprimir
def para_imprimir():
    """Cada pieza girada como va en la cama (z = 0 es la cama)."""
    def apoyar(w):
        b = cq.Compound.makeCompound(w.vals()).BoundingBox()
        return w.translate((-(b.xmin + b.xmax) / 2, -(b.ymin + b.ymax) / 2, -b.zmin))
    p = {}
    p["1_tapa"] = apoyar(tapa().rotate((0, 0, 0), (1, 0, 0), 90))                  # frente en la cama
    p["2_caja"] = apoyar(caja().rotate((0, 0, 0), (1, 0, 0), -90))                 # espalda en la cama
    p["3_traba_riel"] = apoyar(traba_riel().rotate((0, 0, 0), (0, 1, 0), 90))      # de costado
    fila = None
    for n in (1, 2, 3):                                                            # las tres juntas, patines hacia arriba
        t = apoyar(traba_pantalla(n).rotate((0, 0, 0), (1, 0, 0), -90)).translate(((n - 2) * 36.0, 0, 0))
        fila = t if fila is None else fila.union(t)
    p["4_trabas_pantalla"] = fila
    p["5_soporte_mesa"] = apoyar(soporte().rotate((0, 0, 0), (0, 1, 0), 90))       # de costado
    return p
