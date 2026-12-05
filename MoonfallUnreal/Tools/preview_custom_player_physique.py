"""Generate an orthographic SVG comparison from the actual round-tripped FBX.
Runs in background Blender after successful verification, not a gameplay render.
No packages or original character art are edited.
"""
import math
import json
import hashlib
from pathlib import Path
from html import escape
import bpy
import os

ROOT = Path(__file__).resolve().parents[1]
DIR = ROOT / "Saved/CustomPlayerArt"
ALLOWED_BODIES = ("SK_MF_CustomPlayerPhysiquePilot", "SK_MF_FantasyBody_Slender", "SK_MF_FantasyBody_Broad", "SK_MF_FantasyBody_Sturdy")
NAME = os.environ.get("MOONFALL_CUSTOM_BODY", ALLOWED_BODIES[0])
if NAME not in ALLOWED_BODIES:
    raise RuntimeError("Unknown custom body name: " + NAME)
IS_PILOT = NAME == ALLOWED_BODIES[0]
SUFFIX = "" if IS_PILOT else NAME.removeprefix("SK_MF_") + "_"
SOURCE = ROOT / "Art/Production/Rigs" / (NAME + ".gltf")
FBX = DIR / (NAME + ".fbx")
REPORT = DIR / ("roundtrip-report.json" if IS_PILOT else NAME + "-roundtrip-report.json")
DEST = DIR / (SUFFIX + "physique-comparison.svg")
NAMES = ("MF_PlayerUpperBody", "MF_PlayerCore", "MF_PlayerLegs", "MF_PlayerConditioning")

def run():
    if not bpy.app.background or not FBX.is_file() or not REPORT.is_file() or DEST.exists():
        raise RuntimeError("Require a verified FBX and a fresh output path.")
    evidence = json.loads(REPORT.read_text(encoding="utf-8"))
    if (evidence.get("status") != "passed"
            or evidence.get("source_sha256") != hashlib.sha256(SOURCE.read_bytes()).hexdigest()
            or evidence.get("fbx_sha256") != hashlib.sha256(FBX.read_bytes()).hexdigest()):
        raise RuntimeError("FBX round trip is not verified for this exact file.")
    bpy.ops.wm.read_factory_settings(use_empty=True)
    if "FINISHED" not in bpy.ops.import_scene.fbx(filepath=str(FBX)):
        raise RuntimeError("FBX import failed.")
    bodies = [o for o in bpy.context.scene.objects if o.type == "MESH"
              and o.data.shape_keys and all(n in o.data.shape_keys.key_blocks for n in NAMES)
              and any(m.type == "ARMATURE" for m in o.modifiers)]
    if len(bodies) != 1:
        raise RuntimeError("Expected one verified body.")
    mesh = bodies[0]
    keys = mesh.data.shape_keys
    basis = keys.reference_key
    world = mesh.matrix_world
    neutral = [world @ p.co for p in basis.data]
    deltas = [[world.to_3x3() @ (p.co-b.co) for p,b in zip(keys.key_blocks[n].data,basis.data)] for n in NAMES]
    mesh.data.calc_loop_triangles()
    triangles = [tuple(t.vertices) for t in mesh.data.loop_triangles]
    if len(neutral) != len(mesh.data.vertices) or not triangles:
        raise RuntimeError("Unexpected comparison geometry.")
    zmin = min(p.z for p in neutral)
    zmax = max(p.z for p in neutral)
    scale = 170.0  # Same metres-to-pixels scale for all body variants.
    # Draw actual deformed triangular surfaces, with fixed framing and depth
    # ordering. Color is a neutral illustrative shading, not game material.
    def cell(cx, cy, angle, weights, cell_scale=scale):
        pts = [p+sum((d[i]*w for d,w in zip(deltas,weights)), p*0.0) for i,p in enumerate(neutral)]
        s,c = math.sin(angle),math.cos(angle)
        projected = [(cx+(p.x*c-p.y*s)*cell_scale,cy-(p.z-zmin)*cell_scale,p.x*s+p.y*c) for p in pts]
        faces = sorted(triangles,key=lambda tri:sum(projected[i][2] for i in tri))
        out=[]
        for i,j,k in faces:
            a,b,d = pts[i],pts[j],pts[k]
            normal = (b-a).cross(d-a)
            if normal.length < 1e-10: continue
            normal.normalize()
            light = max(0.0,min(1.0,0.55+0.24*normal.z+0.18*(normal.x*s+normal.y*c)))
            gray = int(65+150*light)
            color = f"#{gray:02x}{min(255,gray+9):02x}{min(255,gray+17):02x}"
            xy = " ".join(f"{projected[v][0]:.2f},{projected[v][1]:.2f}" for v in (i,j,k))
            out.append(f'<polygon points="{xy}" fill="{color}" stroke="{color}" stroke-width="0.35"/>')
        return "\n".join(out)
    svg=['<svg xmlns="http://www.w3.org/2000/svg" width="1120" height="1230" viewBox="0 0 1120 1230">',
         '<rect width="1120" height="1230" fill="#151b25"/>',
         '<g font-family="Arial,sans-serif" fill="#eef1f6">',
         '<text x="30" y="38" font-size="24" font-weight="bold">Moonfall | Custom player physique</text>',
         '<text x="30" y="63" font-size="13" fill="#c6ced9">Actual FBX geometry, fixed scale. Neutral illustrative shading; not final game art.</text>']
    for col,(label,weight) in enumerate((("Starting",0.0),("Developed",0.5),("Fully developed",1.0))):
        cx=200+360*col
        svg.append(f'<text x="{cx}" y="96" text-anchor="middle" font-size="18">{escape(label)} ({int(weight*100)}%)</text>')
        for row,angle in enumerate((0.0,math.pi/2)):
            cy=435+370*row
            svg.append(f'<rect x="{cx-165}" y="{cy-329}" width="330" height="335" rx="8" fill="#202938"/>')
            svg.append(cell(cx,cy,angle,(weight,)*4))
    svg.append('<text x="30" y="834" font-size="13" fill="#c6ced9">Top: front projection. Bottom: side projection. All four morphs varied together.</text>')
    svg.append('<text x="30" y="878" font-size="20" font-weight="bold">Independent regional growth</text>')
    svg.append('<text x="30" y="900" font-size="13" fill="#c6ced9">Each panel activates just one morph at 100%, with the other three at zero.</text>')
    for i,label in enumerate(("Upper body", "Core", "Legs", "Conditioning")):
        cx=145+275*i
        weights=tuple(1.0 if j==i else 0.0 for j in range(4))
        svg.append(f'<text x="{cx}" y="930" text-anchor="middle" font-size="16">{escape(label)}</text>')
        svg.append(f'<rect x="{cx-125}" y="942" width="250" height="264" rx="8" fill="#202938"/>')
        svg.append(cell(cx,1196,0.0,weights,130.0))
    svg.extend(['</g></svg>'])
    DEST.write_text("\n".join(svg),encoding="utf-8")
    print("Actual FBX comparison generated:", DEST)

if __name__ == "__main__":
    run()
