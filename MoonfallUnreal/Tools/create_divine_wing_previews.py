"""Generate standalone stylized wing OBJ geometry; import in UE5 editor.

Each mesh is a bilateral pair, facing +X in Unreal, with its origin at the
back attachment. No character assets are touched. Generated OBJ files are
intermediate source assets; imported meshes remain opt-in preview assets.
"""
from pathlib import Path
import math
import tempfile

PACKAGE = "/Game/MoonfallProduction/DivineBosses/Ornaments"
# name, half span cm, rise cm, swept-back cm, number of tapered vanes
PROFILES = (
    ("SM_MF_Z_Wings", 190, 145, 65, 6),
    ("SM_MF_Nyra_Wings", 175, 170, 45, 8),
    ("SM_MF_Morvella_Wings", 165, 125, 85, 5),
    ("SM_MF_Dom_Wings", 220, 185, 90, 7),
)

def geometry(span, rise, sweep, count, sides=(-1, 1), outer_only=False, core_only=False):
    if outer_only and core_only:
        raise ValueError("Conflicting wing geometry modes")
    if count < 2 or not sides or any(side not in (-1, 1) for side in sides):
        raise ValueError("Invalid vane count or side")
    if len(set(sides)) != len(sides) or any(not math.isfinite(x) or x <= 0 for x in (span, rise, sweep)):
        raise ValueError("Invalid wing dimensions or duplicate side")
    vertices, faces = [], []
    for side in sides:
        for index in (range(1) if outer_only else range(1, count) if core_only else range(count)):
            t = index / (count - 1)
            reach = span * (1.0 - 0.32 * t)
            tip = (-sweep * (0.55 + 0.45*t), side*reach, rise*(1.0-1.5*t))
            root = (0.0, side*(8+20*t), 28-45*t)
            mid = tuple(a + .50*(b-a) for a,b in zip(root,tip))
            width = 12 + 8*(1-t)
            # Eight-vertex tapered solid, closed on both sides. Coordinates
            # use UE centimeters; OBJ export converts to right-handed Y-up.
            points = [root, (mid[0],mid[1],mid[2]+width), tip,
                      (mid[0],mid[1],mid[2]-width)]
            if outer_only:
                points = [tuple(a-b for a,b in zip(point,root)) for point in points]
            start = len(vertices)+1
            for x,y,z in points:
                vertices.append((x+3,y,z))
            for x,y,z in points:
                vertices.append((x-3,y,z))
            local = [(0,2,1),(0,3,2),(4,5,6),(4,6,7)]
            for i in range(4):
                j=(i+1)%4
                local.extend(((i,j,j+4),(i,j+4,i+4)))
            # Correct triangle orientation for mirrored wing.
            for face in local:
                indices=tuple(start+i for i in face)
                faces.append(indices if side==1 else indices[::-1])
    return vertices, faces

def write_obj(path, vertices, faces):
    with path.open("w", encoding="ascii") as out:
        out.write("# Moonfall isolated divine wing preview\n")
        for x,y,z in vertices:
            out.write("v %.6f %.6f %.6f\n" % (x,z,-y))
        for a,b,c in faces:
            out.write("f %d %d %d\n" % (a,b,c))

def validate(vertices, faces):
    if not vertices or not faces:
        raise ValueError("Empty wing geometry")
    if any(len(v) != 3 or any(not math.isfinite(x) for x in v) for v in vertices):
        raise ValueError("Nonfinite wing vertex")
    edges={}
    oriented={}
    for face in faces:
        if len(set(face))!=3 or any(i<1 or i>len(vertices) for i in face):
            raise ValueError("Invalid face")
        a,b,c=(vertices[i-1] for i in face)
        u=tuple(y-x for x,y in zip(a,b))
        v=tuple(y-x for x,y in zip(a,c))
        cross=(u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0])
        if sum(x*x for x in cross)<1e-10:
            raise ValueError("Degenerate triangle")
        for x,y in zip(face,face[1:]+face[:1]):
            key=tuple(sorted((x,y)))
            edges[key]=edges.get(key,0)+1
            oriented[key]=oriented.get(key,0)+(1 if x<y else -1)
    if any(n!=2 for n in edges.values()) or any(oriented.values()):
        raise ValueError("Open or nonmanifold vane")

def main():
    import unreal
    assets=unreal.EditorAssetLibrary
    tools=unreal.AssetToolsHelpers.get_asset_tools()
    assets.make_directory(PACKAGE)
    with tempfile.TemporaryDirectory(prefix="moonfall_wings_") as folder:
        variants = [(name+suffix, span, rise, sweep, count, sides)
                    for name,span,rise,sweep,count in PROFILES
                    for suffix,sides in (("",(-1,1)),("_L",(-1,)),("_R",(1,)),
                                         ("_FeatherL",(-1,)),("_FeatherR",(1,)),
                                         ("_CoreL",(-1,)),("_CoreR",(1,)))]
        for name,span,rise,sweep,count,sides in variants:
            target=PACKAGE+"/"+name
            if assets.does_asset_exist(target):
                unreal.log("Preserving existing wing asset: "+target)
                continue
            vertices,faces=geometry(span,rise,sweep,count,sides,outer_only="_Feather" in name,
                                    core_only="_Core" in name)
            validate(vertices,faces)
            source=Path(folder)/(name+".obj")
            write_obj(source,vertices,faces)
            task=unreal.AssetImportTask()
            task.set_editor_property("filename",str(source))
            task.set_editor_property("destination_path",PACKAGE)
            task.set_editor_property("destination_name",name)
            task.set_editor_property("automated",True)
            task.set_editor_property("replace_existing",False)
            task.set_editor_property("save",False)
            tools.import_asset_tasks([task])
            mesh=assets.load_asset(target)
            if not isinstance(mesh,unreal.StaticMesh):
                raise RuntimeError("Import did not produce expected mesh: "+target)
            if not assets.save_loaded_asset(mesh):
                raise RuntimeError("Save failed: "+target)
            unreal.log("Wing preview imported: "+target)
    unreal.log("Inspect orientation, scale, materials and attachment fit before activation.")

if __name__=="__main__":
    main()
