#include <pantalla.h>

#include <letras.h>
#include <parametros.h>
#include <puerto_i2c.h>

#include <string.h>

/* -------------------------------------------------------------------------- */
/* La hoja y lo que se manda                                                  */
/* -------------------------------------------------------------------------- */

/* Un bit por punto: 128 x 64 / 8 = 1024 bytes. La pantalla esta dividida en
 * 8 franjas horizontales de 8 puntos de alto; cada byte es una columna de
 * una franja, con el bit 0 arriba. */
#define BYTES_DE_LA_HOJA         ((PANTALLA_ANCHO * PANTALLA_ALTO) / 8U)

static uint8_t hoja[BYTES_DE_LA_HOJA];

/* Antes de la imagen van unas ordenes que le dicen a la pantalla "lo que
 * sigue llena todo, desde la esquina". Delante de cada orden va 0x80; el
 * 0x40 final avisa que todo lo que sigue son puntos. */
static const uint8_t encabezado_de_la_imagen[] =
{
    0x80, 0x21, 0x80, 0x00, 0x80, 0x7F,     /* columnas 0 a 127 */
    0x80, 0x22, 0x80, 0x00, 0x80, 0x07,     /* franjas 0 a 7 */
    0x40
};

#define BYTES_DEL_ENCABEZADO     sizeof(encabezado_de_la_imagen)

/* Copia de la hoja que se esta mandando. Asi se puede seguir dibujando en
 * la hoja sin deformar la imagen que esta saliendo. */
static uint8_t envio[BYTES_DEL_ENCABEZADO + BYTES_DE_LA_HOJA];

/* Ordenes de encendido de la pantalla (hoja de datos del SSD1306). El 0x00
 * inicial avisa que todo lo que sigue son ordenes. */
static const uint8_t configuracion[] =
{
    0x00,
    0xAE,             /* apagar mientras se configura */
    0xD5, 0x80,       /* velocidad interna de barrido */
    0xA8, 0x3F,       /* 64 renglones */
    0xD3, 0x00,       /* sin desplazamiento vertical */
    0x40,             /* empezar en el renglon 0 */
    0x8D, 0x14,       /* encender el elevador de tension interno */
    0x20, 0x00,       /* los bytes llenan la pantalla de izquierda a derecha */
#if PANTALLA_GIRADA_180_GRADOS
    0xA0, 0xC0,       /* orientacion: girada */
#else
    0xA1, 0xC8,       /* orientacion: normal */
#endif
    0xDA, 0x12,       /* conexionado interno del vidrio de 128 x 64 */
    0x81, 0xCF,       /* brillo */
    0xD9, 0xF1,       /* tiempos de precarga */
    0xDB, 0x40,       /* nivel de apagado de los puntos */
    0xA4,             /* mostrar lo que hay en la memoria */
    0xA6,             /* puntos encendidos sobre fondo negro */
    0x2E,             /* sin desplazamiento automatico */
    0xAF              /* encender */
};

/* -------------------------------------------------------------------------- */
/* Maquina de estados de la pantalla                                          */
/* -------------------------------------------------------------------------- */

typedef enum
{
    ESPERANDO_EL_ENCENDIDO,     /* recien arranca: se le da 100 ms */
    ENVIANDO_CONFIGURACION,
    LISTA,                      /* configurada y sin nada saliendo */
    ENVIANDO_IMAGEN,
    SIN_RESPUESTA               /* no contesto: se reintenta cada segundo */
} estado_t;

/* Tiempos, contados en pasos de 100 ms. */
#define PASOS_ENTRE_REINTENTOS   10U    /* 1 segundo */
#define PASOS_MAXIMOS_DE_ENVIO   3U     /* un envio normal tarda 25 ms */

static estado_t estado;
static uint8_t  pasos_en_este_estado;

static void pasar_a(estado_t nuevo)
{
    estado = nuevo;
    pasos_en_este_estado = 0U;
}

static void mandar_configuracion(void)
{
    if (puerto_i2c_enviar(PANTALLA_DIRECCION_I2C, configuracion, sizeof(configuracion)))
    {
        pasar_a(ENVIANDO_CONFIGURACION);
    }
}

void pantalla_iniciar(void)
{
    memcpy(envio, encabezado_de_la_imagen, BYTES_DEL_ENCABEZADO);
    pantalla_borrar();
    pasar_a(ESPERANDO_EL_ENCENDIDO);
}

void pantalla_paso_de_tiempo(void)
{
    if (pasos_en_este_estado < 255U)
    {
        pasos_en_este_estado++;
    }

    switch (estado)
    {
        case ESPERANDO_EL_ENCENDIDO:
            mandar_configuracion();
            break;

        case SIN_RESPUESTA:
            if (pasos_en_este_estado >= PASOS_ENTRE_REINTENTOS)
            {
                mandar_configuracion();
            }
            break;

        case ENVIANDO_CONFIGURACION:
        case ENVIANDO_IMAGEN:
            /* Un envio que no termina quedo trabado: se corta. */
            if (pasos_en_este_estado >= PASOS_MAXIMOS_DE_ENVIO)
            {
                puerto_i2c_reiniciar();
                pasar_a(SIN_RESPUESTA);
            }
            break;

        case LISTA:
        default:
            break;
    }
}

void pantalla_envio_terminado(void)
{
    if ((estado != ENVIANDO_CONFIGURACION) && (estado != ENVIANDO_IMAGEN))
    {
        return;
    }

    if (puerto_i2c_ultimo_envio_bien())
    {
        pasar_a(LISTA);
    }
    else
    {
        pasar_a(SIN_RESPUESTA);
    }
}

bool pantalla_conectada(void)
{
    return (estado == LISTA) || (estado == ENVIANDO_IMAGEN);
}

void pantalla_mostrar(void)
{
    if ((estado != LISTA) || (!puerto_i2c_libre()))
    {
        return;
    }

    memcpy(&envio[BYTES_DEL_ENCABEZADO], hoja, BYTES_DE_LA_HOJA);

    if (puerto_i2c_enviar(PANTALLA_DIRECCION_I2C, envio, sizeof(envio)))
    {
        pasar_a(ENVIANDO_IMAGEN);
    }
}

/* -------------------------------------------------------------------------- */
/* Dibujo                                                                     */
/* -------------------------------------------------------------------------- */

void pantalla_borrar(void)
{
    memset(hoja, 0, BYTES_DE_LA_HOJA);
}

void pantalla_punto(uint8_t x, uint8_t y)
{
    if ((x >= PANTALLA_ANCHO) || (y >= PANTALLA_ALTO))
    {
        return;     /* lo que cae afuera no se dibuja */
    }

    hoja[((uint16_t)(y / 8U) * PANTALLA_ANCHO) + x] |= (uint8_t)(1U << (y % 8U));
}

/* Dibuja un cuadradito de "tamano" x "tamano" puntos. */
static void bloque_de_puntos(uint16_t x, uint16_t y, uint8_t tamano)
{
    for (uint8_t dy = 0; dy < tamano; dy++)
    {
        for (uint8_t dx = 0; dx < tamano; dx++)
        {
            if (((x + dx) < PANTALLA_ANCHO) && ((y + dy) < PANTALLA_ALTO))
            {
                pantalla_punto((uint8_t)(x + dx), (uint8_t)(y + dy));
            }
        }
    }
}

static void caracter(uint16_t x, uint16_t y, uint8_t tamano, char c)
{
    const uint8_t *columnas = letras_columnas(c);

    for (uint8_t columna = 0; columna < LETRA_ANCHO; columna++)
    {
        for (uint8_t fila = 0; fila < LETRA_ALTO; fila++)
        {
            if ((columnas[columna] >> fila) & 1U)
            {
                bloque_de_puntos((uint16_t)(x + ((uint16_t)columna * tamano)),
                                 (uint16_t)(y + ((uint16_t)fila * tamano)), tamano);
            }
        }
    }
}

void pantalla_texto(uint8_t x, uint8_t y, uint8_t tamano, const char *texto)
{
    uint16_t posicion = x;

    if (tamano == 0U)
    {
        return;
    }

    while ((*texto != '\0') && (posicion < PANTALLA_ANCHO))
    {
        caracter(posicion, y, tamano, *texto);
        posicion = (uint16_t)(posicion + (PANTALLA_PASO_DE_LETRA * tamano));
        texto++;
    }
}

void pantalla_entero(uint8_t x, uint8_t y, uint8_t tamano, int32_t valor)
{
    char     texto[12];             /* signo + 10 cifras + fin */
    char    *lugar = &texto[sizeof(texto) - 1U];
    uint32_t resto = (valor < 0) ? (0U - (uint32_t)valor) : (uint32_t)valor;

    /* Se arma de atras para adelante: primero las unidades. */
    *lugar = '\0';
    do
    {
        lugar--;
        *lugar = (char)('0' + (resto % 10U));
        resto /= 10U;
    } while (resto > 0U);

    if (valor < 0)
    {
        lugar--;
        *lugar = '-';
    }

    pantalla_texto(x, y, tamano, lugar);
}

void pantalla_decimal(uint8_t x, uint8_t y, uint8_t tamano, uint32_t valor, uint8_t decimales)
{
    char     texto[13];             /* 10 cifras + coma + fin, con margen */
    char    *lugar = &texto[sizeof(texto) - 1U];
    uint8_t  cifras_escritas = 0U;

    if (decimales > 6U)
    {
        decimales = 6U;
    }

    /* Se arma de atras para adelante. La coma va despues de los decimales y
     * siempre queda al menos una cifra delante: 0,05 y no ,05. */
    *lugar = '\0';
    do
    {
        lugar--;
        *lugar = (char)('0' + (valor % 10U));
        valor /= 10U;
        cifras_escritas++;

        if ((cifras_escritas == decimales) && (decimales > 0U))
        {
            lugar--;
            *lugar = ',';
        }
    } while ((valor > 0U) || (cifras_escritas <= decimales));

    pantalla_texto(x, y, tamano, lugar);
}
