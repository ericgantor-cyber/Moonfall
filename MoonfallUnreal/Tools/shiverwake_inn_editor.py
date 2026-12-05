"""Idempotently install the two Shiverwake inns in the isolated preview."""
import unreal

LEVEL_PATH = "/Game/NorthernExpanse/Maps/NorthernExpansePreview"
TAG = "NorthExpansePreviewInn"
SHIVERWAKE_INNS = (
    ("inn_shiverwake_anchor", "The Frosted Anchor", "Garrick Salt", (-950.0, 450.0, 60.0)),
    ("inn_shiverwake_moon", "The Moonlit Sail", "Isolde Tide", (950.0, 450.0, 60.0)),
)

def install_shiverwake_inns(actors, npc_class):
    world = unreal.EditorLevelLibrary.get_editor_world()
    if world is None or world.get_path_name().split(".")[0] != LEVEL_PATH:
        raise RuntimeError("Open the isolated Northern preview only")
    settings = world.get_world_settings()
    if settings is None or "MoonfallNorthPreviewGameMode" not in str(settings.get_editor_property("default_game_mode")):
        raise RuntimeError("Refusing to modify a non-preview world")
    if actors is None or npc_class is None:
        raise RuntimeError("Compile the native NPC class first")
    all_actors = list(actors.get_all_level_actors())
    labels = {}
    ids = {}
    for actor in all_actors:
        labels.setdefault(actor.get_actor_label(), []).append(actor)
        if isinstance(actor, npc_class):
            ids.setdefault(str(actor.get_editor_property("resident_id")).lower(), []).append(actor)
    cube = unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Cube.Cube")
    if cube is None:
        raise RuntimeError("Missing basic cube mesh")
    cook_names = {"inn_shiverwake_anchor": "Maren Salt", "inn_shiverwake_moon": "Eamon Tide"}
    maid_names = {"inn_shiverwake_anchor": ("Lysa Salt", "Mira Bay", "Nell Harbor"),
                  "inn_shiverwake_moon": ("Oona Tide", "Petra Sail", "Rhea Moon")}
    maid_sites = {}
    for inn_id, name, _, pos in SHIVERWAKE_INNS:
        # Positions are inside the dry island pad, clear of keeper/cook stations.
        x, y, z = pos
        inward = 1 if x < 0 else -1
        for index, (dx, dy) in enumerate(((0,-230),(230,-230),(230,230))):
            maid_id = inn_id + "_maid_" + str(index+1)
            maid_pos = (x+inward*dx,y+dy,z)
            label = name + " maid " + str(index+1)
            existing = ids.get(maid_id, [])
            if len(existing) > 1:
                raise RuntimeError("Duplicate maid: " + maid_id)
            if existing:
                p = existing[0].get_actor_location()
                if (str(existing[0].get_editor_property("social_role")).lower() != "maid" or
                        (p.x-maid_pos[0])**2+(p.y-maid_pos[1])**2+(p.z-maid_pos[2])**2 > 100):
                    raise RuntimeError("Customized maid preserved: " + maid_id)
            else:
                if labels.get(label):
                    raise RuntimeError("Conflicting maid label: " + label)
                for other in all_actors:
                    if isinstance(other, npc_class):
                        p = other.get_actor_location()
                        if (p.x-maid_pos[0])**2+(p.y-maid_pos[1])**2+(p.z-maid_pos[2])**2 < 160**2:
                            raise RuntimeError("Authored NPC too close to maid: " + label)
            maid_sites.setdefault(inn_id, []).append((maid_id,label,maid_names[inn_id][index],maid_pos))
    guest_names = {"inn_shiverwake_anchor": ("Soren Gull", "Mara Harbor", "Finn Salt"),
                   "inn_shiverwake_moon": ("Iona Sail", "Drew Tide", "Bryn Coast")}
    guest_sites = {}
    for inn_id, name, _, pos in SHIVERWAKE_INNS:
        x, y, z = pos
        inward = 1 if x < 0 else -1
        for index, dy in enumerate((-230,0,230)):
            guest_id = inn_id + "_guest_" + str(index+1)
            guest_pos = (x+inward*460,y+dy,z)
            label = name + " guest " + str(index+1)
            existing = ids.get(guest_id, [])
            if len(existing) > 1:
                raise RuntimeError("Duplicate guest: " + guest_id)
            if existing:
                p = existing[0].get_actor_location()
                if (str(existing[0].get_editor_property("social_role")).lower() != "guest" or
                        (p.x-guest_pos[0])**2+(p.y-guest_pos[1])**2+(p.z-guest_pos[2])**2 > 100):
                    raise RuntimeError("Customized guest preserved: " + guest_id)
            else:
                if labels.get(label):
                    raise RuntimeError("Conflicting guest label: " + label)
                for other in all_actors:
                    if isinstance(other, npc_class):
                        p = other.get_actor_location()
                        if (p.x-guest_pos[0])**2+(p.y-guest_pos[1])**2+(p.z-guest_pos[2])**2 < 160**2:
                            raise RuntimeError("Authored NPC too close to guest: " + label)
            guest_sites.setdefault(inn_id, []).append((guest_id,label,guest_names[inn_id][index],guest_pos))
    planned = []
    for inn_id, name, _, pos in SHIVERWAKE_INNS:
        cook_id = inn_id + "_cook"
        cook_pos = (pos[0], pos[1]+230.0, pos[2])
        occupants = ids.get(cook_id, [])
        if len(occupants) > 1:
            raise RuntimeError("Duplicate cook: " + cook_id)
        if occupants:
            cook = occupants[0]
            p = cook.get_actor_location()
            if (str(cook.get_editor_property("social_role")).lower() != "cook" or
                    (p.x-cook_pos[0])**2+(p.y-cook_pos[1])**2+(p.z-cook_pos[2])**2 > 100):
                raise RuntimeError("Customized cook preserved: " + cook_id)
        else:
            if labels.get(name + " cook"):
                raise RuntimeError("Conflicting cook label: " + name)
            for other in all_actors:
                if isinstance(other, npc_class):
                    p = other.get_actor_location()
                    if (p.x-cook_pos[0])**2+(p.y-cook_pos[1])**2+(p.z-cook_pos[2])**2 < 160**2:
                        raise RuntimeError("Authored NPC too close to cook: " + name)

    for inn_id, name, keeper_name, pos in SHIVERWAKE_INNS:
        occupants = ids.get(inn_id.lower(), [])
        if len(occupants) > 1:
            raise RuntimeError("Duplicate resident: " + inn_id)
        existing = occupants[0] if occupants else None
        if existing is not None:
            p = existing.get_actor_location()
            if (existing.get_actor_label() != name or
                    str(existing.get_editor_property("social_role")).lower() != "innkeeper" or
                    (p.x-pos[0])**2+(p.y-pos[1])**2+(p.z-pos[2])**2 > 100):
                raise RuntimeError("Customized innkeeper preserved: " + inn_id)
        elif labels.get(name):
            raise RuntimeError("Conflicting authored actor: " + name)
        if existing is None:
            for other in all_actors:
                if isinstance(other, npc_class):
                    p = other.get_actor_location()
                    if (p.x-pos[0])**2+(p.y-pos[1])**2+(p.z-pos[2])**2 < 160**2:
                        raise RuntimeError("Authored NPC too close to " + name)
        planned.append((inn_id,name,keeper_name,pos,existing))
    created = []
    def spawn(cls, pos, label):
        actor = actors.spawn_actor_from_class(cls, unreal.Vector(*pos), unreal.Rotator(0,0,0))
        if actor is None:
            raise RuntimeError("Could not create " + label)
        created.append(actor)
        actor.set_actor_label(label)
        actor.set_editor_property("tags", [unreal.Name(TAG)])
        return actor
    try:
        for inn_id,name,keeper_name,pos,existing in planned:
            x,y,z = pos
            if existing is None:
                keeper = spawn(npc_class,pos,name)
                keeper.set_editor_property("resident_id", unreal.Name(inn_id))
                keeper.set_editor_property("display_name", unreal.Text(keeper_name))
                keeper.set_editor_property("settlement_id", unreal.Name(inn_id))
                keeper.set_editor_property("social_role", unreal.Name("Innkeeper"))
                keeper.set_editor_property("greeting", unreal.Text("Welcome to " + name + ". Take a seat and warm yourself."))
                if str(keeper.get_editor_property("resident_id")).lower() != inn_id:
                    raise RuntimeError("Resident ID not retained")
            cook_id = inn_id + "_cook"
            if not ids.get(cook_id):
                cook = spawn(npc_class,(x,y+230.0,z),name + " cook")
                cook.set_editor_property("resident_id", unreal.Name(cook_id))
                cook.set_editor_property("display_name", unreal.Text(cook_names[inn_id]))
                cook.set_editor_property("settlement_id", unreal.Name(inn_id))
                cook.set_editor_property("social_role", unreal.Name("Cook"))
                cook.set_editor_property("greeting", unreal.Text("Fresh fish and hot stew from the kitchen."))
                if str(cook.get_editor_property("resident_id")).lower() != cook_id:
                    raise RuntimeError("Cook ID not retained")
            for maid_id, label, display_name, maid_pos in maid_sites[inn_id]:
                if ids.get(maid_id):
                    continue
                maid = spawn(npc_class,maid_pos,label)
                maid.set_editor_property("resident_id", unreal.Name(maid_id))
                maid.set_editor_property("display_name", unreal.Text(display_name))
                maid.set_editor_property("settlement_id", unreal.Name(inn_id))
                maid.set_editor_property("social_role", unreal.Name("Maid"))
                maid.set_editor_property("greeting", unreal.Text("The guest rooms and tables will be ready for you."))
                if str(maid.get_editor_property("resident_id")).lower() != maid_id:
                    raise RuntimeError("Maid ID not retained")
            for guest_id, label, display_name, guest_pos in guest_sites[inn_id]:
                if ids.get(guest_id):
                    continue
                guest = spawn(npc_class,guest_pos,label)
                guest.set_editor_property("resident_id", unreal.Name(guest_id))
                guest.set_editor_property("display_name", unreal.Text(display_name))
                guest.set_editor_property("settlement_id", unreal.Name(inn_id))
                guest.set_editor_property("social_role", unreal.Name("Guest"))
                guest.set_editor_property("greeting", unreal.Text("I am waiting for the ferry. The hearth here is a welcome sight."))
                if str(guest.get_editor_property("resident_id")).lower() != guest_id:
                    raise RuntimeError("Guest ID not retained")
            sign_label = name + " sign"
            if not labels.get(sign_label):
                sign = spawn(unreal.TextRenderActor,(x,y,280),sign_label)
                sign.get_editor_property("text_render").set_text(unreal.Text(name))
                sign.set_actor_enable_collision(False)
            # Open, nonblocking shelter silhouettes; do not replace authored decoration.
            for part, at, scale in (
                ("roof",(x,y,330),(3.6,2.6,.18)),
                ("left post",(x-155,y+100,165),(.16,.16,3.3)),
                ("right post",(x+155,y+100,165),(.16,.16,3.3)),
                ("bar base",(x,y-145,45),(2.8,.55,.9)),
                ("bar top",(x,y-145,94),(3,.75,.08)),
                ("kitchen base",(x,y+360,42),(.6,1.15,.84)),
                ("kitchen worktop",(x,y+360,88),(.75,1.3,.08)),

            ):
                label = name + " " + part
                if labels.get(label):
                    continue
                prop = spawn(unreal.StaticMeshActor,at,label)
                prop.get_editor_property("static_mesh_component").set_static_mesh(cube)
                prop.set_actor_scale3d(unreal.Vector(*scale))
                prop.set_actor_enable_collision(False)
        return len(created)
    except Exception:
        for actor in reversed(created):
            actors.destroy_actor(actor)
        raise
