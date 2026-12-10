"""Optional scenic streams and cascades for the all-province preview.

No swimming, river collision, erosion, or gameplay changes. The water
runs outside the walkable terrain until authored river banks exist.
"""
import math

MAP = "/Game/NorthernExpanse/Maps/NorthernExpansePreview"
TAG = "MoonfallReferenceStreams"
CENTERS = ((0,0),(-14000,13000),(0,13000),(0,26000),(-14000,26000),
           (-14000,39000),(0,39000),(-14000,52000),(0,52000))
LINKS = ((0,1),(0,2),(1,2),(1,4),(2,3),(2,4),(3,5),(3,6),
         (4,5),(5,7),(6,7),(6,8),(7,8))
# Local positions in cm. West of the two inland provinces, away from
# the entire authored road graph and existing water previews.
STREAMS = (
    (4, "Verdant brook", 240, ((-4600,-2200,30),(-4400,-1100,15),
                               (-4700,0,0),(-4500,1100,-30),(-4500,1450,-280))),
    (5, "Skyshard cascade", 190, ((-5000,-2300,300),(-4800,-1200,230),
                                   (-4900,-300,150),(-4700,300,75),(-4700,470,-550))),
)
MATERIAL = "/Game/MoonfallProduction/ReferenceScenery/M_ReferenceFlowingWater"
BANK_MATERIAL = "/Game/MoonfallProduction/ReferenceScenery/M_ReferenceStreamBank"


def road_distance(x, y, a, b):
    ax, ay = CENTERS[a]
    bx, by = CENTERS[b]
    dx, dy = bx-ax, by-ay
    t = max(0., min(1., ((x-ax)*dx+(y-ay)*dy)/(dx*dx+dy*dy)))
    return math.hypot(x-ax-t*dx, y-ay-t*dy)


def validate_catalog(source_dir=None):
    # Catch drift between editor layout constants and the C++ road graph.
    from pathlib import Path
    import re
    source = Path(source_dir) if source_dir else Path(__file__).resolve().parents[1]/"Source"/"MoonfallUnreal"
    layout = (source/"MoonfallNorthContinentLayout.h").read_text(encoding="utf-8")
    zones = (source/"MoonfallNorthZones.h").read_text(encoding="utf-8")
    center_block = layout.split("ContinentCenters[ZoneCount] = {",1)[1].split("};",1)[0]
    centers = tuple((int(x),int(y)) for x,y in re.findall(r"\{\s*(-?\d+)\s*,\s*(-?\d+)\s*\}",center_block))
    zone_block = zones.split("Zones[ZoneCount] = {",1)[1].split("};",1)[0]
    masks = re.findall(r'(?:\(1u<<\d+\)\|?)+',zone_block)
    assert centers == CENTERS and len(masks) == len(CENTERS)
    neighbors = [set(map(int,re.findall(r'1u<<(\d+)',mask))) for mask in masks]
    assert all(i in neighbors[j] for i,ns in enumerate(neighbors) for j in ns)
    assert tuple((i,j) for i,ns in enumerate(neighbors) for j in sorted(ns) if i<j) == LINKS
    return True


def validate():
    assert len(LINKS) == 13
    for zone, _, half_width, points in STREAMS:
        assert 100 <= half_width <= 300 and 2 <= len(points) <= 6
        cx, cy = CENTERS[zone]
        for a, b in zip(points, points[1:]):
            length = math.dist(a,b)
            assert 100 <= length <= 1500 and b[2] <= a[2]
            # Sample every <= 25 cm and conservatively reserve the width,
            # corner overlap and a further 25 cm between samples.
            samples = math.ceil(length/25)
            margin = half_width+180
            for i in range(samples+1):
                t = i/samples
                x, y = cx+a[0]+(b[0]-a[0])*t, cy+a[1]+(b[1]-a[1])*t
                assert all(abs(x-px) >= 3000+margin or abs(y-py) >= 3000+margin
                           for px, py in CENTERS)
                assert all(road_distance(x,y,u,v) >= 1400+margin for u,v in LINKS)
    return True


def bank_specs(a, b, half_width):
    """Two low banks following each section; visual only, not traversal."""
    dx, dy, dz = (b[j]-a[j] for j in range(3))
    horizontal = math.hypot(dx, dy)
    if horizontal < 100 or abs(dz) > horizontal:
        return ()  # no floating banks beside steep cascades
    side = (-dy/horizontal, dx/horizontal)
    middle = tuple((a[j]+b[j])/2 for j in range(3))
    return tuple((middle[0]+sign*side[0]*(half_width+30),
                  middle[1]+sign*side[1]*(half_width+30), middle[2]-45)
                 for sign in (-1,1))


def validate_banks():
    for _, _, width, points in STREAMS:
        for a,b in zip(points,points[1:]):
            for x,y,z in bank_specs(a,b,width):
                assert math.isfinite(z)
                assert abs(z-(a[2]+b[2])/2) <= 45
                assert math.isclose(math.hypot(x-(a[0]+b[0])/2,y-(a[1]+b[1])/2),width+30)
    return True


def run(with_banks=False):
    import unreal
    if not validate() or not validate_banks():
        raise RuntimeError("Invalid stream layout.")
    world = unreal.EditorLevelLibrary.get_editor_world()
    if not world or world.get_path_name().split(".")[0] != MAP:
        raise RuntimeError("Open only the isolated Northern Expanse preview.")
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    cls = getattr(unreal, "MoonfallNorthContinentActor", None)
    existing = actors.get_all_level_actors() if actors else []
    continents = [a for a in existing if cls is not None and isinstance(a, cls)]
    if len(continents) != 1:
        raise RuntimeError("Expected exactly one compiled continent actor.")
    continent = continents[0]
    if not all(continent.get_editor_property(k) for k in (
            "b_enable_reference_terrain", "b_expand_reference_terrain", "b_enable_all_province_terrain")):
        raise RuntimeError("Enable all-province terrain first.")
    rotation, scale = continent.get_actor_rotation(), continent.get_actor_scale3d()
    if any(abs(v)>0.01 for v in (rotation.pitch,rotation.yaw,rotation.roll)) or any(abs(v-1)>0.001 for v in (scale.x,scale.y,scale.z)):
        raise RuntimeError("Use an unrotated unit-scale continent.")
    tag = unreal.Name(TAG)
    if any(tag in a.get_editor_property("tags") for a in existing):
        raise RuntimeError("Streams already installed.")
    plane = unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Plane.Plane")
    material = unreal.EditorAssetLibrary.load_asset(MATERIAL)
    if plane is None or not isinstance(material, unreal.MaterialInterface):
        raise RuntimeError("Generate the flowing water material first.")
    bank_mesh = unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Cube.Cube") if with_banks else None
    bank_material = unreal.EditorAssetLibrary.load_asset(BANK_MATERIAL) if with_banks else None
    if with_banks and (bank_mesh is None or not isinstance(bank_material, unreal.MaterialInterface)):
        raise RuntimeError("Generate the bank material first.")
    created = []
    with unreal.ScopedEditorTransaction("Install reference streams"):
        try:
            for zone,label,half_width,points in STREAMS:
                center = continent.get_province_center_world_location(zone)
                for i,(a,b) in enumerate(zip(points,points[1:])):
                    dx,dy,dz = (b[j]-a[j] for j in range(3))
                    position = unreal.Vector(center.x+(a[0]+b[0])/2,
                                             center.y+(a[1]+b[1])/2,
                                             center.z-100+(a[2]+b[2])/2)
                    direction = unreal.Rotator(math.degrees(math.atan2(dz,math.hypot(dx,dy))),
                                               math.degrees(math.atan2(dy,dx)),0)
                    actor = actors.spawn_actor_from_class(unreal.StaticMeshActor,position,direction)
                    if actor is None:
                        raise RuntimeError("Could not spawn stream section.")
                    created.append(actor)
                    actor.set_actor_label(f"{label} {i+1}")
                    actor.set_editor_property("tags",[tag])
                    mesh = actor.get_editor_property("static_mesh_component")
                    mesh.set_static_mesh(plane)
                    mesh.set_material(0,material)
                    mesh.set_collision_profile_name("NoCollision")
                    mesh.set_editor_property("cast_shadow",False)
                    mesh.set_can_ever_affect_navigation(False)
                    actor.set_actor_scale3d(unreal.Vector((math.dist(a,b)+60)/100,half_width/50,1))
                    if with_banks:
                        for side, (x,y,z) in enumerate(bank_specs(a,b,half_width)):
                            bank = actors.spawn_actor_from_class(unreal.StaticMeshActor,
                                unreal.Vector(center.x+x,center.y+y,center.z-100+z),direction)
                            if bank is None:
                                raise RuntimeError("Could not spawn stream bank.")
                            created.append(bank)
                            bank.set_actor_label(f"{label} bank {i+1}-{side+1}")
                            bank.set_editor_property("tags",[tag])
                            bm=bank.get_editor_property("static_mesh_component")
                            bm.set_static_mesh(bank_mesh)
                            bm.set_material(0,bank_material)
                            bm.set_collision_profile_name("NoCollision")
                            bm.set_can_ever_affect_navigation(False)
                            bank.set_actor_scale3d(unreal.Vector((math.dist(a,b)+60)/100,0.9,0.8))
        except Exception:
            for actor in reversed(created):
                actors.destroy_actor(actor)
            raise
    unreal.log("Eight scenic stream/cascade sections placed. Review manually before saving.")


if __name__ == "__main__":
    run()
