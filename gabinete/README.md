# Gabinete

Gabinete para riel DIN de 35 mm, de 91 × 76 × 51 mm, impreso en PLA. Todas las piezas van a presión, sin tornillos.

| Carpeta | Contenido |
|---|---|
| `para_imprimir/` | Los cinco STL, ya orientados como van en la cama |
| `modelo/` | Programa del modelo (`gabinete.py`, CadQuery) y el conjunto armado en STEP |
| `imagenes/` | Vistas del modelo |

## Piezas

| Archivo | Pieza |
|---|---|
| `TC-20_1_tapa.stl` | Tapa con la ventana de la pantalla, los LED y los rótulos |
| `TC-20_2_caja.stl` | Caja: aloja la placa |
| `TC-20_3_traba_riel.stl` | Traba que engancha el riel DIN |
| `TC-20_4_trabas_pantalla.stl` | Tres trabas de pantalla de distinto alto: se usa la que entra justa |
| `TC-20_5_soporte_mesa.stl` | Tramo de riel con base, para usarlo sobre la mesa |

Impresión: 0,20 mm, 4 bucles de pared, sin soportes.

Las medidas de la placa están al principio de `gabinete.py`: si cambia una, se vuelven a generar todas las piezas.
