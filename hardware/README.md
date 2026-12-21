# Hardware

| Carpeta | Contenido |
|---|---|
| `esquematico/Transmisor_de_Corriente_Alterna/` | Proyecto de KiCad 10: esquemático y placa |
| `esquematico/Capturas del diagrama y pcb/` | Capturas del esquemático y del trazado |
| `esquematico/protoboard/` | Esquema del prototipo en placa de pruebas |
| `placa/` | Fotos de la fabricación y de la placa armada |
| `simulacion_proteus/` | Simulación de la cadena analógica |

## La placa

Doble faz, 87 × 72 mm, hecha por planchado de tóner y cloruro férrico.
La Black Pill, el módulo MAX485 y la pantalla van sobre zócalos.

## Restricciones de fabricación (PCB casera)

- Placa de **100 × 150 mm como máximo**.
- **Separación mínima entre cobres: 1,0 mm. Ancho mínimo de pista: 1,0 mm.**
- Sin metalizado de agujeros: cada paso de cara se suelda de los dos lados.

## Para una próxima revisión

- Girar 180° el zócalo J4 del módulo MAX485: en esta placa la transmisión y la recepción
  quedaron cruzadas y se corrigieron con dos cables.
- Antes de fabricar, imprimir el trazado en escala real y apoyar encima los módulos.
