"""Validate committed source meshes without installing Unreal."""
from pathlib import Path
import json
import math
import unittest

ROOT = Path(__file__).resolve().parents[1] / "MoonfallUnreal"
ART = ROOT / "Art" / "Production"
class ProductionArtTests(unittest.TestCase):
    def test_alignment_adornment_and_weapon_motion_preserve_existing_art(self):
        src=ROOT/"Source"/"MoonfallUnreal"
        hero=(src/"MoonfallHeroPawn.cpp").read_text()
        header=(src/"MoonfallHeroPawn.h").read_text()
        motion=hero.split("void AMoonfallHeroPawn::RefreshMoralityAdornments()",1)[1].split("void AMoonfallHeroPawn::RefreshImmersionVisual(",1)[0]
        self.assertIn("Stage!=0&&!bReduceMotion",motion)
        self.assertIn("WingBreath",motion)
        self.assertIn("CrownFloat",motion)
        self.assertIn("CrownYaw",motion)
        self.assertIn("MoralityAdornmentPieces.Num()==18",motion)
        self.assertIn("bAdornmentMotionApplied",motion)
        self.assertIn("NextAdornmentAnimationAt=AnimationNow+1.0/30.0",hero)
        self.assertNotIn("SetSkeletalMesh",motion)
        self.assertNotIn("SetTimer(",motion)
        self.assertIn("GetWeaponAttunementAnimationPulse",header)
        pulse=hero.split("float AMoonfallHeroPawn::GetWeaponAttunementAnimationPulse(",1)[1].split("bool AMoonfallHeroPawn::RegisterEquipmentVisualEntry(",1)[0]
        self.assertIn("GetWeaponAttunementVisualStrength(School)",pulse)
        self.assertIn("EMoonfallAnimationState::Attack",pulse)
        self.assertIn("Age>=.30f",pulse)
        self.assertIn("Strength*4.f*T*(1.f-T)",pulse)
        self.assertNotIn("SetMaterial",pulse)

    def test_blacksmith_forge_motion_is_bounded_and_cosmetic(self):
        npc=(ROOT/"Source"/"MoonfallUnreal"/"MoonfallWorldNPC.cpp").read_text()
        forge=npc.split("constexpr int32 ForgePartCount=7;",1)[1].split("void AMoonfallWorldNPC::ClearKitchenFamiliar()",1)[0]
        self.assertIn("ForgeRangeSquared=900.0*900.0",forge)
        self.assertIn("ForgeAnimationInterval=1.f/24.f",forge)
        self.assertIn("Hero->bReduceMotion",forge)
        self.assertIn("ClearTimer(ForgeAnimationTimer)",forge)
        self.assertIn("ForgeVisualParts.Num()>=ForgePartCount",forge)
        self.assertIn("Part->SetCollisionEnabled(ECollisionEnabled::NoCollision)",forge)
        self.assertIn("Part->SetCanEverAffectNavigation(false)",forge)
        self.assertIn("Phase>=.85",forge)
        self.assertNotIn("SpawnActor",forge)
        self.assertNotIn("SaveWorldProgress",forge)
        self.assertNotIn("WalletCopper",forge)
        self.assertIn('LivingIntent==TEXT("Working")',npc)
        self.assertIn('FName(TEXT("Forge.Hammer"))',npc)
        self.assertIn("RefreshForgeVisual(bForgeWork,HeroLocation)",npc)

    def test_dungeon_entrance_motion_preserves_open_passage(self):
        dungeon=(ROOT/"Source"/"MoonfallUnreal"/"MoonfallDungeonLayout.cpp").read_text()
        self.assertIn("Rune->SetCollisionEnabled(ECollisionEnabled::NoCollision)",dungeon)
        self.assertIn("Rune->SetCanEverAffectNavigation(false)",dungeon)
        self.assertIn("PrimaryActorTick.bCanEverTick = false",dungeon)
        motion=dungeon.split("void AMoonfallDungeonLayout::AnimateEntranceMotion()",1)[1].split("void AMoonfallDungeonLayout::EndPlay(",1)[0]
        self.assertIn("Hero->bReduceMotion",motion)
        self.assertIn("Age>=1.8",motion)
        self.assertIn("StopEntranceMotion()",motion)
        self.assertIn("ClearTimer(EntranceMotionTimer)",dungeon)
        for token in ("Walls->","EntranceTrigger->","SetActorLocation","SpawnActor","DiscoverDungeonEntrance"):
            self.assertNotIn(token,motion)
        entry=dungeon.split("void AMoonfallDungeonLayout::HandleEntrance(",1)[1].split("void AMoonfallDungeonLayout::HandleFinalChamber(",1)[0]
        self.assertLess(entry.index("DiscoverDungeonEntrance"),entry.index("StartEntranceMotion(Hero)"))

    def test_loot_and_claimed_chest_motion_preserve_reward_transactions(self):
        src=ROOT/"Source"/"MoonfallUnreal"
        loot=(src/"MoonfallGroundLoot.cpp").read_text()
        chest=(src/"MoonfallGrottoTreasure.cpp").read_text()
        motion=loot.split("void AMoonfallGroundLoot::AnimateLootReveal()",1)[1].split("void AMoonfallGroundLoot::EndPlay(",1)[0]
        self.assertIn("Age>=1.2",motion)
        self.assertIn("Hero->bReduceMotion",motion)
        self.assertIn("StopLootReveal()",motion)
        self.assertIn("ClearTimer(RevealTimer)",loot)
        self.assertNotIn("SetActorLocation",motion)
        self.assertNotIn("CollectGroundEquipmentCode",motion)
        self.assertIn("ChestLid->SetCollisionEnabled(ECollisionEnabled::NoCollision)",chest)
        self.assertIn("ChestLid->SetHiddenInGame(ResourceIndex!=-1)",chest)
        claim=chest.split("if (!Mode->ClaimGrotto(GrottoIndex)) return false;",1)[1].split("if (!Mode->CollectOceanResource",1)[0]
        self.assertLess(claim.index("bResourceDepleted=true"),claim.index("SetTimer(OpenTimer"))
        self.assertLess(claim.index("SetActorEnableCollision(false)"),claim.index("SetTimer(OpenTimer"))
        opening=chest.split("void AMoonfallGrottoTreasure::AnimateChestOpen()",1)[1].split("bool AMoonfallGrottoTreasure::TryClaim",1)[0]
        self.assertIn("Age>=.9",opening)
        self.assertIn("Hero->bReduceMotion",opening)
        self.assertIn("Destroy();",opening)
        self.assertNotIn("ClaimGrotto",opening)
        self.assertNotIn("CollectOceanResource",opening)

    def test_world_object_motion_is_cosmetic_bounded_and_accessible(self):
        src=ROOT/"Source"/"MoonfallUnreal"
        shrine=(src/"MoonfallCheckpointShrine.cpp").read_text()
        projectile=(src/"MoonfallEnemyProjectile.cpp").read_text()
        motion=shrine.split("void AMoonfallCheckpointShrine::AnimateShrine()",1)[1].split("void AMoonfallCheckpointShrine::EndPlay(",1)[0]
        self.assertIn("Hero->bReduceMotion",motion)
        self.assertIn("Age>=2.0",motion)
        self.assertIn("StopShrineAnimation()",motion)
        self.assertIn("ClearTimer(ShrineAnimationTimer)",shrine)
        self.assertNotIn("DiscoverShrine(this)",motion)
        self.assertNotIn("SetActorLocation",motion)
        flight=projectile.split("void AMoonfallEnemyProjectile::Tick(",1)[1].split("void AMoonfallEnemyProjectile::HandleBeginOverlap(",1)[0]
        self.assertIn("PrimaryActorTick.bStartWithTickEnabled=false",projectile)
        self.assertIn("SetActorTickEnabled(bArcaneMotion)",projectile)
        self.assertIn("Hero->bReduceMotion",flight)
        self.assertIn("SetActorTickEnabled(false)",flight)
        self.assertIn("Visual->SetRelativeScale3D",flight)
        self.assertNotIn("Collision->",flight)
        self.assertNotIn("Damage",flight)

    def test_divine_motion_preview_preserves_source_and_has_fourteen_new_clips(self):
        import base64
        import struct
        root=ART/"Rigs"
        source=json.loads((root/"SK_MF_AshenWarden_BossMotion.gltf").read_text())
        rig=json.loads((root/"SK_MF_DivineMotionPreview.gltf").read_text())
        for field in ("skins","meshes","materials"):
            self.assertEqual(rig[field],source[field])
        self.assertEqual(rig["nodes"][:-1],source["nodes"][:-1])
        for field in ("accessors","bufferViews","animations"):
            self.assertEqual(rig[field][:len(source[field])],source[field])
        old=base64.b64decode(source["buffers"][0]["uri"].split(",",1)[1],validate=True)
        data=base64.b64decode(rig["buffers"][0]["uri"].split(",",1)[1],validate=True)
        self.assertTrue(data.startswith(old))
        self.assertEqual(len(data),rig["buffers"][0]["byteLength"])
        new=rig["animations"][len(source["animations"]):]
        self.assertEqual(len(new),14)
        self.assertEqual(len(rig["animations"]),27)
        self.assertEqual({a["name"] for a in new},
            {"DivineAwaken","DivineAscension","DivineCorruption","DivineCrownIgnition",
             "VoidJudgment","VoidCollapse","EclipsePulse","EclipseMark","HellfireChannel",
             "CelestialSmite","DivineStagger","DivineRecovery","DivineHover","DivineDefeat"})
        def read(index,size):
            a=rig["accessors"][index]
            v=rig["bufferViews"][a["bufferView"]]
            self.assertEqual(a["componentType"],5126)
            offset=v.get("byteOffset",0)+a.get("byteOffset",0)
            end=offset+4*size*a["count"]
            self.assertLessEqual(end,v.get("byteOffset",0)+v["byteLength"])
            self.assertLessEqual(end,len(data))
            return [struct.unpack_from("<"+"f"*size,data,offset+i*4*size) for i in range(a["count"])]
        for clip in new:
            self.assertGreaterEqual(len(clip["channels"]),5)
            for channel in clip["channels"]:
                self.assertIn(channel["target"]["node"],rig["skins"][0]["joints"])
                self.assertNotEqual(channel["target"]["node"],0)
                self.assertEqual(channel["target"]["path"],"rotation")
                sampler=clip["samplers"][channel["sampler"]]
                times=[x[0] for x in read(sampler["input"],1)]
                q=read(sampler["output"],4)
                self.assertEqual(len(times),len(q))
                self.assertEqual(times[0],0)
                self.assertTrue(all(b>a for a,b in zip(times,times[1:])))
                self.assertTrue(all(abs(sum(v*v for v in x)-1)<1e-5 for x in q))
                self.assertTrue(any(sum(v*v for v in x[:3])>1e-6 for x in q))

    def test_original_dragon_and_aquatic_motion_assets(self):
        import base64
        import struct
        root=ART/"Rigs"
        manifest=json.loads((root/"creature_motion_manifest.json").read_text())
        self.assertEqual(manifest["schema"],1)
        self.assertEqual({x["variant"] for x in manifest["assets"]},{"EclipseDragon","AbyssalHunter"})
        self.assertEqual(sum(len(x["clips"]) for x in manifest["assets"]),31)
        for entry in manifest["assets"]:
            with self.subTest(variant=entry["variant"]):
                rig=json.loads((root/entry["file"]).read_text())
                data=base64.b64decode(rig["buffers"][0]["uri"].split(",",1)[1],validate=True)
                self.assertEqual(len(data),rig["buffers"][0]["byteLength"])
                joints=rig["skins"][0]["joints"]
                self.assertEqual(len(joints),entry["joints"])
                def read(index):
                    a=rig["accessors"][index]
                    v=rig["bufferViews"][a["bufferView"]]
                    size={"SCALAR":1,"VEC2":2,"VEC3":3,"VEC4":4,"MAT4":16}[a["type"]]
                    fmt={5126:"f",5123:"H"}[a["componentType"]]
                    stride=struct.calcsize("<"+fmt*size)
                    offset=v.get("byteOffset",0)+a.get("byteOffset",0)
                    self.assertLessEqual(offset+stride*a["count"],v.get("byteOffset",0)+v["byteLength"])
                    self.assertLessEqual(offset+stride*a["count"],len(data))
                    return [struct.unpack_from("<"+fmt*size,data,offset+i*stride) for i in range(a["count"])]
                vertices=triangles=0
                for prim in rig["meshes"][0]["primitives"]:
                    p=read(prim["attributes"]["POSITION"])
                    n=read(prim["attributes"]["NORMAL"])
                    uv=read(prim["attributes"]["TEXCOORD_0"])
                    j=read(prim["attributes"]["JOINTS_0"])
                    w=read(prim["attributes"]["WEIGHTS_0"])
                    idx=read(prim["indices"])
                    self.assertTrue(len(p)==len(n)==len(uv)==len(j)==len(w))
                    self.assertTrue(all(all(math.isfinite(v) for v in q) for q in p))
                    self.assertTrue(all(abs(sum(v*v for v in q)-1)<1e-5 for q in n))
                    self.assertTrue(all(all(0<=v<=1 for v in q) for q in uv))
                    self.assertTrue(all(all(0<=v<len(joints) for v in q) for q in j))
                    self.assertTrue(all(abs(sum(q)-1)<1e-5 for q in w))
                    self.assertTrue(all(0<=i[0]<len(p) for i in idx))
                    self.assertEqual(len(idx)%3,0)
                    vertices+=len(p)
                    triangles+=len(idx)//3
                self.assertEqual(vertices,entry["vertices"])
                self.assertEqual(triangles,entry["triangles"])
                self.assertEqual(len(read(rig["skins"][0]["inverseBindMatrices"])),len(joints))
                self.assertEqual([a["name"] for a in rig["animations"]],entry["clips"])
                for clip in rig["animations"]:
                    self.assertGreaterEqual(len(clip["channels"]),4)
                    for channel in clip["channels"]:
                        self.assertIn(channel["target"]["node"],joints)
                        self.assertNotEqual(channel["target"]["node"],0)
                        self.assertEqual(channel["target"]["path"],"rotation")
                        sampler=clip["samplers"][channel["sampler"]]
                        times=[x[0] for x in read(sampler["input"])]
                        q=read(sampler["output"])
                        self.assertEqual(len(times),len(q))
                        self.assertEqual(times[0],0)
                        self.assertTrue(all(b>a for a,b in zip(times,times[1:])))
                        self.assertTrue(all(abs(sum(v*v for v in x)-1)<1e-5 for x in q))
                        self.assertTrue(any(sum(v*v for v in x[:3])>1e-6 for x in q))

    def test_world_motion_variants_preserve_meshes_and_validate_clips(self):
        import base64
        import struct
        root=ART/"Rigs"
        manifest=json.loads((root/"world_motion_manifest.json").read_text())
        self.assertEqual(manifest["schema"],1)
        self.assertEqual(len(manifest["assets"]),6)
        self.assertEqual(sum(len(a["added_clips"]) for a in manifest["assets"]),51)
        for entry in manifest["assets"]:
            with self.subTest(variant=entry["variant"]):
                source=json.loads((root/entry["source"]).read_text())
                rig=json.loads((root/entry["variant"]).read_text())
                for field in ("skins","meshes","materials"):
                    self.assertEqual(rig[field],source[field])
                self.assertEqual(rig["nodes"][:-1],source["nodes"][:-1])
                original=base64.b64decode(source["buffers"][0]["uri"].split(",",1)[1],validate=True)
                data=base64.b64decode(rig["buffers"][0]["uri"].split(",",1)[1],validate=True)
                self.assertEqual(len(data),rig["buffers"][0]["byteLength"])
                self.assertTrue(data.startswith(original))
                for field in ("bufferViews","accessors","animations"):
                    self.assertEqual(rig[field][:len(source[field])],source[field])
                self.assertEqual(len(source["animations"]),entry["original_clips"])
                self.assertEqual(len(rig["animations"]),entry["total_clips"])
                new=rig["animations"][entry["original_clips"]:]
                self.assertEqual([a["name"] for a in new],entry["added_clips"])
                self.assertEqual(len({a["name"] for a in rig["animations"]}),len(rig["animations"]))
                def read(index,size):
                    a=rig["accessors"][index]
                    v=rig["bufferViews"][a["bufferView"]]
                    self.assertEqual(a["componentType"],5126)
                    offset=v.get("byteOffset",0)+a.get("byteOffset",0)
                    end=offset+4*size*a["count"]
                    self.assertLessEqual(end,v.get("byteOffset",0)+v["byteLength"])
                    self.assertLessEqual(end,len(data))
                    return [struct.unpack_from("<"+"f"*size,data,offset+i*4*size) for i in range(a["count"])]
                for clip in new:
                    self.assertGreaterEqual(len(clip["channels"]),4)
                    for channel in clip["channels"]:
                        self.assertIn(channel["target"]["node"],rig["skins"][0]["joints"])
                        self.assertNotEqual(channel["target"]["node"],0)
                        self.assertEqual(channel["target"]["path"],"rotation")
                        sampler=clip["samplers"][channel["sampler"]]
                        times=[x[0] for x in read(sampler["input"],1)]
                        q=read(sampler["output"],4)
                        self.assertEqual(len(times),len(q))
                        self.assertEqual(times[0],0)
                        self.assertTrue(all(b>a for a,b in zip(times,times[1:])))
                        self.assertTrue(all(abs(sum(v*v for v in x)-1)<1e-5 for x in q))
                        self.assertTrue(any(sum(v*v for v in x[:3])>1e-6 for x in q))

    def test_expanded_resident_motion_preserves_original_rigs(self):
        import base64
        import struct
        common = {"Concerned","Hopeful","Reassured","Jealous","Annoyed","Tense",
                  "Disappointed","Pleased","Comfortable","Wave","Bow"}
        roles = {"FirstlightCivilian":{"Cook","Clean","Serve","Study"},
                 "FirstlightMerchant":{"InspectGoods","Negotiate","Restock"},
                 "FirstlightQuestkeeper":{"ExplainPlan","WarnDanger","CelebrateCompletion"}}
        for name, work in roles.items():
            with self.subTest(role=name):
                original = json.loads((ART / "Rigs" / ("SK_MF_"+name+".gltf")).read_text())
                expanded = json.loads((ART / "Rigs" / ("SK_MF_"+name+"_ExpandedMotion.gltf")).read_text())
                self.assertEqual(expanded["skins"],original["skins"])
                self.assertEqual(expanded["meshes"],original["meshes"])
                self.assertEqual(expanded["materials"],original["materials"])
                self.assertEqual(expanded["nodes"][:-1],original["nodes"][:-1])
                old_data=base64.b64decode(original["buffers"][0]["uri"].split(",",1)[1],validate=True)
                data=base64.b64decode(expanded["buffers"][0]["uri"].split(",",1)[1],validate=True)
                self.assertEqual(len(data),expanded["buffers"][0]["byteLength"])
                self.assertTrue(data.startswith(old_data))
                count=len(original["animations"])
                self.assertEqual(expanded["animations"][:count],original["animations"])
                self.assertEqual(expanded["accessors"][:len(original["accessors"])],original["accessors"])
                self.assertEqual(expanded["bufferViews"][:len(original["bufferViews"])],original["bufferViews"])
                new=expanded["animations"][count:]
                self.assertEqual({a["name"] for a in new},common|work)
                self.assertEqual(len(new),len(common|work))
                def read(index,size):
                    a=expanded["accessors"][index]
                    v=expanded["bufferViews"][a["bufferView"]]
                    self.assertEqual(a["componentType"],5126)
                    offset=v.get("byteOffset",0)+a.get("byteOffset",0)
                    self.assertLessEqual(offset+4*size*a["count"],v.get("byteOffset",0)+v["byteLength"])
                    self.assertLessEqual(offset+4*size*a["count"],len(data))
                    return [struct.unpack_from("<"+"f"*size,data,offset+i*4*size) for i in range(a["count"])]
                for clip in new:
                    self.assertGreaterEqual(len(clip["channels"]),4)
                    for channel in clip["channels"]:
                        self.assertIn(channel["target"]["node"],expanded["skins"][0]["joints"])
                        self.assertNotEqual(channel["target"]["node"],0)
                        self.assertEqual(channel["target"]["path"],"rotation")
                        sampler=clip["samplers"][channel["sampler"]]
                        times=[q[0] for q in read(sampler["input"],1)]
                        q=read(sampler["output"],4)
                        self.assertEqual(len(times),len(q))
                        self.assertEqual(times[0],0)
                        self.assertTrue(all(b>a for a,b in zip(times,times[1:])))
                        self.assertTrue(all(abs(sum(v*v for v in x)-1)<1e-5 for x in q))
                        self.assertTrue(any(sum(v*v for v in x[:3])>1e-6 for x in q))

    def test_arcane_sheep_chef_skeletal_source(self):
        import base64
        import struct
        rig = json.loads((ART / "Rigs" / "SK_MF_ArcaneSheepChef.gltf").read_text())
        data = base64.b64decode(rig["buffers"][0]["uri"].split(",",1)[1], validate=True)
        self.assertEqual(len(data), rig["buffers"][0]["byteLength"])
        self.assertEqual(len(rig["skins"][0]["joints"]), 15)
        self.assertEqual(len(rig["materials"]), 6)
        def read(index):
            a = rig["accessors"][index]
            view = rig["bufferViews"][a["bufferView"]]
            size = {"SCALAR":1,"VEC2":2,"VEC3":3,"VEC4":4,"MAT4":16}[a["type"]]
            fmt = {5126:"f",5123:"H"}[a["componentType"]]
            offset = view.get("byteOffset",0) + a.get("byteOffset",0)
            stride = struct.calcsize("<"+fmt)*size
            self.assertLessEqual(offset+stride*a["count"], view.get("byteOffset",0)+view["byteLength"])
            self.assertLessEqual(offset+stride*a["count"],len(data))
            return [struct.unpack_from("<"+fmt*size,data,offset+i*stride) for i in range(a["count"])]
        positions = []
        for prim in rig["meshes"][0]["primitives"]:
            p = read(prim["attributes"]["POSITION"])
            n = read(prim["attributes"]["NORMAL"])
            uv = read(prim["attributes"]["TEXCOORD_0"])
            joints = read(prim["attributes"]["JOINTS_0"])
            weights = read(prim["attributes"]["WEIGHTS_0"])
            idx = read(prim["indices"])
            self.assertEqual(len(p),len(n))
            self.assertEqual(len(p),len(uv))
            self.assertEqual(len(p),len(joints))
            self.assertEqual(len(p),len(weights))
            self.assertTrue(all(all(math.isfinite(v) for v in q) for q in p))
            self.assertTrue(all(abs(sum(x*x for x in q)-1)<1e-5 for q in n))
            self.assertTrue(all(all(0<=v<=1 for v in q) for q in uv))
            self.assertTrue(all(all(0<=j<15 for j in q) for q in joints))
            self.assertTrue(all(abs(sum(q)-1)<1e-5 for q in weights))
            self.assertTrue(all(0<=i[0]<len(p) for i in idx))
            self.assertEqual(len(idx)%3,0)
            positions.extend(p)
        self.assertGreater(len(positions),3000)
        self.assertLess(len(positions),4000)
        self.assertEqual(len(read(rig["skins"][0]["inverseBindMatrices"])),15)
        self.assertEqual({a["name"] for a in rig["animations"]},
                         {"Idle","Walk","Stir","Chop","Infuse","Serve","Bow","Greet","Celebrate","Dismiss"})
        for clip in rig["animations"]:
            self.assertGreaterEqual(len(clip["channels"]),4)
            for channel in clip["channels"]:
                self.assertNotEqual(channel["target"]["node"],0)
                self.assertEqual(channel["target"]["path"],"rotation")
                sampler=clip["samplers"][channel["sampler"]]
                times=[q[0] for q in read(sampler["input"])]
                rotations=read(sampler["output"])
                self.assertEqual(len(times),len(rotations))
                self.assertEqual(times[0],0)
                self.assertTrue(all(b>a for a,b in zip(times,times[1:])))
                self.assertTrue(all(abs(sum(v*v for v in q)-1)<1e-5 for q in rotations))
                # Subtle breathing tracks can rotate by only three degrees.
                # Test nonidentity using the quaternion vector, not an arbitrary five-degree cutoff.
                self.assertTrue(any(sum(v*v for v in q[:3])>1e-6 for q in rotations))

    def test_optional_art_package_probes_cached_only_in_packaged_builds(self):
        src = ROOT / "Source" / "MoonfallUnreal"
        cache = (src / "MoonfallOptionalArt.h").read_text()
        self.assertIn("#if WITH_EDITOR", cache)
        self.assertIn("return Probe();", cache)
        self.assertIn("static const bool Available=Probe();", cache)
        self.assertNotIn("UObject*", cache)
        for filename, count in (("MoonfallGroundLoot.cpp", 5),
                                ("MoonfallDungeonLayout.cpp", 4),
                                ("MoonfallCheckpointShrine.cpp", 2)):
            source = (src / filename).read_text()
            self.assertEqual(source.count("MoonfallOptionalArt::PackageAvailable("), count)
            self.assertEqual(source.count("FPackageName::DoesPackageExist("), count)

    def test_texture_and_mesh_quality_budgets(self):
        import configparser
        config = configparser.ConfigParser()
        config.read(ROOT / "Config" / "DefaultScalability.ini")
        for tier, (aniso, bias, pool, lod) in enumerate(zip(
                (2, 4, 8, 16), (1, 0.5, 0, 0),
                (512, 768, 1024, 1536), (1.5, 1.25, 1, 1))):
            tex = config[f"TextureQuality@{tier}"]
            self.assertEqual(tex.getint("r.MaxAnisotropy"), aniso)
            self.assertEqual(tex.getfloat("r.Streaming.MipBias"), bias)
            self.assertEqual(tex.getint("r.Streaming.PoolSize"), pool)
            self.assertEqual(tex.getint("r.Streaming.LimitPoolSizeToVRAM"), 1)
            self.assertEqual(tex.getint("r.Streaming.UsePerTextureBias"), 1)
            self.assertEqual(config[f"ViewDistanceQuality@{tier}"].getfloat(
                "r.StaticMeshLODDistanceScale"), lod)

    def test_meshes_have_valid_uvs_faces_and_material_slots(self):
        manifest = json.loads((ART / "manifest.json").read_text())
        self.assertEqual(manifest["destination"], "/Game/MoonfallProduction/Meshes")
        self.assertEqual(len(manifest["assets"]), 19)
        self.assertEqual({a["name"] for a in manifest["assets"]}, {
            "SM_MF_FirstlightSword", "SM_MF_LunarReliquary", "SM_MF_GothicColumn",
            "SM_MF_FirstlightShield", "SM_MF_FirstlightCuirass", "SM_MF_EclipseAmulet",
            "SM_MF_MoonwardenStaff",
         "SM_MF_AshenWarhammer",
         "SM_MF_WardenHelm",
         "SM_MF_MoonlitLantern",
         "SM_MF_SanctuaryBrazier",
         "SM_MF_MoonstoneObelisk",
         "SM_MF_RelicUrn",
         "SM_MF_EclipseAltar",
         "SM_MF_CavernCrystalCluster",
         "SM_MF_FerryMooringPost",
         "SM_MF_BossTotem",
         "SM_MF_RitualFocus", "SM_MF_FirstlightGuardSword"})
        materials = {l.split()[1] for l in (ART / "Meshes" / "moonfall_relics.mtl").read_text().splitlines() if l.startswith("newmtl ")}
        for asset in manifest["assets"]:
            name = asset["name"]
            self.assertEqual(asset["file"], name + ".obj")
            self.assertTrue(name.startswith("SM_MF_"))
            vertices, uv, faces = [], [], []
            active = None
            for line in (ART / "Meshes" / asset["file"]).read_text().splitlines():
                parts = line.split()
                if not parts: continue
                if parts[0] == "v": vertices.append(tuple(map(float, parts[1:])))
                elif parts[0] == "vt": uv.append(tuple(map(float, parts[1:])))
                elif parts[0] == "usemtl":
                    active = parts[1]
                    self.assertIn(active, materials)
                elif parts[0] == "f":
                    self.assertIn(active, materials)
                    self.assertEqual(len(parts), 4)
                    faces.append([tuple(map(int, x.split("/"))) for x in parts[1:]])
            self.assertEqual(len(faces), asset["triangles"])
            self.assertGreater(len(vertices), 100)
            self.assertTrue(all(len(v)==3 and all(math.isfinite(x) for x in v) for v in vertices))
            self.assertTrue(all(len(t)==2 and all(0<=x<=1 for x in t) for t in uv))
            for face in faces:
                self.assertEqual(len({v for v,_ in face}),3)
                for v,t in face:
                    self.assertTrue(1<=v<=len(vertices))
                    self.assertTrue(1<=t<=len(uv))
    def test_expanded_vector_art_is_local_and_allowlisted(self):
        import xml.etree.ElementTree as ET
        directory = ART / "VectorArt"
        manifest = json.loads((directory / "manifest.json").read_text())
        self.assertEqual(manifest["schema"], 1)
        assets = manifest["assets"]
        self.assertEqual(len(assets), 12)
        self.assertEqual(len({a["name"] for a in assets}), 12)
        self.assertEqual(sum(a["role"] == "spell_symbol" for a in assets), 4)
        self.assertEqual({p.name for p in directory.glob("*.svg")}, {a["file"] for a in assets})
        namespace = "{http://www.w3.org/2000/svg}"
        for asset in assets:
            self.assertEqual(asset["file"], asset["name"] + ".svg")
            svg = ET.parse(directory / asset["file"]).getroot()
            self.assertEqual(svg.tag, namespace + "svg")
            self.assertEqual(svg.attrib["viewBox"], "0 0 128 128")
            for node in svg.iter():
                self.assertIn(node.tag, {namespace+x for x in ("svg", "g", "path", "circle")})
                for key, value in node.attrib.items():
                    self.assertFalse(key.lower().startswith("on"))
                    self.assertNotIn("url(", value.lower())
                    self.assertNotIn("href", key.lower())

    def test_world_mesh_bindings_preserve_fallbacks_and_collision(self):
        src = ROOT / "Source" / "MoonfallUnreal"
        shrine = (src / "MoonfallCheckpointShrine.cpp").read_text()
        arena = (src / "MoonfallArena.cpp").read_text()
        for token in ("SM_MF_LunarReliquary", "Bounds.IsValid", "FMath::IsFinite(Span)",
                      "ShrineBase->SetStaticMesh(Imported)", "ShrineBeacon->SetVisibility(false)",
                      "DiscoveryRange->InitSphereRadius(220.f)"):
            self.assertIn(token, shrine)
        self.assertLess(shrine.index("ShrineBase->SetStaticMesh(Imported)"), shrine.index("ShrineBeacon->SetVisibility(false)"))
        for token in ("SM_MF_GothicColumn", "ColumnBounds.IsValid", "Size.GetMin()>0.1f",
                      "ImportedColumns->SetCollisionEnabled(ECollisionEnabled::NoCollision)",
                      "ImportedColumns->SetCanEverAffectNavigation(false)",
                      "Pieces==MoonfallSanctuaryArchitecture::GothicStone",
                      "Piece.ScaleZ>=4.9f", "ImportedColumns->AddInstance(",
                      "Details->AddInstance(FTransform(", "DungeonRoad->SetStaticMesh(Cube.Object)"):
            self.assertIn(token, arena)
        self.assertLess(arena.index("ImportedColumns->AddInstance("), arena.index("ImportedColumns->RegisterComponent()"))
        self.assertIn("!=INDEX_NONE)\n     continue;", arena)
        
    def test_shield_heraldry_is_display_only(self):
        arena = (ROOT / "Source" / "MoonfallUnreal" / "MoonfallArena.cpp").read_text()
        art = arena.split("// Imported heraldry is display-only",1)[1].split("// Four soft moon-blue beacons",1)[0]
        for token in ("SanctuaryShieldHeraldry", "IsValid(ProductionShield)",
                      "Bounds.IsValid", "Shields->SetStaticMesh(ProductionShield)",
                      "Shields->SetCollisionEnabled(ECollisionEnabled::NoCollision)",
                      "Shields->SetCanEverAffectNavigation(false)",
                      "Shields->SetCastShadow(false)", "Shields->SetGenerateOverlapEvents(false)",
                      "{-760.f,760.f}", "{2670.f,3170.f,3870.f,4370.f}"):
            self.assertIn(token, art)
        self.assertLess(art.index("Shields->AddInstance("), art.index("Shields->RegisterComponent()"))
        self.assertNotIn("SpawnActor", art)

    def test_optional_sanctuary_ornaments_are_bounded_and_display_only(self):
        arena = (ROOT / "Source/MoonfallUnreal/MoonfallArena.cpp").read_text()
        ornaments = arena.split("// Optional static ornament batches", 1)[1].split("for (const FVector& Position : Lanterns)", 1)[0]
        for token in ("Count>4", "Bounds.IsValid", "FMath::IsFinite(Span)",
                      "Ornaments->SetCollisionEnabled(ECollisionEnabled::NoCollision)",
                      "Ornaments->SetGenerateOverlapEvents(false)",
                      "Ornaments->SetCanEverAffectNavigation(false)",
                      "Ornaments->SetCastShadow(false)", "Ornaments->SetCullDistances(8000,12000)",
                      "SanctuaryProductionLanterns", "SanctuaryProductionObelisks"):
            self.assertIn(token, ornaments)
        self.assertLess(ornaments.index("Ornaments->AddInstance("), ornaments.index("Ornaments->RegisterComponent()"))
        self.assertNotIn("SpawnActor", ornaments)
        self.assertNotIn("SetTimer", ornaments)
        self.assertIn("SM_MF_MoonlitLantern.SM_MF_MoonlitLantern", arena)
        self.assertIn("SM_MF_MoonstoneObelisk.SM_MF_MoonstoneObelisk", arena)
        self.assertIn("SM_MF_SanctuaryBrazier.SM_MF_SanctuaryBrazier", arena)
        self.assertIn("SanctuaryProductionBraziers", ornaments)
        self.assertIn("Braziers,UE_ARRAY_COUNT(Braziers),90.f", ornaments)
        self.assertNotIn("NewObject<UPointLightComponent>", ornaments)
        self.assertNotIn("SpawnSystem", ornaments)

    def test_ferry_mooring_art_preserves_boarding_and_landing(self):
        gate = (ROOT / "Source/MoonfallUnreal/MoonfallNorthFerryGate.cpp").read_text()
        art = gate.split("// Optional Volume II decoration:", 1)[1].split("ArrivalMarker =", 1)[0]
        for token in ('FerryMooringArt', 'SM_MF_FerryMooringPost',
                      "Posts->SetCollisionEnabled(ECollisionEnabled::NoCollision)",
                      "Posts->SetGenerateOverlapEvents(false)",
                      "Posts->SetCanEverAffectNavigation(false)",
                      "Posts->SetCastShadow(false)", "Posts->SetCullDistances(6000,10000)",
                      "FMath::IsFinite(Span)", "Posts->SetStaticMesh(Mesh)", "{-260.f,260.f}"):
            self.assertIn(token, art)
        self.assertLess(art.index("CreateDefaultSubobject"), art.index("DoesPackageExist"))
        self.assertIn("BoardingVolume->InitSphereRadius(190.f)", gate)
        self.assertIn("ArrivalMarker->SetRelativeLocation(FVector(650.f, 0.f, 130.f))", gate)
        self.assertNotIn("SetTimer", art)

    def test_eclipse_altar_is_opt_in_and_independent_of_checkpoint(self):
        src = ROOT / "Source/MoonfallUnreal"
        shrine = (src / "MoonfallCheckpointShrine.cpp").read_text()
        header = (src / "MoonfallCheckpointShrine.h").read_text()
        art = shrine.split("// Optional altar ornament.", 1)[1].split("// Dark-fantasy beacon lighting", 1)[0]
        for token in ("SM_MF_EclipseAltar", "EclipseAltarArt->SetCollisionEnabled(ECollisionEnabled::NoCollision)",
                      "EclipseAltarArt->SetGenerateOverlapEvents(false)",
                      "EclipseAltarArt->SetCanEverAffectNavigation(false)",
                      "EclipseAltarArt->SetCastShadow(false)", "FMath::IsFinite(Span)",
                      "EclipseAltarArt->SetVisibility(false)", "80.f/static_cast<float>(Span)"):
            self.assertIn(token, art)
        self.assertIn("bool bShowEclipseAltar = false", header)
        self.assertIn("bShowEclipseAltar&&IsValid(EclipseAltarArt->GetStaticMesh())", shrine)
        self.assertIn("DiscoveryRange->InitSphereRadius(220.f)", shrine)
        self.assertIn("GetActorLocation() + FVector(0.f, 0.f, 130.f)", header)
        self.assertNotIn("SetTimer", art)
        self.assertNotIn("ShrineBase->SetStaticMesh", art)

    def test_equipment_loot_uses_optional_slot_specific_art(self):
        loot = (ROOT / "Source/MoonfallUnreal/MoonfallGroundLoot.cpp").read_text()
        art = loot.split("// Prefer a reviewed imported mesh", 1)[1].split("// Visual variation", 1)[0]
        for token in ("Slot==3?ProductionHelm", "Slot==15?ProductionShield",
                      "(Slot==2||Slot==9)?ProductionAmulet", "FMath::IsFinite(Span)",
                      "PickupMesh->SetStaticMesh(Imported)", "bUsingProductionMesh=true"):
            self.assertIn(token, art)
        self.assertIn("SM_MF_WardenHelm.SM_MF_WardenHelm", loot)
        self.assertIn("SM_MF_FirstlightShield.SM_MF_FirstlightShield", loot)
        self.assertIn("PickupDetailA->SetHiddenInGame(bUsingProductionMesh", loot)
        self.assertIn("PickupMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision)", loot)
        self.assertNotIn("DoesPackageExist", art)

    def test_dungeon_crystals_and_boss_totems_preserve_combat_space(self):
        dungeon = (ROOT / "Source/MoonfallUnreal/MoonfallDungeonLayout.cpp").read_text()
        setup = dungeon.split("// Imported decor never replaces blocking geometry", 1)[1].split("// Visual-only instanced-mesh distance fade", 1)[0]
        for token in ("SM_MF_CavernCrystalCluster", "SM_MF_BossTotem",
                      "Art->SetCollisionEnabled(ECollisionEnabled::NoCollision)",
                      "Art->SetGenerateOverlapEvents(false)",
                      "Art->SetCanEverAffectNavigation(false)",
                      "Art->SetCastShadow(false)", "Art->SetCullDistances(6000,10000)"):
            self.assertIn(token, setup)
        self.assertIn("ChamberCrystalArt->ClearInstances()", dungeon)
        self.assertIn("BossTotemArt->ClearInstances()", dungeon)
        self.assertIn("FVector Scale(60.f/Size.X,32.f/Size.Y,65.f/Size.Z)", dungeon)
        self.assertIn("X+160.f-Center.X*Scale.X", dungeon)
        self.assertIn("300.f-Bounds.Min.Z*Scale.Z", dungeon)
        self.assertIn("if(Chamber==ChamberCount-1)AddWallOrnaments(BossTotemArt,X)", dungeon)
        self.assertIn("else if(Chamber>0 && Chamber%2==0)AddWallOrnaments(ChamberCrystalArt,X)", dungeon)
        self.assertNotIn("SpawnActor", setup)

    def test_treasure_and_shrine_room_art_follows_existing_room_types(self):
        dungeon = (ROOT / "Source/MoonfallUnreal/MoonfallDungeonLayout.cpp").read_text()
        setup = dungeon.split("// Imported decor never replaces blocking geometry", 1)[1].split("// Visual-only instanced-mesh distance fade", 1)[0]
        self.assertIn("SM_MF_RelicUrn.SM_MF_RelicUrn", setup)
        self.assertIn("SM_MF_RitualFocus.SM_MF_RitualFocus", setup)
        self.assertIn("ChamberCrystalArt,BossTotemArt,TreasureUrnArt,ShrineFocusArt", setup)
        for name in ("TreasureUrnArt", "ShrineFocusArt"):
            self.assertIn(name + "->ClearInstances()", dungeon)
            self.assertIn(name + "->PreAllocateInstancesMemory(2*(ChamberCount-2))", dungeon)
        art = dungeon.split("// Use the existing independent room-type calculation", 1)[1].split("FloorBatch.Add", 1)[0]
        self.assertIn("const int32 RoomType=GetChamberType(Chamber)", art)
        self.assertIn("if(RoomType==2)AddWallOrnaments(TreasureUrnArt,X-320.f)", art)
        self.assertIn("else if(RoomType==3)AddWallOrnaments(ShrineFocusArt,X-320.f)", art)
        self.assertNotIn("LayoutRandom.", art)
        self.assertNotIn("SpawnActor", art)

    def test_expanded_warden_motion_preserves_original_geometry_and_clips(self):
        import base64
        import struct
        rigs = ART / "Rigs"
        original = json.loads((rigs / "SK_MF_FirstlightWarden.gltf").read_text())
        expanded = json.loads((rigs / "SK_MF_FirstlightWarden_ExpandedMotion.gltf").read_text())
        for key in ("meshes", "skins", "materials"):
            self.assertEqual(original[key], expanded[key])
        self.assertEqual(original["nodes"][:17], expanded["nodes"][:17])
        self.assertEqual(original["animations"], expanded["animations"][:5])
        self.assertEqual(original["accessors"], expanded["accessors"][:len(original["accessors"])])
        self.assertEqual(original["bufferViews"], expanded["bufferViews"][:len(original["bufferViews"])])
        def buffer(asset):
            return base64.b64decode(asset["buffers"][0]["uri"].split(",", 1)[1], validate=True)
        old, data = buffer(original), buffer(expanded)
        self.assertEqual(data[:len(old)], old)
        self.assertEqual(len(data), expanded["buffers"][0]["byteLength"])
        def values(index):
            acc = expanded["accessors"][index]
            view = expanded["bufferViews"][acc["bufferView"]]
            width = {"SCALAR": 1, "VEC4": 4}[acc["type"]]
            self.assertEqual(acc["componentType"], 5126)
            offset = view["byteOffset"]
            self.assertEqual(offset % 4, 0)
            self.assertGreaterEqual(offset, len(old))
            self.assertLessEqual(offset + view["byteLength"], len(data))
            self.assertEqual(view["byteLength"], acc["count"] * width * 4)
            raw = struct.unpack_from("<" + "f" * (acc["count"] * width), data, offset)
            return [raw[i:i+width] for i in range(0, len(raw), width)]
        clips = expanded["animations"][5:]
        self.assertEqual([clip["name"] for clip in clips], ["Run", "HeavyAttack", "Stagger", "Defeat"])
        self.assertEqual(sum(len(clip["channels"]) for clip in clips), 30)
        for clip in clips:
            targets = set()
            for channel in clip["channels"]:
                node = channel["target"]["node"]
                self.assertIn(node, expanded["skins"][0]["joints"])
                self.assertNotIn(node, targets)
                targets.add(node)
                self.assertEqual(channel["target"]["path"], "rotation")
                sampler = clip["samplers"][channel["sampler"]]
                times = [v[0] for v in values(sampler["input"])]
                rotations = values(sampler["output"])
                self.assertEqual(len(times), len(rotations))
                self.assertEqual(times[0], 0)
                self.assertTrue(all(math.isfinite(t) for t in times))
                self.assertTrue(all(a < b for a, b in zip(times, times[1:])))
                for rotation in rotations:
                    self.assertAlmostEqual(sum(x*x for x in rotation), 1, places=5)
                if clip["name"] == "Run":
                    self.assertEqual(rotations[0], rotations[-1])

    def test_ashen_warden_preserves_skeleton_and_adds_weighted_geometry(self):
        import base64
        import struct
        rigs = ART / "Rigs"
        original = json.loads((rigs / "SK_MF_FirstlightWarden_ExpandedMotion.gltf").read_text())
        variant = json.loads((rigs / "SK_MF_AshenWarden.gltf").read_text())
        self.assertEqual(variant["skins"], original["skins"])
        self.assertEqual(variant["nodes"][:17], original["nodes"][:17])
        self.assertEqual(variant["animations"], original["animations"])
        self.assertEqual(variant["meshes"][0]["primitives"][:3], original["meshes"][0]["primitives"])
        self.assertEqual(variant["accessors"][:len(original["accessors"])], original["accessors"])
        self.assertEqual(variant["bufferViews"][:len(original["bufferViews"])], original["bufferViews"])
        old = base64.b64decode(original["buffers"][0]["uri"].split(",", 1)[1], validate=True)
        data = base64.b64decode(variant["buffers"][0]["uri"].split(",", 1)[1], validate=True)
        self.assertEqual(data[:len(old)], old)
        self.assertEqual(len(data), variant["buffers"][0]["byteLength"])
        self.assertEqual(len(variant["materials"]), 4)
        primitive = variant["meshes"][0]["primitives"][3]
        self.assertEqual(primitive["material"], 3)
        def read(index):
            acc = variant["accessors"][index]
            view = variant["bufferViews"][acc["bufferView"]]
            width = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4}[acc["type"]]
            code = {5126: "f", 5123: "H"}[acc["componentType"]]
            self.assertGreaterEqual(view["byteOffset"], len(old))
            self.assertEqual(view["byteOffset"] % 4, 0)
            self.assertEqual(view["byteLength"], struct.calcsize("<" + code) * width * acc["count"])
            self.assertLessEqual(view["byteOffset"] + view["byteLength"], len(data))
            raw = struct.unpack_from("<" + code * width * acc["count"], data, view["byteOffset"])
            return [raw[i:i+width] for i in range(0, len(raw), width)]
        attrs = primitive["attributes"]
        positions = read(attrs["POSITION"])
        normals = read(attrs["NORMAL"])
        uv = read(attrs["TEXCOORD_0"])
        joints = read(attrs["JOINTS_0"])
        weights = read(attrs["WEIGHTS_0"])
        indices = [x[0] for x in read(primitive["indices"])]
        self.assertEqual(len(positions), 378)
        self.assertEqual(len(indices), 126 * 3)
        self.assertEqual(len(normals), len(positions))
        self.assertEqual(len(joints), len(weights))
        self.assertEqual(len(joints), len(positions))
        self.assertEqual(len(uv), len(positions))
        self.assertTrue(all(0 <= i < len(positions) for i in indices))
        self.assertTrue(all(math.isfinite(x) for pos in positions for x in pos))
        for normal, joint, weight, coord in zip(normals, joints, weights, uv):
            self.assertAlmostEqual(sum(x*x for x in normal), 1, places=5)
            self.assertTrue(all(0 <= x < 17 for x in joint))
            self.assertEqual(weight, (1.0, 0.0, 0.0, 0.0))
            self.assertTrue(all(0 <= x <= 1 for x in coord))
        self.assertGreater(max(v[1] for v in positions), 2.1)

    def test_frostbound_warden_preserves_skeleton_and_adds_weighted_geometry(self):
        import base64
        import struct
        rigs = ART / "Rigs"
        original = json.loads((rigs / "SK_MF_FirstlightWarden_ExpandedMotion.gltf").read_text())
        variant = json.loads((rigs / "SK_MF_FrostboundWarden.gltf").read_text())
        self.assertEqual(variant["skins"], original["skins"])
        self.assertEqual(variant["nodes"][:17], original["nodes"][:17])
        self.assertEqual(variant["animations"], original["animations"])
        self.assertEqual(variant["meshes"][0]["primitives"][:3], original["meshes"][0]["primitives"])
        self.assertEqual(variant["accessors"][:len(original["accessors"])], original["accessors"])
        self.assertEqual(variant["bufferViews"][:len(original["bufferViews"])], original["bufferViews"])
        old = base64.b64decode(original["buffers"][0]["uri"].split(",", 1)[1], validate=True)
        data = base64.b64decode(variant["buffers"][0]["uri"].split(",", 1)[1], validate=True)
        self.assertEqual(data[:len(old)], old)
        self.assertEqual(len(data), variant["buffers"][0]["byteLength"])
        self.assertEqual(len(variant["materials"]), 4)
        primitive = variant["meshes"][0]["primitives"][3]
        self.assertEqual(primitive["material"], 3)
        def read(index):
            acc = variant["accessors"][index]
            view = variant["bufferViews"][acc["bufferView"]]
            width = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4}[acc["type"]]
            code = {5126: "f", 5123: "H"}[acc["componentType"]]
            self.assertGreaterEqual(view["byteOffset"], len(old))
            self.assertEqual(view["byteOffset"] % 4, 0)
            self.assertEqual(view["byteLength"], struct.calcsize("<" + code) * width * acc["count"])
            self.assertLessEqual(view["byteOffset"] + view["byteLength"], len(data))
            raw = struct.unpack_from("<" + code * width * acc["count"], data, view["byteOffset"])
            return [raw[i:i+width] for i in range(0, len(raw), width)]
        attrs = primitive["attributes"]
        positions = read(attrs["POSITION"])
        normals = read(attrs["NORMAL"])
        uv = read(attrs["TEXCOORD_0"])
        joints = read(attrs["JOINTS_0"])
        weights = read(attrs["WEIGHTS_0"])
        indices = [x[0] for x in read(primitive["indices"])]
        self.assertEqual(len(positions), 612)
        self.assertEqual(len(indices), 204 * 3)
        self.assertEqual(len(normals), len(positions))
        self.assertEqual(len(joints), len(weights))
        self.assertEqual(len(joints), len(positions))
        self.assertEqual(len(uv), len(positions))
        self.assertTrue(all(0 <= i < len(positions) for i in indices))
        self.assertTrue(all(math.isfinite(x) for pos in positions for x in pos))
        for normal, joint, weight, coord in zip(normals, joints, weights, uv):
            self.assertAlmostEqual(sum(x*x for x in normal), 1, places=5)
            self.assertTrue(all(0 <= x < 17 for x in joint))
            self.assertEqual(weight, (1.0, 0.0, 0.0, 0.0))
            self.assertTrue(all(0 <= x <= 1 for x in coord))
        self.assertGreater(max(v[1] for v in positions), 2.2)

    def test_warden_import_preflight_is_read_only_and_rejects_incompatible_assets(self):
        import ast
        script = (ROOT / "Content/Python/validate_warden_production_rigs.py").read_text()
        tree = ast.parse(script)
        constants = [node for node in tree.body if isinstance(node, ast.Assign)
                     and isinstance(node.targets[0], ast.Name)
                     and node.targets[0].id in {"ROOT", "VARIANTS", "CLIPS"}]
        validator = next(node for node in tree.body if isinstance(node, ast.FunctionDef)
                         and node.name == "validate")
        env = {}
        exec(compile(ast.Module(body=constants+[validator], type_ignores=[]), "<rig preflight>", "exec"), env)
        class Mesh:
            def __init__(self, skeleton): self.skeleton = skeleton
            def get_editor_property(self, name): return getattr(self, name)
        class Sequence(Mesh):
            enable_root_motion = False
        assets = {}
        for variant in env["VARIANTS"]:
            skeleton = object()
            folder = env["ROOT"] + "/" + variant
            assets[folder + "/SK_MF_" + variant] = Mesh(skeleton)
            for clip in env["CLIPS"]:
                assets[folder + "/A_MF_" + variant + "_" + clip] = Sequence(skeleton)
        validate = env["validate"]
        self.assertEqual(len(assets), 30)
        self.assertEqual(validate(assets.get, Mesh, Sequence), [])
        folder = env["ROOT"] + "/AshenWarden"
        path = folder + "/A_MF_AshenWarden_Run"
        assets[path].enable_root_motion = True
        assets[path].skeleton = object()
        errors = validate(assets.get, Mesh, Sequence)
        self.assertEqual(len(errors), 2)
        self.assertTrue(any("skeleton mismatch" in error for error in errors))
        self.assertTrue(any("Root motion" in error for error in errors))
        self.assertTrue(assets[path].enable_root_motion)
        del assets[path]
        self.assertEqual(len(validate(assets.get, Mesh, Sequence)), 1)
        self.assertEqual(len(validate(lambda path: None, Mesh, Sequence)), 3)
        for token in ("save_loaded_asset(", "delete_asset(", "set_editor_property(", "import_asset_tasks("):
            self.assertNotIn(token, script)

    def test_moonfang_quadruped_rig_geometry_and_motion(self):
        import base64
        import struct
        rig = json.loads((ART / "Rigs/SK_MF_Moonfang.gltf").read_text())
        raw = base64.b64decode(rig["buffers"][0]["uri"].split(",", 1)[1], validate=True)
        self.assertEqual(len(raw), rig["buffers"][0]["byteLength"])
        self.assertEqual(rig["skins"][0]["joints"], list(range(12)))
        self.assertEqual(len(rig["nodes"]), 13)
        self.assertEqual(len(rig["materials"]), 3)
        def read(i):
            a = rig["accessors"][i]
            v = rig["bufferViews"][a["bufferView"]]
            width = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT4": 16}[a["type"]]
            code = {5126: "f", 5123: "H"}[a["componentType"]]
            self.assertEqual(v["byteOffset"] % 4, 0)
            self.assertEqual(v["byteLength"], a["count"] * width * struct.calcsize(code))
            self.assertLessEqual(v["byteOffset"] + v["byteLength"], len(raw))
            data = struct.unpack_from("<" + code * a["count"] * width, raw, v["byteOffset"])
            return [data[k:k+width] for k in range(0, len(data), width)]
        parents = {}
        for i, node in enumerate(rig["nodes"][:12]):
            for child in node.get("children", []):
                self.assertNotIn(child, parents)
                parents[child] = i
                self.assertGreater(child, i)
        self.assertEqual(set(parents), set(range(1, 12)))
        translations = []
        for i, node in enumerate(rig["nodes"][:12]):
            origin = translations[parents[i]] if i else (0, 0, 0)
            translations.append(tuple(a+b for a,b in zip(origin, node["translation"])))
        matrices = read(rig["skins"][0]["inverseBindMatrices"])
        self.assertEqual(len(matrices), 12)
        for pos, matrix in zip(translations, matrices):
            for actual, expected in zip(matrix, (1,0,0,0,0,1,0,0,0,0,1,0,-pos[0],-pos[1],-pos[2],1)):
                self.assertAlmostEqual(actual, expected, places=5)
        triangles = 0
        weighted = set()
        for primitive in rig["meshes"][0]["primitives"]:
            attrs = primitive["attributes"]
            positions = read(attrs["POSITION"])
            normals = read(attrs["NORMAL"])
            joints = read(attrs["JOINTS_0"])
            weights = read(attrs["WEIGHTS_0"])
            uv = read(attrs["TEXCOORD_0"])
            indices = [v[0] for v in read(primitive["indices"])]
            self.assertEqual(len(indices) % 3, 0)
            triangles += len(indices) // 3
            self.assertTrue(all(0 <= i < len(positions) for i in indices))
            self.assertEqual(len(positions), len(normals))
            self.assertEqual(len(positions), len(joints))
            self.assertEqual(len(positions), len(weights))
            self.assertEqual(len(positions), len(uv))
            for normal, joint, weight, coord in zip(normals, joints, weights, uv):
                self.assertAlmostEqual(sum(x*x for x in normal), 1, places=5)
                self.assertTrue(all(0 <= x < 12 for x in joint))
                self.assertEqual(weight, (1.0, 0.0, 0.0, 0.0))
                self.assertTrue(all(0 <= x <= 1 for x in coord))
                weighted.add(joint[0])
            self.assertTrue(all(math.isfinite(x) for pos in positions for x in pos))
        self.assertEqual(triangles, 1356)
        self.assertEqual(weighted, set(range(1, 12)))
        self.assertEqual([a["name"] for a in rig["animations"]], ["Idle", "Walk", "Bite", "HitReact", "Sprint", "Alert", "Lunge", "Defeat"])
        self.assertEqual(sum(len(a["channels"]) for a in rig["animations"][4:]), 35)
        self.assertEqual([len(a["channels"]) for a in rig["animations"][4:]], [8, 6, 10, 11])
        for animation in rig["animations"]:
            targets = set()
            for channel in animation["channels"]:
                node = channel["target"]["node"]
                self.assertIn(node, range(1, 12))
                self.assertNotIn(node, targets)
                targets.add(node)
                self.assertEqual(channel["target"]["path"], "rotation")
                sampler = animation["samplers"][channel["sampler"]]
                times = [x[0] for x in read(sampler["input"])]
                rotations = read(sampler["output"])
                self.assertEqual(len(times), len(rotations))
                self.assertEqual(times[0], 0)
                self.assertTrue(all(a < b for a,b in zip(times,times[1:])))
                for q in rotations:
                    self.assertAlmostEqual(sum(x*x for x in q), 1, places=5)
                if animation["name"] in {"Idle", "Walk", "Sprint"}:
                    self.assertEqual(rotations[0], rotations[-1])

    def test_veilwing_flying_rig_geometry_and_motion(self):
        import base64
        import struct
        rig = json.loads((ART / "Rigs/SK_MF_Veilwing.gltf").read_text())
        raw = base64.b64decode(rig["buffers"][0]["uri"].split(",", 1)[1], validate=True)
        self.assertEqual(len(raw), rig["buffers"][0]["byteLength"])
        self.assertEqual(rig["skins"][0]["joints"], list(range(11)))
        self.assertEqual(len(rig["nodes"]), 12)
        self.assertEqual(len(rig["materials"]), 3)
        self.assertTrue(rig["materials"][1]["doubleSided"])
        def read(i):
            a = rig["accessors"][i]
            v = rig["bufferViews"][a["bufferView"]]
            width = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT4": 16}[a["type"]]
            code = {5126: "f", 5123: "H"}[a["componentType"]]
            self.assertEqual(v["byteOffset"] % 4, 0)
            self.assertEqual(v["byteLength"], a["count"] * width * struct.calcsize(code))
            self.assertLessEqual(v["byteOffset"] + v["byteLength"], len(raw))
            data = struct.unpack_from("<" + code * a["count"] * width, raw, v["byteOffset"])
            return [data[k:k+width] for k in range(0, len(data), width)]
        parents = {}
        for i, node in enumerate(rig["nodes"][:11]):
            for child in node.get("children", []):
                self.assertNotIn(child, parents)
                parents[child] = i
                self.assertGreater(child, i)
        self.assertEqual(set(parents), set(range(1, 11)))
        translations = []
        for i, node in enumerate(rig["nodes"][:11]):
            origin = translations[parents[i]] if i else (0, 0, 0)
            translations.append(tuple(a+b for a,b in zip(origin, node["translation"])))
        matrices = read(rig["skins"][0]["inverseBindMatrices"])
        self.assertEqual(len(matrices), 11)
        for pos, matrix in zip(translations, matrices):
            for actual, expected in zip(matrix, (1,0,0,0,0,1,0,0,0,0,1,0,-pos[0],-pos[1],-pos[2],1)):
                self.assertAlmostEqual(actual, expected, places=5)
        triangles = 0
        weighted = set()
        for primitive in rig["meshes"][0]["primitives"]:
            attrs = primitive["attributes"]
            positions = read(attrs["POSITION"])
            normals = read(attrs["NORMAL"])
            joints = read(attrs["JOINTS_0"])
            weights = read(attrs["WEIGHTS_0"])
            uv = read(attrs["TEXCOORD_0"])
            indices = [v[0] for v in read(primitive["indices"])]
            self.assertEqual(len(indices) % 3, 0)
            triangles += len(indices) // 3
            self.assertTrue(all(0 <= i < len(positions) for i in indices))
            self.assertEqual(len(positions), len(normals))
            self.assertEqual(len(positions), len(joints))
            self.assertEqual(len(positions), len(weights))
            self.assertEqual(len(positions), len(uv))
            for normal, joint, weight, coord in zip(normals, joints, weights, uv):
                self.assertAlmostEqual(sum(x*x for x in normal), 1, places=5)
                self.assertTrue(all(0 <= x < 11 for x in joint))
                self.assertEqual(weight, (1.0, 0.0, 0.0, 0.0))
                self.assertTrue(all(0 <= x <= 1 for x in coord))
                weighted.add(joint[0])
            self.assertTrue(all(math.isfinite(x) for pos in positions for x in pos))
        self.assertEqual(triangles, 618)
        self.assertEqual(weighted, set(range(1, 11)))
        self.assertEqual([a["name"] for a in rig["animations"]], ["Flap", "Glide", "Dive", "HitReact", "PerchIdle"])
        self.assertEqual(sum(len(a["channels"]) for a in rig["animations"]), 27)
        self.assertEqual([len(a["channels"]) for a in rig["animations"]], [6, 5, 6, 5, 5])
        for animation in rig["animations"]:
            targets = set()
            for channel in animation["channels"]:
                node = channel["target"]["node"]
                self.assertIn(node, range(1, 11))
                self.assertNotIn(node, targets)
                targets.add(node)
                self.assertEqual(channel["target"]["path"], "rotation")
                sampler = animation["samplers"][channel["sampler"]]
                times = [x[0] for x in read(sampler["input"])]
                rotations = read(sampler["output"])
                self.assertEqual(len(times), len(rotations))
                self.assertEqual(times[0], 0)
                self.assertTrue(all(a < b for a,b in zip(times,times[1:])))
                for q in rotations:
                    self.assertAlmostEqual(sum(x*x for x in q), 1, places=5)
                if animation["name"] in {"Flap", "Glide", "PerchIdle"}:
                    self.assertEqual(rotations[0], rotations[-1])

    def test_ashen_boss_motion_preserves_source_and_validates_new_clips(self):
        import base64
        import struct
        rigs = ART / "Rigs"
        source = json.loads((rigs / "SK_MF_AshenWarden.gltf").read_text())
        boss = json.loads((rigs / "SK_MF_AshenWarden_BossMotion.gltf").read_text())
        for key in ("meshes", "skins", "materials"):
            self.assertEqual(source[key], boss[key])
        self.assertEqual(source["nodes"][:17], boss["nodes"][:17])
        self.assertEqual(source["animations"], boss["animations"][:9])
        for key in ("accessors", "bufferViews"):
            self.assertEqual(source[key], boss[key][:len(source[key])])
        def buffer(asset):
            return base64.b64decode(asset["buffers"][0]["uri"].split(",", 1)[1], validate=True)
        original, data = buffer(source), buffer(boss)
        self.assertEqual(data[:len(original)], original)
        self.assertEqual(len(data), boss["buffers"][0]["byteLength"])
        def read(i):
            acc = boss["accessors"][i]
            view = boss["bufferViews"][acc["bufferView"]]
            width = {"SCALAR": 1, "VEC4": 4}[acc["type"]]
            self.assertEqual(acc["componentType"], 5126)
            offset = view["byteOffset"]
            self.assertEqual(offset % 4, 0)
            self.assertGreaterEqual(offset, len(original))
            self.assertLessEqual(offset + view["byteLength"], len(data))
            self.assertEqual(view["byteLength"], acc["count"] * width * 4)
            raw = struct.unpack_from("<" + "f" * acc["count"] * width, data, offset)
            return [raw[j:j+width] for j in range(0, len(raw), width)]
        clips = boss["animations"][9:]
        self.assertEqual([a["name"] for a in clips], ["BossOverheadSlam", "BossSweepingStrike", "BossPhaseRoar", "BossKneelingRecovery"])
        self.assertEqual([len(a["channels"]) for a in clips], [11, 9, 8, 10])
        for clip in clips:
            targets = set()
            for channel in clip["channels"]:
                node = channel["target"]["node"]
                self.assertIn(node, range(1, 17))
                self.assertNotIn(node, targets)
                targets.add(node)
                self.assertEqual(channel["target"]["path"], "rotation")
                sampler = clip["samplers"][channel["sampler"]]
                times = [t[0] for t in read(sampler["input"])]
                rotations = read(sampler["output"])
                self.assertEqual(len(times), len(rotations))
                self.assertEqual(times[0], 0)
                self.assertTrue(all(math.isfinite(t) for t in times))
                self.assertTrue(all(a < b for a, b in zip(times, times[1:])))
                for q in rotations:
                    self.assertAlmostEqual(sum(x*x for x in q), 1, places=5)
                self.assertEqual(rotations[0], rotations[-1])

    def test_firstlight_civilian_rig_geometry_and_social_motion(self):
        import base64
        import struct
        rig = json.loads((ART / "Rigs/SK_MF_FirstlightCivilian.gltf").read_text())
        raw = base64.b64decode(rig["buffers"][0]["uri"].split(",", 1)[1], validate=True)
        self.assertEqual(len(raw), rig["buffers"][0]["byteLength"])
        self.assertEqual(rig["skins"][0]["joints"], list(range(17)))
        self.assertEqual(len(rig["nodes"]), 18)
        self.assertEqual(len(rig["materials"]), 5)
        def read(i):
            a = rig["accessors"][i]
            v = rig["bufferViews"][a["bufferView"]]
            width = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT4": 16}[a["type"]]
            code = {5126: "f", 5123: "H"}[a["componentType"]]
            self.assertEqual(v["byteOffset"] % 4, 0)
            self.assertEqual(v["byteLength"], a["count"] * width * struct.calcsize(code))
            self.assertLessEqual(v["byteOffset"] + v["byteLength"], len(raw))
            data = struct.unpack_from("<" + code * a["count"] * width, raw, v["byteOffset"])
            return [data[k:k+width] for k in range(0, len(data), width)]
        parents = {}
        for i, node in enumerate(rig["nodes"][:17]):
            for child in node.get("children", []):
                self.assertNotIn(child, parents)
                parents[child] = i
                self.assertGreater(child, i)
        self.assertEqual(set(parents), set(range(1, 17)))
        translations = []
        for i, node in enumerate(rig["nodes"][:17]):
            origin = translations[parents[i]] if i else (0, 0, 0)
            translations.append(tuple(a+b for a,b in zip(origin, node["translation"])))
        matrices = read(rig["skins"][0]["inverseBindMatrices"])
        self.assertEqual(len(matrices), 17)
        for pos, matrix in zip(translations, matrices):
            for actual, expected in zip(matrix, (1,0,0,0,0,1,0,0,0,0,1,0,-pos[0],-pos[1],-pos[2],1)):
                self.assertAlmostEqual(actual, expected, places=5)
        triangles = 0
        weighted = set()
        for primitive in rig["meshes"][0]["primitives"]:
            attrs = primitive["attributes"]
            positions = read(attrs["POSITION"])
            normals = read(attrs["NORMAL"])
            joints = read(attrs["JOINTS_0"])
            weights = read(attrs["WEIGHTS_0"])
            uv = read(attrs["TEXCOORD_0"])
            indices = [v[0] for v in read(primitive["indices"])]
            self.assertEqual(len(indices) % 3, 0)
            triangles += len(indices) // 3
            self.assertTrue(all(0 <= i < len(positions) for i in indices))
            self.assertEqual(len(positions), len(normals))
            self.assertEqual(len(positions), len(joints))
            self.assertEqual(len(positions), len(weights))
            self.assertEqual(len(positions), len(uv))
            for normal, joint, weight, coord in zip(normals, joints, weights, uv):
                self.assertAlmostEqual(sum(x*x for x in normal), 1, places=5)
                self.assertTrue(all(0 <= x < 17 for x in joint))
                self.assertEqual(weight, (1.0, 0.0, 0.0, 0.0))
                self.assertTrue(all(0 <= x <= 1 for x in coord))
                weighted.add(joint[0])
            self.assertTrue(all(math.isfinite(x) for pos in positions for x in pos))
        self.assertEqual(triangles, 1132)
        self.assertEqual(weighted, set(range(1, 17)))
        self.assertEqual([a["name"] for a in rig["animations"]], ["Idle", "Walk", "Greet", "Talk", "Fear"])
        self.assertEqual(sum(len(a["channels"]) for a in rig["animations"]), 30)
        self.assertEqual([len(a["channels"]) for a in rig["animations"]], [4, 7, 5, 6, 8])
        for animation in rig["animations"]:
            targets = set()
            for channel in animation["channels"]:
                node = channel["target"]["node"]
                self.assertIn(node, range(1, 17))
                self.assertNotIn(node, targets)
                targets.add(node)
                self.assertEqual(channel["target"]["path"], "rotation")
                sampler = animation["samplers"][channel["sampler"]]
                times = [x[0] for x in read(sampler["input"])]
                rotations = read(sampler["output"])
                self.assertEqual(len(times), len(rotations))
                self.assertEqual(times[0], 0)
                self.assertTrue(all(a < b for a,b in zip(times,times[1:])))
                for q in rotations:
                    self.assertAlmostEqual(sum(x*x for x in q), 1, places=5)
                if animation["name"] in {"Idle", "Walk", "Talk"}:
                    self.assertEqual(rotations[0], rotations[-1])

    def test_firstlight_merchant_rig_geometry_and_trade_motion(self):
        import base64
        import struct
        rig = json.loads((ART / "Rigs/SK_MF_FirstlightMerchant.gltf").read_text())
        raw = base64.b64decode(rig["buffers"][0]["uri"].split(",", 1)[1], validate=True)
        self.assertEqual(len(raw), rig["buffers"][0]["byteLength"])
        source = json.loads((ART / "Rigs/SK_MF_FirstlightCivilian.gltf").read_text())
        old = base64.b64decode(source["buffers"][0]["uri"].split(",", 1)[1], validate=True)
        self.assertEqual(raw[:len(old)], old)
        self.assertEqual(rig["skins"], source["skins"])
        self.assertEqual(rig["nodes"][:17], source["nodes"][:17])
        self.assertEqual(rig["animations"][:5], source["animations"])
        self.assertEqual(rig["meshes"][0]["primitives"][:5], source["meshes"][0]["primitives"])
        self.assertEqual(rig["accessors"][:len(source["accessors"])], source["accessors"])
        self.assertEqual(rig["bufferViews"][:len(source["bufferViews"])], source["bufferViews"])
        self.assertEqual(rig["skins"][0]["joints"], list(range(17)))
        self.assertEqual(len(rig["nodes"]), 18)
        self.assertEqual(len(rig["materials"]), 6)
        def read(i):
            a = rig["accessors"][i]
            v = rig["bufferViews"][a["bufferView"]]
            width = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT4": 16}[a["type"]]
            code = {5126: "f", 5123: "H"}[a["componentType"]]
            self.assertEqual(v["byteOffset"] % 4, 0)
            self.assertEqual(v["byteLength"], a["count"] * width * struct.calcsize(code))
            self.assertLessEqual(v["byteOffset"] + v["byteLength"], len(raw))
            data = struct.unpack_from("<" + code * a["count"] * width, raw, v["byteOffset"])
            return [data[k:k+width] for k in range(0, len(data), width)]
        parents = {}
        for i, node in enumerate(rig["nodes"][:17]):
            for child in node.get("children", []):
                self.assertNotIn(child, parents)
                parents[child] = i
                self.assertGreater(child, i)
        self.assertEqual(set(parents), set(range(1, 17)))
        translations = []
        for i, node in enumerate(rig["nodes"][:17]):
            origin = translations[parents[i]] if i else (0, 0, 0)
            translations.append(tuple(a+b for a,b in zip(origin, node["translation"])))
        matrices = read(rig["skins"][0]["inverseBindMatrices"])
        self.assertEqual(len(matrices), 17)
        for pos, matrix in zip(translations, matrices):
            for actual, expected in zip(matrix, (1,0,0,0,0,1,0,0,0,0,1,0,-pos[0],-pos[1],-pos[2],1)):
                self.assertAlmostEqual(actual, expected, places=5)
        triangles = 0
        weighted = set()
        for primitive in rig["meshes"][0]["primitives"]:
            attrs = primitive["attributes"]
            positions = read(attrs["POSITION"])
            normals = read(attrs["NORMAL"])
            joints = read(attrs["JOINTS_0"])
            weights = read(attrs["WEIGHTS_0"])
            uv = read(attrs["TEXCOORD_0"])
            indices = [v[0] for v in read(primitive["indices"])]
            self.assertEqual(len(indices) % 3, 0)
            triangles += len(indices) // 3
            self.assertTrue(all(0 <= i < len(positions) for i in indices))
            self.assertEqual(len(positions), len(normals))
            self.assertEqual(len(positions), len(joints))
            self.assertEqual(len(positions), len(weights))
            self.assertEqual(len(positions), len(uv))
            for normal, joint, weight, coord in zip(normals, joints, weights, uv):
                self.assertAlmostEqual(sum(x*x for x in normal), 1, places=5)
                self.assertTrue(all(0 <= x < 17 for x in joint))
                self.assertEqual(weight, (1.0, 0.0, 0.0, 0.0))
                self.assertTrue(all(0 <= x <= 1 for x in coord))
                weighted.add(joint[0])
            self.assertTrue(all(math.isfinite(x) for pos in positions for x in pos))
        self.assertEqual(triangles, 1240)
        self.assertEqual(weighted, set(range(1, 17)))
        self.assertEqual([a["name"] for a in rig["animations"]], ["Idle", "Walk", "Greet", "Talk", "Fear", "PresentGoods", "CountCoins", "ThankCustomer"])
        self.assertEqual(sum(len(a["channels"]) for a in rig["animations"]), 46)
        self.assertEqual([len(a["channels"]) for a in rig["animations"]], [4, 7, 5, 6, 8, 6, 6, 4])
        for animation in rig["animations"]:
            targets = set()
            for channel in animation["channels"]:
                node = channel["target"]["node"]
                self.assertIn(node, range(1, 17))
                self.assertNotIn(node, targets)
                targets.add(node)
                self.assertEqual(channel["target"]["path"], "rotation")
                sampler = animation["samplers"][channel["sampler"]]
                times = [x[0] for x in read(sampler["input"])]
                rotations = read(sampler["output"])
                self.assertEqual(len(times), len(rotations))
                self.assertEqual(times[0], 0)
                self.assertTrue(all(a < b for a,b in zip(times,times[1:])))
                for q in rotations:
                    self.assertAlmostEqual(sum(x*x for x in q), 1, places=5)
                if animation["name"] in {"Idle", "Walk", "Talk"}:
                    self.assertEqual(rotations[0], rotations[-1])

    def test_firstlight_questkeeper_rig_geometry_and_quest_motion(self):
        import base64
        import struct
        rig = json.loads((ART / "Rigs/SK_MF_FirstlightQuestkeeper.gltf").read_text())
        raw = base64.b64decode(rig["buffers"][0]["uri"].split(",", 1)[1], validate=True)
        self.assertEqual(len(raw), rig["buffers"][0]["byteLength"])
        source = json.loads((ART / "Rigs/SK_MF_FirstlightCivilian.gltf").read_text())
        old = base64.b64decode(source["buffers"][0]["uri"].split(",", 1)[1], validate=True)
        self.assertEqual(raw[:len(old)], old)
        self.assertEqual(rig["skins"], source["skins"])
        self.assertEqual(rig["nodes"][:17], source["nodes"][:17])
        self.assertEqual(rig["animations"][:5], source["animations"])
        self.assertEqual(rig["meshes"][0]["primitives"][:5], source["meshes"][0]["primitives"])
        self.assertEqual(rig["accessors"][:len(source["accessors"])], source["accessors"])
        self.assertEqual(rig["bufferViews"][:len(source["bufferViews"])], source["bufferViews"])
        self.assertEqual(rig["skins"][0]["joints"], list(range(17)))
        self.assertEqual(len(rig["nodes"]), 18)
        self.assertEqual(len(rig["materials"]), 7)
        def read(i):
            a = rig["accessors"][i]
            v = rig["bufferViews"][a["bufferView"]]
            width = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT4": 16}[a["type"]]
            code = {5126: "f", 5123: "H"}[a["componentType"]]
            self.assertEqual(v["byteOffset"] % 4, 0)
            self.assertEqual(v["byteLength"], a["count"] * width * struct.calcsize(code))
            self.assertLessEqual(v["byteOffset"] + v["byteLength"], len(raw))
            data = struct.unpack_from("<" + code * a["count"] * width, raw, v["byteOffset"])
            return [data[k:k+width] for k in range(0, len(data), width)]
        parents = {}
        for i, node in enumerate(rig["nodes"][:17]):
            for child in node.get("children", []):
                self.assertNotIn(child, parents)
                parents[child] = i
                self.assertGreater(child, i)
        self.assertEqual(set(parents), set(range(1, 17)))
        translations = []
        for i, node in enumerate(rig["nodes"][:17]):
            origin = translations[parents[i]] if i else (0, 0, 0)
            translations.append(tuple(a+b for a,b in zip(origin, node["translation"])))
        matrices = read(rig["skins"][0]["inverseBindMatrices"])
        self.assertEqual(len(matrices), 17)
        for pos, matrix in zip(translations, matrices):
            for actual, expected in zip(matrix, (1,0,0,0,0,1,0,0,0,0,1,0,-pos[0],-pos[1],-pos[2],1)):
                self.assertAlmostEqual(actual, expected, places=5)
        triangles = 0
        weighted = set()
        for primitive in rig["meshes"][0]["primitives"]:
            attrs = primitive["attributes"]
            positions = read(attrs["POSITION"])
            normals = read(attrs["NORMAL"])
            joints = read(attrs["JOINTS_0"])
            weights = read(attrs["WEIGHTS_0"])
            uv = read(attrs["TEXCOORD_0"])
            indices = [v[0] for v in read(primitive["indices"])]
            self.assertEqual(len(indices) % 3, 0)
            triangles += len(indices) // 3
            self.assertTrue(all(0 <= i < len(positions) for i in indices))
            self.assertEqual(len(positions), len(normals))
            self.assertEqual(len(positions), len(joints))
            self.assertEqual(len(positions), len(weights))
            self.assertEqual(len(positions), len(uv))
            for normal, joint, weight, coord in zip(normals, joints, weights, uv):
                self.assertAlmostEqual(sum(x*x for x in normal), 1, places=5)
                self.assertTrue(all(0 <= x < 17 for x in joint))
                self.assertEqual(weight, (1.0, 0.0, 0.0, 0.0))
                self.assertTrue(all(0 <= x <= 1 for x in coord))
                weighted.add(joint[0])
            self.assertTrue(all(math.isfinite(x) for pos in positions for x in pos))
        self.assertEqual(triangles, 1252)
        self.assertEqual(weighted, set(range(1, 17)))
        self.assertEqual([a["name"] for a in rig["animations"]], ["Idle", "Walk", "Greet", "Talk", "Fear", "OfferQuest", "PointDirection", "AcknowledgeCompletion"])
        self.assertEqual(sum(len(a["channels"]) for a in rig["animations"]), 46)
        self.assertEqual([len(a["channels"]) for a in rig["animations"]], [4, 7, 5, 6, 8, 6, 4, 6])
        for animation in rig["animations"]:
            targets = set()
            for channel in animation["channels"]:
                node = channel["target"]["node"]
                self.assertIn(node, range(1, 17))
                self.assertNotIn(node, targets)
                targets.add(node)
                self.assertEqual(channel["target"]["path"], "rotation")
                sampler = animation["samplers"][channel["sampler"]]
                times = [x[0] for x in read(sampler["input"])]
                rotations = read(sampler["output"])
                self.assertEqual(len(times), len(rotations))
                self.assertEqual(times[0], 0)
                self.assertTrue(all(a < b for a,b in zip(times,times[1:])))
                for q in rotations:
                    self.assertAlmostEqual(sum(x*x for x in q), 1, places=5)
                if animation["name"] in {"Idle", "Walk", "Talk"}:
                    self.assertEqual(rotations[0], rotations[-1])

    def test_firstlight_city_guard_rig_geometry_and_patrol_motion(self):
        import base64
        import struct
        rig = json.loads((ART / "Rigs/SK_MF_FirstlightCityGuard.gltf").read_text())
        raw = base64.b64decode(rig["buffers"][0]["uri"].split(",", 1)[1], validate=True)
        self.assertEqual(len(raw), rig["buffers"][0]["byteLength"])
        source = json.loads((ART / "Rigs/SK_MF_FirstlightCivilian.gltf").read_text())
        old = base64.b64decode(source["buffers"][0]["uri"].split(",", 1)[1], validate=True)
        self.assertEqual(raw[:len(old)], old)
        self.assertEqual(rig["skins"], source["skins"])
        self.assertEqual(rig["nodes"][:17], source["nodes"][:17])
        self.assertEqual(rig["animations"][:5], source["animations"])
        self.assertEqual(rig["meshes"][0]["primitives"][:5], source["meshes"][0]["primitives"])
        self.assertEqual(rig["accessors"][:len(source["accessors"])], source["accessors"])
        self.assertEqual(rig["bufferViews"][:len(source["bufferViews"])], source["bufferViews"])
        self.assertEqual(rig["skins"][0]["joints"], list(range(17)))
        self.assertEqual(len(rig["nodes"]), 18)
        self.assertEqual(len(rig["materials"]), 7)
        def read(i):
            a = rig["accessors"][i]
            v = rig["bufferViews"][a["bufferView"]]
            width = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT4": 16}[a["type"]]
            code = {5126: "f", 5123: "H"}[a["componentType"]]
            self.assertEqual(v["byteOffset"] % 4, 0)
            self.assertEqual(v["byteLength"], a["count"] * width * struct.calcsize(code))
            self.assertLessEqual(v["byteOffset"] + v["byteLength"], len(raw))
            data = struct.unpack_from("<" + code * a["count"] * width, raw, v["byteOffset"])
            return [data[k:k+width] for k in range(0, len(data), width)]
        parents = {}
        for i, node in enumerate(rig["nodes"][:17]):
            for child in node.get("children", []):
                self.assertNotIn(child, parents)
                parents[child] = i
                self.assertGreater(child, i)
        self.assertEqual(set(parents), set(range(1, 17)))
        translations = []
        for i, node in enumerate(rig["nodes"][:17]):
            origin = translations[parents[i]] if i else (0, 0, 0)
            translations.append(tuple(a+b for a,b in zip(origin, node["translation"])))
        matrices = read(rig["skins"][0]["inverseBindMatrices"])
        self.assertEqual(len(matrices), 17)
        for pos, matrix in zip(translations, matrices):
            for actual, expected in zip(matrix, (1,0,0,0,0,1,0,0,0,0,1,0,-pos[0],-pos[1],-pos[2],1)):
                self.assertAlmostEqual(actual, expected, places=5)
        triangles = 0
        weighted = set()
        for primitive in rig["meshes"][0]["primitives"]:
            attrs = primitive["attributes"]
            positions = read(attrs["POSITION"])
            normals = read(attrs["NORMAL"])
            joints = read(attrs["JOINTS_0"])
            weights = read(attrs["WEIGHTS_0"])
            uv = read(attrs["TEXCOORD_0"])
            indices = [v[0] for v in read(primitive["indices"])]
            self.assertEqual(len(indices) % 3, 0)
            triangles += len(indices) // 3
            self.assertTrue(all(0 <= i < len(positions) for i in indices))
            self.assertEqual(len(positions), len(normals))
            self.assertEqual(len(positions), len(joints))
            self.assertEqual(len(positions), len(weights))
            self.assertEqual(len(positions), len(uv))
            for normal, joint, weight, coord in zip(normals, joints, weights, uv):
                self.assertAlmostEqual(sum(x*x for x in normal), 1, places=5)
                self.assertTrue(all(0 <= x < 17 for x in joint))
                self.assertEqual(weight, (1.0, 0.0, 0.0, 0.0))
                self.assertTrue(all(0 <= x <= 1 for x in coord))
                weighted.add(joint[0])
            self.assertTrue(all(math.isfinite(x) for pos in positions for x in pos))
        self.assertEqual(triangles, 1344)
        self.assertEqual(weighted, set(range(1, 17)))
        self.assertEqual([a["name"] for a in rig["animations"]], ["Idle", "Walk", "Greet", "Talk", "Fear", "Patrol", "WarnHalt", "Lookout", "Salute"])
        self.assertEqual(sum(len(a["channels"]) for a in rig["animations"]), 51)
        self.assertEqual([len(a["channels"]) for a in rig["animations"]], [4, 7, 5, 6, 8, 8, 5, 4, 4])
        for animation in rig["animations"]:
            targets = set()
            for channel in animation["channels"]:
                node = channel["target"]["node"]
                self.assertIn(node, range(1, 17))
                self.assertNotIn(node, targets)
                targets.add(node)
                self.assertEqual(channel["target"]["path"], "rotation")
                sampler = animation["samplers"][channel["sampler"]]
                times = [x[0] for x in read(sampler["input"])]
                rotations = read(sampler["output"])
                self.assertEqual(len(times), len(rotations))
                self.assertEqual(times[0], 0)
                self.assertTrue(all(a < b for a,b in zip(times,times[1:])))
                for q in rotations:
                    self.assertAlmostEqual(sum(x*x for x in q), 1, places=5)
                if animation["name"] in {"Idle", "Walk", "Talk", "Patrol"}:
                    self.assertEqual(rotations[0], rotations[-1])

    def test_firstlight_guard_combat_motion_preserves_original_art(self):
        import base64
        import struct
        original=json.loads((ART / "Rigs/SK_MF_FirstlightCityGuard.gltf").read_text())
        rig=json.loads((ART / "Rigs/SK_MF_FirstlightCityGuard_CombatMotion.gltf").read_text())
        raw=base64.b64decode(rig["buffers"][0]["uri"].split(",",1)[1],validate=True)
        old=base64.b64decode(original["buffers"][0]["uri"].split(",",1)[1],validate=True)
        self.assertEqual(len(raw),rig["buffers"][0]["byteLength"])
        self.assertEqual(raw[:len(old)],old)
        for key in ("meshes","materials","skins"):
            self.assertEqual(rig[key],original[key])
        self.assertEqual(rig["nodes"][:17],original["nodes"][:17])
        for key in ("accessors","bufferViews","animations"):
            self.assertEqual(rig[key][:len(original[key])],original[key])
        added=rig["animations"][9:]
        self.assertEqual([a["name"] for a in added],["GuardStrike","GuardHeavyStrike","GuardRecover"])
        self.assertEqual([len(a["channels"]) for a in added],[12,12,10])
        def read(index,width):
            acc=rig["accessors"][index]
            view=rig["bufferViews"][acc["bufferView"]]
            self.assertGreaterEqual(view["byteOffset"],len(old))
            self.assertEqual(view["byteOffset"]%4,0)
            self.assertEqual(acc["componentType"],5126)
            self.assertEqual(view["byteLength"],acc["count"]*width*4)
            self.assertLessEqual(view["byteOffset"]+view["byteLength"],len(raw))
            values=struct.unpack_from("<"+"f"*acc["count"]*width,raw,view["byteOffset"])
            return [values[i:i+width] for i in range(0,len(values),width)]
        for animation,duration in zip(added,(1.2,1.65,1.05)):
            targets=set()
            for channel in animation["channels"]:
                target=channel["target"]
                self.assertEqual(target["path"],"rotation")
                self.assertIn(target["node"],range(1,17))
                self.assertNotIn(target["node"],targets)
                targets.add(target["node"])
                sampler=animation["samplers"][channel["sampler"]]
                times=[v[0] for v in read(sampler["input"],1)]
                rotations=read(sampler["output"],4)
                self.assertEqual(len(times),len(rotations))
                self.assertEqual(times[0],0)
                self.assertAlmostEqual(times[-1],duration,places=5)
                self.assertTrue(all(a<b for a,b in zip(times,times[1:])))
                self.assertEqual(rotations[-1],(0.,0.,0.,1.))
                for rotation in rotations:
                    self.assertAlmostEqual(sum(x*x for x in rotation),1.,places=5)

    def test_guard_sword_grip_pivot_and_attachment_contract(self):
        source=(ART/"Meshes/SM_MF_FirstlightGuardSword.obj").read_text()
        vertices=[tuple(map(float,line.split()[1:])) for line in source.splitlines() if line.startswith("v ")]
        self.assertEqual(len(vertices),324)
        self.assertEqual(min(v[2] for v in vertices),-12.)
        self.assertEqual(max(v[2] for v in vertices),80.)
        self.assertEqual(max(abs(v[0]) for v in vertices),9.)
        self.assertEqual({l.split()[1] for l in source.splitlines() if l.startswith("usemtl ")},{"steel","bronze","leather"})
        binding=json.loads((ART/"Rigs/FirstlightGuardSwordAttachment.json").read_text())
        self.assertEqual(binding["bone"],"hand_R")
        self.assertEqual(binding["grip_origin_cm"],[0,0,0])
        self.assertEqual(binding["blade_axis"],"+Z")
        self.assertEqual(binding["collision"],"disabled")
        self.assertFalse(binding["native_binding_verified"])

    def test_pbr_profiles_and_non_destructive_material_installer(self):
        catalog = json.loads((ART / "materials.json").read_text())
        slots = {"bronze", "leather", "steel", "stone", "moonstone"}
        self.assertEqual(set(catalog["materials"]), slots)
        for key, profile in catalog["materials"].items():
            self.assertEqual(len(profile["base_color"]), 3)
            self.assertTrue(all(math.isfinite(v) and 0 <= v <= 1 for v in
                                profile["base_color"] + [profile["metallic"], profile["roughness"]]))
            self.assertEqual(profile["metallic"], float(key in {"bronze", "steel"}))
        script = (ROOT / "Content/Python/install_production_materials.py").read_text()
        for token in ("MP_BASE_COLOR", "MP_METALLIC", "MP_ROUGHNESS",
                      "found != expected", "current is None or current.get_path_name() == DEFAULT",
                      "mesh.set_material(index, materials[slot])", "does_asset_exist(target)"):
            self.assertIn(token, script)
        self.assertLess(script.index("found != expected"), script.index("mesh.set_material(index"))
        self.assertNotIn("delete_asset(", script)

    def test_textured_material_graph_uses_correct_channels_and_fallbacks(self):
        script = (ROOT / "Content/Python/install_production_materials.py").read_text()
        for token in ('("BaseColor", "RGB", unreal.MaterialProperty.MP_BASE_COLOR)',
                      '("Normal", "RGB", unreal.MaterialProperty.MP_NORMAL)',
                      '("ORM", "R", unreal.MaterialProperty.MP_AMBIENT_OCCLUSION)',
                      '("ORM", "G", unreal.MaterialProperty.MP_ROUGHNESS)',
                      '("ORM", "B", unreal.MaterialProperty.MP_METALLIC)',
                      "SAMPLERTYPE_COLOR", "SAMPLERTYPE_NORMAL", "SAMPLERTYPE_MASKS",
                      '("_Textured" if textures else "")',
                      "len(textures) != len(SLOTS)*len(kinds)",
                      "elif textures and current.get_path_name() == previous:"):
            self.assertIn(token, script)
        self.assertLess(script.index("textures = load_texture_pack()"), script.index("mesh.set_material(index"))
        self.assertNotIn("delete_asset(", script)

    def test_material_preflight_rejects_virtual_textures_without_mutating_assets(self):
        import ast
        from types import SimpleNamespace
        script = (ROOT / "Content/Python/install_production_materials.py").read_text()
        tree = ast.parse(script)
        loader = next(node for node in tree.body
                      if isinstance(node, ast.FunctionDef) and node.name == "load_texture_pack")
        class Texture:
            def __init__(self, kind):
                self.properties = {"srgb": kind == "BaseColor",
                                   "compression_settings": {"Normal": "normal", "ORM": "masks"}.get(kind),
                                   "virtual_texture_streaming": False, "never_stream": False}
            def get_editor_property(self, key):
                return self.properties[key]
        slots = {"bronze", "leather", "steel", "stone", "moonstone"}
        root = "/Game/MoonfallProduction/Textures"
        assets = {root + "/T_MF_" + slot.title() + "_" + kind: Texture(kind)
                  for slot in slots for kind in ("BaseColor", "Normal", "ORM")}
        warnings = []
        fake = SimpleNamespace(Texture2D=Texture,
                               TextureCompressionSettings=SimpleNamespace(TC_NORMALMAP="normal", TC_MASKS="masks"),
                               EditorAssetLibrary=SimpleNamespace(does_asset_exist=assets.__contains__, load_asset=assets.get),
                               log_warning=warnings.append)
        env = {"unreal": fake, "SLOTS": slots, "TEXTURE_ROOT": root}
        exec(compile(ast.Module(body=[loader], type_ignores=[]), "<material preflight>", "exec"), env)
        load = env["load_texture_pack"]
        self.assertEqual(len(load()), 15)
        target = root + "/T_MF_Bronze_Normal"
        assets[target].properties["virtual_texture_streaming"] = True
        with self.assertRaisesRegex(RuntimeError, "Virtual textures require different material samplers"):
            load()
        self.assertTrue(assets[target].properties["virtual_texture_streaming"])
        assets[target].properties["virtual_texture_streaming"] = False
        assets[target].properties["never_stream"] = True
        self.assertEqual(len(load()), 15)
        self.assertTrue(assets[target].properties["never_stream"])
        self.assertEqual(len(warnings), 1)
        self.assertIn(target, warnings[0])
        assets.pop(target)
        with self.assertRaisesRegex(RuntimeError, "Import all fifteen"):
            load()
        assets.clear()
        self.assertEqual(load(), {})

    def test_texture_import_validates_existing_and_streams_new_assets(self):
        script = (ROOT / "Content/Python/import_production_textures.py").read_text()
        preflight = script.split("def run():", 1)[1].split("if tasks:", 1)[0]
        self.assertLess(preflight.index("validate_texture(texture, kind, target)"),
                        preflight.index("if not path.is_file()"))
        self.assertIn('texture.set_editor_property("never_stream", False)', script)
        self.assertIn('texture.set_editor_property("virtual_texture_streaming", False)', script)
        self.assertIn("TMGS_FROM_TEXTURE_GROUP", script)
        self.assertIn('task.set_editor_property("replace_existing", False)', script)
        validation = script.split("def validate_texture(", 1)[1].split("def run():", 1)[0]
        self.assertNotIn("set_editor_property", validation)
        self.assertIn("TC_NORMALMAP", validation)
        self.assertIn("TC_MASKS", validation)

    def test_texture_generation_is_repeatable_and_periodic(self):
        import importlib.util
        import struct
        import tempfile
        import zlib
        spec = importlib.util.spec_from_file_location("mf_texture", ART / "generate_texture_maps.py")
        gen = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(gen)
        with tempfile.TemporaryDirectory() as directory:
            output = Path(directory)
            self.assertEqual(gen.generate(64, output), 15)
            files = sorted(output.glob("*.png"))
            self.assertEqual(len(files), 15)
            for path in files:
                data = path.read_bytes()
                self.assertEqual(data[:8], b"\x89PNG\r\n\x1a\n")
                self.assertEqual(struct.unpack(">II", data[16:24]), (64, 64))
                pos, compressed = 8, bytearray()
                while pos < len(data):
                    count = struct.unpack(">I", data[pos:pos+4])[0]
                    kind = data[pos+4:pos+8]
                    payload = data[pos+8:pos+8+count]
                    crc = struct.unpack(">I", data[pos+8+count:pos+12+count])[0]
                    self.assertEqual(crc, zlib.crc32(kind+payload)&0xffffffff)
                    if kind == b"IDAT": compressed.extend(payload)
                    pos += 12+count
                raw = zlib.decompress(compressed)
                self.assertEqual(len(raw), 64*(64*3+1))
                if path.stem.endswith("_ORM"):
                    pixels = [raw[y*193+1:y*193+193] for y in range(64)]
                    metallic = 255 if "Steel" in path.stem or "Bronze" in path.stem else 0
                    self.assertTrue(all(row[i] == metallic for row in pixels for i in range(2,192,3)))
            original = {p.name:p.read_bytes() for p in files}
            gen.generate(64, output)
            self.assertEqual(original, {p.name:p.read_bytes() for p in files})
            files[0].write_bytes(b"protected")
            with self.assertRaises(FileExistsError): gen.generate(64, output)
            self.assertEqual(files[0].read_bytes(), b"protected")
        for name in gen.NAMES:
            self.assertAlmostEqual(gen.height_at(name,.123,.456,101), gen.height_at(name,1.123,.456,101))
            self.assertAlmostEqual(gen.height_at(name,.123,.456,101), gen.height_at(name,.123,1.456,101))
        script = (ROOT / "Content/Python/import_production_textures.py").read_text()
        for token in ('"replace_existing", False', '"srgb", kind == "BaseColor"',
                      "TC_NORMALMAP", "TC_MASKS", "isinstance(texture, unreal.Texture2D)"):
            self.assertIn(token, script)

    def test_optional_niagara_spell_effect_budget_and_fallback(self):
        src = ROOT / "Source" / "MoonfallUnreal"
        pawn = (src / "MoonfallHeroPawn.cpp").read_text()
        header = (src / "MoonfallHeroPawn.h").read_text()
        config = json.loads((ROOT / "MoonfallUnreal.uproject").read_text())
        self.assertIn({"Name":"Niagara","Enabled":True}, config["Plugins"])
        self.assertIn('PrivateDependencyModuleNames.Add("Niagara")', (src / "MoonfallUnreal.Build.cs").read_text())
        self.assertIn("SpellImpactSystems", header)
        fx = pawn.split("bool AMoonfallHeroPawn::TryPlayAuthoredSpellImpact",1)[1].split("void AMoonfallHeroPawn::CastLeft()",1)[0]
        for token in ("bReduceMotion", "NM_DedicatedServer", "Point.ContainsNaN()",
                      "School==3", "SpellImpactSystems.IsValidIndex(School)",
                      "ActiveSpellImpactFX.Num()>=Profile.MaxActive", "SpawnSystemAtLocation(",
                      "ENCPoolMethod::None", "WeakFX", "DestroyComponent()", "2.f,false"):
            self.assertIn(token, fx)
        self.assertLess(fx.index("ActiveSpellImpactFX.Num()>=Profile.MaxActive"), fx.index("SpawnSystemAtLocation("))
        self.assertIn("SpellFXProfile(", fx)
        self.assertIn("FSpellFXProfile{4,20", (src / "MoonfallImpactFeedback.h").read_text())
        self.assertNotIn("TakeSpellDamage", fx)
        self.assertNotIn("Mana -=", fx)
        cast = pawn.split("bool AMoonfallHeroPawn::TryCast(", 1)[1].split("bool AMoonfallHeroPawn::TryPlayAuthoredSpellImpact(", 1)[0]
        cue = cast.split("// Presentation is optional.", 1)[1]
        self.assertIn("if (!TryPlayAuthoredSpellImpact(School, ResolvedImpactPoint, Multiplier)", cue)
        self.assertIn("&& IsValid(this) && !IsActorBeingDestroyed() && GetWorld()", cue)
        for guard in ("ResolvedImpactDamage > 0.f && !bReduceMotion",
                      "GetNetMode()!=NM_DedicatedServer && !ResolvedImpactPoint.ContainsNaN()"):
            self.assertLess(cue.index(guard), cue.index("TryPlayAuthoredSpellImpact("))
        self.assertLess(cue.index("TryPlayAuthoredSpellImpact("), cue.index("DrawDebugSphere("))
        self.assertIn("DrawDebugSphere(GetWorld(),ResolvedImpactPoint", cue)
        self.assertLess(cast.index("Mana -= Costs[School] * Multiplier;"),
                        cast.index("TryPlayAuthoredSpellImpact("))

    def test_cinematic_scalability_and_isolated_lighting(self):
        import configparser
        ini = configparser.ConfigParser()
        ini.read(ROOT / "Config/DefaultScalability.ini")
        for level, bloom in enumerate((1,2,4,5)):
            group = ini["PostProcessQuality@" + str(level)]
            for key in ("r.MotionBlurQuality", "r.DepthOfFieldQuality",
                        "r.SceneColorFringeQuality", "r.LensFlareQuality"):
                self.assertEqual(group.getint(key), 0)
            self.assertEqual(group.getint("r.BloomQuality"), bloom)
        script = (ROOT / "Tools/install_cinematic_preview_lighting.py").read_text()
        for token in ("/Game/NorthernExpanse/Maps/NorthernExpansePreview",
                      "DynamicGlobalIlluminationMethod.LUMEN", "ReflectionMethod.LUMEN",
                      '"motion_blur_amount": 0.0', '"unbound", True',
                      "ScopedEditorTransaction", "existing actors preserved"):
            self.assertIn(token, script)
        self.assertLess(script.index('world.get_path_name()'), script.index("spawn_actor_from_class("))
        self.assertNotIn("save_current_level(", script)

    def test_nanite_benchmarks_leave_runtime_meshes_untouched(self):
        script = (ROOT / "Tools/create_nanite_benchmark_assets.py").read_text()
        for token in ('DEST = "/Game/MoonfallProduction/NanitePreview"',
                      'NAMES = ("SM_MF_GothicColumn", "SM_MF_LunarReliquary")',
                      "duplicate_asset(source, target)", 'set_editor_property("enabled", True)',
                      'set_editor_property("keep_percent_triangles", 1.0)',
                      'set_editor_property("fallback_percent_triangles", 1.0)',
                      "NaniteFallbackTarget.PERCENT_TRIANGLES",
                      "editor.set_nanite_settings(mesh, settings, True)"):
            self.assertIn(token, script)
        self.assertLess(script.index("does_asset_exist(target)"), script.index("duplicate_asset(source, target)"))
        self.assertLess(script.index("duplicate_asset(source, target)"), script.index("editor.set_nanite_settings("))
        self.assertNotIn("delete_asset(", script)

    def test_warden_skin_and_animation_source(self):
        import base64
        import struct
        asset = json.loads((ART / "Rigs/SK_MF_FirstlightWarden.gltf").read_text())
        self.assertEqual(asset["asset"]["version"], "2.0")
        buffer = asset["buffers"][0]
        raw = base64.b64decode(buffer["uri"].split(",",1)[1], validate=True)
        self.assertEqual(len(raw), buffer["byteLength"])
        dimensions = {"SCALAR":1, "VEC2":2, "VEC3":3, "VEC4":4, "MAT4":16}
        formats = {5126:"f", 5123:"H"}
        def read(index):
            a = asset["accessors"][index]
            view = asset["bufferViews"][a["bufferView"]]
            count = a["count"] * dimensions[a["type"]]
            fmt = "<" + str(count) + formats[a["componentType"]]
            self.assertEqual(view["byteOffset"] % 4, 0)
            self.assertEqual(struct.calcsize(fmt), view["byteLength"])
            self.assertLessEqual(view["byteOffset"] + view["byteLength"], len(raw))
            values = struct.unpack_from(fmt, raw, view["byteOffset"])
            self.assertTrue(all(math.isfinite(v) for v in values))
            return values
        for index in range(len(asset["accessors"])):
            read(index)
        skin = asset["skins"][0]
        self.assertEqual(len(skin["joints"]), 17)
        self.assertEqual(len(set(skin["joints"])), 17)
        self.assertEqual(len(read(skin["inverseBindMatrices"])), 17*16)
        total_triangles = 0
        for primitive in asset["meshes"][0]["primitives"]:
            attrs = primitive["attributes"]
            pos = read(attrs["POSITION"])
            joints = read(attrs["JOINTS_0"])
            weights = read(attrs["WEIGHTS_0"])
            count = len(pos)//3
            self.assertEqual(len(joints), count*4)
            self.assertEqual(len(weights), count*4)
            self.assertTrue(all(0 <= j < 17 for j in joints))
            for i in range(0,len(weights),4):
                self.assertAlmostEqual(sum(weights[i:i+4]), 1.0)
                self.assertTrue(all(0 <= w <= 1 for w in weights[i:i+4]))
            indices = read(primitive["indices"])
            self.assertEqual(len(indices)%3, 0)
            self.assertTrue(all(0 <= i < count for i in indices))
            for i in range(0,len(indices),3):
                self.assertEqual(len(set(indices[i:i+3])), 3)
            total_triangles += len(indices)//3
        self.assertEqual(total_triangles, 1296)
        self.assertEqual({a["name"] for a in asset["animations"]},
                         {"Idle","Walk","Attack","Guard","HitReact"})
        for clip in asset["animations"]:
            for channel in clip["channels"]:
                self.assertIn(channel["target"]["node"], skin["joints"])
                sampler = clip["samplers"][channel["sampler"]]
                times, rotations = read(sampler["input"]), read(sampler["output"])
                self.assertEqual(times[0], 0)
                self.assertTrue(all(b > a for a,b in zip(times,times[1:])))
                self.assertEqual(len(rotations), len(times)*4)
                for i in range(0,len(rotations),4):
                    self.assertAlmostEqual(sum(q*q for q in rotations[i:i+4]), 1.0, places=5)

    def test_ornate_warden_is_real_skinned_geometry_and_preserves_original(self):
        import base64
        import struct
        original = json.loads((ART / "Rigs/SK_MF_FirstlightWarden.gltf").read_text())
        asset = json.loads((ART / "Rigs/SK_MF_FirstlightWarden_Ornate.gltf").read_text())
        raw = base64.b64decode(asset["buffers"][0]["uri"].split(",", 1)[1], validate=True)
        old = base64.b64decode(original["buffers"][0]["uri"].split(",", 1)[1], validate=True)
        self.assertEqual(len(raw), asset["buffers"][0]["byteLength"])
        self.assertEqual(raw[:len(old)], old)
        self.assertEqual(asset["skins"], original["skins"])
        self.assertEqual(asset["animations"], original["animations"])
        self.assertEqual(asset["nodes"][:17], original["nodes"][:17])
        self.assertEqual(len(asset["materials"]), 7)
        self.assertEqual(asset["meshes"][0]["primitives"][:3], original["meshes"][0]["primitives"])
        def read(index):
            a = asset["accessors"][index]
            v = asset["bufferViews"][a["bufferView"]]
            dim = {"SCALAR":1, "VEC2":2, "VEC3":3, "VEC4":4}[a["type"]]
            fmt = "<" + str(a["count"] * dim) + {5126:"f", 5123:"H"}[a["componentType"]]
            self.assertEqual(v["byteOffset"] % 4, 0)
            self.assertEqual(struct.calcsize(fmt), v["byteLength"])
            self.assertLessEqual(v["byteOffset"] + v["byteLength"], len(raw))
            return struct.unpack_from(fmt, raw, v["byteOffset"])
        new = asset["meshes"][0]["primitives"][3:]
        self.assertEqual(len(new), 4)
        attrs = new[0]["attributes"]
        self.assertTrue(all(p["attributes"] == attrs for p in new))
        pos, normals, uv = (read(attrs[k]) for k in ("POSITION", "NORMAL", "TEXCOORD_0"))
        joints, weights = (read(attrs[k]) for k in ("JOINTS_0", "WEIGHTS_0"))
        count = len(pos)//3
        self.assertEqual(count, 21673)
        self.assertEqual(len(normals), count*3)
        self.assertEqual(len(uv), count*2)
        self.assertEqual(len(joints), count*4)
        self.assertEqual(len(weights), count*4)
        self.assertTrue(all(math.isfinite(v) for v in pos + normals + uv))
        self.assertTrue(all(0 <= j < 17 for j in joints))
        for i in range(0, len(weights), 4):
            self.assertEqual(weights[i:i+4], (1.0, 0.0, 0.0, 0.0))
        for i in range(0, len(normals), 3):
            self.assertAlmostEqual(sum(v*v for v in normals[i:i+3]), 1.0, places=5)
        triangles = 0
        for p in new:
            indices = read(p["indices"])
            self.assertEqual(len(indices)%3, 0)
            self.assertTrue(all(i < count for i in indices))
            triangles += len(indices)//3
        self.assertEqual(triangles, 33632)

    def test_ornate_warden_embedded_pbr_textures(self):
        import base64
        import struct
        import zlib
        asset = json.loads((ART / "Rigs/SK_MF_FirstlightWarden_Ornate.gltf").read_text())
        self.assertEqual(len(asset["images"]), 12)
        self.assertEqual(len(asset["textures"]), 12)
        for i, material in enumerate(asset["materials"][3:]):
            pbr = material["pbrMetallicRoughness"]
            self.assertEqual(pbr["baseColorTexture"]["index"], i*3)
            self.assertEqual(material["normalTexture"]["index"], i*3+1)
            self.assertEqual(pbr["metallicRoughnessTexture"]["index"], i*3+2)
            self.assertEqual(material["occlusionTexture"]["index"], i*3+2)
        for i, image in enumerate(asset["images"]):
            self.assertEqual(asset["textures"][i]["source"], i)
            raw = base64.b64decode(image["uri"].split(",",1)[1], validate=True)
            self.assertEqual(raw[:8], bytes((137,80,78,71,13,10,26,10)))
            offset, data, palette = 8, bytearray(), None
            while offset < len(raw):
                length = struct.unpack_from(">I", raw, offset)[0]
                kind = raw[offset+4:offset+8]
                payload = raw[offset+8:offset+8+length]
                crc = struct.unpack_from(">I", raw, offset+8+length)[0]
                self.assertEqual(zlib.crc32(kind+payload) & 0xffffffff, crc)
                if kind == b"IHDR":
                    self.assertEqual(struct.unpack(">IIBBBBB", payload), (256,256,8,3,0,0,0))
                elif kind == b"PLTE":
                    palette = payload
                elif kind == b"IDAT":
                    data.extend(payload)
                offset += 12+length
            self.assertEqual(offset, len(raw))
            self.assertEqual(len(palette), 768)
            pixels = zlib.decompress(data)
            self.assertEqual(len(pixels), 256*257)
            self.assertTrue(all(pixels[y*257] == 0 for y in range(256)))
            self.assertGreater(len(set(pixels)), 5)

    def test_pc_audit_is_local_read_only_and_does_not_claim_gpu_support(self):
        script = (ROOT / "Build/Get-MoonfallPCAudit.ps1").read_text()
        for token in ("Win32_Processor", "Win32_OperatingSystem", "Win32_VideoController",
                      "TotalVisibleMemorySize", "NumberOfLogicalProcessors", "DriverVersion",
                      "DirectX12FeatureSupport = 'Not tested'", "DedicatedVRAM = 'Not determined'",
                      "MeasuredFPS = 'Not tested'", "ConvertTo-Json"):
            self.assertIn(token, script)
        for token in ("Invoke-WebRequest", "Invoke-RestMethod", "Set-CimInstance", "Set-ItemProperty",
                      "Out-File", "Set-Content", "Start-Process", "RunAs"):
            self.assertNotIn(token, script)
        hud = (ROOT / "Source/MoonfallUnreal/MoonfallCombatHUD.cpp").read_text()
        audit = hud.split("// Static hardware inventory only",1)[1].split("DrawText(HelpText",1)[0]
        for token in ("MenuWidth>=480.f", "MenuHeight>=460.f", "static const uint64 RAMGiB",
                      "FPlatformMemory::GetConstants().TotalPhysical", "NumberOfCoresIncludingHyperthreads()",
                      "PC AUDIT"):
            self.assertIn(token, audit)
        self.assertNotIn("ApplySettings", audit)

    def test_pc_audit_reports_active_renderer_without_guessing_capabilities(self):
        source = ROOT / "Source/MoonfallUnreal"
        hud = (source / "MoonfallCombatHUD.cpp").read_text()
        self.assertIn('PrivateDependencyModuleNames.Add("RHI")', (source / "MoonfallUnreal.Build.cs").read_text())
        block = hud.split("// Report the active RHI",1)[1].split("DrawText(HelpText",1)[0]
        for token in ("GRHIAdapterName.IsEmpty()", "GRHIAdapterName.Left(40)",
                      "GDynamicRHI?FString(GDynamicRHI->GetName())", 'TEXT("Unknown GPU")',
                      "MenuHeight>=540.f", "MenuTop+42.f"):
            self.assertIn(token, block)
        for token in ("ApplySettings", "SetOverallScalabilityLevel", "ExecuteConsoleCommand"):
            self.assertNotIn(token, block)

    def test_memory_audit_is_cached_and_reports_unknown_safely(self):
        source = ROOT / "Source/MoonfallUnreal"
        pawn = (source / "MoonfallHeroPawn.cpp").read_text()
        hud = (source / "MoonfallCombatHUD.cpp").read_text()
        audit = pawn.split("void AMoonfallHeroPawn::RefreshGraphicsMemoryAudit()",1)[1].split("void AMoonfallHeroPawn::OptionsUp()",1)[0]
        for token in ("AuditDedicatedVideoMemory=AuditTextureMemory=AuditTexturePool=-1",
                      "NM_DedicatedServer", "!GDynamicRHI", "RHIGetTextureMemoryStats(Stats)",
                      "Stats.DedicatedVideoMemory>0", "Stats.AllocatedMemorySize>0",
                      "Stats.TexturePoolSize>0"):
            self.assertIn(token, audit)
        self.assertIn("if (bOptionsOpen) RefreshGraphicsMemoryAudit();", pawn)
        self.assertIn('TEXT("VRAM unknown")', hud)
        self.assertNotIn("RHIGetTextureMemoryStats", hud)
        self.assertNotIn("ApplySettings", audit)

    def test_bug_report_is_explicit_local_bounded_and_accessible(self):
        source = ROOT / "Source/MoonfallUnreal"
        pawn = (source / "MoonfallHeroPawn.cpp").read_text()
        hud = (source / "MoonfallCombatHUD.cpp").read_text()
        audit = pawn.split("void AMoonfallHeroPawn::ExportBugReport()",1)[1].split("void AMoonfallHeroPawn::RefreshGraphicsMemoryAudit()",1)[0]
        for token in ("!bOptionsOpen", "!IsLocallyControlled()", "NM_DedicatedServer",
                      "Now-LastBugReportAt<5.0", "FJsonSerializer::Serialize",
                      "FPaths::ProjectSavedDir()", 'TEXT("BugReports")',
                      "FGuid::NewGuid()", "SaveStringToFile", "REPORT SAVED", "SAVE FAILED",
                      "one_percent_low_fps", "gpu_ms_estimate", "gameplay_sample_ready"):
            self.assertIn(token, audit)
        for token in ("LoadFileToString", "GetUserName", "GetComputerName", "HttpModule",
                      "LaunchURL", "SaveGameToSlot", "ApplySettings"):
            self.assertNotIn(token, audit)
        self.assertIn('ActionName="BugReport",Key=F8', (ROOT / "Config/DefaultInput.ini").read_text())
        self.assertIn('if (bOptionsOpen) { ExportBugReport(); return; }', pawn)
        self.assertIn('MouseY>=MenuTop+42.f && MouseY<=MenuTop+60.f', pawn)
        self.assertIn('REPORT [F8/R3]', hud)
        self.assertIn('MenuTop+42.f,140.f,18.f', hud)

    def test_crash_recovery_snapshots_are_local_throttled_and_lifecycle_scoped(self):
        pawn = (ROOT / "Source/MoonfallUnreal/MoonfallHeroPawn.cpp").read_text()
        recovery = pawn.split("void AMoonfallHeroPawn::UpdateRecoverySnapshot(double Now)",1)[1].split("void AMoonfallHeroPawn::ExportBugReport()",1)[0]
        for token in ("EWorldType::Game", "NM_DedicatedServer", "!IsLocallyControlled()",
                      "Now+10.0", "Now+60.0", 'TEXT("Recovery")',
                      "RecoverySnapshotPath.IsEmpty()", "FGuid::NewGuid()",
                      "Json.Len()<=32768", "FJsonSerializer::Serialize",
                      "Files.Move(*Previous,*Next,false)", "Files.Move(*Next,*Temp,false)",
                      'TEXT(".previous.json")', 'TEXT(".next.json")',
                      "Super::EndPlay(EndPlayReason)"):
            self.assertIn(token, recovery)
        for token in ("HttpModule", "LaunchURL", "LoadFileToString",
                      "SaveGameToSlot", "GetUserName", "GetComputerName"):
            self.assertNotIn(token, recovery)
        self.assertIn("if (bGameplay) UpdateRecoverySnapshot(Now);", pawn)
        self.assertIn("StageAuditWarmupUntil=-1;", pawn)
        self.assertIn("StageAudit.Reset();", pawn)
        self.assertNotIn("Files.Move(*RecoverySnapshotPath,*Temp,true)", recovery)

    def test_custom_player_physique_pilot(self):
        import base64
        import struct
        asset = json.loads((ART / "Rigs/SK_MF_CustomPlayerPhysiquePilot.gltf").read_text())
        self.assertEqual(asset["asset"]["version"], "2.0")
        raw = base64.b64decode(asset["buffers"][0]["uri"].split(",", 1)[1], validate=True)
        self.assertEqual(len(raw), asset["buffers"][0]["byteLength"])
        def read(index):
            a = asset["accessors"][index]
            v = asset["bufferViews"][a["bufferView"]]
            width = {"SCALAR": 1, "VEC3": 3, "VEC4": 4, "MAT4": 16}[a["type"]]
            fmt = {5121: "B", 5123: "H", 5126: "f"}[a["componentType"]]
            n = a["count"] * width
            self.assertLessEqual(v["byteOffset"] + v["byteLength"], len(raw))
            self.assertEqual(struct.calcsize("<" + fmt * n), v["byteLength"])
            values = struct.unpack_from("<" + fmt * n, raw, v["byteOffset"])
            self.assertTrue(all(math.isfinite(x) for x in values))
            return values
        mesh = asset["meshes"][0]
        self.assertEqual(mesh["extras"]["targetNames"], [
            "MF_PlayerUpperBody", "MF_PlayerCore", "MF_PlayerLegs", "MF_PlayerConditioning"])
        self.assertEqual(mesh["weights"], [0, 0, 0, 0])
        p = mesh["primitives"][0]
        positions = read(p["attributes"]["POSITION"])
        count = len(positions) // 3
        self.assertEqual(count, 1888)
        indices = read(p["indices"])
        self.assertEqual(len(indices), 3736 * 3)
        self.assertLess(max(indices), count)
        joints = read(p["attributes"]["JOINTS_0"])
        weights = read(p["attributes"]["WEIGHTS_0"])
        self.assertEqual(len(joints), count * 4)
        self.assertEqual(len(weights), count * 4)
        skin = asset["skins"][0]
        self.assertEqual(len(skin["joints"]), 18)
        root = skin["skeleton"]
        self.assertNotIn(root, skin["joints"])
        self.assertEqual(asset["scenes"][asset["scene"]]["nodes"], [root])
        children = asset["nodes"][root]["children"]
        self.assertEqual(len(children), 2)
        self.assertEqual(sum("mesh" in asset["nodes"][i] for i in children), 1)
        self.assertEqual(sum(i in skin["joints"] for i in children), 1)
        self.assertEqual(len(read(skin["inverseBindMatrices"])), 18 * 16)
        self.assertLess(max(joints), len(skin["joints"]))
        for i in range(0, len(weights), 4):
            self.assertAlmostEqual(sum(weights[i:i+4]), 1.0, places=5)
            self.assertTrue(all(0 <= w <= 1 for w in weights[i:i+4]))
        normals = read(p["attributes"]["NORMAL"])
        self.assertEqual(len(normals), len(positions))
        for i in range(0, len(normals), 3):
            self.assertAlmostEqual(sum(v*v for v in normals[i:i+3]), 1.0, places=5)
        self.assertEqual(len(p["targets"]), 4)
        for target in p["targets"]:
            delta = read(target["POSITION"])
            self.assertEqual(len(delta), len(positions))
            morph_normals = read(target["NORMAL"])
            self.assertEqual(len(morph_normals), len(positions))
            for i in range(0, len(normals), 3):
                self.assertAlmostEqual(sum((normals[i+k] + morph_normals[i+k])**2
                                           for k in range(3)), 1.0, places=5)
            self.assertTrue(any(abs(x) > 0.0001 for x in delta))
            self.assertLess(max(abs(x) for x in delta), 0.07)
            for i in range(0, len(delta), 3):
                if positions[i+1] >= 1.55:
                    self.assertEqual(delta[i:i+3], (0.0, 0.0, 0.0))

        # Check all 81 combinations of zero, half and full regional growth.
        # A single full-body pose would miss isolated and intermediate folds.
        from itertools import product
        deltas = [read(target["POSITION"]) for target in p["targets"]]
        faces = [tuple(3 * x for x in indices[i:i+3])
                 for i in range(0, len(indices), 3)]
        def face_normal(points, face):
            a, b, c = face
            x, y, z = (points[b+k] - points[a+k] for k in range(3))
            u, v, w = (points[c+k] - points[a+k] for k in range(3))
            return (y*w-z*v, z*u-x*w, x*v-y*u)
        baseline = [face_normal(positions, face) for face in faces]
        areas = [math.sqrt(sum(x*x for x in normal)) for normal in baseline]
        self.assertTrue(all(area > 1e-12 for area in areas))
        for blend in product((0.0, 0.5, 1.0), repeat=4):
            deformed = [value + sum(blend[j] * deltas[j][i] for j in range(4))
                        for i, value in enumerate(positions)]
            for i, face in enumerate(faces):
                normal = face_normal(deformed, face)
                area = math.sqrt(sum(x*x for x in normal))
                ratio = area / areas[i]
                self.assertTrue(0.5 <= ratio <= 2.0,
                                ("excessive local distortion", blend, i, ratio))
                cosine = sum(x*y for x, y in zip(normal, baseline[i])) / (area * areas[i])
                self.assertGreater(cosine, 0.5, ("folded face", blend, i, cosine))

    def test_custom_player_pilot_import_is_isolated(self):
        import ast
        exporter = (ROOT / "Tools/export_custom_player_physique.py").read_text()
        importer = (ROOT / "Content/Python/import_custom_player_physique.py").read_text()
        ast.parse(exporter)
        ast.parse(importer)
        locomotion = (ROOT / "Content/Python/import_custom_player_locomotion.py").read_text()
        ast.parse(locomotion)
        generator = (ROOT / "Tools/animate_custom_player_physique.py").read_text()
        ast.parse(generator)
        for token in ('range(start,end+1)', 'full_frame_min_sole_offset_m',
                      'mixed_triangle_samples', 'for weights in combinations',
                      'full_frame_root_drift_m'):
            self.assertIn(token, generator)
        for token in ('lowest_sole() < rest_sole-0.0005', 'for amount in (2,4,6,8,12,16,20)',
                      'value*factor', 'Ground rotation correction failed before export',
                      'ground_candidates.append(candidates)', 'for links in reversed(predecessors)',
                      'Selected continuous ground pose violates sole constraint',
                      'Ground sole penetrates bind plane after FBX reimport'):
            self.assertIn(token, generator)
        for token in ('mesh.vertex_groups.get("foot_" + side)', 'g.weight >= 0.5',
                      'sole_plane = min(rest[i].z', 'side+"_sole_offset_m"',
                      '"foot_samples":foot_samples', '"ground_contact_verified":False'):
            self.assertIn(token, generator)
        animated_preview = (ROOT / "Tools/preview_animated_custom_player_physique.py").read_text()
        ast.parse(animated_preview)
        for token in ('animated-physique-comparison.svg', 'clip.get("sha256")', 'obj.to_mesh()',
                      'evaluated_points(0.0)', 'evaluated_points(1.0)', 'scale = 150.0',
                      'motion["clips"][label]["frames"]', 'bpy.context.scene.frame_set'):
            self.assertIn(token, animated_preview)
        evidence_path = ROOT / "Content/Python/custom_player_animation_evidence.py"
        evidence_scope = {}
        exec(compile(evidence_path.read_text(), str(evidence_path), "exec"), evidence_scope)
        validate = evidence_scope["require_animated_body"]
        good = {"frames_sampled": 5, "triangle_samples": 37360, "min_area_ratio": 0.982,
                "max_area_ratio": 1.565, "min_normal_cosine": 0.946, "min_full_growth_rms_m": 0.0187,
                "full_frame_count":25, "mixed_triangle_samples":112080,
                "full_frame_root_drift_m":0.0, "full_frame_min_sole_offset_m":0.0,
                "mixed_min_area_ratio":0.98, "mixed_max_area_ratio":1.565,
                "mixed_min_normal_cosine":0.946}
        clip = {"frames": 24, "pose_motion_m": 0.02, "loop_error_m": 0.0,
                "root_drift_m": 0.0, "animated_body": good}
        validate(clip, "Walk")
        run_good = dict(good, full_frame_count=19)
        run_clip = dict(clip, frames=18, animated_body=run_good)
        validate(run_clip, "Run")
        with self.assertRaises(RuntimeError):
            validate(dict(run_clip, animated_body=dict(run_good, full_frame_min_sole_offset_m=-0.003)), "Run")
        for key, value in (("frames", 23), ("frames", 24.0), ("pose_motion_m", 0.0),
                           ("pose_motion_m", float("inf")), ("loop_error_m", 0.006),
                           ("loop_error_m", -0.001), ("root_drift_m", 0.002),
                           ("root_drift_m", float("nan")), ("root_drift_m", True)):
            with self.assertRaises(RuntimeError):
                validate(dict(clip, **{key: value}), "Walk")
        for key in ("frames", "pose_motion_m", "loop_error_m", "root_drift_m"):
            incomplete = dict(clip)
            del incomplete[key]
            with self.assertRaises(RuntimeError):
                validate(incomplete, "Walk")
        for key, value in (("full_frame_count", 5), ("mixed_triangle_samples", 0),
                           ("full_frame_min_sole_offset_m", -0.003), ("full_frame_root_drift_m", 0.01),
                           ("mixed_min_normal_cosine", float("nan"))):
            with self.assertRaises(RuntimeError):
                validate(dict(clip, animated_body=dict(good, **{key: value})), "Walk")
        with self.assertRaises(RuntimeError):
            validate({}, "Walk")
        for key, value in (("frames_sampled", 4), ("triangle_samples", 0), ("min_area_ratio", 0.0),
                           ("max_area_ratio", 6.0), ("min_normal_cosine", -0.1),
                           ("min_full_growth_rms_m", float("nan")), ("min_full_growth_rms_m", True)):
            with self.assertRaises(RuntimeError):
                validate(dict(clip, animated_body=dict(good, **{key: value})), "Walk")
        for script_name in ("import_custom_player_locomotion.py", "prepare_custom_player_pilot.py"):
            self.assertIn("require_animated_body(", (ROOT / "Content/Python" / script_name).read_text())
        for token in ('bound_meshes[0].select_set(True)', 'object_types={"ARMATURE", "MESH"}', 'use_mesh_modifiers=False', 'Animation rest frame differs:'):
            self.assertIn(token, generator)
        for token in ('inspect_animated_body(rig, start, end)', 'animated_rig.pose.bones[bone.name].matrix_basis.copy()', 'evaluated.to_mesh()', 'for weight in (0.5, 1.0)', '"animated_body": deformation', 'effects[1] <= effects[0]'):
            self.assertIn(token, generator)
        for label, frames in (("Fall", 24), ("Swim", 30)):
            self.assertIn(f'"{label}": ({frames},', generator)
            self.assertIn(f'if name == "{label}":', generator)
            self.assertIn(f'"{label}": {frames}', locomotion)
        blendspace = (ROOT / "Content/Python/create_custom_player_blendspace.py").read_text()
        ast.parse(blendspace)
        pilot_blueprint = (ROOT / "Content/Python/create_custom_player_pawn.py").read_text()
        ast.parse(pilot_blueprint)
        self.assertIn('("align_pilot_body_to_capsule", True)', pilot_blueprint)
        align_source = (ROOT / "Source/MoonfallUnreal/MoonfallCustomPlayerPawn.cpp").read_text()
        align = align_source.split("void AMoonfallCustomPlayerPawn::AlignPilotBodyToCapsule()", 1)[1].split("void AMoonfallCustomPlayerPawn::TryStartPilotLocomotion()", 1)[0]
        for token in ("!bAlignPilotBodyToCapsule||!bUsePilotTestSave", "Body->GetAttachParent()!=Capsule",
                      "GetUnscaledCapsuleHalfHeight()", "TargetZ=-HalfHeight-Box.Min.Z",
                      "Body->SetRelativeLocation(Offset)", "Body->GetAnimClass()||Body->GetAnimInstance()"):
            self.assertIn(token, align)
        for token in ("SetCapsuleSize(", "SetActorLocation(", "SetRelativeScale3D("):
            self.assertNotIn(token, align)
        pilot_mode = (ROOT / "Content/Python/create_custom_player_gamemode.py").read_text()
        ast.parse(pilot_mode)
        pilot_map = (ROOT / "Content/Python/create_custom_player_test_map.py").read_text()
        ast.parse(pilot_map)
        setup = (ROOT / "Content/Python/prepare_custom_player_pilot.py").read_text()
        ast.parse(setup)
        for token in ("verify_inputs()", "motion.get(\"body_sha256\")",
                      "unreal.AppReturnType.NO", "answer != unreal.AppReturnType.YES",
                      "runpy.run_path", 'p.get_path_name().startswith(PILOT + "/")',
                      "saving.save_packages(packages, True)", "runpy.run_path(str(SCRIPTS / MAP_STAGE)"):
            self.assertIn(token, setup)
        # Pure evidence loading is allowed before consent; asset authoring is not.
        consent = setup.index("if answer != unreal.AppReturnType.YES")
        self.assertLess(consent, setup.index("runpy.run_path(str(SCRIPTS / stage)"))
        self.assertLess(consent, setup.index("saving.save_packages(packages, True)"))
        self.assertLess(consent, setup.index("runpy.run_path(str(SCRIPTS / MAP_STAGE)"))
        self.assertLess(setup.index("saving.save_packages(packages, True)"), setup.index("runpy.run_path(str(SCRIPTS / MAP_STAGE)"))
        for token in ("save_dirty_packages(", "delete_asset(", "GameMapsSettings"):
            self.assertNotIn(token, setup)
        pilot_launch = (ROOT / "Build/Start-CustomPlayerPilot.ps1").read_text()
        for token in ("Test-UnrealEngineVersion.ps1", "Test-CustomPlayerAssetNative.ps1",
                      "-RequireLocomotion", "L_MF_CustomPlayerPilot.umap",
                      "BP_MF_CustomPlayerPilotMode.uasset", '"$map?game=$mode"',
                      "-game -windowed", "Visual gameplay verification is manual"):
            self.assertIn(token, pilot_launch)
        self.assertLess(pilot_launch.index("-RequireLocomotion"), pilot_launch.index("& $editor $project $url"))
        for token in ("-NullRHI", "Remove-Item", "DefaultEngine.ini"):
            self.assertNotIn(token, pilot_launch)
        for token in ('"/L_MF_CustomPlayerPilot"', 'levels.is_in_play_in_editor()',
                      'pawn.get_editor_property("use_pilot_test_save")',
                      'does_asset_exist(MAP)', 'saving.get_dirty_map_packages()',
                      'saving.get_dirty_content_packages()', 'levels.new_level(MAP, is_partitioned_world=False)',
                      'world.get_path_name().split(".")[0] != MAP',
                      'settings.set_editor_property("default_game_mode", mode_class)',
                      'component.set_collision_profile_name("BlockAll")',
                      'unreal.PlayerStart', 'unreal.DirectionalLight', 'levels.save_current_level()'):
            self.assertIn(token, pilot_map)
        self.assertLess(pilot_map.index("saving.get_dirty_map_packages()"), pilot_map.index("levels.new_level("))
        self.assertLess(pilot_map.index("does_asset_exist(MAP)"), pilot_map.index("levels.new_level("))
        for token in ("delete_asset(", "save_all_dirty_packages(", "GameMapsSettings"):
            self.assertNotIn(token, pilot_map)
        for token in ("/Script/MoonfallUnreal.MoonfallUnrealGameMode",
                      "isinstance(defaults, unreal.MoonfallCustomPlayerPawn)",
                      'blend.get_editor_property("skeleton") != skeleton',
                      'does_asset_exist(PILOT + "/" + NAME)',
                      '("default_pawn_class", pawn_class)', '("spawn_legacy_arena", False)',
                      '("generate_dungeon_world", False)', '("enable_living_world_pulse", False)',
                      "compile_blueprint(blueprint)", "mode.get_editor_property(key) != value"):
            self.assertIn(token, pilot_mode)
        self.assertLess(pilot_mode.index("does_asset_exist("), pilot_mode.index(".create_asset("))
        for token in ("delete_asset(", "save_asset(", "set_current_level(", "set_game_mode(", "GameMapsSettings"):
            self.assertNotIn(token, pilot_mode)
        for token in ("/Script/MoonfallUnreal.MoonfallCustomPlayerPawn", "unreal.BlueprintFactory()",
                      'factory.set_editor_property("parent_class", parent)',
                      'sequence.get_editor_property("skeleton") != skeleton',
                      'does_asset_exist(PILOT + "/" + NAME)', '("configured_custom_body", body)',
                      '("configured_pilot_ground_blend_space", blend)',
                      '("auto_start_pilot_locomotion", True)', "compile_blueprint(blueprint)",
                      "defaults.get_editor_property(key) != value"):
            self.assertIn(token, pilot_blueprint)
        self.assertLess(pilot_blueprint.index("does_asset_exist("), pilot_blueprint.index(".create_asset("))
        for token in ("delete_asset(", "save_asset(", "set_current_level(", "set_game_mode("):
            self.assertNotIn(token, pilot_blueprint)
        for token in ("unreal.BlendSpaceFactory1D()", "unreal.BlendSpace1D",
                      '("Idle", 0.0, 2.0)', '("Walk", 1.0, 1.0)', '("Run", 2.0, 0.75)',
                      'sequence.get_editor_property("skeleton") != skeleton',
                      'does_asset_exist(DEST + "/" + NAME)', '("max", 2.0)',
                      'asset.set_editor_property("sample_data", samples)',
                      'actual_axis.get_editor_property("max") != 2.0'):
            self.assertIn(token, blendspace)
        self.assertLess(blendspace.index("does_asset_exist("), blendspace.index(".create_asset("))
        for token in ("delete_asset(", "save_asset(", "SetAnimInstanceClass"):
            self.assertNotIn(token, blendspace)
        for token in ('"body_sha256"', '"source_sha256"', '"fbx_sha256"', '"sha256"',
                      'set(clips) != set(CLIPS)', 'FBXIT_ANIMATION',
                      '("import_mesh", False)', '("import_animations", True)',
                      '("replace_existing", False)', '("save", False)',
                      '("skeleton", skeleton)', 'unreal.AnimSequence',
                      'sequence.get_play_length()', 'sequence.get_editor_property("skeleton") != skeleton'):
            self.assertIn(token, locomotion)
        self.assertLess(locomotion.index("inputs[name] = (path, frames)"),
                        locomotion.index("import_asset_tasks([task])"))
        for token in ("delete_asset(", "save_asset(", '("replace_existing", True)'):
            self.assertNotIn(token, locomotion)
        for token in ("bpy.app.background", "DEST.exists()", "use_empty=True",
                      "use_selection=True", "use_mesh_modifiers=False",
                      "add_leaf_bones=False", "len(rig.data.bones) != 18"):
            self.assertIn(token, exporter)
        for token in ('/Game/MoonfallProduction/CustomPlayerPilot',
                      '"replace_existing", False', '"save", False',
                      '"import_morph_targets", True', '"create_physics_asset", False',
                      '"import_animations", False', "isinstance(mesh, unreal.SkeletalMesh)",
                      "list_assets(DEST, recursive=True"):
            self.assertIn(token, importer)
        for token in ("delete_asset(", "save_asset(", "replace_existing\", True"):
            self.assertNotIn(token, importer)
        pawn = (ROOT / "Source/MoonfallUnreal/MoonfallHeroPawn.cpp").read_text()
        assign = pawn.split("bool AMoonfallHeroPawn::AssignCustomPlayerPhysiqueBody(", 1)[1].split(
            "void AMoonfallHeroPawn::ApplyPhysiqueMorphs(", 1)[0]
        for token in ("!HasCustomPlayerPhysique()", "!HasAuthority()",
                      "IsCompatibleCustomPlayerPhysiqueBody(Previous,NewBody,bHasAuthoredAnimation)",
                      "Body->SetSkeletalMesh(NewBody,true)", "RefreshPlayerPhysique();"):
            self.assertIn(token, assign)
        compatibility = pawn.split("bool AMoonfallHeroPawn::IsCompatibleCustomPlayerPhysiqueBody(", 1)[1].split(
            "bool AMoonfallHeroPawn::AssignCustomPlayerPhysiqueBody(", 1)[0]
        for token in ("Previous->GetSkeleton()!=NewBody->GetSkeleton()",
                      "!IsValid(Previous)&&bHasAnimationInstance",
                      "MF_PlayerUpperBody", "MF_PlayerCore", "MF_PlayerLegs", "MF_PlayerConditioning"):
            self.assertIn(token, compatibility)
        self.assertIn("Body->GetAnimClass()!=nullptr||Body->GetAnimInstance()!=nullptr", assign)
        self.assertLess(assign.index("PrepareRigForAssetChange()"), assign.index("SetSkeletalMesh("))
        self.assertLess(assign.index("SetSkeletalMesh("), assign.rindex("CharacterRig->RefreshRig()"))
        self.assertLess(assign.index("IsCompatibleCustomPlayerPhysiqueBody("),
                        assign.index("Body->SetSkeletalMesh("))
        self.assertIn("Body->GetSkeletalMeshAsset()!=NewBody", assign)
        morphs = pawn.split("void AMoonfallHeroPawn::ApplyPhysiqueMorphs(", 1)[1].split(
            "bool AMoonfallHeroPawn::ApplyPlayerPhysiqueToPreview(", 1)[0]
        self.assertEqual(morphs.count("!bUseEarnedSnapshot&&bPhysiquePresentationInitialized?DisplayedPhysique["), 4)
        animation_snapshot = pawn.split("bool AMoonfallHeroPawn::GetPlayerPhysiquePresentation(", 1)[1].split(
            "void AMoonfallHeroPawn::ApplyPhysiqueMorphs(", 1)[0]
        self.assertIn("UpperBody=Core=Legs=Conditioning=0.f;", animation_snapshot)
        self.assertIn("if(!HasCustomPlayerPhysique())return false;", animation_snapshot)
        self.assertEqual(animation_snapshot.count("MoonfallPhysique::Sanitize(bPhysiquePresentationInitialized?DisplayedPhysique["), 4)
        for i, field in enumerate(("PlayerUpperBody", "PlayerCore", "PlayerLegs", "PlayerConditioning")):
            self.assertIn(f"DisplayedPhysique[{i}]:{field}", animation_snapshot)
        self.assertNotIn("SetMorphTarget", animation_snapshot)
        anim_header = (ROOT / "Source/MoonfallUnreal/MoonfallCustomPlayerAnimInstance.h").read_text()
        anim = (ROOT / "Source/MoonfallUnreal/MoonfallCustomPlayerAnimInstance.cpp").read_text()
        for token in ("NativeInitializeAnimation()", "NativeUpdateAnimation(float DeltaSeconds)",
                      "NativeUninitializeAnimation()", "BlueprintReadOnly", "public UAnimInstance"):
            self.assertIn(token, anim_header)
        for token in ("ResetPhysiqueSnapshot();", "TryGetPawnOwner()", "GetSkelMeshComponent()!=Hero->GetMesh()",
                      "!Hero->HasPlayerPhysiqueVisuals()", "Hero->GetPlayerPhysiquePresentation("):
            self.assertIn(token, anim)
        self.assertNotIn("NativeThreadSafeUpdateAnimation", anim)
        for token in ("GroundSpeed=GroundLocomotionBlend=0.f", "Movement->IsMovingOnGround()",
                      "Movement->IsFalling()", "Movement->IsSwimming()", "if(!bGrounded)return;",
                      "Velocity.Size2D()", "MoonfallPhysique::GroundBlend("):
            self.assertIn(token, anim)
        for token in ("WalkReferenceSpeed=600.f", "RunReferenceSpeed=870.f",
                      "GroundLocomotionBlend=0.f", "bGrounded=false", "bFalling=false", "bSwimming=false"):
            self.assertIn(token, anim_header)
        for token in ("SmoothedGroundLocomotionBlend=0.f", "SnapshotOwner.Reset()",
                      "SnapshotOwner.Get()==Owner", "SnapshotBody.Reset()",
                      "SnapshotBody.Get()==BodyAsset", "SnapshotBody=BodyAsset", "bContinuousGround",
                      "MoonfallPhysique::SmoothGroundBlend(PreviousBlend,GroundLocomotionBlend,DeltaSeconds)",
                      "UpdatePhysiqueSnapshot(DeltaSeconds)"):
            self.assertIn(token, anim)
        self.assertIn("float SmoothedGroundLocomotionBlend=0.f", anim_header)
        self.assertIn("TWeakObjectPtr<USkeletalMesh> SnapshotBody", anim_header)
        self.assertLess(anim.index("!FMath::IsFinite(Velocity.Z)"), anim.index("bGrounded=Movement->IsMovingOnGround()"))
        for token in ("float VerticalSpeed=0.f", "float AirborneSeconds=0.f",
                      "bool bJustLanded=false", "float LandingBlend=0.f"):
            self.assertIn(token, anim_header)
        for token in ("bPreviouslyFalling=bSameOwner&&bFalling",
                      "VerticalSpeed=AirborneSeconds=LandingBlend=0.f",
                      "bJustLanded=false", "if(bFalling&&!bSwimming)",
                      "MoonfallPhysique::AirborneTime(", "bJustLanded=bPreviouslyFalling&&bGrounded&&!bSwimming",
                      "MoonfallPhysique::LandingIntensity(PreviousVerticalSpeed)"):
            self.assertIn(token, anim)
        for token in ("bool bEnableTerrainSnapshot=false", "bool bHasWalkableTerrain=false",
                      "FVector TerrainNormal=FVector::UpVector", "float TerrainSlopeDegrees=0.f"):
            self.assertIn(token, anim_header)
        for token in ("bHasWalkableTerrain=false", "TerrainNormal=FVector::UpVector",
                      "TerrainSlopeDegrees=0.f", "Movement->CurrentFloor.IsWalkableFloor()",
                      "Movement->CurrentFloor.HitResult.IsValidBlockingHit()",
                      "Normal.GetSafeNormal()", "Unit.Z>0.0", "Unit.IsNormalized()"):
            self.assertIn(token, anim)
        self.assertNotIn("LineTrace", anim)
        for token in ("LandingPoseWeight=0.f", "MoveForwardBlend=0.f", "MoveRightBlend=0.f",
                      "TerrainForwardGrade=0.f", "TerrainRightGrade=0.f"):
            self.assertIn(token, anim_header)
        for token in ("LandingPoseWeight=MoveForwardBlend=MoveRightBlend=0.f",
                      "TerrainForwardGrade=TerrainRightGrade=0.f",
                      "MoonfallPhysique::ReleaseLanding(PreviousLandingPose,DeltaSeconds)",
                      "MoonfallPhysique::DirectionalBlend(", "ActorRotation.ContainsNaN()",
                      "MoonfallPhysique::TerrainGrade(", "Movement->MaxSwimSpeed"):
            self.assertIn(token, anim)
        self.assertNotIn("SetMorphTarget", anim)
        self.assertNotIn("SetAnimInstanceClass", pawn)
        preview = pawn.split("bool AMoonfallHeroPawn::ApplyPlayerPhysiqueToPreview(", 1)[1].split(
            "static bool IsCompatiblePhysiqueArmor(", 1)[0]
        self.assertIn("!HasPlayerPhysiqueVisuals()", preview)
        self.assertIn("ApplyPhysiqueMorphs(Preview,true)", preview)
        self.assertIn("Preview==GetMesh()", preview)
        self.assertIn("Preview->GetSkeletalMeshAsset()!=GetMesh()->GetSkeletalMeshAsset()", preview)
        refresh = pawn.split("void AMoonfallHeroPawn::RefreshPlayerPhysique()", 1)[1].split(
            "void AMoonfallHeroPawn::AdvancePlayerPhysique(", 1)[0]
        self.assertLess(refresh.index("LastPhysiqueVisualStep="),
                        refresh.index("if(!IsValid(Body->GetSkeletalMeshAsset()))return;"))
        tick = pawn.split("void AMoonfallHeroPawn::TickPlayerPhysique(", 1)[1].split(
            "void AMoonfallHeroPawn::BeginSprint()", 1)[0]
        self.assertIn("VisualRefreshDue(Now,NextPhysiqueArmorRefreshAt)", tick)
        self.assertIn("IsValid(GetMesh()->GetSkeletalMeshAsset())", tick)
        self.assertIn("TickPhysiquePresentation(DeltaSeconds);", tick)
        presentation = pawn.split("void AMoonfallHeroPawn::TickPhysiquePresentation(", 1)[1].split(
            "void AMoonfallHeroPawn::AdvancePlayerPhysique(", 1)[0]
        self.assertIn("PhysiqueVisualSeconds<0.1f", presentation)
        self.assertIn("MoonfallPhysique::BlendVisual", presentation)
        armor = pawn.split("static bool IsCompatiblePhysiqueArmor(", 1)[1].split(
            "void AMoonfallHeroPawn::RefreshPlayerPhysique()", 1)[0]
        for token in ("Armor==Body", "Armor->GetOwner()!=Body->GetOwner()",
                      "Moonfall.CustomPlayerArmor", "IsValid(ArmorAsset)",
                      "BodyAsset->GetSkeleton()==ArmorAsset->GetSkeleton()"):
            self.assertIn(token, armor)
        self.assertIn("IsCompatiblePhysiqueArmor(Body,Component)", refresh)
        self.assertIn("!IsCompatiblePhysiqueArmor(GetMesh(),Armor)", presentation)
        self.assertIn("PhysiqueArmorCache.RemoveAtSwap(I)", presentation)
        self.assertNotIn("GetComponents(", presentation)
        earned = pawn.split("void AMoonfallHeroPawn::AdvancePlayerPhysique(", 1)[1].split(
            "void AMoonfallHeroPawn::RecordPlayerPhysiqueHit(", 1)[0]
        self.assertNotIn("RefreshPlayerPhysique();", earned)
        self.assertIn("if(bReduceMotion)", presentation)
        actor = (ROOT / "Source/MoonfallUnreal/MoonfallCharacterPreviewActor.cpp").read_text()
        bind = actor.split("bool AMoonfallCharacterPreviewActor::BindEmptyCustomPlayerBody(", 1)[1].split(
            "bool AMoonfallCharacterPreviewActor::RefreshCustomPlayerPhysique(", 1)[0]
        for token in ("!Hero->HasCustomPlayerPhysique()", "!Hero->HasPlayerPhysiqueVisuals()",
                      "Moonfall.CustomPlayerPreview", "IsValid(CharacterMesh->GetSkeletalMeshAsset())",
                      "CharacterMesh->GetAnimInstance()", "CharacterMesh->SetSkeletalMesh(Body,true)"):
            self.assertIn(token, bind)
        comparison = (ROOT / "Tools/preview_custom_player_physique.py").read_text()
        ast.parse(comparison)
        self.assertIn("bpy.ops.import_scene.fbx", comparison)
        self.assertIn("roundtrip-report.json", comparison)
        self.assertIn('evidence.get("fbx_sha256")', comparison)
        self.assertIn('hashlib.sha256(FBX.read_bytes()).hexdigest()', comparison)
        for token in ('evidence.get("source_sha256")', 'evidence.get("fbx_sha256")',
                      'hashlib.sha256(original.read_bytes()).hexdigest()',
                      'hashlib.sha256(SOURCE.read_bytes()).hexdigest()'):
            self.assertIn(token, importer)
        self.assertLess(importer.index('evidence.get("fbx_sha256")'),
                        importer.index("import_asset_tasks([task])"))
        self.assertIn("for d,w in zip(deltas,weights)", comparison)
        self.assertIn("weights=tuple(1.0 if j==i else 0.0 for j in range(4))", comparison)
        self.assertIn("Independent regional growth", comparison)
        verifier = (ROOT / "Tools/verify_custom_player_physique.py").read_text()
        for token in ("evaluated_depsgraph_get()", "evaluated.to_mesh()", "evaluated.to_mesh_clear()",
                      "bone.matrix_basis = saved_pose[bone.name]", "Matrix.Rotation(",
                      '"posed_deformation": pose_report', "for weight in (0.5, 1.0):"):
            self.assertIn(token, verifier)
        ast.parse(verifier)
        self.assertIn('"source_sha256": source_sha256', verifier)
        self.assertIn('"fbx_sha256": fbx_sha256', verifier)
        self.assertIn('Source or FBX changed during verification.', verifier)
        for token in ('product((0.0, 0.5, 1.0), repeat=4)', 'normal.dot(original)',
                      '"triangle_samples": samples', '"morph_profiles": profiles',
                      'result["vertices"] != source["vertices"]',
                      '"unreal_import_verified": False'):
            self.assertIn(token, verifier)
        self.assertIn("physique-comparison.svg", comparison)
        runner = (ROOT / "Build/Test-CustomPlayerAssetNative.ps1").read_text()
        self.assertIn("'Moonfall.Character.CustomPlayerImportedAsset','Moonfall.Character.CustomPlayerPhysique'", runner)
        self.assertIn("MOONFALL_CUSTOM_PLAYER_IMPORTED_ASSET_VERIFIED", runner)
        native_assets = (ROOT / "Source/MoonfallUnreal/MoonfallCustomPlayerAssetTests.cpp").read_text()
        for token in ("Moonfall.Character.CustomPlayerPilotConfiguration",
                      "Pawn->UsesCustomPlayerPilotSaveSlot()", "Mode->DefaultPawnClass.Get()==PawnClass",
                      "Pawn->ConfiguredCustomBody.Get()==Body", "!Mesh->GetAnimClass()",
                      "MOONFALL_CUSTOM_PLAYER_PILOT_CONFIGURATION_VERIFIED"):
            self.assertIn(token, native_assets)
        for token in ("[switch]$RequirePilot", "Moonfall.Character.CustomPlayerPilotConfiguration",
                      "PilotConfigurationVerified=$pilotPassed", "MOONFALL_CUSTOM_PLAYER_PILOT_CONFIGURATION_VERIFIED"):
            self.assertIn(token, runner)
        self.assertIn("-RequireLocomotion -RequirePilot", pilot_launch)
        for token in ("LoadObject<UWorld>", "L_MF_CustomPlayerPilot.L_MF_CustomPlayerPilot",
                      "Settings->DefaultGameMode.Get()==ModeClass", "PilotWorld->PersistentLevel->Actors",
                      "Cast<APlayerStart>(Actor)", "GetCollisionProfileName()==FName(TEXT(\"BlockAll\"))",
                      "Block->GetActorRotation().Equals(FRotator::ZeroRotator,0.01)",
                      "Block->GetActorEnableCollision()", "Component->IsQueryCollisionEnabled()",
                      "Component->GetCollisionResponseToChannel(ECC_Pawn)==ECR_Block",
                      'TEXT("Exactly one pilot PlayerStart")', 'TEXT("Exactly one expected collision floor")'):
            self.assertIn(token, native_assets)
        for token in ("MoonfallRequireCustomPlayerLocomotion", "Moonfall.Character.CustomPlayerImportedLocomotion",
                      "GetBlendParameter(0)", "GetBlendSamples()", "GetSamplesFromBlendInput(",
                      "Direction<2", "Step<=40", "Pass<2", "Pass==0?WarmIndex:ColdIndex",
                      "Samples.IsValidIndex(Sample.SampleDataIndex)", "FMath::IsFinite(Sample.TotalWeight)",
                      "Match==INDEX_NONE||Seen[Match]", "FMath::IsNearlyEqual(Actual[K],Expected[K],0.005f)",
                      "FMath::IsNearlyEqual(Actual[0]+Actual[1]+Actual[2],1.f,0.005f)",
                      "MOONFALL_CUSTOM_PLAYER_IMPORTED_LOCOMOTION_VERIFIED"):
            self.assertIn(token, native_assets)
        for token in ("[switch]$RequireLocomotion", "Moonfall.Character.CustomPlayerImportedLocomotion",
                      "MOONFALL_CUSTOM_PLAYER_IMPORTED_LOCOMOTION_VERIFIED", "LocomotionVerified=$locomotionPassed"):
            self.assertIn(token, runner)
        self.assertIn("Moonfall.Character.CustomPlayerOptInDefaults", runner)
        hero_header = (ROOT / "Source/MoonfallUnreal/MoonfallHeroPawn.h").read_text()
        custom_header = (ROOT / "Source/MoonfallUnreal/MoonfallCustomPlayerPawn.h").read_text()
        self.assertIn("UsesCustomPlayerSaveSlot() const { return false; }", hero_header)
        self.assertIn("UsesCustomPlayerSaveSlot() const override { return true; }", custom_header)
        self.assertIn("UsesCustomPlayerPilotSaveSlot() const { return false; }", hero_header)
        self.assertIn("bool bUsePilotTestSave=false;", custom_header)
        self.assertIn("UsesCustomPlayerPilotSaveSlot() const override { return bUsePilotTestSave; }", custom_header)
        self.assertIn('("use_pilot_test_save", True)', pilot_blueprint)
        self.assertIn('defaults.get_editor_property("use_pilot_test_save")', pilot_mode)
        slot = pawn.split("const FString& AMoonfallHeroPawn::MoonfallWorldSlot() const", 1)[1].split(
            "AMoonfallHeroPawn::AMoonfallHeroPawn()", 1)[0]
        for token in ("MoonfallPersistentWorldV1", "MoonfallMasteryPreviewWorldV1",
                      "MoonfallCustomPlayerWorldV1", "MoonfallCustomPlayerMasteryPreviewWorldV1",
                      "if(UsesCustomPlayerSaveSlot())", "IsMasteryCheckpointPreview()?CustomPreview:Custom"):
            self.assertIn(token, slot)
        for token in ("MoonfallCustomPlayerPilotWorldV1", "MoonfallCustomPlayerPilotMasteryPreviewWorldV1",
                      "UsesCustomPlayerSaveSlot()&&UsesCustomPlayerPilotSaveSlot()",
                      "IsMasteryCheckpointPreview()?PilotPreview:Pilot"):
            self.assertIn(token, slot)
        self.assertLess(slot.index("UsesCustomPlayerSaveSlot()&&UsesCustomPlayerPilotSaveSlot()"),
                        slot.index("if(UsesCustomPlayerSaveSlot())"))
        self.assertEqual(pawn.count("MoonfallWorldSlot()"), 6)
        save = pawn.split("bool AMoonfallHeroPawn::SaveWorldProgress()", 1)[1].split(
            "bool AMoonfallHeroPawn::LoadWorldProgress()", 1)[0]
        ownership = save.split("if (UsesCustomPlayerSaveSlot()", 1)[1].split(
            "TGuardValue<bool> SaveGuard", 1)[0]
        for token in ("!GetWorld()", "GetNetMode()!=NM_Standalone", "!HasCustomPlayerPhysique()",
                      "!IsLocallyControlled()", "UGameplayStatics::GetPlayerPawn(this,0)!=this"):
            self.assertIn(token, ownership)
        self.assertIn("return false;", ownership)
        load = pawn.split("bool AMoonfallHeroPawn::LoadWorldProgress()", 1)[1]
        self.assertIn("LoadGameFromSlot(MoonfallWorldSlot(), 0)", load)
        custom_pawn = (ROOT / "Source/MoonfallUnreal/MoonfallCustomPlayerPawn.cpp").read_text()
        self.assertIn('Tags.AddUnique(FName(TEXT("Moonfall.CustomPlayer")))', custom_pawn)
        self.assertIn('ComponentTags.AddUnique(FName(TEXT("Moonfall.CustomPlayerBody")))', custom_pawn)
        self.assertIn("Super::PossessedBy(NewController);", custom_pawn)
        self.assertLess(custom_pawn.index("if(IsValid(Body->GetSkeletalMeshAsset()))"),
                        custom_pawn.index("AssignCustomPlayerPhysiqueBody(ConfiguredCustomBody)"))
        self.assertIn("if(!IsValid(ConfiguredCustomBody)||Body->GetAnimClass()||Body->GetAnimInstance())return;", custom_pawn)
        self.assertNotIn("SetSkeletalMesh(", custom_pawn)
        startup = custom_pawn.split("void AMoonfallCustomPlayerPawn::TryStartPilotLocomotion()", 1)[1].split(
            "void AMoonfallCustomPlayerPawn::Tick(", 1)[0]
        for token in ("!bAutoStartPilotLocomotion", "!IsLocallyControlled()", "!HasAuthority()",
                      "!HasPlayerPhysiqueVisuals()", "ConfiguredPilotGroundBlendSpace->GetSkeleton()!=Mesh->GetSkeleton()",
                      "Body->GetAnimClass()||Body->GetAnimInstance()",
                      "Body->PlayAnimation(ConfiguredPilotGroundBlendSpace.Get(),true)"):
            self.assertIn(token, startup)
        self.assertLess(startup.index("Body->GetAnimClass()"), startup.index("Body->PlayAnimation("))
        after_start = startup.split("Body->PlayAnimation(ConfiguredPilotGroundBlendSpace.Get(),true);", 1)[1]
        for token in ("IsActorBeingDestroyed()||!IsValid(Body)||GetMesh()!=Body||Body->GetAnimClass()",
                      "!IsValid(ConfiguredCustomBody)||Body->GetSkeletalMeshAsset()!=ConfiguredCustomBody.Get()"):
            self.assertIn(token, after_start)
            self.assertLess(after_start.index(token), after_start.index("Body->GetSingleNodeInstance()"))
        self.assertIn("GetNetMode()!=NM_Standalone", startup)
        self.assertIn("GetNetMode()!=NM_Standalone", custom_pawn.split("void AMoonfallCustomPlayerPawn::Tick(", 1)[1])
        self.assertIn("bool bAutoStartPilotLocomotion=false;", custom_header)
        pilot_tick = custom_pawn.split("void AMoonfallCustomPlayerPawn::Tick(float DeltaSeconds)", 1)[1]
        for token in ("Super::Tick(DeltaSeconds);", "!IsValid(ConfiguredPilotGroundBlendSpace)",
                      "!IsLocallyControlled()", "!HasPlayerPhysiqueVisuals()",
                      "ConfiguredPilotGroundBlendSpace->GetSkeleton()!=Mesh->GetSkeleton()",
                      "Body->GetSingleNodeInstance()", "Current!=ConfiguredPilotGroundBlendSpace.Get()",
                      "Asset->GetSkeleton()==Mesh->GetSkeleton()", "Movement->IsSwimming()&&bSwim",
                      "Movement->IsFalling()&&bFall", "if(Current!=Desired)", "if(!Instance->IsPlaying())return;",
                      "Instance->SetAnimationAsset(Desired,true,1.f)", "Instance->GetCurrentAsset()!=Desired",
                      "Desired!=ConfiguredPilotGroundBlendSpace.Get()",
                      "Movement->IsMovingOnGround()", "MoonfallPhysique::GroundBlend(",
                      "Instance->SetBlendSpacePosition(FVector(Blend,0.f,0.f))"):
            self.assertIn(token, pilot_tick)
        for token in ("!IsValid(Body)||!IsValid(ConfiguredCustomBody)||Body->GetAnimClass()",
                      "Mesh!=ConfiguredCustomBody.Get()"):
            self.assertIn(token, pilot_tick)
            self.assertLess(pilot_tick.index(token), pilot_tick.index("Body->GetSingleNodeInstance()"))
        transition = pilot_tick.split("Instance->SetAnimationAsset(Desired,true,1.f);", 1)[1]
        for token in ("IsActorBeingDestroyed()||!IsValid(Body)||GetMesh()!=Body||Body->GetAnimClass()",
                      "Body->GetSkeletalMeshAsset()!=ConfiguredCustomBody.Get()"):
            self.assertIn(token, transition)
            self.assertLess(transition.index(token), transition.index("Body->GetSingleNodeInstance()"))
        for token in ("PreviousPilotGroundInstance.Reset()", "PreviousPilotGroundBody.Reset()",
                      "PreviousPilotGroundAsset.Reset()", "bSmooth=bUsePilotTestSave&&bValidGround",
                      "Current==Desired&&PreviousInstance.Get()==Instance",
                      "PreviousBody.Get()==ConfiguredCustomBody.Get()",
                      "PreviousAsset.Get()==ConfiguredPilotGroundBlendSpace.Get()",
                      "MoonfallPhysique::SmoothGroundBlend(PreviousBlend,Target,DeltaSeconds)"):
            self.assertIn(token, pilot_tick)
        self.assertLess(pilot_tick.index("PreviousPilotGroundInstance.Reset()"),
                        pilot_tick.index("if(!IsValid(ConfiguredPilotGroundBlendSpace)"))
        possession = custom_pawn.split("void AMoonfallCustomPlayerPawn::PossessedBy(", 1)[1].split(
            "void AMoonfallCustomPlayerPawn::AlignPilotBodyToCapsule()", 1)[0]
        for token in ("PreviousPilotGroundInstance.Reset()", "PreviousPilotGroundBody.Reset()",
                      "PreviousPilotGroundAsset.Reset()", "PreviousPilotGroundBlend=0.f"):
            self.assertLess(possession.index(token), possession.index("if(!HasAuthority()"))
        self.assertLess(pilot_tick.index("if(!IsValid(Movement))return;"),
                        pilot_tick.index("Instance->SetAnimationAsset("))
        self.assertLess(pilot_tick.index("Desired->GetSkeleton()!=ConfiguredCustomBody->GetSkeleton()"),
                        pilot_tick.index("Instance->SetPlaying(true)"))
        after_refresh = pilot_tick.split("RefreshPlayerPhysique();", 1)[1]
        for token in ("!HasAuthority()", "!IsLocallyControlled()", "Health<=0.f",
                      "!HasPlayerPhysiqueVisuals()", "!IsValid(ConfiguredCustomBody->GetSkeleton())",
                      "ConfiguredPilotGroundBlendSpace->GetSkeleton()!=ConfiguredCustomBody->GetSkeleton()"):
            self.assertLess(after_refresh.index(token), after_refresh.index("Instance->SetBlendSpacePosition("))
        for token in ("!IsValid(Instance)", "Body->GetSingleNodeInstance()!=Instance",
                      "!Instance->IsPlaying()", "Instance->GetCurrentAsset()!=Desired"):
            self.assertLess(after_refresh.index(token),
                            after_refresh.index("Instance->SetBlendSpacePosition("))
        for token in ("PlayAnimation(", "SetAnimationMode(", "SetAnimInstanceClass("):
            self.assertNotIn(token, pilot_tick)
        mode = (ROOT / "Source/MoonfallUnreal/MoonfallUnrealGameMode.cpp").read_text()
        self.assertIn("DefaultPawnClass = AMoonfallHeroPawn::StaticClass();", mode)
        self.assertNotIn("AMoonfallCustomPlayerPawn::StaticClass()", mode)

    def test_importer_is_allowlisted_non_destructive(self):
        source = (ROOT / "Content/Python/import_production_art.py").read_text()
        for token in ('"replace_existing", False','"auto_generate_collision", False','/Game/MoonfallProduction/Meshes','does_asset_exist(target)','isinstance(mesh, unreal.StaticMesh)'):
            self.assertIn(token,source)
        self.assertNotIn("delete_asset(",source)

    def test_resident_activity_pose_survives_stationary_returns(self):
        npc = (ROOT / "Source/MoonfallUnreal/MoonfallWorldNPC.cpp").read_text()
        routine = npc.split("void AMoonfallWorldNPC::AdvanceLivingRoutine(", 1)[1]
        pose = routine.split("const auto UpdateActivityPose=", 1)[1].split(
            "if(bAtInn){UpdateActivityPose", 1)[0]
        for token in ("!CharacterRig->bRigAvailable", "NM_DedicatedServer",
                      "!bStationary&&Motion.bMoving", "bTaskWork||",
                      "bAtInn?State::Social", "bAtGuestLodging?State::Idle",
                      "bForgeWork&&Pose==State::Work", "!bOwnActivityCue&&Pose==State::Social"):
            self.assertIn(token, pose)
        self.assertIn("if(bAtInn){UpdateActivityPose(true,false);return;}", routine)
        self.assertIn('LivingIntent=TEXT("Holding Position");UpdateActivityPose(true,false);return;', routine)
        self.assertIn("UpdateActivityPose(!bMoved,false,true);", routine)
        self.assertIn("bTravelPending?State::Idle", pose)
        self.assertIn("bMoving||bTravelPending)DesiredCue=NAME_None;", pose)
        self.assertLess(routine.index("RecordAnimationStep(AnimationBefore,Now,.4)"),routine.index("UpdateActivityPose(!bMoved,false,true);"))
        cleaning = routine.split("if(Mode->BeginInnSpillCleanup", 1)[1].split(
            "bCleanup=true;", 1)[0]
        self.assertLess(cleaning.index("UpdateActivityPose(true,true);"),
                        cleaning.index("Mode->CleanInnSpill(SettlementId,this)"))
        self.assertNotIn("if(IsActorBeingDestroyed()||bAtInn)return;", routine)

    def test_resident_expression_sample_is_cosmetic_and_bounded(self):
        npc = (ROOT / "Source/MoonfallUnreal/MoonfallWorldNPC.cpp").read_text()
        header = (ROOT / "Source/MoonfallUnreal/MoonfallWorldNPC.h").read_text()
        getter = npc.split("FMoonfallResidentExpressionSample AMoonfallWorldNPC::GetResidentExpressionSample(",1)[1].split("bool AMoonfallWorldNPC::IsAffectionReady()",1)[0]
        for token in ("bResidentDefeated", "bCompanionDowned", "NM_DedicatedServer", "EMoonfallRigVisualTier::Minimal", "GetRigMotionSample().bMoving", "Hero->FocusedResident.Get()==this", "LastConversationMood", "GetAmbientSocialReaction()", "ExpressionFade(AmbientSocialReactionUntil-Now)"):
            self.assertIn(token,getter)
        self.assertIn("struct FMoonfallResidentExpressionSample",header)
        for forbidden in ("SetRigExpression(", "SetMorphTarget(", "SetActorRotation(", "LineTrace", "SetTimer", "AdjustNpcRelationship(", "GetEmotionalState("):
            self.assertNotIn(forbidden,getter)

    def test_social_attention_is_bounded_cosmetic_and_event_driven(self):
        rig = (ROOT / "Source/MoonfallUnreal/MoonfallActorRigComponent.cpp").read_text()
        header = (ROOT / "Source/MoonfallUnreal/MoonfallActorRigComponent.h").read_text()
        mode = (ROOT / "Source/MoonfallUnreal/MoonfallUnrealGameMode.cpp").read_text()
        getter = rig.split("FMoonfallRigLookSample UMoonfallActorRigComponent::GetSocialAttentionSample()",1)[1].split("UMoonfallActorRigComponent::UMoonfallActorRigComponent()",1)[0]
        for token in ("SocialAttentionTarget.Get()", "Now>=SocialAttentionUntil", "SocialAttentionUntil-Now>5.0", "GetRigMotionSample().bMoving", "FMath::Square(400.0)", "GetRigLookSample(EyeLocation,55.f,25.f)", "Sample.bWithinLimits", "EMoonfallRigVisualTier::Minimal"):
            self.assertIn(token,getter)
        self.assertIn("TWeakObjectPtr<AActor> SocialAttentionTarget;",header)
        self.assertIn("SetSocialAttention(Listener,3.0)",mode)
        self.assertIn("SetSocialAttention(Speaker,3.0)",mode)
        self.assertIn("SetSocialAttention(Hero,5.0)",mode)
        self.assertNotIn("LineTrace",getter)
        self.assertNotIn("SetActorRotation",getter)
        self.assertNotIn("SetTimer",getter)

    def test_resident_activity_cue_recovery_is_bounded(self):
        npc = (ROOT / "Source/MoonfallUnreal/MoonfallWorldNPC.cpp").read_text()
        header = (ROOT / "Source/MoonfallUnreal/MoonfallWorldNPC.h").read_text()
        recovery = npc.split("void AMoonfallWorldNPC::RefreshActivityPresentation(", 1)[1].split(
            "void AMoonfallWorldNPC::AdvanceLivingRoutine(", 1)[0]
        for token in ("DesiredCue!=DesiredActivityPresentationCue", "StopPresentationCue(Previous)",
                      "bActivityCueCompleted", "EMoonfallRigVisualTier::Minimal",
                      "ActivityCueRetryUntil=Now+3.0", "Now>ActivityCueRetryUntil",
                      "Now<NextActivityCueAttempt", "NextActivityCueAttempt=Now+0.5",
                      "FName PlaybackCue=DesiredCue", "HasPresentationCue(PlaybackCue)", "PlayPresentationCue(PlaybackCue)",
                      "ActiveActivityPresentationCue=PlaybackCue", "HasPresentationCue(Candidate)"):
            self.assertIn(token, recovery)
        self.assertLess(recovery.index("EMoonfallRigVisualTier::Minimal"),
                        recovery.index("ActivityCueRetryUntil=Now+3.0"))
        self.assertLess(recovery.index("Now<NextActivityCueAttempt"),
                        recovery.index("PlayPresentationCue(PlaybackCue)"))
        self.assertIn("FName DesiredActivityPresentationCue=NAME_None;", header)
        self.assertIn("RefreshActivityPresentation(DesiredCue,Now)", npc)
        self.assertIn("RefreshActivityPresentation(NAME_None,FMath::IsFinite(Now)?Now:0.0)", npc)
        self.assertNotIn("SetTimer(", recovery)

    def test_resident_role_animation_allowlist_and_safety(self):
        npc = (ROOT / "Source/MoonfallUnreal/MoonfallWorldNPC.cpp").read_text()
        mapping = npc.split("FName ResidentRoutineCue(", 1)[1].split("bool IsMerchantServiceRole(", 1)[0]
        for cue in ("Guard.Inspect", "Guard.ReadReport", "Guard.Watch", "Resident.Eat",
                    "Resident.Rest", "Resident.Trade", "Resident.Survey", "Resident.Read",
                    "Resident.Handcraft", "Resident.Work", "Resident.Music", "Resident.Garden",
                    "Resident.Story", "Resident.Stargaze", "Resident.Sketch"):
            self.assertIn(cue, mapping)
        self.assertIn('if(Role==FName(TEXT("Blacksmith")))return NAME_None;', mapping)
        self.assertIn('bAtHome?FName(TEXT("Resident.Eat")):NAME_None', mapping)
        self.assertIn('bAtHome?FName(TEXT("Resident.Rest")):NAME_None', mapping)
        pose = npc.split("const auto UpdateActivityPose=", 1)[1].split("if(bAtInn){UpdateActivityPose", 1)[0]
        self.assertIn("if(bAlert||bCompanionDowned||bInConversation||bHoldCompanion||bMoving||bTravelPending)DesiredCue=NAME_None;", pose)
        self.assertIn("DesiredCue.IsNone()&&!bMoving&&bUsePersonalityRoutines", pose)
        self.assertIn("ResidentRoutineCue(SocialRole,LivingIntent,bAtHome)", pose)
        self.assertIn("const bool bOwnActivityCue=!DesiredCue.IsNone();", pose)
        self.assertLess(pose.index("if(bAlert||"), pose.index("RefreshActivityPresentation(DesiredCue,Now)"))
        self.assertNotIn("SetTimer(", pose)

if __name__ == "__main__":
    unittest.main()
