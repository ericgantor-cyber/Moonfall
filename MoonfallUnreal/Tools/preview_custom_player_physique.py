"""Generate an orthographic SVG comparison from the actual round-tripped FBX.
Runs in background Blender after successful verification, not a gameplay render.
No packages or original character art are edited.
"""
import math
import json
from pathlib import Path
from html import escape
import bpy

ROOT = Path(__file__).resolve().parents[1]
DIR = ROOT / "Saved/CustomPlayerArt"
FBX = DIR / "SK_MF_CustomPlayerPhysiquePilot.fbx"
REPORT = DIR / "roundtrip-report.json"
DEST = DIR / "physique-comparison.svg"
NAMES = ("MF_PlayerUpperBody", "MF_PlayerCore", "MF_PlayerLegs", "MF_PlayerConditioning")

def run():
    if not bpy.app.background or not FBX.is_file() or not REPORT.is_file() or DEST.exists():
        raise RuntimeError("Require a verified FBX and a fresh output path.")
    if json.loads(REPORT.read_text())["status"] != "passed":
        raise RuntimeError("FBX round trip is not verified.")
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
    scale = 328.0 / (zmax-zmin)
    # Draw actual deformed triangular surfaces, with fixed framing and depth
    # ordering. Color is a neutral illustrative shading, not game material.
    def cell(cx, cy, angle, weight):
        pts = [p+sum((d[i]*weight for d in deltas), p*0.0) for i,p in enumerate(neutral)]
        s,c = math.sin(angle),math.cos(angle)
        projected = [(cx+(p.x*c-p.y*s)*scale,cy-(p.z-zmin)*scale,p.x*s+p.y*c) for p in pts]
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
    svg=['<svg xmlns="http://www.w3.org/2000/svg" width="1120" height="850" viewBox="0 0 1120 850">',
         '<rect width="1120" height="850" fill="#151b25"/>',
         '<g font-family="Arial,sans-serif" fill="#eef1f6">',
         '<text x="30" y="38" font-size="24" font-weight="bold">Moonfall | Custom player physique pilot</text>',
         '<text x="30" y="63" font-size="13" fill="#c6ced9">Actual FBX geometry, fixed scale. Neutral illustrative shading; not final game art.</text>']
    for col,(label,weight) in enumerate((("Starting",0.0),("Developed",0.5),("Fully developed",1.0))):
        cx=200+360*col
        svg.append(f'<text x="{cx}" y="96" text-anchor="middle" font-size="18">{escape(label)} ({int(weight*100)}%)</text>')
        for row,angle in enumerate((0.0,math.pi/2)):
            cy=435+370*row
            svg.append(f'<rect x="{cx-165}" y="{cy-329}" width="330" height="335" rx="8" fill="#202938"/>')
            svg.append(cell(cx,cy,angle,weight))
    svg.extend(['<text x="30" y="834" font-size="13" fill="#c6ced9">Top: front projection. Bottom: side projection. All four morphs varied together for comparison only.</text>','</g></svg>'])
    DEST.write_text("\n".join(svg),encoding="utf-8")
    print("Actual FBX comparison generated:", DEST)

if __name__ == "__main__":
    run()
