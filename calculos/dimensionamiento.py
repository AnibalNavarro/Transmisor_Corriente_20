"""Dimensionamiento del TC-20 - transmisor de corriente alterna 0-20 A.

Calcula, en orden: relacion del sensor, resistencia de carga Rb, divisor de
polarizacion, frecuencia de muestreo, filtro antisolapamiento, tiempo de
conversion del ADC, carga de CPU del calculo de RMS, resolucion/ENOB y el
presupuesto temporal de tareas.

Si cambia un componente, se cambia aca y se vuelve a correr:
    python dimensionamiento.py

Requiere: numpy  (pip install numpy)
"""
import numpy as np
L=lambda t: print("\n=== "+t+" ===")

L("SENSOR SCT-013-000")
N=2000.0  # relacion 100A/50mA
Inom=20.0
Isec=Inom/N; Ipk=Isec*np.sqrt(2)
print(f"  relacion de transformacion 1:{N:.0f}  (100 A / 50 mA)")
print(f"  I primaria nominal      = {Inom} A rms")
print(f"  I secundaria            = {Isec*1e3:.3f} mA rms")
print(f"  I secundaria de pico    = {Ipk*1e3:.3f} mA")

L("RESISTENCIA DE CARGA (burden)")
VDD=3.3; Voff=VDD/2
print(f"  VDD={VDD} V, offset={Voff} V, excursion disponible = +-{Voff} V")
for Rb in [100,110,120]:
    Vpk=Ipk*Rb; Vrms=Isec*Rb
    vmin,vmax=Voff-Vpk,Voff+Vpk
    apro=2*Vpk/VDD*100
    Imax=(Voff-0.05)/Rb/np.sqrt(2)*N
    P=Isec**2*Rb
    print(f"  Rb={Rb:4d} ohm -> Vrms={Vrms:.4f} V  Vpk={Vpk:.4f} V  rango {vmin:.3f}..{vmax:.3f} V"
          f"  aprov={apro:.1f}%  satura a {Imax:.1f} A  P={P*1e3:.2f} mW")

Rb=100.0
L(f"ADOPTADO Rb = {Rb:.0f} ohm")
Vrms=Isec*Rb; Vpk=Ipk*Rb
print(f"  sensibilidad de la cadena S = Rb/N = {Rb/N*1e3:.3f} mV por A rms")
print(f"  a 20 A: {Vrms:.4f} V rms ; pico {Vpk:.4f} V ; aprovechamiento {2*Vpk/VDD*100:.1f} %")
print(f"  saturacion a {(Voff-0.05)/Rb/np.sqrt(2)*N:.1f} A -> margen de sobrecarga {((Voff-0.05)/Vpk-1)*100:.1f} %")

L("DIVISOR DE OFFSET")
R1=R2=10e3; C=100e-6   # electrolitico de 100 uF del stock
Zp=R1*R2/(R1+R2)
print(f"  R1=R2={R1/1e3:.0f}k -> Voff={VDD*R2/(R1+R2):.3f} V ; Z={Zp/1e3:.1f}k")
print(f"  con C={C*1e6:.0f}uF: fc={1/(2*np.pi*Zp*C):.3f} Hz -> a 50 Hz Zc={1/(2*np.pi*50*C):.2f} ohm (referencia firme)")
print(f"  consumo del divisor = {VDD/(R1+R2)*1e6:.0f} uA")

L("MUESTREO")
f0=50.0
for fs in [4000,8000]:
    print(f"  fs={fs} Hz -> {fs/f0:.0f} muestras por ciclo (entero: {float(fs/f0).is_integer()}) ; Nyquist={fs/2:.0f} Hz")
fs=8000.0; fc=1000.0
print(f"  ADOPTADO fs={fs:.0f} Hz, filtro Sallen-Key 2do orden fc={fc:.0f} Hz")
for f in [50,500,1000,2000,4000]:
    H=1/np.sqrt(1+(f/fc)**4)
    print(f"    |H({f:5.0f} Hz)| = {20*np.log10(H):7.2f} dB")
print(f"  armonica mas alta medida con error < 3 dB: {fc/f0:.0f}a")

L("ADC DEL STM32F411")
fadc=25e6
for ts in [3,15,28,56]:
    tc=(ts+12)/fadc
    print(f"  t_sampling={ts:2d} ciclos -> T_conv=({ts}+12)/{fadc/1e6:.0f}MHz = {tc*1e6:.3f} us"
          f"  ({tc/(1/fs)*100:.2f} % del periodo de muestreo)")
Tm=1/fs
print(f"  periodo de muestreo = {Tm*1e6:.1f} us")

L("CALCULO DE RMS - CARGA DE CPU")
ciclos_ventana=10; Nm=int(fs/f0*ciclos_ventana); Tv=ciclos_ventana/f0
print(f"  ventana = {ciclos_ventana} ciclos de red = {Tv*1e3:.0f} ms = {Nm} muestras")
fcpu=100e6
for cpm in [6,8,12]:
    t=Nm*cpm/fcpu
    print(f"  {cpm:2d} ciclos/muestra -> {t*1e6:7.1f} us de computo  = {t/Tv*100:.4f} % de carga")
print(f"  raiz cuadrada (VSQRT.F32, ~14 ciclos) = {14/fcpu*1e9:.0f} ns (despreciable)")

L("RESOLUCION Y ENOB")
for N_ in [10,12,16]:
    q=VDD/2**N_
    qI=q/(Rb/N*np.sqrt(2))   # paso en A de pico
    print(f"  N={N_:2d} bits -> q={q*1e6:8.2f} uV ; equivale a {q/(Rb/N):.4f} A de pico"
          f" ; SNR teorica={6.02*N_+1.76:.1f} dB")
Nb=12; q=VDD/2**Nb
print(f"  ADOPTADO N=12 (nativo del F411)")
print(f"  codigos usados a 20 A = {int(2*Ipk*Rb/VDD*2**Nb)} de {2**Nb} ({2*Ipk*Rb/VDD*100:.1f} %)")
print(f"  resolucion en corriente = {q/(Rb/N)*1e3:.2f} mA de pico = {q/(Rb/N)/np.sqrt(2)*1e3:.2f} mA rms")
enob=10.0
print(f"  ENOB esperado del ADC interno ~{enob} bits -> SNR efectiva {6.02*enob+1.76:.1f} dB")
print(f"  resolucion efectiva = {VDD/2**enob/(Rb/N)*1e3:.1f} mA de pico")

L("PROMEDIADO")
for M in [10,50,100]:
    print(f"  M={M:3d} ventanas -> mejora {0.5*np.log2(M):.2f} bits ; tasa de salida {1/(Tv*M):.2f} Hz")

L("VERIFICACION TEMPORAL GLOBAL (por ventana de 200 ms)")
tareas=[("Conversion ADC + DMA (1600 conv x 1,08 us)",Nm*1.08e-6),
        ("Filtro de continua IIR 1er orden (4 ciclos/muestra)",Nm*4/fcpu),
        ("Calculo de RMS (8 ciclos/muestra)",Nm*8/fcpu),
        ("Escalado a unidades de ingenieria",50*20/fcpu),
        ("Actualizacion de registros Modbus",200/fcpu),
        ("Refresco del display OLED (I2C, cada 500 ms)",0.5*8e-3),
        ("Maquina de estados + despacho de eventos",500/fcpu)]
tot=0
for n,t in tareas:
    print(f"  {n:46s} {t*1e6:9.1f} us"); tot+=t
print(f"  {'TOTAL':46s} {tot*1e6:9.1f} us  de {Tv*1e6:.0f} us disponibles -> carga {tot/Tv*100:.2f} %")
print(f"  margen = {(1-tot/Tv)*100:.2f} %")

L("FILTRO SALLEN-KEY (valores adoptados, R del stock)")
R3=R4=10e3; C1=22e-9; C2=10e-9
fc_r=1/(2*np.pi*R3*np.sqrt(C1*C2)); Q=0.5*np.sqrt(C1/C2)
print(f"  R3=R4={R3/1e3:.0f}k C1={C1*1e9:.0f}nF C2={C2*1e9:.0f}nF -> fc={fc_r:.1f} Hz  Q={Q:.3f}")
for f in [50,1000,4000]:
    H=1/np.sqrt(1+(f/fc_r)**4)
    print(f"    |H({f:5.0f} Hz)| = {20*np.log10(H):7.2f} dB")
