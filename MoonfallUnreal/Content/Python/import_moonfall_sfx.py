"""Run inside Unreal Editor Python after generating prototype WAV files.
Set MOONFALL_SFX_SOURCE to the directory of generated WAVs.
Existing imported assets are never overwritten.
"""
import os
from pathlib import Path
import unreal

source = Path(os.environ["MOONFALL_SFX_SOURCE"])
destination = "/Game/MoonfallAudio/SFX"
names = (
    "SwordSwing", "MeleeHit", "SpellHit", "EnemyDefeat",
    "Dodge", "HeroHurt", "Guard", "Parry",
    "Cast0", "Cast1", "Cast2", "Cast3", "Cast4", "Cast5",
    "FishCast", "FishBite", "FishReel", "FishCatch",
    "InnDrinkSpill", "InnFoodSpill", "InnClean",
    "EnemyTell",
    "BossTell",
    "BossPhase",
    "DivineRelease",
    "AquaticTell",
    "AquaticAttack",
    "WaterEnter",
    "WaterExit",
    "WaterDive",
    "WaterSurface",
    "ShrineActivate",
    "ForgeWork",
    "KitchenWork",
    "TavernServe",
    "TavernEat",
    "TavernDrink",
    "StepGeneric",
    "StepStone",
    "StepWood",
    "StepGrass",
    "StepSand",
    "StepSnow",
    "StepMetal",
    "AmbAshen",
    "AmbForest",
    "AmbHollow",
    "AmbFoundry",
    "AmbFrost",
    "AmbEclipse",
    "AmbRain",
    "AmbStorm",
    "AmbSnow",
    "AmbAsh",
    "AmbUnderwater",
    "DungeonEntry",
    "DungeonChamber",
    "MusicAshen",
    "MusicForest",
    "MusicHollow",
    "MusicFoundry",
    "MusicFrost",
    "MusicEclipse",
    "MusicSanctuary",
    "MusicCombat",
    "MusicBoss", "AmbDungeon", "MusicDungeon",
    "AquaticBite",
    "AquaticRam",
    "AquaticShock",
    "AquaticLunge",
    "AquaticRazor",
    "AquaticCrush",
    "RangedTell",
    "CasterTell",
    "WardTell",
    "HealTell",
    "DragonRoar",
    "DragonBreath",
    "DragonWingbeat",
    "DragonTakeoff",
    "DragonLand",
    "DragonBite",
    "DragonFeed",
    "DragonDefeat",
    "DragonRoarFire",
    "DragonBreathFire",
    "DragonRoarFrost",
    "DragonBreathFrost",
    "DragonRoarStorm",
    "DragonBreathStorm",
    "DragonRoarVoid",
    "DragonBreathVoid",
    "DragonRoarCelestial",
    "DragonBreathCelestial",
    "DragonRoarNature",
    "DragonBreathNature",
    "DragonRoarStone",
    "DragonBreathStone",
    "DragonRoarWater",
    "DragonBreathWater",
    "NpcPrepare",
    "NpcLinen",
    "NpcWelcome",
    "NpcRead",
    "NpcHandcraft",
    "NpcGarden",
    "NpcMusic",
    "NpcTrade",
    "NpcSocial",
    "PlayerMeal",
    "PlayerDrink",
    "PlayerRest",
    "CraftSuccess",
    "LevelUp",
    "QuestComplete",
    "EquipSuccess",
)
for name in names:
    if not (source / (name + ".wav")).is_file():
        raise FileNotFoundError(name)
tasks = []
for name in names:
    if unreal.EditorAssetLibrary.does_asset_exist(destination + "/" + name):
        continue
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", str(source / (name + ".wav")))
    task.set_editor_property("destination_path", destination)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", False)
    task.set_editor_property("save", True)
    tasks.append(task)
if tasks:
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
for name in names:
    asset = unreal.EditorAssetLibrary.load_asset(destination + "/" + name)
    if not isinstance(asset, unreal.SoundBase):
        raise RuntimeError("Missing or invalid SFX asset: " + name)
unreal.log("Moonfall prototype SFX bank verified. Packaging uses the configured always-cook directory.")
