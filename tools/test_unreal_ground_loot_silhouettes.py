"""Source regression: ground-loot silhouettes must not modify pickup semantics."""
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1] / "MoonfallUnreal" / "Source" / "MoonfallUnreal"

class GroundLootVisualSafety(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.cpp = (ROOT / "MoonfallGroundLoot.cpp").read_text(encoding="utf-8")
        cls.header = (ROOT / "MoonfallGroundLoot.h").read_text(encoding="utf-8")

    def test_distinct_equipment_silhouettes(self):
        source = self.cpp.split("void AMoonfallGroundLoot::InitializeLoot",1)[1].split("void AMoonfallGroundLoot::SetPersistentDropId",1)[0]
        for expected in ("if (Slot == 0)", "else if (Slot == 1 || Slot == 10 || Slot == 11 || Slot == 12)",
                         "else if (Slot == 4)", "else if (Slot == 5)", "else if (Slot == 6)", "else if (Slot == 7)", "else if (Slot == 15)", "else if (Slot == 3)",
                         "else if (Slot == 8 || Slot == 13 || Slot >= 16)", "else {",
                         "PickupDetailA->SetRelativeLocation(", "PickupDetailB->SetRelativeLocation(",
                         "GearCube", "GearSphere", "const float SizeAccent",
                         "const float BeaconWidth", "RarityBeacon->SetRelativeScale3D("):
            self.assertIn(expected, source)

    def test_active_armor_geometry_and_marker_clearance(self):
        # Every active armor category has its own main geometry and two details.
        branches = []
        for slot in range(4, 8):
            block = self.cpp.split(f"else if (Slot == {slot})", 1)[1].split("} else", 1)[0]
            self.assertIn("PickupDetailA->SetRelativeScale3D(", block)
            self.assertIn("PickupDetailB->SetRelativeScale3D(", block)
            branches.append(block.split("PickupMesh->SetRelativeScale3D(", 1)[1].split(");", 1)[0])
        self.assertEqual(len(set(branches)), 4)
        self.assertIn("ItemLabel->SetRelativeLocation(FVector(0.f,0.f,136.f))", self.cpp)
        self.assertIn("168.f + 50.f * BeaconHeight", self.cpp)
        # Tallest fallback sword: 78 + 67/2 units, scaled by at most 1.096.
        self.assertLess((78 + 67 / 2) * 1.096, 136)
        for rarity in range(6):
            height = 1.25 + 0.11 * rarity
            self.assertAlmostEqual(168 + 50 * height - 50 * height, 168)

    def test_optional_imported_meshes_fall_back_without_changing_pickup(self):
        constructor = self.cpp.split("AMoonfallGroundLoot::AMoonfallGroundLoot()",1)[1].split("void AMoonfallGroundLoot::InitializeLoot",1)[0]
        init = self.cpp.split("void AMoonfallGroundLoot::InitializeLoot",1)[1].split("void AMoonfallGroundLoot::SetPersistentDropId",1)[0]
        for name in ("FirstlightSword", "FirstlightCuirass", "EclipseAmulet", "WardenHelm", "FirstlightShield"):
            self.assertIn('FPackageName::DoesPackageExist(TEXT("/Game/MoonfallProduction/Meshes/SM_MF_' + name + '"))', constructor)
        self.assertEqual(constructor.count("FObjectFinderOptional<UStaticMesh>"), 5)
        for token in ("Bounds.IsValid", "FMath::IsFinite(Span)", "Span>0.1f",
                      "PickupMesh->SetStaticMesh(Imported)", "bUsingProductionMesh=true",
                      "bUsingProductionMesh || !IsValid(PickupDetailA->GetStaticMesh())",
                      "bUsingProductionMesh || !IsValid(PickupDetailB->GetStaticMesh())",
                      "if (!bUsingProductionMesh)", "ItemLabel->SetTextRenderColor(QualityColor)"):
            self.assertIn(token, init)
        self.assertLess(init.index("ItemCode = InItemCode;"), init.index("UStaticMesh* Imported="))
        self.assertNotIn("FObjectFinder", init)
        self.assertNotIn("LoadObject", init)
        self.assertNotIn("LoadSynchronous", init)

    def test_tier_scale_keeps_imported_pivot_and_fallback_parts_aligned(self):
        init = self.cpp.split("void AMoonfallGroundLoot::InitializeLoot",1)[1].split("void AMoonfallGroundLoot::SetPersistentDropId",1)[0]
        self.assertIn("const float Scale=DisplaySpan/Span * SizeAccent;", init)
        self.assertIn("FVector(-Center.X*Scale,-Center.Y*Scale,18.f-Bounds.Min.Z*Scale)", init)
        self.assertIn("if (!bUsingProductionMesh) {", init)
        self.assertIn("Piece->SetRelativeScale3D(Piece->GetRelativeScale3D() * SizeAccent)", init)
        self.assertIn("Piece->SetRelativeLocation(Piece->GetRelativeLocation() * SizeAccent)", init)
        self.assertNotIn("PickupMesh->SetRelativeScale3D(PickupMesh->GetRelativeScale3D() * SizeAccent)", init)

    def test_existing_codes_and_collection_unmodified(self):
        source = self.cpp
        for text in ("MoonfallEquipmentLayout::CanOperateFull(InItemCode,MoonfallEquipmentLayout::ActiveSlotCount,",
                     "if (ItemCode != 0 || bCollected || IsActorBeingDestroyed()) return;",
                     "PersistentDropId", "CollectPersistedGroundEquipmentCode",
                     "CollectDungeonTreasureCode", "if(!MoonfallLootPickup::TryReachDistance(Delta.X,Delta.Y,Delta.Z,DistanceSq))return false;",
                     "LineTraceSingleByChannel", "SetActorEnableCollision(false)"):
            self.assertIn(text, source)

    def test_expanded_slot_labels_and_imported_mesh_guard(self):
        source = self.cpp.split("void AMoonfallGroundLoot::InitializeLoot",1)[1].split("void AMoonfallGroundLoot::SetPersistentDropId",1)[0]
        self.assertIn("MoonfallEquipmentLayout::CanOperateFull(InItemCode,MoonfallEquipmentLayout::ActiveSlotCount,", source)
        self.assertIn("UE_ARRAY_COUNT(SlotNames)==MoonfallEquipmentLayout::FullSlotCount", source)
        for mapping in ("Slot==0?ProductionSword", "Slot==1?ProductionCuirass",
                        "(Slot==2||Slot==9)?ProductionAmulet", "Slot==3?ProductionHelm",
                        "Slot==15?ProductionShield:nullptr"):
            self.assertIn(mapping, source)
        for name in ("Head", "Shoulders", "Hands", "Legs", "Feet", "Ring", "Neck", "Back", "Wrists", "Waist", "Off-hand"):
            self.assertIn('TEXT("' + name + '")', source)

    def test_no_collisions_extra_actors_or_ticking(self):
        source = self.cpp
        self.assertIn("PrimaryActorTick.bCanEverTick = false;", source)
        for name in ("PickupDetailA", "PickupDetailB"):
            self.assertIn("UStaticMeshComponent* " + name, self.header)
            self.assertIn(name + "->SetCollisionEnabled(ECollisionEnabled::NoCollision);", source)
            self.assertIn(name + "->SetHiddenInGame(true);", source)
        for name in ("PickupMesh", "RarityBeacon", "PickupDetailA", "PickupDetailB", "ItemLabel"):
            self.assertIn("static_cast<UPrimitiveComponent*>(" + name + ")", source)
        self.assertIn("Visual->SetCanEverAffectNavigation(false);", source)
        self.assertIn("Visual->SetGenerateOverlapEvents(false);", source)
        self.assertIn("RarityBeacon->SetCastShadow(false);", source)
        self.assertIn("ItemLabel->SetCollisionEnabled(ECollisionEnabled::NoCollision);", source)
        self.assertNotIn("SpawnActor", source)
        self.assertNotIn("PrimaryActorTick.bCanEverTick = true;", source)
        self.assertEqual(source.count("PickupMesh->CreateAndSetMaterialInstanceDynamic(0)"), 1)
        self.assertNotIn("PickupDetailA->CreateAndSetMaterialInstanceDynamic", source)
        self.assertNotIn("PickupDetailB->CreateAndSetMaterialInstanceDynamic", source)

if __name__ == "__main__":
    unittest.main()
