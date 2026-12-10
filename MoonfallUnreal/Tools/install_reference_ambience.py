"""Editor-only import and assignment of the nine generated ambience WAVs.
Never changes project audio settings, overwrites content, or saves the map.
"""
from pathlib import Path
from create_reference_ambience import PROFILES

MAP="/Game/NorthernExpanse/Maps/NorthernExpansePreview"
PACKAGE="/Game/MoonfallProduction/ReferenceAmbience"


def run(directory):
    import unreal
    world=unreal.EditorLevelLibrary.get_editor_world()
    if not world or world.get_path_name().split(".")[0]!=MAP:
        raise RuntimeError("Open only the isolated Northern Expanse preview.")
    actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    cls=getattr(unreal,"MoonfallNorthWeatherActor",None)
    weather=[a for a in actors.get_all_level_actors() if cls is not None and isinstance(a,cls)] if actors else []
    if len(weather)!=1:
        raise RuntimeError("Expected exactly one compiled weather actor.")
    actor=weather[0]
    if not actor.get_editor_property("b_follow_player_province"):
        raise RuntimeError("Enable follow-player province mode first.")
    assets=unreal.EditorAssetLibrary
    tools=unreal.AssetToolsHelpers.get_asset_tools()
    assets.make_directory(PACKAGE)
    pending=[]
    for name,*_ in PROFILES:
        name="A_Reference_"+name
        path=PACKAGE+"/"+name
        source=Path(directory)/ (name+".wav")
        if assets.does_asset_exist(path):
            sound=assets.load_asset(path)
            if not isinstance(sound,unreal.SoundWave) or not sound.get_editor_property("looping"):
                raise RuntimeError("Existing asset is not a looping sound wave: "+path)
        elif not source.is_file():
            raise FileNotFoundError(str(source))
        pending.append((name,path,source))
    resolved=[]
    created=[]
    previous=list(actor.get_editor_property("regional_ambience"))
    was_enabled=actor.get_editor_property("b_enable_regional_ambience")
    with unreal.ScopedEditorTransaction("Install reference ambience"):
        try:
            for name,path,source in pending:
                if assets.does_asset_exist(path):
                    sound=assets.load_asset(path)
                else:
                    task=unreal.AssetImportTask()
                    for k,v in {"filename":str(source.resolve()),"destination_path":PACKAGE,
                                "destination_name":name,"automated":True,"replace_existing":False,"save":False}.items():
                        task.set_editor_property(k,v)
                    tools.import_asset_tasks([task])
                    sound=assets.load_asset(path)
                    if assets.does_asset_exist(path):
                        created.append(path)
                    if not isinstance(sound,unreal.SoundWave):
                        raise RuntimeError("Audio import failed: "+path)
                    sound.set_editor_property("looping",True)
                    if not assets.save_loaded_asset(sound):
                        raise RuntimeError("Audio save failed: "+path)
                resolved.append(sound)
            actor.modify()
            actor.set_editor_property("regional_ambience",resolved)
            actor.set_editor_property("b_enable_regional_ambience",True)
        except Exception:
            actor.set_editor_property("regional_ambience",previous)
            actor.set_editor_property("b_enable_regional_ambience",was_enabled)
            for path in reversed(created):
                assets.delete_asset(path)
            raise
    unreal.log("Nine regional placeholder ambience loops assigned. Playtest and save the level manually.")
