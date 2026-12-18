"""G-code kostki kalibracyjnej 20x20x20 mm dla Alfawise U30 (Marlin, PLA, bowden).
Prosty generator: 2 obwody, 3 warstwy pelne na dole i u gory, 20 % wypelnienia liniami
naprzemiennie X / Y. Uzycie: python -I kostka_gcode.py [plik.gcode] [dysza] [stol]
"""
import math, sys

OUT = sys.argv[1] if len(sys.argv) > 1 else "kostka_20mm.gcode"
T_NOZZLE = int(sys.argv[2]) if len(sys.argv) > 2 else 205
T_BED = int(sys.argv[3]) if len(sys.argv) > 3 else 60

SIZE, CX, CY = 20.0, 110.0, 110.0
H, H1 = 0.2, 0.2                 # wysokosc warstwy, pierwsza warstwa
W, W1 = 0.45, 0.5                # szerokosc linii, pierwsza warstwa
LAYERS = int(round(SIZE / H))
SOLID = 3                        # warstwy pelne dol / gora
INFILL = 0.20
FIL_AREA = math.pi * (1.75 / 2) ** 2
F_FIRST, F_WALL, F_INFILL, F_TRAVEL = 20 * 60, 30 * 60, 45 * 60, 120 * 60
RETRACT, F_RETRACT = 5.0, 40 * 60

g = []
pos = [0.0, 0.0]


def e_for(length, w, h):
    return length * w * h / FIL_AREA


def travel(x, y, retract=True):
    if retract:
        g.append(f"G1 E-{RETRACT:.2f} F{F_RETRACT}")
    g.append(f"G0 X{x:.3f} Y{y:.3f} F{F_TRAVEL}")
    if retract:
        g.append(f"G1 E{RETRACT:.2f} F{F_RETRACT}")
    pos[:] = [x, y]


def line(x, y, w, h, f):
    d = math.hypot(x - pos[0], y - pos[1])
    if d < 1e-6:
        return
    g.append(f"G1 X{x:.3f} Y{y:.3f} E{e_for(d, w, h):.5f} F{f}")
    pos[:] = [x, y]


def square(inset, w, h, f, first):
    x0, y0 = CX - SIZE / 2 + inset, CY - SIZE / 2 + inset
    x1, y1 = CX + SIZE / 2 - inset, CY + SIZE / 2 - inset
    travel(x0, y0, retract=not first)
    for x, y in ((x1, y0), (x1, y1), (x0, y1), (x0, y0)):
        line(x, y, w, h, f)


def zigzag(inset, spacing, along_x, w, h, f):
    lo, hi = -SIZE / 2 + inset, SIZE / 2 - inset
    n = int((hi - lo) / spacing) + 1
    for i in range(n):
        c = lo + i * spacing
        a, b = (lo, hi) if i % 2 == 0 else (hi, lo)
        if along_x:
            p0, p1 = (CX + a, CY + c), (CX + b, CY + c)
        else:
            p0, p1 = (CX + c, CY + a), (CX + c, CY + b)
        if i == 0:
            travel(*p0)
        else:
            line(*p0, w, h, f)      # krotki odcinek wzdluz krawedzi
        line(*p1, w, h, f)


g += [
    "; Kostka kalibracyjna 20 mm - Alfawise U30, PLA",
    "M75                ; start licznika druku (ekran druku, statystyki)",
    f"M140 S{T_BED}",
    f"M104 S{T_NOZZLE}",
    "G28",
    "G90", "M83", "M107",
    f"M190 S{T_BED}",
    f"M109 S{T_NOZZLE}",
    "G92 E0",
    # linia czyszczaca z przodu stolu
    "G0 Z0.3 F600", "G0 X20 Y8 F6000",
    f"G1 X120 Y8 E{e_for(100, 0.8, 0.3):.4f} F1500",
    f"G1 X120 Y9 E{e_for(1, 0.8, 0.3):.4f} F1500",
    f"G1 X20 Y9 E{e_for(100, 0.8, 0.3):.4f} F1500",
]
pos[:] = [20.0, 9.0]

spacing = W - H * (1 - math.pi / 4)          # odstep sasiednich linii
for layer in range(LAYERS):
    first = layer == 0
    z = H1 + layer * H
    w = W1 if first else W
    g.append(f"; warstwa {layer + 1}/{LAYERS}")
    g.append(f"G0 Z{z:.2f} F600")       # wycofanie robi pierwszy przejazd warstwy
    if layer == 1:
        g.append("M106 S255")
    f_wall = F_FIRST if first else F_WALL
    f_fill = F_FIRST if first else F_INFILL
    # obwody: wewnetrzny, potem zewnetrzny
    square(w / 2 + spacing, w, H1 if first else H, f_wall, False)
    square(w / 2, w, H1 if first else H, f_wall, False)
    inset = w / 2 + 2 * spacing - 0.15 * w   # lekka zakladka wypelnienia na obwod
    solid = layer < SOLID or layer >= LAYERS - SOLID
    zigzag(inset, spacing if solid else W / INFILL, layer % 2 == 0, w, H1 if first else H, f_fill)

g += [
    f"G1 E-{RETRACT:.2f} F{F_RETRACT}",
    f"G0 Z{SIZE + 10:.1f} F600",
    "G0 X10 Y200 F6000",
    "M107", "M104 S0", "M140 S0", "M84",
    "M77                ; koniec licznika druku",
    "M117 Kostka gotowa",
]


def add_progress(lines, slowdown=1.25):
    """Wstawia M73 P<procent> R<minuty> na poczatku kazdej warstwy.
    Czas liczony z dlugosci ruchow i predkosci (bez przyspieszen, stad mnoznik)."""
    t, x, y, z, f = 0.0, 0.0, 0.0, 0.0, 1000.0
    times = []
    for l in lines:
        if l.startswith(("G0", "G1")):
            p = {w[0]: float(w[1:]) for w in l.split()[1:] if w[0] in "XYZEF"}
            f = p.get("F", f)
            nx, ny, nz = p.get("X", x), p.get("Y", y), p.get("Z", z)
            d = math.sqrt((nx - x) ** 2 + (ny - y) ** 2 + (nz - z) ** 2) or abs(p.get("E", 0))
            t += d / f * 60 * slowdown
            x, y, z = nx, ny, nz
        times.append(t)
    total = t
    start = next(i for i, l in enumerate(lines) if l.startswith("; warstwa 1/"))
    t0 = times[start]
    out = []
    for i, l in enumerate(lines):
        if l.startswith("; warstwa "):
            done = (times[i] - t0) / (total - t0)
            out.append(f"M73 P{int(done * 100)} R{math.ceil((total - times[i]) / 60)}")
        if l.startswith("M77"):
            out.append("M73 P100 R0")
        out.append(l)
    return out, total - t0


g, print_s = add_progress(g)
with open(OUT, "w", newline="\n") as fh:
    fh.write("\n".join(g) + "\n")
ex = sum(float(l.split(" E")[1].split()[0]) for l in g if l.startswith("G1") and " E" in l and "X" in l)
print(f"{OUT}: {len(g)} linii, {LAYERS} warstw, filament ~{ex / 1000:.2f} m, druk ~{print_s / 60:.0f} min")
