import numpy as np, matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.ticker import MultipleLocator
from matplotlib.patches import Patch

AZUL,NARANJA,VERDE,VIOLETA="#1F6FB2","#D1700A","#2E7D4F","#8E44AD"
GRIS,TINTA="#9AA0A6","#202124"
plt.rcParams.update({"font.family":"DejaVu Sans","font.size":9,
 "axes.edgecolor":"#C4C7C5","axes.linewidth":0.8,"axes.labelcolor":TINTA,
 "axes.titlesize":10,"axes.titleweight":"bold","axes.titlecolor":TINTA,
 "xtick.color":TINTA,"ytick.color":TINTA,"xtick.labelsize":8,"ytick.labelsize":8,
 "grid.color":"#E3E5E4","grid.linewidth":0.6,"legend.frameon":False,"legend.fontsize":8,
 "figure.facecolor":"white","axes.facecolor":"white","savefig.dpi":200,"savefig.bbox":"tight"})
def limpiar(ax):
    ax.spines["top"].set_visible(False); ax.spines["right"].set_visible(False)
    ax.set_axisbelow(True); ax.grid(True)

VDD,Voff,Rb,Ntr=3.3,1.65,100.0,2000.0
def vpk(I): return I/Ntr*np.sqrt(2)*Rb

# ---------- Fig 1: excursion en el ADC ----------
t=np.linspace(0,0.04,1200)
fig,ax=plt.subplots(figsize=(6.6,3.7))
ax.axhspan(0,VDD,color=AZUL,alpha=0.05,lw=0)
for y,c,ls,lab in [(VDD,NARANJA,"-","Límites del ADC (0 y 3,3 V)"),(0,NARANJA,"-",None)]:
    ax.axhline(y,color=c,lw=1.6,ls=ls,label=lab)
ax.axhline(Voff,color=GRIS,lw=1.2,ls="--",label="Offset de polarización (1,65 V)")
ax.plot(t*1e3,Voff+vpk(20)*np.sin(2*np.pi*50*t),color=AZUL,lw=2.0,
        label="20 A rms — fondo de escala nominal")
ax.plot(t*1e3,Voff+vpk(22.6)*np.sin(2*np.pi*50*t),color=VIOLETA,lw=1.3,ls=":",
        label="22,6 A rms — inicio de saturación")
for y0,y1 in [(0,Voff-vpk(20)),(Voff+vpk(20),VDD)]:
    ax.axhspan(y0,y1,color=GRIS,alpha=0.22,lw=0)
ax.annotate("",xy=(37,Voff-vpk(20)),xytext=(37,Voff+vpk(20)),
            arrowprops=dict(arrowstyle="<->",color=VERDE,lw=1.6))
ax.text(36.2,Voff,"2,83 V\n85,7 % del\nfondo de escala",fontsize=7.5,color=VERDE,
        ha="right",va="center",fontweight="bold")
ax.set_xlabel("Tiempo  [ms]"); ax.set_ylabel("Tensión en la entrada del ADC  [V]")
ax.set_title("Excursión de la señal acondicionada dentro del rango del ADC")
ax.set_xlim(0,40); ax.set_ylim(-0.25,4.35)
ax.xaxis.set_major_locator(MultipleLocator(5)); ax.yaxis.set_major_locator(MultipleLocator(0.5))
h,l=ax.get_legend_handles_labels()
h.append(Patch(facecolor=GRIS,alpha=0.22)); l.append("Rango no utilizado (margen)")
ax.legend(h,l,loc="upper left",bbox_to_anchor=(0.0,1.0),ncol=2,fontsize=7.2)
limpiar(ax); fig.savefig("fig/f1_excursion.png"); plt.close(fig)

# ---------- Fig 2: eleccion de Rb ----------
Rbv=np.linspace(60,140,400)
apro=2*(20/Ntr*np.sqrt(2))*Rbv/VDD*100
Isat=(Voff-0.05)/Rbv/np.sqrt(2)*Ntr
fig,(a1,a2)=plt.subplots(1,2,figsize=(7.2,3.0))
a1.plot(Rbv,apro,color=AZUL,lw=2.0)
a1.axhline(100,color=NARANJA,lw=1.4,ls="--",label="Saturación del ADC")
a1.plot([100],[85.7],marker="o",ms=9,mfc="none",mec=VIOLETA,mew=2.0)
a1.annotate("100 Ω\n85,7 %",xy=(100,85.7),xytext=(66,96),fontsize=7.5,
            arrowprops=dict(arrowstyle="-",color=VIOLETA,lw=1.0))
a1.set_xlabel("Resistencia de carga  $R_b$  [Ω]"); a1.set_ylabel("Aprovechamiento del ADC  [%]")
a1.set_title("Aprovechamiento del fondo de escala"); a1.legend(loc="lower right",fontsize=7)
limpiar(a1)
a2.plot(Rbv,Isat,color=VERDE,lw=2.0)
a2.axhline(20,color=NARANJA,lw=1.4,ls="--",label="Corriente nominal (20 A)")
a2.plot([100],[22.6],marker="o",ms=9,mfc="none",mec=VIOLETA,mew=2.0)
a2.annotate("100 Ω\n22,6 A",xy=(100,22.6),xytext=(108,30),fontsize=7.5,
            arrowprops=dict(arrowstyle="-",color=VIOLETA,lw=1.0))
a2.set_xlabel("Resistencia de carga  $R_b$  [Ω]"); a2.set_ylabel("Corriente de saturación  [A rms]")
a2.set_title("Margen de sobrecarga"); a2.set_ylim(15,38); a2.legend(loc="upper right",fontsize=7)
limpiar(a2)
fig.tight_layout(); fig.savefig("fig/f2_burden.png"); plt.close(fig)

# ---------- Fig 3: filtro antialias ----------
f=np.logspace(0,4.1,600); fc=1000.0
H=1/np.sqrt(1+(f/fc)**4)
fig,ax=plt.subplots(figsize=(6.2,3.0))
ax.semilogx(f,20*np.log10(H),color=AZUL,lw=2.0,label="Sallen-Key 2.º orden, $f_c=1$ kHz")
ax.axvline(4000,color=VERDE,lw=1.4,ls=":",label="Nyquist con $f_s=8$ kHz")
ax.axvline(1000,color=NARANJA,lw=1.3,ls="--",label="20.ª armónica (1 kHz)")
ax.plot([4000],[-24.1],marker="o",ms=7,mfc="none",mec=VIOLETA,mew=2.0)
ax.annotate("$-24{,}1$ dB",xy=(4000,-24.1),xytext=(1300,-14),fontsize=8,
            arrowprops=dict(arrowstyle="-",color=VIOLETA,lw=1.0))
ax.set_xlabel("Frecuencia  [Hz]"); ax.set_ylabel("Atenuación  [dB]")
ax.set_title("Filtro antisolapamiento"); ax.set_ylim(-60,6); ax.set_xlim(10,12000)
ax.legend(loc="lower left",fontsize=7.5); limpiar(ax)
fig.savefig("fig/f3_filtro.png"); plt.close(fig)

# ---------- Fig 4: cronograma ----------
tareas=[("Anteproyecto y aprobación",1,1),("Compra de componentes",1,2),
        ("Diseño detallado y simulación",2,1),("Armado del acondicionamiento",3,1),
        ("Firmware: timer + ADC + DMA",3,2),("Ensayo de la cadena analógica",4,1),
        ("Verificación de tiempos de tarea",4,1),("Máquina de estados y eventos",5,1),
        ("Modbus RTU sobre RS-485",5,2),("Display e interfaz local",6,1),
        ("Calibración y validación",6,2),("Gabinete e integración",7,1),
        ("Informe final y defensa",7,1)]
fig,ax=plt.subplots(figsize=(7.2,4.0))
cols=[AZUL,VERDE,NARANJA,VIOLETA]
for i,(n,ini_,dur) in enumerate(tareas):
    y=len(tareas)-1-i
    ax.barh(y,dur,left=ini_-0.5,height=0.6,color=cols[i%4],alpha=0.88,zorder=3)
ax.set_yticks(range(len(tareas)))
ax.set_yticklabels([t[0] for t in tareas][::-1],fontsize=8)
ax.set_xticks(range(1,8))
ax.set_xticklabels([f"Semana {i}" for i in range(1,8)],fontsize=7.5)
ax.set_xlim(0.35,7.7)
ax.set_xlabel("Semanas contadas desde la aprobación del anteproyecto",labelpad=8)
ax.set_title("Plan de trabajo")
ax.grid(True,axis="x"); ax.grid(False,axis="y")
ax.spines["top"].set_visible(False); ax.spines["right"].set_visible(False); ax.set_axisbelow(True)
fig.savefig("fig/f4_cronograma.png"); plt.close(fig)
print("ok")
