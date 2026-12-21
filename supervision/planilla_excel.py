"""
PLANILLA DE EXCEL DEL PANEL
===========================

Arma el archivo .xlsx que se guarda con el boton "Guardar datos".

Un .xlsx es, por dentro, una carpeta comprimida (zip) con archivos de texto
en formato XML: uno por hoja, uno con los estilos, uno con el grafico. Este
modulo escribe esos archivos a mano para no depender de ningun paquete que
haya que instalar: usa solo lo que trae Python.

La planilla tiene dos hojas:

  Resumen   datos del ensayo, minimo / promedio / maximo (con formulas que
            leen la otra hoja), tiempo en cada estado, eventos y el grafico.
  Datos     un renglon por cada consulta respondida por el TC-20.

Lo unico que usa el resto del programa es la funcion escribir_planilla().
"""

import datetime
import zipfile
from xml.sax.saxutils import escape


# -----------------------------------------------------------------------------
# Estilos: el numero es la posicion dentro de <cellXfs> (ver hoja_de_estilos)
# -----------------------------------------------------------------------------

(NORMAL, TITULO, ROTULO, ENCABEZADO, FECHA_Y_HORA, DOS_DECIMALES, UN_DECIMAL, ENTERO,
 CENTRADO, ESTADO_ALARMA, ESTADO_FALLA, ESTADO_CONFIGURACION, NOTA, FECHA_A_LA_IZQUIERDA,
 DOS_DECIMALES_A_LA_IZQUIERDA, ENTERO_A_LA_IZQUIERDA, UN_DECIMAL_A_LA_IZQUIERDA) = range(17)

ESTILO_DEL_ESTADO = {"ALARMA": ESTADO_ALARMA, "FALLA": ESTADO_FALLA,
                     "CONFIGURACIÓN": ESTADO_CONFIGURACION}

COLUMNAS_DE_DATOS = [                      # titulo, ancho, estilo
    ("Fecha y hora", 24, FECHA_Y_HORA),
    ("Tiempo [s]", 12, UN_DECIMAL),
    ("Corriente [A]", 14, DOS_DECIMALES),
    ("Estado", 20, CENTRADO),
    ("Falla", 38, NORMAL),
    ("Alarma", 10, CENTRADO),
    ("Umbral [A]", 12, DOS_DECIMALES),
    ("Nivel medio [cuentas]", 22, ENTERO),
    ("Valor eficaz [cuentas]", 22, UN_DECIMAL),
    ("Demora del cálculo [µs]", 24, ENTERO),
    ("Bloques perdidos", 18, ENTERO),
    ("Prueba de falla", 16, CENTRADO),
]


# -----------------------------------------------------------------------------
# Piezas chicas para escribir celdas
# -----------------------------------------------------------------------------

def letra_de_columna(numero):
    """1 -> A, 2 -> B, ... 27 -> AA."""
    letras = ""
    while numero > 0:
        numero, resto = divmod(numero - 1, 26)
        letras = chr(65 + resto) + letras
    return letras


def celda_de_texto(columna, fila, texto, estilo=NORMAL):
    return '<c r="%s%d" s="%d" t="inlineStr"><is><t>%s</t></is></c>' % (
        letra_de_columna(columna), fila, estilo, escape(str(texto)))


def celda_de_numero(columna, fila, numero, estilo=NORMAL):
    return '<c r="%s%d" s="%d"><v>%s</v></c>' % (letra_de_columna(columna), fila, estilo, repr(float(numero)))


def celda_de_formula(columna, fila, formula, valor, estilo=NORMAL):
    """Guarda la formula y tambien el resultado ya calculado, para que se vea
    bien aunque el programa que abra el archivo no recalcule."""
    return '<c r="%s%d" s="%d"><f>%s</f><v>%s</v></c>' % (
        letra_de_columna(columna), fila, estilo, escape(formula), repr(float(valor)))


def fila_de_la_hoja(numero, celdas):
    return '<row r="%d">%s</row>' % (numero, "".join(celdas))


def fecha_para_excel(segundos):
    """Excel guarda las fechas como dias contados desde el 30/12/1899."""
    momento = datetime.datetime.fromtimestamp(segundos)
    return (momento - datetime.datetime(1899, 12, 30)).total_seconds() / 86400.0


# -----------------------------------------------------------------------------
# Hoja "Datos"
# -----------------------------------------------------------------------------

def hoja_de_datos(renglones):
    """renglones: lista de diccionarios, uno por consulta (ver panel_tc20.py)."""
    comienzo = renglones[0]["segundo"]
    filas = [fila_de_la_hoja(1, [celda_de_texto(k + 1, 1, titulo, ENCABEZADO)
                                 for k, (titulo, _, _) in enumerate(COLUMNAS_DE_DATOS)])]
    for numero, renglon in enumerate(renglones, start=2):
        filas.append(fila_de_la_hoja(numero, [
            celda_de_numero(1, numero, fecha_para_excel(renglon["segundo"]), FECHA_Y_HORA),
            celda_de_numero(2, numero, round(renglon["segundo"] - comienzo, 1), UN_DECIMAL),
            celda_de_numero(3, numero, renglon["corriente_a"], DOS_DECIMALES),
            celda_de_texto(4, numero, renglon["estado"], ESTILO_DEL_ESTADO.get(renglon["estado"], CENTRADO)),
            celda_de_texto(5, numero, renglon["falla"], NORMAL),
            celda_de_texto(6, numero, "Sí" if renglon["alarma"] else "No", CENTRADO),
            celda_de_numero(7, numero, renglon["umbral_a"], DOS_DECIMALES),
            celda_de_numero(8, numero, renglon["nivel_medio_cuentas"], ENTERO),
            celda_de_numero(9, numero, renglon["eficaz_cuentas"], UN_DECIMAL),
            celda_de_numero(10, numero, renglon["demora_del_calculo_us"], ENTERO),
            celda_de_numero(11, numero, renglon["bloques_perdidos"], ENTERO),
            celda_de_texto(12, numero, "Sí" if renglon["prueba"] else "No", CENTRADO),
        ]))

    ultima_fila = len(renglones) + 1
    ultima_columna = letra_de_columna(len(COLUMNAS_DE_DATOS))
    anchos = "".join('<col min="%d" max="%d" width="%d" customWidth="1"/>' % (k + 1, k + 1, ancho)
                     for k, (_, ancho, _) in enumerate(COLUMNAS_DE_DATOS))
    return (
        '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'
        '<worksheet xmlns="http://schemas.openxmlformats.org/spreadsheetml/2006/main">'
        '<dimension ref="A1:%s%d"/>' % (ultima_columna, ultima_fila) +
        # la primera fila queda fija al bajar por la hoja
        '<sheetViews><sheetView workbookViewId="0">'
        '<pane ySplit="1" topLeftCell="A2" activePane="bottomLeft" state="frozen"/>'
        '<selection pane="bottomLeft" activeCell="A2" sqref="A2"/>'
        '</sheetView></sheetViews>'
        '<sheetFormatPr defaultRowHeight="15"/>'
        '<cols>%s</cols>' % anchos +
        '<sheetData>%s</sheetData>' % "".join(filas) +
        '<autoFilter ref="A1:%s%d"/>' % (ultima_columna, ultima_fila) +
        '<pageMargins left="0.7" right="0.7" top="0.75" bottom="0.75" header="0.3" footer="0.3"/>'
        '</worksheet>')


# -----------------------------------------------------------------------------
# Hoja "Resumen"
# -----------------------------------------------------------------------------

def hoja_de_resumen(datos_del_ensayo, renglones, eventos):
    ultima = len(renglones) + 1                     # ultima fila de la hoja Datos
    corrientes = [renglon["corriente_a"] for renglon in renglones]
    duracion = round(renglones[-1]["segundo"] - renglones[0]["segundo"], 1)
    periodo = datos_del_ensayo["periodo_de_consulta_s"]
    rango_de_corriente = "Datos!C2:C%d" % ultima
    rango_de_estados = "Datos!D2:D%d" % ultima

    filas = []
    fila = [1]                                      # en una lista para poder cambiarla desde adentro

    def renglon(celdas):
        filas.append(fila_de_la_hoja(fila[0], celdas))
        fila[0] += 1

    def texto(rotulo, valor):
        renglon([celda_de_texto(1, fila[0], rotulo, ROTULO), celda_de_texto(2, fila[0], valor)])

    renglon([celda_de_texto(1, fila[0], "TC-20 · Registro de mediciones", TITULO)])
    renglon([celda_de_texto(1, fila[0], "Guardado por el panel de supervisión (Modbus RTU)", NOTA)])
    fila[0] += 1

    texto("Equipo", "TC-20, transmisor de corriente alterna de 0 a 20 A")
    texto("Red", datos_del_ensayo["red"])
    texto("Versión del firmware", datos_del_ensayo["version"])
    renglon([celda_de_texto(1, fila[0], "Inicio del registro", ROTULO),
             celda_de_numero(2, fila[0], fecha_para_excel(renglones[0]["segundo"]), FECHA_A_LA_IZQUIERDA)])
    renglon([celda_de_texto(1, fila[0], "Fin del registro", ROTULO),
             celda_de_numero(2, fila[0], fecha_para_excel(renglones[-1]["segundo"]), FECHA_A_LA_IZQUIERDA)])
    renglon([celda_de_texto(1, fila[0], "Duración [s]", ROTULO),
             celda_de_formula(2, fila[0], "MAX(Datos!B2:B%d)" % ultima, duracion, UN_DECIMAL_A_LA_IZQUIERDA)])
    renglon([celda_de_texto(1, fila[0], "Cantidad de mediciones", ROTULO),
             celda_de_formula(2, fila[0], "COUNT(%s)" % rango_de_corriente, len(renglones), ENTERO_A_LA_IZQUIERDA)])
    fila_del_periodo = fila[0]
    renglon([celda_de_texto(1, fila[0], "Período de consulta [s]", ROTULO),
             celda_de_numero(2, fila[0], periodo, DOS_DECIMALES_A_LA_IZQUIERDA),
             celda_de_texto(3, fila[0], "Configurado en panel_tc20.py", NOTA)])
    fila[0] += 1

    renglon([celda_de_texto(1, fila[0], "Corriente mínima [A]", ROTULO),
             celda_de_formula(2, fila[0], "MIN(%s)" % rango_de_corriente, min(corrientes), DOS_DECIMALES_A_LA_IZQUIERDA)])
    renglon([celda_de_texto(1, fila[0], "Corriente promedio [A]", ROTULO),
             celda_de_formula(2, fila[0], "AVERAGE(%s)" % rango_de_corriente,
                              sum(corrientes) / len(corrientes), DOS_DECIMALES_A_LA_IZQUIERDA)])
    renglon([celda_de_texto(1, fila[0], "Corriente máxima [A]", ROTULO),
             celda_de_formula(2, fila[0], "MAX(%s)" % rango_de_corriente, max(corrientes), DOS_DECIMALES_A_LA_IZQUIERDA)])
    renglon([celda_de_texto(1, fila[0], "Umbral de alarma al final [A]", ROTULO),
             celda_de_formula(2, fila[0], "Datos!G%d" % ultima, renglones[-1]["umbral_a"], DOS_DECIMALES_A_LA_IZQUIERDA)])
    fila[0] += 1

    renglon([celda_de_texto(1, fila[0], "Tiempo en cada estado", ENCABEZADO),
             celda_de_texto(2, fila[0], "Mediciones", ENCABEZADO),
             celda_de_texto(3, fila[0], "Segundos (aprox.)", ENCABEZADO)])
    for estado in datos_del_ensayo["estados"]:
        cantidad = sum(1 for r in renglones if r["estado"] == estado)
        renglon([celda_de_texto(1, fila[0], estado),
                 celda_de_formula(2, fila[0], 'COUNTIF(%s,"%s")' % (rango_de_estados, estado), cantidad, ENTERO),
                 celda_de_formula(3, fila[0], "B%d*$B$%d" % (fila[0], fila_del_periodo), cantidad * periodo, UN_DECIMAL)])
    renglon([celda_de_texto(1, fila[0], "Los segundos son la cantidad de mediciones por el período de consulta.", NOTA)])
    fila[0] += 1

    renglon([celda_de_texto(1, fila[0], "Comunicación", ENCABEZADO), celda_de_texto(2, fila[0], "Consultas", ENCABEZADO)])
    for rotulo, clave in (("Respondidas", "respondidas"), ("Sin respuesta", "sin_respuesta"), ("Dañadas", "danadas")):
        renglon([celda_de_texto(1, fila[0], rotulo), celda_de_numero(2, fila[0], datos_del_ensayo[clave], ENTERO)])
    renglon([celda_de_texto(1, fila[0], "Contadas por el panel desde que se abrió.", NOTA)])
    fila[0] += 1

    renglon([celda_de_texto(1, fila[0], "Hora", ENCABEZADO), celda_de_texto(2, fila[0], "Evento", ENCABEZADO)])
    for evento in reversed(eventos):                # del mas viejo al mas nuevo
        renglon([celda_de_texto(1, fila[0], evento["hora"], CENTRADO), celda_de_texto(2, fila[0], evento["texto"])])

    return (
        '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'
        '<worksheet xmlns="http://schemas.openxmlformats.org/spreadsheetml/2006/main" '
        'xmlns:r="http://schemas.openxmlformats.org/officeDocument/2006/relationships">'
        '<dimension ref="A1:C%d"/>' % (fila[0] - 1) +
        '<sheetViews><sheetView tabSelected="1" workbookViewId="0"/></sheetViews>'
        '<sheetFormatPr defaultRowHeight="15"/>'
        '<cols><col min="1" max="1" width="32" customWidth="1"/>'
        '<col min="2" max="2" width="46" customWidth="1"/>'
        '<col min="3" max="3" width="20" customWidth="1"/></cols>'
        '<sheetData>%s</sheetData>' % "".join(filas) +
        '<pageMargins left="0.7" right="0.7" top="0.75" bottom="0.75" header="0.3" footer="0.3"/>'
        '<drawing r:id="rId1"/>'
        '</worksheet>')


# -----------------------------------------------------------------------------
# Grafico: corriente y umbral en funcion del tiempo
# -----------------------------------------------------------------------------

def texto_del_grafico(texto, tamano=1000, negrita=False):
    return ('<c:tx><c:rich><a:bodyPr/><a:p><a:pPr><a:defRPr sz="%d" b="%d"/></a:pPr>'
            '<a:r><a:rPr lang="es-AR" sz="%d" b="%d"/><a:t>%s</a:t></a:r></a:p></c:rich></c:tx>'
            '<c:overlay val="0"/>' % (tamano, negrita, tamano, negrita, escape(texto)))


def serie_del_grafico(numero, columna, ultima, color, ancho, punteada):
    trazo = '<a:prstDash val="dash"/>' if punteada else '<a:prstDash val="solid"/>'
    return (
        '<c:ser><c:idx val="%d"/><c:order val="%d"/>' % (numero, numero) +
        '<c:tx><c:strRef><c:f>Datos!$%s$1</c:f></c:strRef></c:tx>' % columna +
        '<c:spPr><a:ln w="%d"><a:solidFill><a:srgbClr val="%s"/></a:solidFill>%s</a:ln></c:spPr>' % (ancho, color, trazo) +
        '<c:marker><c:symbol val="none"/></c:marker>'
        '<c:xVal><c:numRef><c:f>Datos!$B$2:$B$%d</c:f></c:numRef></c:xVal>' % ultima +
        '<c:yVal><c:numRef><c:f>Datos!$%s$2:$%s$%d</c:f></c:numRef></c:yVal>' % (columna, columna, ultima) +
        '<c:smooth val="0"/></c:ser>')


def eje_del_grafico(numero, cruza_con, posicion, titulo, con_grilla):
    grilla = ('<c:majorGridlines><c:spPr><a:ln w="6350"><a:solidFill><a:srgbClr val="D9D9D9"/></a:solidFill></a:ln>'
              '</c:spPr></c:majorGridlines>') if con_grilla else ''
    return (
        '<c:valAx><c:axId val="%d"/><c:scaling><c:orientation val="minMax"/></c:scaling>' % numero +
        '<c:delete val="0"/><c:axPos val="%s"/>%s' % (posicion, grilla) +
        '<c:title>%s</c:title>' % texto_del_grafico(titulo) +
        '<c:numFmt formatCode="General" sourceLinked="0"/>'
        '<c:majorTickMark val="out"/><c:minorTickMark val="none"/><c:tickLblPos val="nextTo"/>'
        '<c:crossAx val="%d"/><c:crosses val="autoZero"/><c:crossBetween val="midCat"/></c:valAx>' % cruza_con)


def grafico(ultima):
    return (
        '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'
        '<c:chartSpace xmlns:c="http://schemas.openxmlformats.org/drawingml/2006/chart" '
        'xmlns:a="http://schemas.openxmlformats.org/drawingml/2006/main" '
        'xmlns:r="http://schemas.openxmlformats.org/officeDocument/2006/relationships">'
        '<c:roundedCorners val="0"/>'
        '<c:chart><c:title>%s</c:title>' % texto_del_grafico("Corriente eficaz medida por el TC-20", 1200, True) +
        '<c:autoTitleDeleted val="0"/>'
        '<c:plotArea><c:layout/>'
        '<c:scatterChart><c:scatterStyle val="lineMarker"/><c:varyColors val="0"/>' +
        serie_del_grafico(0, "C", ultima, "257DE0", 19050, False) +      # corriente: azul, linea llena
        serie_del_grafico(1, "G", ultima, "666666", 12700, True) +       # umbral: gris, punteada
        '<c:axId val="10"/><c:axId val="20"/></c:scatterChart>' +
        eje_del_grafico(10, 20, "b", "Tiempo [s]", False) +
        eje_del_grafico(20, 10, "l", "Corriente [A]", True) +
        '</c:plotArea>'
        '<c:legend><c:legendPos val="b"/><c:overlay val="0"/></c:legend>'
        '<c:plotVisOnly val="1"/><c:dispBlanksAs val="gap"/>'
        '</c:chart></c:chartSpace>')


# Donde va el grafico dentro de la hoja Resumen: desde la columna F, fila 3.
DIBUJO = (
    '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'
    '<xdr:wsDr xmlns:xdr="http://schemas.openxmlformats.org/drawingml/2006/spreadsheetDrawing" '
    'xmlns:a="http://schemas.openxmlformats.org/drawingml/2006/main">'
    '<xdr:oneCellAnchor><xdr:from><xdr:col>5</xdr:col><xdr:colOff>0</xdr:colOff>'
    '<xdr:row>2</xdr:row><xdr:rowOff>0</xdr:rowOff></xdr:from>'
    '<xdr:ext cx="7560000" cy="4140000"/>'
    '<xdr:graphicFrame macro=""><xdr:nvGraphicFramePr><xdr:cNvPr id="2" name="Grafico de corriente"/>'
    '<xdr:cNvGraphicFramePr/></xdr:nvGraphicFramePr>'
    '<xdr:xfrm><a:off x="0" y="0"/><a:ext cx="0" cy="0"/></xdr:xfrm>'
    '<a:graphic><a:graphicData uri="http://schemas.openxmlformats.org/drawingml/2006/chart">'
    '<c:chart xmlns:c="http://schemas.openxmlformats.org/drawingml/2006/chart" '
    'xmlns:r="http://schemas.openxmlformats.org/officeDocument/2006/relationships" r:id="rId1"/>'
    '</a:graphicData></a:graphic></xdr:graphicFrame><xdr:clientData/></xdr:oneCellAnchor></xdr:wsDr>')


# -----------------------------------------------------------------------------
# Estilos de las celdas (letra Arial en todo el libro)
# -----------------------------------------------------------------------------

def hoja_de_estilos():
    centrado = '<alignment horizontal="center" vertical="center"/>'
    a_la_izquierda = '<alignment horizontal="left"/>'

    def formato(numero=0, letra=0, relleno=0, borde=0, alineacion=""):
        atributos = 'numFmtId="%d" fontId="%d" fillId="%d" borderId="%d" xfId="0"' % (numero, letra, relleno, borde)
        if numero:
            atributos += ' applyNumberFormat="1"'
        if letra:
            atributos += ' applyFont="1"'
        if relleno:
            atributos += ' applyFill="1"'
        if borde:
            atributos += ' applyBorder="1"'
        if alineacion:
            return '<xf %s applyAlignment="1">%s</xf>' % (atributos, alineacion)
        return '<xf %s/>' % atributos

    formatos = [
        formato(),                                              # NORMAL
        formato(letra=1),                                       # TITULO
        formato(letra=2),                                       # ROTULO
        formato(letra=3, relleno=2, borde=1, alineacion=centrado),   # ENCABEZADO
        formato(numero=164, alineacion=centrado),               # FECHA_Y_HORA
        formato(numero=2),                                      # DOS_DECIMALES
        formato(numero=165),                                    # UN_DECIMAL
        formato(numero=1),                                      # ENTERO
        formato(alineacion=centrado),                           # CENTRADO
        formato(letra=3, relleno=3, alineacion=centrado),       # ESTADO_ALARMA
        formato(letra=3, relleno=4, alineacion=centrado),       # ESTADO_FALLA
        formato(letra=2, relleno=5, alineacion=centrado),       # ESTADO_CONFIGURACION
        formato(letra=4),                                       # NOTA
        formato(numero=164, alineacion=a_la_izquierda),         # FECHA_A_LA_IZQUIERDA
        formato(numero=2, alineacion=a_la_izquierda),           # DOS_DECIMALES_A_LA_IZQUIERDA
        formato(numero=1, alineacion=a_la_izquierda),           # ENTERO_A_LA_IZQUIERDA
        formato(numero=165, alineacion=a_la_izquierda),         # UN_DECIMAL_A_LA_IZQUIERDA
    ]

    def relleno(color):
        return '<fill><patternFill patternType="solid"><fgColor rgb="FF%s"/><bgColor indexed="64"/></patternFill></fill>' % color

    return (
        '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'
        '<styleSheet xmlns="http://schemas.openxmlformats.org/spreadsheetml/2006/main">'
        '<numFmts count="2">'
        '<numFmt numFmtId="164" formatCode="dd/mm/yyyy\\ hh:mm:ss.0"/>'
        '<numFmt numFmtId="165" formatCode="0.0"/>'
        '</numFmts>'
        '<fonts count="5">'
        '<font><sz val="10"/><name val="Arial"/><family val="2"/></font>'                              # 0 comun
        '<font><b/><sz val="14"/><name val="Arial"/><family val="2"/></font>'                          # 1 titulo
        '<font><b/><sz val="10"/><name val="Arial"/><family val="2"/></font>'                          # 2 negrita
        '<font><b/><sz val="10"/><color rgb="FFFFFFFF"/><name val="Arial"/><family val="2"/></font>'   # 3 negrita blanca
        '<font><i/><sz val="9"/><color rgb="FF666666"/><name val="Arial"/><family val="2"/></font>'    # 4 nota
        '</fonts>'
        '<fills count="6">'
        '<fill><patternFill patternType="none"/></fill>'
        '<fill><patternFill patternType="gray125"/></fill>' +
        relleno("1F4E79") +        # 2 encabezado: azul oscuro
        relleno("DC3C3D") +        # 3 alarma: rojo
        relleno("8B1A1A") +        # 4 falla: rojo oscuro
        relleno("FBB315") +        # 5 configuracion: amarillo
        '</fills>'
        '<borders count="2">'
        '<border><left/><right/><top/><bottom/><diagonal/></border>'
        '<border><left style="thin"><color rgb="FFFFFFFF"/></left><right style="thin"><color rgb="FFFFFFFF"/></right>'
        '<top/><bottom/><diagonal/></border>'
        '</borders>'
        '<cellStyleXfs count="1"><xf numFmtId="0" fontId="0" fillId="0" borderId="0"/></cellStyleXfs>'
        '<cellXfs count="%d">%s</cellXfs>' % (len(formatos), "".join(formatos)) +
        '<cellStyles count="1"><cellStyle name="Normal" xfId="0" builtinId="0"/></cellStyles>'
        '</styleSheet>')


# -----------------------------------------------------------------------------
# Archivos fijos que arman el libro
# -----------------------------------------------------------------------------

TIPOS_DE_CONTENIDO = (
    '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'
    '<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">'
    '<Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>'
    '<Default Extension="xml" ContentType="application/xml"/>'
    '<Override PartName="/xl/workbook.xml" ContentType="application/vnd.openxmlformats-officedocument.spreadsheetml.sheet.main+xml"/>'
    '<Override PartName="/xl/worksheets/sheet1.xml" ContentType="application/vnd.openxmlformats-officedocument.spreadsheetml.worksheet+xml"/>'
    '<Override PartName="/xl/worksheets/sheet2.xml" ContentType="application/vnd.openxmlformats-officedocument.spreadsheetml.worksheet+xml"/>'
    '<Override PartName="/xl/styles.xml" ContentType="application/vnd.openxmlformats-officedocument.spreadsheetml.styles+xml"/>'
    '<Override PartName="/xl/drawings/drawing1.xml" ContentType="application/vnd.openxmlformats-officedocument.drawing+xml"/>'
    '<Override PartName="/xl/charts/chart1.xml" ContentType="application/vnd.openxmlformats-officedocument.drawingml.chart+xml"/>'
    '</Types>')

RELACIONES = '<?xml version="1.0" encoding="UTF-8" standalone="yes"?><Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">%s</Relationships>'
TIPO_DE_RELACION = "http://schemas.openxmlformats.org/officeDocument/2006/relationships/"


def relacion(numero, tipo, destino):
    return '<Relationship Id="rId%d" Type="%s%s" Target="%s"/>' % (numero, TIPO_DE_RELACION, tipo, destino)


LIBRO = (
    '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'
    '<workbook xmlns="http://schemas.openxmlformats.org/spreadsheetml/2006/main" '
    'xmlns:r="http://schemas.openxmlformats.org/officeDocument/2006/relationships">'
    '<bookViews><workbookView activeTab="0"/></bookViews>'
    '<sheets><sheet name="Resumen" sheetId="1" r:id="rId1"/><sheet name="Datos" sheetId="2" r:id="rId2"/></sheets>'
    '<calcPr calcId="191029" fullCalcOnLoad="1"/>'
    '</workbook>')


# -----------------------------------------------------------------------------
# Lo que usa el resto del programa
# -----------------------------------------------------------------------------

def escribir_planilla(camino, datos_del_ensayo, renglones, eventos):
    """Escribe el archivo .xlsx en "camino". Tiene que haber al menos un renglon."""
    ultima = len(renglones) + 1
    with zipfile.ZipFile(camino, "w", zipfile.ZIP_DEFLATED) as libro:
        libro.writestr("[Content_Types].xml", TIPOS_DE_CONTENIDO)
        libro.writestr("_rels/.rels", RELACIONES % relacion(1, "officeDocument", "xl/workbook.xml"))
        libro.writestr("xl/workbook.xml", LIBRO)
        libro.writestr("xl/_rels/workbook.xml.rels", RELACIONES % (
            relacion(1, "worksheet", "worksheets/sheet1.xml") +
            relacion(2, "worksheet", "worksheets/sheet2.xml") +
            relacion(3, "styles", "styles.xml")))
        libro.writestr("xl/styles.xml", hoja_de_estilos())
        libro.writestr("xl/worksheets/sheet1.xml", hoja_de_resumen(datos_del_ensayo, renglones, eventos))
        libro.writestr("xl/worksheets/_rels/sheet1.xml.rels", RELACIONES % relacion(1, "drawing", "../drawings/drawing1.xml"))
        libro.writestr("xl/worksheets/sheet2.xml", hoja_de_datos(renglones))
        libro.writestr("xl/drawings/drawing1.xml", DIBUJO)
        libro.writestr("xl/drawings/_rels/drawing1.xml.rels", RELACIONES % relacion(1, "chart", "../charts/chart1.xml"))
        libro.writestr("xl/charts/chart1.xml", grafico(ultima))
