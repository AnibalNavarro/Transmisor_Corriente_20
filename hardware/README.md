# Hardware

| Carpeta | Contenido |
|---|---|
| `esquematico/` | Proyecto KiCad con el esquemático. |
| `placa/` | Diseño de la PCB y los archivos para imprimir el planchado. |

## Restricciones de fabricación (PCB casera por planchado de tóner)

- Placa de **100 × 150 mm como máximo** (FR4 doble faz de 10 × 15 cm).
- **Separación mínima entre cobres: 1,0 mm. Ancho mínimo de pista: 1,0 mm.**
  Por debajo de ~0,6 mm el tóner se corre y cierra el canal.
- Sin metalizado de agujeros: cada vía es un alambre soldado de los dos lados.

## Pendiente antes de dibujar

- **Jack hembra de 3,5 mm del sensor:** medir con el téster qué par de contactos es el bobinado
  (resistencia baja, decenas a un par de cientos de ohm). En la placa solo se conectan esos dos.
- Medir la separación real entre patas del jack comprado y comparar con el límite de 1,0 mm.
