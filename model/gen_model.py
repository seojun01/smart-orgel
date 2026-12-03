#!/usr/bin/env python3
"""
Smart Orgel - parametric 3D model generator (v3, Arduino UNO build)
====================================================================
2026-11-23 팀 회의 구성: 상자 안에는 UNO, DFPlayer Mini, 스피커 2개, 28BYJ-48 모터,
삼색(RGB) LED 1, 가변저항만 넣는다. LCD, 버튼, DHT11, 조도센서는 밖 브레드보드에 두고
뒷벽 전선 구멍으로 점퍼선을 뺀다 (그래서 LCD 창, 버튼 캡 등이 없다).

All dimensions in mm. Edit P to resize, then re-run:
    python3 gen_model.py          (needs: trimesh numpy manifold3d scipy networkx)
Outputs next to this script: stl/*.stl, assembly.glb, report.json
Also prints an interference check of the printed parts against stand-ins for
the real components (UNO, motor, shaft).

The lid (02_top_plate) is hinged on the back wall by two M3-bolt hinges (left and right), no lid screws.
Z axis is up. USB side is +Y (back wall). Speakers: left wall (-X) and right wall (+X).
Wire slot (to the outside breadboard) is in the front wall (-Y).
Potentiometer hole is in the top plate (turn it from above).
"""
import json
import os
import pathlib
import numpy as np
import trimesh
from trimesh.transformations import translation_matrix, rotation_matrix

HERE = pathlib.Path(__file__).resolve().parent
FIGURE_STL = pathlib.Path(os.environ.get("FIGURE_STL", pathlib.Path(__file__).parent / "figure.stl"))
OUT = HERE / "stl"

# ── global parameters ────────────────────────────────────────
P = dict(
    BASE_W=144, BASE_D=144, BASE_H=46,        # enclosure footprint / height
    WALL=3, FLOOR=2, PLATE_H=3,
    # figure (your STL, its own base is the turntable) sits 0.4 above the plate on the motor shaft
    TT_GAP=0.4, FIG_HOLE=(128.28, 126.46),     # D-hole centre in the STL's own coordinates (measured)
    POT_X=56.0, POT_Y=-50.0,                   # potentiometer: front-right corner, outside the figure's turn circle
    # 28BYJ-48: body Ø28 x 19, ears 35 apart, shaft offset 8 from body centre
    MOTOR_BODY_R=14, MOTOR_BODY_H=19, MOTOR_EAR_SPAN=35, MOTOR_SHAFT_OFF=8,
    BOSS_R=4.5, BOSS_H=1.5, SHAFT_R=2.5, SHAFT_L=6, SHAFT_FLATS=3.0,
    # UNO R3 (board 68.6 x 53.4), long axis along Y, USB/DC jack end faces the back wall (+Y)
    UNO_X0=26.7, UNO_YEDGE=64.0, UNO_STANDOFF=5, UNO_TOP_H=12.6,
    # speakers, measured 45 x 31 x 14 (length incl. ear flanges x width x depth): one on each side wall
    # (-X and +X), long side along Y, face against the wall, held by a rib pocket + glue.
    # Grille circle R is a guess (cone size not measured); ear-hole spacing not measured, so no screw holes yet.
    SPK_L=45.0, SPK_W=31.0, SPK_T=14.0, SPK_FIT=0.3, SPK_RIB_T=1.6, SPK_RIB_D=6.0,
    SPK_Z=23, SPK_GRILLE_R=12,
    # DFPlayer Mini (20.65 x 20.45 x 1.6 board). Mounted FLIPPED: header pins point UP so jumper wires plug
    # in from above (lid open); the microSD socket is then under the board at the front edge.
    # Cradle in the front-right corner, SD slot faces the front wall (-Y).
    # Board bottom sits DFP_LIFT above the floor so the SD socket (sticks ~2 mm below) clears it.
    DFP_W=20.65, DFP_D=20.45, DFP_T=1.6, DFP_LIFT=5.0, DFP_PIN_UP=8.5, DFP_CX=31.0, DFP_FIT=0.4,
    DFP_WALL=1.6, DFP_LIP=0.6, DFP_SD_W=16, DFP_SD_H=6,
    # hinged lid: pin hinge on the back wall (axis along X), friction rim, thumb scoop in the front wall
    HINGE_R=5.0, HINGE_PIN=3.4, HINGE_SEG=10.0, HINGE_GAP=0.5, HINGE_X=42.0,   # M3 bolt pin, two hinges
    RIM_T=1.6, RIM_H=3.0, RIM_FIT=0.4, RIM_LEN=40,
    # wire slot to the outside breadboard (front wall)
    WIRE_W=34, WIRE_H=8, WIRE_Z=20,
    LED_X=-45.0, LED_Y=-60.0,                    # one 5 mm RGB LED, front-left of the top plate, outside the figure's turn circle
)
BASE_H = P["BASE_H"]
PLATE_TOP = BASE_H + P["PLATE_H"]
TT_Z0 = PLATE_TOP + P["TT_GAP"]                # figure base bottom
MOTOR_Y = -P["MOTOR_SHAFT_OFF"]                # body centre (shaft is at 0,0)

# ── primitive helpers ────────────────────────────────────────
def box(w, d, h, x, y, z):
    return trimesh.creation.box(extents=[w, d, h],
                                transform=translation_matrix([x, y, z]))

def cyl(r, h, x, y, z, sections=48):
    return trimesh.creation.cylinder(radius=r, height=h, sections=sections,
                                     transform=translation_matrix([x, y, z]))

def cyl_x(r, h, x, y, z):                       # axis along X
    m = trimesh.creation.cylinder(radius=r, height=h, sections=32)
    m.apply_transform(rotation_matrix(np.pi / 2, [0, 1, 0]))
    m.apply_transform(translation_matrix([x, y, z]))
    return m

def cyl_y(r, h, x, y, z):                       # axis along Y
    m = trimesh.creation.cylinder(radius=r, height=h, sections=32)
    m.apply_transform(rotation_matrix(np.pi / 2, [1, 0, 0]))
    m.apply_transform(translation_matrix([x, y, z]))
    return m

def sph(r, x, y, z):
    m = trimesh.creation.icosphere(radius=r)     # icosphere ignores transform=, so move it here
    m.apply_translation([x, y, z])
    return m

def cone(r, h, x, y, z):
    return trimesh.creation.cone(radius=r, height=h,
             transform=translation_matrix([x, y, z]))

def torus(R, r, x, y, z, rot=None):
    m = trimesh.creation.torus(major_radius=R, minor_radius=r)
    if rot is not None:
        m.apply_transform(rotation_matrix(*rot))
    m.apply_transform(translation_matrix([x, y, z]))
    return m

def clean(m):
    try: m.merge_vertices()
    except Exception: pass
    m.fix_normals()
    return m

def uni(*ms):
    out = ms[0]
    for m in ms[1:]:
        out = clean(out.union(m))
    return out

def diff(a, b):
    return clean(a.difference(b))

def uno_to_world(bx, by):
    """UNO board coords (origin lower-left, USB on the left edge) -> world XY (board turned 90°, USB end toward +Y)."""
    return by - P["UNO_X0"], P["UNO_YEDGE"] - bx

def speaker_ribs():
    """Four low ribs around each speaker footprint on the inner side walls (pocket, 0.3 mm clearance)."""
    hw, wall = P["BASE_W"] / 2, P["WALL"]
    L, Wd = P["SPK_L"] + 2 * P["SPK_FIT"], P["SPK_W"] + 2 * P["SPK_FIT"]
    t, dp, z = P["SPK_RIB_T"], P["SPK_RIB_D"], P["SPK_Z"]
    parts = []
    for sx in (-1, 1):
        xc = sx * (hw - wall - dp / 2 + 0.25)                  # reaches 0.5 into the wall so it fuses
        for sz in (-1, 1):                                     # long ribs, above and below
            parts.append(box(dp + 0.5, L + 2 * t, t, xc, 0, z + sz * (Wd / 2 + t / 2)))
        for sy in (-1, 1):                                     # end ribs
            parts.append(box(dp + 0.5, t, Wd, xc, sy * (L / 2 + t / 2), z))
    return parts

def dfp_geom():
    """DFPlayer cradle numbers shared by the cradle, the SD slot and the check box."""
    hd, fit = P["BASE_D"] / 2, P["DFP_FIT"]
    x0, x1 = P["DFP_CX"] - P["DFP_W"] / 2 - fit, P["DFP_CX"] + P["DFP_W"] / 2 + fit   # inner pocket
    y0 = -hd + P["WALL"] + 0.6                                  # board front edge, just off the wall
    y1 = y0 + P["DFP_D"] + 2 * fit
    zb = P["FLOOR"] + P["DFP_LIFT"]                             # board bottom
    zt = zb + P["DFP_T"]                                        # board top
    return dict(x0=x0, x1=x1, y0=y0, y1=y1, zb=zb, zt=zt, top=zt + 1.5,
                sd_z=zb - 1.0)                                  # socket/card centre ~1 below the board

def build_dfp_cradle():
    """Two side walls + back wall with a lip over the back edge, two rails under the side edges.
    Side walls have no lip: the female jumper housings sit on the header bodies there.
    Pushing the card in loads the back wall. Board drops in from above; friction + a dot of glue if loose."""
    d, w, lip = dfp_geom(), P["DFP_WALL"], P["DFP_LIP"]
    FL, hd = P["FLOOR"], P["BASE_D"] / 2
    yf = -hd + P["WALL"] - 0.5                                  # walls start inside the front wall
    zc, h = (FL + d["top"]) / 2, d["top"] - FL
    parts = []
    ym = (d["y0"] + d["y1"]) / 2
    for sx, xe in ((-1, d["x0"]), (1, d["x1"])):                # side walls + rail under the board edge
        xc = xe + sx * w / 2
        parts.append(box(w, d["y1"] - yf + w, h, xc, (yf + d["y1"] + w) / 2, zc))
        rw = P["DFP_FIT"] + 2.0                                 # rail reaches 2 mm under the board
        parts.append(box(rw, 14, d["zb"] - FL, xe - sx * rw / 2, ym, FL + (d["zb"] - FL) / 2))
    parts.append(box(d["x1"] - d["x0"] + 2 * w, w, h, P["DFP_CX"], d["y1"] + w / 2, zc))      # back wall
    parts.append(box(10, lip, 1.0, P["DFP_CX"], d["y1"] - lip / 2, d["top"] - 0.5))           # back lip
    return parts

# two hinges on the back wall, left and right. Each = lid knuckle (inner) + base knuckle (outer) on an
# M3 x 20-25 bolt: head against the lid knuckle, nut in a hex trap in the base knuckle's outer face.
def hinge_axis():
    return P["BASE_D"] / 2 + P["HINGE_R"] + 0.5, PLATE_TOP - P["HINGE_R"] - 0.05      # (y, z): knuckle top sits just under the plate top (0.05 avoids a tangent seam), nothing sticks up

def hinge_segments(kind):
    xi, w, g = P["HINGE_X"], P["HINGE_SEG"], P["HINGE_GAP"]
    if kind == "lid":
        return [(-(xi + w), -xi), (xi, xi + w)]
    return [(-(xi + 2 * w + g), -(xi + w + g)), (xi + w + g, xi + 2 * w + g)]

def hinge_knuckles(kind):
    hd, (ya, za) = P["BASE_D"] / 2, hinge_axis()
    parts = []
    for a, b in hinge_segments(kind):
        w, xc = b - a, (a + b) / 2
        parts.append(cyl_x(P["HINGE_R"], w, xc, ya, za))
        if kind == "base":      # web down into the back wall
            parts.append(box(w, ya - hd + 0.5, za - (BASE_H - 9), xc, (hd - 0.5 + ya) / 2, (za + BASE_H - 9) / 2))
        else:                   # web back into the plate edge
            parts.append(box(w, ya - hd + 1.0, P["PLATE_H"], xc, (hd - 1.0 + ya) / 2, BASE_H + P["PLATE_H"] / 2))
    return parts

def hinge_pin_hole():
    """M3 clearance holes through both knuckles of each hinge + a hex nut trap in each outer base face."""
    ya, za = hinge_axis()
    xi, w, g = P["HINGE_X"], P["HINGE_SEG"], P["HINGE_GAP"]
    xo = xi + 2 * w + g                                         # outer face of the base knuckle
    cuts = []
    for sx in (-1, 1):
        cuts.append(cyl_x(P["HINGE_PIN"] / 2, xo - xi + 2, sx * (xo + xi) / 2, ya, za))
        trap = trimesh.creation.cylinder(radius=5.8 / np.sqrt(3), height=2.7 + 1, sections=6)
        trap.apply_transform(rotation_matrix(np.pi / 2, [0, 1, 0]))      # M3 nut: 5.5 AF + 0.3, 2.4 + 0.3 deep
        trap.apply_translation([sx * (xo - 2.7 / 2 + 0.5), ya, za])
        cuts.append(trap)
    return uni(*cuts)

def lid_rim():
    """Short ribs under the plate that drop inside the walls: keeps the lid centred and closed by friction."""
    inner = P["BASE_W"] / 2 - P["WALL"] - P["RIM_FIT"]
    t, h, L = P["RIM_T"], P["RIM_H"], P["RIM_LEN"]
    zc = BASE_H - h / 2
    c = inner - t / 2
    return [box(t, L, h, sx * c, 0, zc) for sx in (-1, 1)] + [box(L, t, h, 0, sy * c, zc) for sy in (-1, 1)]

# ════════════════════════════════════════════════════════════
# 1. BASE SHELL  (open-top box: UNO, DFPlayer, 2 speakers, motor hangs above UNO)
# ════════════════════════════════════════════════════════════
def build_base():
    W, D, H = P["BASE_W"], P["BASE_D"], BASE_H
    hw, hd = W / 2, D / 2
    FL = P["FLOOR"]
    body = uni(box(W, D, H, 0, 0, H / 2),
               *[cyl(7, 2, sx*45, sy*45, 1) for sx in (-1, 1) for sy in (-1, 1)])

    # cavity open to the top (the top plate is the lid)
    cutters = [box(W - 2*P["WALL"], D - 2*P["WALL"], H - FL + 1,
                   0, 0, FL + (H - FL + 1) / 2)]

    # speaker grilles: hex grid of Ø3 holes. Speaker 1 left wall (-X), speaker 2 right wall (+X)
    sp_z, R = P["SPK_Z"], P["SPK_GRILLE_R"]
    for iy in range(-4, 5):
        for iz in range(-4, 5):
            dy = iy * 5 + (2.5 if iz % 2 else 0)
            dz = iz * 4.4
            if np.hypot(dy, dz) <= R:
                cutters.append(cyl_x(1.5, 8, -hw, dy, sp_z + dz))
                cutters.append(cyl_x(1.5, 8, hw, dy, sp_z + dz))

    # wire slot, front wall (-Y): jumper wires to the outside breadboard
    cutters.append(box(P["WIRE_W"], 8, P["WIRE_H"], 0, -hd + 1.5, P["WIRE_Z"]))

    # USB-B + DC-jack slot, back wall (+Y); generous so either cable fits
    usb_z = P["FLOOR"] + P["UNO_STANDOFF"] + 1.6 + 5.5
    cutters.append(box(44, 8, 14, 0, hd - 1.5, usb_z))

    # thumb scoop: exposes the lid's front edge so a finger can lift it
    cutters.append(box(24, 6, 6, 0, -hd + 1, BASE_H - 2.5))

    # SD card slot through the front wall, in line with the DFPlayer socket
    d = dfp_geom()
    cutters.append(box(P["DFP_SD_W"], 8, P["DFP_SD_H"], P["DFP_CX"], -hd + 1.5, d["sd_z"]))

    body = diff(body, uni(*cutters))

    posts = []
    # UNO standoffs (M3, board holes)
    for bx, by in ((14.0, 2.5), (15.3, 50.7), (66.1, 7.6), (66.1, 35.5)):
        x, y = uno_to_world(bx, by)
        posts.append(cyl(3.5, P["UNO_STANDOFF"], x, y, FL + P["UNO_STANDOFF"] / 2))
    body = uni(body, *posts, *build_dfp_cradle(), *speaker_ribs(), *hinge_knuckles("base"))

    holes = [hinge_pin_hole()]
    for bx, by in ((14.0, 2.5), (15.3, 50.7), (66.1, 7.6), (66.1, 35.5)):
        x, y = uno_to_world(bx, by)
        holes.append(cyl(1.4, P["UNO_STANDOFF"] + 1, x, y, FL + P["UNO_STANDOFF"] / 2 + 0.5))
    return diff(body, uni(*holes))

# ════════════════════════════════════════════════════════════
# 2. TOP PLATE (lid): shaft, motor ears, RGB LED, pot
# ════════════════════════════════════════════════════════════
def build_plate():
    z0, z1 = BASE_H, PLATE_TOP
    plate = box(P["BASE_W"], P["BASE_D"], P["PLATE_H"], 0, 0, (z0 + z1) / 2)

    cut = [cyl(P["BOSS_R"] + 0.4, 12, 0, 0, z0 + 1.5)]            # motor boss/shaft
    for sx in (-1, 1):                                            # motor ears, M3
        ex, ey = sx * P["MOTOR_EAR_SPAN"] / 2, MOTOR_Y
        cut.append(cyl(1.7, 10, ex, ey, z0 + 1.5))
        cut.append(cyl(3.2, 1.6, ex, ey, z1 - 0.8))              # screw-head counterbore
    cut.append(cyl(3.7, 8, P["POT_X"], P["POT_Y"], z0 + 1.5))                    # potentiometer M7
    cut.append(cyl(2.6, 8, P["LED_X"], P["LED_Y"], z0 + 1.5))     # Ø5.2 RGB LED
    hd = P["BASE_D"] / 2
    for a, b in hinge_segments("base"):                            # clear the base knuckles
        cut.append(box(b - a + 0.8, 8, 8, (a + b) / 2, hd + 1.5 - 0.0 + 0.0, (z0 + z1) / 2))
    plate = uni(plate, *hinge_knuckles("lid"), *lid_rim())
    return diff(plate, uni(*cut, hinge_pin_hole()))

# ════════════════════════════════════════════════════════════
# stand-ins for real components (interference check only, not exported)
# ════════════════════════════════════════════════════════════
def references():
    z0 = BASE_H
    uno = box(53.4, 68.6, P["UNO_TOP_H"], 0, P["UNO_YEDGE"] - 34.3,
              P["FLOOR"] + P["UNO_STANDOFF"] + P["UNO_TOP_H"] / 2)
    motor = uni(cyl(P["MOTOR_BODY_R"], P["MOTOR_BODY_H"], 0, MOTOR_Y, z0 - P["MOTOR_BODY_H"] / 2),
                box(P["MOTOR_EAR_SPAN"] + 7, 7, 0.8, 0, MOTOR_Y, z0 - 0.4))
    boss = cyl(P["BOSS_R"], P["BOSS_H"], 0, 0, z0 + P["BOSS_H"] / 2)
    shaft = cyl(P["SHAFT_R"], P["SHAFT_L"], 0, 0, z0 + P["BOSS_H"] + P["SHAFT_L"] / 2) \
        .intersection(box(8, P["SHAFT_FLATS"], 10, 0, 0, z0 + 4))   # flats face ±Y, matching the D-hole in the figure STL
    hw, z = P["BASE_W"] / 2 - P["WALL"], P["SPK_Z"]
    spk = [box(P["SPK_T"], P["SPK_L"], P["SPK_W"], sx * (hw - P["SPK_T"] / 2), 0, z) for sx in (-1, 1)]
    d = dfp_geom()                                              # board + SD socket (socket sticks 2 above)
    dfp = uni(box(P["DFP_W"], P["DFP_D"], P["DFP_T"], P["DFP_CX"], (d["y0"] + d["y1"]) / 2, d["zb"] + P["DFP_T"] / 2),
              box(14, 15, 2.0, P["DFP_CX"], d["y0"] + 7.5 - 0.2, d["zb"] - 1.0))      # SD socket under the front edge
    # header bodies + pins up, plus the female jumper housings (14 mm) plugged onto them
    ph = P["DFP_PIN_UP"] - 6 + 14                               # body 2.5 + housing 14, from the board top
    pins = [box(2.5, P["DFP_D"], ph, P["DFP_CX"] + sx * (P["DFP_W"] / 2 - 1.25),
                (d["y0"] + d["y1"]) / 2, d["zt"] + ph / 2) for sx in (-1, 1)]
    pot = cyl(8, 14, P["POT_X"], P["POT_Y"], PLATE_TOP + 7)      # knob Ø16 x 14 above the plate
    led = cyl(3.2, 9, P["LED_X"], P["LED_Y"], PLATE_TOP + 4.5)   # RGB LED dome above the plate
    return dict(uno=uno, motor=motor, boss=boss, shaft=shaft, pot=pot, led=led, dfp=uni(dfp, *pins),
                spk_l=spk[0], spk_r=spk[1])

def vol(m):
    return 0.0 if m is None or len(m.faces) == 0 else abs(m.volume)

def interference(parts):
    ref = references()
    pairs = [("base", "uno"), ("base", "dfp"), ("base", "spk_l"), ("base", "spk_r"), ("plate", "spk_l"),
             ("plate", "spk_r"), ("base", "plate"), ("base", "motor"), ("plate", "motor"),
             ("plate", "boss"), ("figure", "base"), ("figure", "plate"), ("figure", "pot"), ("figure", "led"),
             ("figure", "shaft"), ("figure", "boss")]
    names = {k: v for k, v in (("base", parts.get("01_base_shell")), ("plate", parts.get("02_top_plate")),
                               ("figure", parts.get("figure"))) if v is not None}
    print("\ninterference (mm³, 0 = fits)")
    for a, b in pairs:
        if a not in names:
            continue
        A = names[a]
        B = ref[b] if b in ref else names[b]
        v = vol(A.intersection(B))
        print(f"  {a:10s} x {b:9s} {v:9.1f}" + ("" if v < 1 else "   <-- CHECK"))

def load_figure():
    """Your figure STL, moved so its motor D-hole sits on the shaft and its base 0.4 above the plate.
    Returns (full mesh for the interference check, simplified ~40k-face copy for the viewer).
    Neither is exported: print the original STL."""
    if not FIGURE_STL.exists():
        print("figure STL not found, skipped:", FIGURE_STL)
        return None, None
    m = trimesh.load(FIGURE_STL, force="mesh")
    m.apply_translation((-P["FIG_HOLE"][0], -P["FIG_HOLE"][1], TT_Z0 - m.bounds[0][2]))
    return m, m.simplify_quadric_decimation(face_count=40000)

# ════════════════════════════════════════════════════════════
def main():
    OUT.mkdir(exist_ok=True)
    for old in OUT.glob("*.stl"):
        old.unlink()

    items = [
        ("01_base_shell", build_base(), (47, 52, 60)),
        ("02_top_plate", build_plate(), (55, 60, 65)),
    ]

    report, scene_geoms, by_name = [], [], {}
    for name, mesh, color in items:
        m = clean(mesh)
        by_name[name] = m
        m.export(OUT / f"{name}.stl")
        ok = bool(m.is_watertight)
        report.append(dict(part=name, file=f"stl/{name}.stl", watertight=ok,
                           verts=len(m.vertices), faces=len(m.faces),
                           volume_mm3=round(m.volume, 1),
                           bbox=[round(v, 1) for v in m.bounds.flatten()]))
        print(f"{name:20s} watertight={ok}  faces={len(m.faces):6d}  vol={m.volume/1000:7.1f} cm3")
        g = m.copy()
        g.visual = trimesh.visual.ColorVisuals(g)
        g.visual.face_colors = np.tile(list(color) + [255], (len(g.faces), 1))
        scene_geoms.append(g)
    fig, fig_light = load_figure()
    if fig is not None:                                         # viewer + checks only, not exported as STL
        by_name["figure"] = fig
        g = fig_light.copy()
        g.visual = trimesh.visual.ColorVisuals(g)
        g.visual.face_colors = np.tile([184, 115, 51, 255], (len(g.faces), 1))
        scene_geoms.append(g)
    interference(by_name)

    trimesh.Scene(scene_geoms).export(HERE / "assembly.glb")
    (HERE / "report.json").write_text(json.dumps(report, indent=2, ensure_ascii=False))
    print("\nOK: stl/, assembly.glb, report.json written to", HERE)

if __name__ == "__main__":
    main()
