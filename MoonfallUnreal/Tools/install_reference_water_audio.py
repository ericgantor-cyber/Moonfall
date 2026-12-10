"""Optional two-source spatial audio for the isolated scenic water preview."""
from install_reference_streams import STREAMS, MAP, TAG as STREAM_TAG
from install_reference_ambience import PACKAGE
import math

TAG = "MoonfallReferenceWaterAudio"
# One emitter per water feature, near its downstream cascade.
PROFILES = ((4, "Verdant brook audio", "Verdant", 350, 2200, 0.22),
            (5, "Skyshard waterfall audio", "Skyshard", 500, 3000, 0.28))


# Optional obstruction response. Simple collision keeps the trace cost bounded.
OCCLUSION = (
    (4, 1800.0, 0.48, 0.35),
    (5, 1200.0, 0.40, 0.45),
)

def occlusion_settings(zone):
    for z, lowpass, gain, transition in OCCLUSION:
        if zone == z:
            return lowpass, gain, transition
    raise ValueError("Unknown water audio zone")


def validate():
    assert len(PROFILES) == len(STREAMS) == 2
    for (zone, _, _, inner, falloff, volume), stream in zip(PROFILES, STREAMS):
        assert zone == stream[0] and 0 < inner < falloff <= 3000
        assert 0 < volume <= 0.3
        assert all(math.isfinite(v) for v in stream[3][-1])
    assert tuple(p[0] for p in OCCLUSION) == tuple(p[0] for p in PROFILES)
    for zone, lowpass, gain, transition in OCCLUSION:
        assert 800 <= lowpass <= 4000 and 0.25 <= gain <= 0.75
        assert 0.1 <= transition <= 1.0
        assert occlusion_settings(zone) == (lowpass,gain,transition)
    return True


def run(with_occlusion=True):
    import unreal
    if not validate():
        raise RuntimeError("Invalid water audio profiles.")
    world = unreal.EditorLevelLibrary.get_editor_world()
    if not world or world.get_path_name().split(".")[0] != MAP:
        raise RuntimeError("Open the isolated Northern Expanse preview.")
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    cls = getattr(unreal, "MoonfallNorthContinentActor", None)
    existing = actors.get_all_level_actors() if actors else []
    continents = [a for a in existing if cls is not None and isinstance(a, cls)]
    if len(continents) != 1:
        raise RuntimeError("Expected one compiled continent.")
    continent = continents[0]
    tag = unreal.Name(TAG)
    if any(tag in a.get_editor_property("tags") for a in existing):
        raise RuntimeError("Water audio already installed.")
    if not all(continent.get_editor_property(flag) for flag in (
        "b_enable_reference_terrain", "b_expand_reference_terrain", "b_enable_all_province_terrain"
    )):
        raise RuntimeError("Enable expanded all-province terrain first.")
    stream_actors = [a for a in existing if unreal.Name(STREAM_TAG) in a.get_editor_property("tags")]
    expected_labels = {f"{label} {i+1}" for _,label,_,points in STREAMS for i in range(len(points)-1)}
    found_labels = [a.get_actor_label() for a in stream_actors if a.get_actor_label() in expected_labels]
    if len(found_labels) != len(expected_labels) or set(found_labels) != expected_labels:
        raise RuntimeError("Install or repair the complete scenic streams first.")
    rotation, scale = continent.get_actor_rotation(), continent.get_actor_scale3d()
    if any(abs(v)>0.01 for v in (rotation.pitch,rotation.yaw,rotation.roll)) or any(abs(v-1)>0.001 for v in (scale.x,scale.y,scale.z)):
        raise RuntimeError("Use an unrotated unit-scale continent.")
    stream_by_label = {a.get_actor_label():a for a in stream_actors if a.get_actor_label() in expected_labels}
    prepared = []
    for (zone,label,name,inner,falloff,volume),stream in zip(PROFILES,STREAMS):
        sound = unreal.EditorAssetLibrary.load_asset(PACKAGE+"/A_Reference_"+name)
        if not isinstance(sound,unreal.SoundWave) or not sound.get_editor_property("looping"):
            raise RuntimeError("Install looping reference ambience first: "+name)
        center = continent.get_province_center_world_location(zone)
        x,y,z = stream[3][-1]
        # Reject moved or stale stream actors rather than attaching sound to empty space.
        points = stream[3]
        for i,(a,b) in enumerate(zip(points,points[1:])):
            actual = stream_by_label[f"{stream[1]} {i+1}"].get_actor_location()
            expected = (center.x+(a[0]+b[0])/2, center.y+(a[1]+b[1])/2, center.z-100+(a[2]+b[2])/2)
            if not all(math.isfinite(v) for v in (actual.x,actual.y,actual.z)) or math.dist((actual.x,actual.y,actual.z),expected)>10:
                raise RuntimeError("Stream section moved or stale: "+stream[1])
        position = unreal.Vector(center.x+x,center.y+y,center.z+z)
        attenuation = unreal.SoundAttenuationSettings()
        for key,value in {
            "attenuate":True,"spatialize":True,
            "attenuation_shape":unreal.AttenuationShape.SPHERE,
            "distance_algorithm":unreal.AttenuationDistanceModel.LINEAR,
            "attenuation_shape_extents":unreal.Vector(inner,0,0),
            "falloff_distance":float(falloff),
        }.items():
            attenuation.set_editor_property(key,value)
        if with_occlusion:
            lowpass,gain,transition = occlusion_settings(zone)
            for key,value in {
                "enable_occlusion":True,
                "occlusion_trace_channel":unreal.CollisionChannel.ECC_VISIBILITY,
                "use_complex_collision_for_occlusion":False,
                "occlusion_low_pass_filter_frequency":lowpass,
                "occlusion_volume_attenuation":gain,
                "occlusion_interpolation_time":transition,
            }.items():
                attenuation.set_editor_property(key,value)
        else:
            attenuation.set_editor_property("enable_occlusion",False)
        prepared.append((label,position,sound,attenuation,volume))
    created=[]
    with unreal.ScopedEditorTransaction("Install spatial water audio"):
        try:
            for label,position,sound,attenuation,volume in prepared:
                actor=actors.spawn_actor_from_class(unreal.AmbientSound,position,unreal.Rotator(0,0,0))
                if actor is None:
                    raise RuntimeError("Could not place water audio.")
                created.append(actor)
                actor.set_actor_label(label)
                actor.set_editor_property("tags",[tag])
                audio=actor.get_editor_property("audio_component")
                if audio is None:
                    raise RuntimeError("Missing audio component.")
                audio.modify()
                audio.set_editor_property("auto_activate",False)
                audio.set_editor_property("can_play_multiple_instances",False)
                audio.set_sound(sound)
                audio.set_editor_property("allow_spatialization",True)
                audio.set_editor_property("override_attenuation",True)
                audio.set_editor_property("attenuation_overrides",attenuation)
                audio.set_volume_multiplier(volume)
                audio.set_editor_property("auto_activate",True)
        except Exception:
            for actor in reversed(created):
                actors.destroy_actor(actor)
            raise
    unreal.log("Two spatial water audio previews placed; check attenuation and playback before saving.")


if __name__ == "__main__":
    run()
