"""Render a fixed-scale pose comparison from the verified animated FBX files.
The SVG is a geometry review sheet, not a game screenshot or final art.
"""
import hashlib
import json
import math
from pathlib import Path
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
DEST = DIR / (SUFFIX + "animated-physique-comparison.svg")
NAMES = ("MF_PlayerUpperBody", "MF_PlayerCore", "MF_PlayerLegs", "MF_PlayerConditioning")
CLIPS = ("Idle", "Walk", "Run", "Fall", "Swim")

def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def run():
    if not bpy.app.background or DEST.exists():
        raise RuntimeError("Require background Blender and a fresh output path.")
    body = json.loads((DIR / ("roundtrip-report.json" if IS_PILOT else NAME + "-roundtrip-report.json")).read_text(encoding="utf-8"))
    motion = json.loads((DIR / (SUFFIX + "locomotion-report.json")).read_text(encoding="utf-8"))
    if (body.get("status") != "passed" or motion.get("status") != "passed"
            or body.get("source_sha256") != digest(SOURCE)
            or body.get("fbx_sha256") != digest(DIR / (NAME + ".fbx"))
            or motion.get("body_sha256") != body.get("fbx_sha256")
            or set(motion.get("clips", {})) != set(CLIPS)):
        raise RuntimeError("Require verified matching body and motion evidence.")
    for label in CLIPS:
        clip = motion["clips"][label]
        if (clip.get("sha256") != digest(DIR / ("AN_MF_CustomPlayer_" + SUFFIX + label + ".fbx"))
                or clip.get("animated_body", {}).get("triangle_samples") != 37360):
            raise RuntimeError("Missing current animated body verification: " + label)

    # Fixed physical scale and camera angles across every pose and growth level.
    scale = 150.0
    svg = ['<svg xmlns="http://www.w3.org/2000/svg" width="1120" height="1690" viewBox="0 0 1120 1690">',
           '<rect width="1120" height="1690" fill="#151b25"/>',
           '<g font-family="Arial,sans-serif" fill="#eef1f6">',
           '<text x="30" y="36" font-size="24" font-weight="bold">Moonfall | Animated physique review</text>',
           '<text x="30" y="60" font-size="13">Actual evaluated FBX skin and morphs at quarter-cycle poses. Fixed scale; prototype geometry, not gameplay.</text>']
    for col, label in enumerate(("Starting • front", "Developed • front", "Starting • side", "Developed • side")):
        svg.append(f'<text x="{170+270*col}" y="93" text-anchor="middle" font-size="16">{label}</text>')
    for row, label in enumerate(CLIPS):
        bpy.ops.wm.read_factory_settings(use_empty=True)
        path = DIR / ("AN_MF_CustomPlayer_" + SUFFIX + label + ".fbx")
        if "FINISHED" not in bpy.ops.import_scene.fbx(filepath=str(path), use_anim=True):
            raise RuntimeError("Animation preview import failed: " + label)
        rigs = [o for o in bpy.context.scene.objects if o.type == "ARMATURE"]
        meshes = [o for o in bpy.context.scene.objects if o.type == "MESH" and
                  o.data.shape_keys and all(n in o.data.shape_keys.key_blocks for n in NAMES)]
        if len(rigs) != 1 or len(meshes) != 1:
            raise RuntimeError("Expected animated pilot mesh and rig.")
        rig, mesh = rigs[0], meshes[0]
        if not any(m.type == "ARMATURE" and m.object == rig for m in mesh.modifiers):
            raise RuntimeError("Pilot preview is not skinned.")
        if not rig.animation_data or not rig.animation_data.action:
            raise RuntimeError("Pilot preview missing animation.")
        start, end = (round(x) for x in rig.animation_data.action.frame_range)
        if end-start != motion["clips"][label]["frames"]:
            raise RuntimeError("Pilot preview clip duration mismatch.")
        bpy.context.scene.frame_set(start + round((end-start)/4))
        mesh.data.calc_loop_triangles()
        faces = [tuple(f.vertices) for f in mesh.data.loop_triangles]
        if len(faces) != 3736:
            raise RuntimeError("Unexpected animated pilot topology.")
        def evaluated_points(weight):
            for name in NAMES:
                mesh.data.shape_keys.key_blocks[name].value = weight
            bpy.context.view_layer.update()
            obj = mesh.evaluated_get(bpy.context.evaluated_depsgraph_get())
            data = obj.to_mesh()
            try:
                points = [obj.matrix_world @ v.co for v in data.vertices]
                if len(points) != len(mesh.data.vertices) or any(not math.isfinite(x) for p in points for x in p):
                    raise RuntimeError("Invalid animated preview geometry.")
                return points
            finally:
                obj.to_mesh_clear()
        neutral, grown = evaluated_points(0.0), evaluated_points(1.0)
        if max((a-b).length for a,b in zip(neutral,grown)) <= 0.0001:
            raise RuntimeError("No visible physique morph in animated preview.")
        zmin = min(p.z for p in neutral)
        top = 105+310*row
        svg.append(f'<text x="18" y="{top+18}" font-size="13" fill="#c6ced9">{label}</text>')
        for col,(pts,angle) in enumerate(((neutral,0.0),(grown,0.0),(neutral,math.pi/2),(grown,math.pi/2))):
            cx, cy = 170+270*col, top+290
            svg.append(f'<rect x="{cx-125}" y="{top+24}" width="250" height="278" rx="8" fill="#202938"/>')
            s,c = math.sin(angle),math.cos(angle)
            projected = [(cx+(p.x*c-p.y*s)*scale,cy-(p.z-zmin)*scale,p.x*s+p.y*c) for p in pts]
            svg.append(f'<g clip-path="url(#panel{row}_{col})"><defs><clipPath id="panel{row}_{col}"><rect x="{cx-125}" y="{top+24}" width="250" height="278" rx="8"/></clipPath></defs>')
            for i,j,k in sorted(faces,key=lambda f:sum(projected[v][2] for v in f)):
                a,b,d = pts[i],pts[j],pts[k]
                normal = (b-a).cross(d-a)
                if normal.length <= 1e-10:
                    continue
                normal.normalize()
                light = max(0.0,min(1.0,0.55+0.24*normal.z+0.18*(normal.x*s+normal.y*c)))
                gray = int(65+150*light)
                color = f"#{gray:02x}{min(255,gray+9):02x}{min(255,gray+17):02x}"
                xy = " ".join(f"{projected[v][0]:.2f},{projected[v][1]:.2f}" for v in (i,j,k))
                svg.append(f'<polygon points="{xy}" fill="{color}" stroke="{color}" stroke-width="0.35"/>')
            svg.append("</g>")
    svg.extend(["</g></svg>"])
    DEST.write_text("\n".join(svg),encoding="utf-8")
    print("Animated physique review generated:", DEST)

if __name__ == "__main__":
    run()
