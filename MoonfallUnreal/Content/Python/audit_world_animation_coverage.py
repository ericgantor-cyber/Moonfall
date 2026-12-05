"""Read-only UE5 editor preflight. Source art is not evidence of in-game binding."""
from pathlib import Path
import json
import unreal

PROJECT=Path(unreal.Paths.project_dir()).resolve()
RIGS=PROJECT/"Art"/"Production"/"Rigs"
DEST="/Game/MoonfallProduction/Rigs"

def source_variants():
    manifest=json.loads((RIGS/"world_motion_manifest.json").read_text())
    names=[entry["variant"] for entry in manifest["assets"]]
    creatures=json.loads((RIGS/"creature_motion_manifest.json").read_text())
    names.extend(entry["file"] for entry in creatures["assets"])
    names.append("SK_MF_DivineMotionPreview.gltf")
    names+=["SK_MF_FirstlightCivilian_ExpandedMotion.gltf",
            "SK_MF_FirstlightMerchant_ExpandedMotion.gltf",
            "SK_MF_FirstlightQuestkeeper_ExpandedMotion.gltf",
            "SK_MF_ArcaneSheepChef.gltf"]
    for name in names:
        if Path(name).name!=name or not name.startswith("SK_MF_") or not name.endswith(".gltf"):
            raise ValueError("Unexpected source filename")
        doc=json.loads((RIGS/name).read_text())
        variant=Path(name).stem.removeprefix("SK_MF_")
        yield variant,[clip["name"] for clip in doc["animations"]]

def run():
    if not (PROJECT/"MoonfallUnreal.uproject").is_file():
        raise RuntimeError("Open MoonfallUnreal.")
    lib=unreal.EditorAssetLibrary
    def load(path):
        return lib.load_asset(path) if lib.does_asset_exist(path) else None
    results=[]
    for variant,clips in source_variants():
        folder=DEST+"/"+variant
        mesh=load(folder+"/SK_MF_"+variant)
        skeleton=mesh.get_editor_property("skeleton") if isinstance(mesh,unreal.SkeletalMesh) else None
        row={"variant":variant,"source_clips":len(clips),"skeletal_mesh_imported":skeleton is not None,
             "compatible_sequences":0,"missing_or_invalid":[],"runtime_binding":"not audited"}
        for clip in clips:
            seq=load(folder+"/A_MF_"+variant+"_"+clip)
            valid=(skeleton is not None and isinstance(seq,unreal.AnimSequence)
                   and seq.get_editor_property("skeleton")==skeleton
                   and not seq.get_editor_property("enable_root_motion"))
            if valid:
                row["compatible_sequences"]+=1
            else:
                row["missing_or_invalid"].append(clip)
        results.append(row)
        unreal.log(json.dumps(row))
    unreal.log("Coverage: %d/%d compatible sequences across %d source variants." %
               (sum(r["compatible_sequences"] for r in results),sum(r["source_clips"] for r in results),len(results)))
    unreal.log("Does not verify runtime actor assignments, animation graphs, native playback, or cooked Windows builds.")
    return results

if __name__=="__main__":
    run()
