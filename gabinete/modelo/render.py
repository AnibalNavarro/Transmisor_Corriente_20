# Render simple con z-buffer (numpy) de las piezas de modelo.py
import sys
import numpy as np
import cadquery as cq
from PIL import Image
from modelo import construir, COLORES


def mallas(piezas):
    out = []
    for i, (nombre, wp) in enumerate(piezas.items()):
        comp = cq.Compound.makeCompound(wp.vals())
        vs, ts = comp.tessellate(0.03, 0.15)
        v = np.array([(a.x, a.y, a.z) for a in vs], dtype=float)
        t = np.array(ts, dtype=int)
        out.append((i + 1, nombre, v, t))
    return out


def render(ms, dir_cam, ancho, alto, escala, centro, ss=3, excluir=()):
    W, H = ancho * ss, alto * ss
    c = np.array(dir_cam, float); c /= np.linalg.norm(c)      # hacia la camara
    d = -c
    up = np.array([0, 0, 1.0])
    der = np.cross(d, up); der /= np.linalg.norm(der)
    arr = np.cross(der, d)
    luz = np.array([-0.35, -0.9, 0.55]); luz /= np.linalg.norm(luz)
    luz2 = np.array([0.8, -0.4, 0.2]); luz2 /= np.linalg.norm(luz2)

    zb = np.full((H, W), np.inf)
    col = np.zeros((H, W, 3))
    nb = np.zeros((H, W, 3))
    idb = np.zeros((H, W), int)
    s = escala * ss
    cen = np.array(centro, float)

    for pid, nombre, v, t in ms:
        if nombre in excluir:
            continue
        base = np.array(COLORES[nombre])
        p = v - cen
        X = p @ der * s + W / 2
        Y = H / 2 - p @ arr * s
        Z = p @ d
        tri = v[t]
        n = np.cross(tri[:, 1] - tri[:, 0], tri[:, 2] - tri[:, 0])
        ln = np.linalg.norm(n, axis=1); ok = ln > 1e-12
        n[ok] /= ln[ok][:, None]
        for k in np.nonzero(ok)[0]:
            i0, i1, i2 = t[k]
            x0, y0, x1, y1, x2, y2 = X[i0], Y[i0], X[i1], Y[i1], X[i2], Y[i2]
            xa = max(int(np.floor(min(x0, x1, x2))), 0); xb = min(int(np.ceil(max(x0, x1, x2))) + 1, W)
            ya = max(int(np.floor(min(y0, y1, y2))), 0); yb = min(int(np.ceil(max(y0, y1, y2))) + 1, H)
            if xa >= xb or ya >= yb:
                continue
            den = (y1 - y2) * (x0 - x2) + (x2 - x1) * (y0 - y2)
            if abs(den) < 1e-9:
                continue
            gx, gy = np.meshgrid(np.arange(xa, xb) + 0.5, np.arange(ya, yb) + 0.5)
            w0 = ((y1 - y2) * (gx - x2) + (x2 - x1) * (gy - y2)) / den
            w1 = ((y2 - y0) * (gx - x2) + (x0 - x2) * (gy - y2)) / den
            w2 = 1 - w0 - w1
            m = (w0 >= -1e-6) & (w1 >= -1e-6) & (w2 >= -1e-6)
            if not m.any():
                continue
            z = w0 * Z[i0] + w1 * Z[i1] + w2 * Z[i2]
            zz = zb[ya:yb, xa:xb]
            m &= z < zz
            if not m.any():
                continue
            nn = n[k]
            if nn @ c < 0:
                nn = -nn
            lam = max(nn @ luz, 0.0); lam2 = max(nn @ luz2, 0.0)
            emis = nombre in ("lectura", "led_verde", "led_rojo")
            inten = 1.0 if emis else 0.46 + 0.52 * lam + 0.12 * lam2
            zz[m] = z[m]
            col[ya:yb, xa:xb][m] = np.clip(base * inten, 0, 1)
            nb[ya:yb, xa:xb][m] = nn
            idb[ya:yb, xa:xb][m] = pid

    # fondo con degradado suave
    yy = np.linspace(0, 1, H)[:, None]
    fondo = np.stack([(0.96 - 0.10 * yy) * np.ones((1, W))] * 3, axis=2)
    fondo[..., 2] += 0.012
    vac = idb == 0
    col[vac] = fondo[vac]

    # contornos: cambio de pieza, de normal o salto de profundidad
    borde = np.zeros((H, W), bool)
    zf = np.where(np.isinf(zb), 1e6, zb)
    for dx, dy in ((1, 0), (0, 1)):
        a_id, b_id = idb[: H - dy, : W - dx], idb[dy:, dx:]
        a_n, b_n = nb[: H - dy, : W - dx], nb[dy:, dx:]
        a_z, b_z = zf[: H - dy, : W - dx], zf[dy:, dx:]
        e = (a_id != b_id) | ((a_n * b_n).sum(2) < 0.75) | (np.abs(a_z - b_z) > 1.2)
        e &= (a_id != 0) | (b_id != 0)
        borde[: H - dy, : W - dx] |= e
    # no marcar contornos dentro de los textos (quedan sucios)
    col[borde] *= 0.45

    img = Image.fromarray((np.clip(col, 0, 1) * 255).astype(np.uint8))
    return img.resize((ancho, alto), Image.LANCZOS)


if __name__ == "__main__":
    piezas = construir()
    ms = mallas(piezas)
    print("triangulos:", sum(len(t) for _, _, _, t in ms))
    a = render(ms, (0.62, -1.0, 0.27), 1500, 1050, 8.2, (4, 12, 45))
    a.save("vista_perspectiva.png")
    b = render(ms, (0.0, -1.0, 0.0), 1000, 1200, 12.5, (0, 0, 45), excluir=("riel",))
    b.save("vista_frente.png")
    print("ok")
