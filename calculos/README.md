# Cálculos

`dimensionamiento.py` calcula todos los valores de diseño del anteproyecto y los imprime en
pantalla: resistencia de carga, divisor de polarización, frecuencia de muestreo, filtro,
tiempo de conversión del ADC, carga de CPU y presupuesto temporal de tareas.

```
python dimensionamiento.py
```

`simulacion_cadena_analogica.m` (MATLAB, sin toolboxes) simula todo el camino de la señal:
pinza → Rb → filtro Sallen-Key → ADC de 12 bits con ruido → cálculo de RMS del firmware, y
compara la corriente medida con la verdadera. Se abre en MATLAB y se corre con **Run** (F5).
Prueba cuatro casos: 20 A senoidal, barrido de 0,2 a 26 A, carga no lineal (fuente conmutada)
y frecuencia de red entre 49 y 51 Hz.

**Regla:** si cambia un componente, se cambia primero acá, se vuelve a correr y se verifica que
todo siga cerrando. Recién después se toca el esquemático o el firmware.

## Valores adoptados (al 30/10/2026)

| Parámetro | Valor | Resultado |
|---|---|---|
| Resistencia de carga Rb | 100 Ω | 50 mV/A; satura a 22,6 A |
| Divisor de polarización | 2 × 10 kΩ | 1,65 V |
| Desacople del divisor | 100 µF electrolítico | 31,8 Ω a 50 Hz |
| Filtro Sallen-Key | R3 = R4 = 10 kΩ, C1 = 22 nF, C2 = 10 nF | fc = 1073 Hz, Q = 0,74 |
| Frecuencia de muestreo | 8 kHz | 160 muestras por ciclo de red |
| Carga de CPU estimada | — | 2,97 % |
