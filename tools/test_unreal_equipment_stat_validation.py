"""Source-level Unreal equipment validation checks; native compilation still required."""
from pathlib import Path
import unittest
SOURCE = (Path(__file__).resolve().parents[1] / "MoonfallUnreal" / "Source" / "MoonfallUnreal" / "MoonfallHeroPawn.cpp")
HEADER = SOURCE.with_name("MoonfallHeroPawn.h")
class EquipmentStatSafety(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.source = SOURCE.read_text(encoding="utf-8")
    def test_adult_modular_body_coverage_is_opt_in_and_visual_only(self):
        header = HEADER.read_text(encoding="utf-8")
        self.assertIn("bEnableAdultModularWardrobe=false", header)
        body = self.source.split("bool AMoonfallHeroPawn::CollectCustomPlayerGarments(", 1)[1].split(
            "void AMoonfallHeroPawn::RefreshEquipmentVisuals()", 1)[0]
        for token in ("!IsLocallyControlled()", "!bEnableAdultModularWardrobe",
                      "!HasCustomPlayerPhysique()", "!IsValid(Body)||!Body->IsRegistered()",
                      "Moonfall.ModularAdultBody",
                      "Moonfall.ModularOuterGarment", "Moonfall.ModularUnderGarment",
                      "Part==Body", "Asset->GetSkeleton()!=BodyAsset->GetSkeleton()",
                      "Part->GetCollisionEnabled()!=ECollisionEnabled::NoCollision",
                      "!Outer.IsEmpty()&&!Under.IsEmpty()"):
            self.assertLess(body.index(token), body.index("Part->SetVisibility("))
        for forbidden in ("SetSkeletalMesh(", "GetValidatedEquipmentCodes(", "Unequip",
                          "SaveWorldProgress(", "Body->SetVisibility", "SetCollisionEnabled("):
            self.assertNotIn(forbidden, body)

    def test_wardrobe_footer_shares_geometry_and_requires_confirmation(self):
        hud = SOURCE.with_name("MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        self.assertIn("GetWardrobeFooterButton(Left,Top,PanelWidth,PanelHeight,WardrobeBounds)", hud)
        self.assertIn("GetWardrobeFooterButton(PanelL,PanelT,PanelW,PanelH,WardrobeBounds)", self.source)
        self.assertIn("Click / X / DEL", hud)
        collect = self.source.split("bool AMoonfallHeroPawn::CollectCustomPlayerGarments(", 1)[1].split(
            "bool AMoonfallHeroPawn::SetCustomPlayerBodyCoverage(", 1)[0]
        self.assertIn("!IsLocallyControlled()", collect)
        self.assertIn("GetNetMode()==NM_DedicatedServer", collect)
        state = self.source.split("bool AMoonfallHeroPawn::GetCustomPlayerBodyCoverage(", 1)[1].split(
            "bool AMoonfallHeroPawn::CanUseWardrobeFooter()", 1)[0]
        self.assertIn("bAnyOuter?EMoonfallBodyCoverage::Clothed", state)
        self.assertIn("if(bAnyUnder&&!bAllUnder)OutCoverage=EMoonfallBodyCoverage::Unclothed", state)
        step = self.source.split("bool AMoonfallHeroPawn::StepCustomPlayerCoverage()", 1)[1].split(
            "void AMoonfallHeroPawn::RefreshEquipmentVisuals()", 1)[0]
        self.assertLess(step.index("if(!IsWardrobeRevealArmed())"), step.index("EMoonfallBodyCoverage::Unclothed,true"))
        self.assertIn("WardrobeRevealUntil=Now+5.0", step)
        self.assertIn("if(WardrobeRevealUntil-Now>4.5)return true;", step)
        self.assertNotIn("SaveWorldProgress(", step)
        self.assertIn("if(WardrobeRevealUntil>=0.0&&!CanUseWardrobeFooter())", self.source)
        self.assertIn("if (bCharacterStatsOpen && StepCustomPlayerCoverage()) return;", self.source)

    def test_set_preview_cache_tracks_selection_and_loadout(self):
        hud = SOURCE.with_name("MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        preview = hud.split("const uint64 SetLoadout", 1)[1].split("DrawText(CachedSetPreviewLine,", 1)[0]
        for token in ("CachedSetPreviewHero.Get()!=Hero", "CachedSetPreviewLoadout!=SetLoadout",
                      "CachedSetPreviewRevision!=SetRevision", "CachedSetPreviewCode!=SelectedCode",
                      "SetNow-SetPreviewUpdatedAt>=0.25", "if(bRefreshSet)",
                      "CachedSetPreviewLine=SetLine"):
            self.assertIn(token, preview)

    def test_set_preview_reports_gains_and_losses(self):
        hud = SOURCE.with_name("MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        preview = hud.split("FString SetChanges;", 1)[1].split("DrawText(CachedSetPreviewLine,", 1)[0]
        for token in ("Trait<=3", "Threshold<=4", "GetSetPieceCount(Trait)",
                      "GetProjectedSetPieceCount(Trait,SelectedCode)",
                      "(Current>=Threshold)==(Projected>=Threshold)",
                      "SetMilestoneDeltaBps(Trait,Threshold,Current,Projected)",
                      'TEXT("%s %+.1f%%")', 'TEXT(" raw")',
                      "SET PREVIEW: bonuses unchanged"):
            self.assertIn(token, preview)

    def test_set_preview_does_not_report_losses_for_invalid_ring_loadout(self):
        hud = SOURCE.with_name("MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        preview = hud.split("FString SetChanges;", 1)[1].split("DrawText(CachedSetPreviewLine,", 1)[0]
        self.assertIn("Hero->MatchesValidatedEquipmentSnapshot(WornCodes)", preview)
        self.assertIn("if(bValidDetail&&bSetLoadoutValid)", preview)
        self.assertIn('TEXT("SET PREVIEW: invalid loadout")', preview)
        getter = self.source.split("int32 AMoonfallHeroPawn::GetProjectedSetPieceCount(", 1)[1].split("bool AMoonfallHeroPawn::HasLegendaryPerk(", 1)[0]
        self.assertIn("if(GetRawEquipmentSlotCode(I)!=ValidatedCodes[I])return GetSetPieceCount(Affix);", getter)

    def test_ring_preview_rejects_invalid_worn_references(self):
        hud = SOURCE.with_name("MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        preview = hud.split("const bool bRingLoadoutValid=", 1)[1].split("const FString PowerCompareLine", 1)[0]
        self.assertIn("Hero->MatchesValidatedEquipmentSnapshot(WornCodes)", preview)
        self.assertIn("bFlexibleRingCandidate&&!bAlreadyEquipped&&bRingLoadoutValid", preview)
        self.assertIn('TEXT("INVALID LOADOUT")', preview)
        guard = self.source.split("bool AMoonfallHeroPawn::MatchesValidatedEquipmentSnapshot(", 1)[1].split("\n}", 1)[0]
        self.assertIn("Codes.Num()!=MoonfallEquipmentLayout::FullSlotCount", guard)
        self.assertIn("GetRawEquipmentSlotCode(Slot)!=Codes[Slot]", guard)
        self.assertNotIn("SaveWorldProgress(", guard)

    def test_ring_comparison_identifies_actual_finger_and_swap_type(self):
        hud = SOURCE.with_name("MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        comparison = hud.split("const int32 PreviewFinger=", 1)[1].split("FString DirectStatDelta;", 1)[0]
        self.assertIn("MoonfallEquipmentLayout::RingIndex(RingPreview.Target)+1", comparison)
        self.assertIn('CompareCode>0?TEXT("replace"):TEXT("empty")', comparison)
        self.assertIn("best eligible finger %d (%s)", comparison)
        self.assertIn("R%d %s", comparison)
        self.assertEqual(comparison.count("!bHasDestination?FString(CompareWord)"), 2)

    def test_comparison_displays_signed_tier_and_quality_deltas(self):
        hud = SOURCE.with_name("MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        comparison = hud.split("const FString PowerCompareLine", 1)[1].split("BagText(StatCompareLine,", 1)[0]
        self.assertIn("SelectedTier-EquippedTier", comparison)
        self.assertIn("SelectedRarity-EquippedRarity", comparison)
        self.assertIn("InventoryTraitNames[EquippedAffix],InventoryTraitNames[SelectedAffix]", comparison)
        self.assertIn("T%+d Q%+d P%+d", comparison)
        self.assertIn("best eligible finger", comparison)
        self.assertIn("EquippedCode>0", comparison)

    def test_advisor_handles_filtered_or_missing_selection(self):
        hud = SOURCE.with_name("MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        advisor = hud.split("const uint64 AdvisorLoadoutHash", 1)[1].split("DrawText(AdvisorLine,", 1)[0]
        self.assertIn("bAdvisorHasSelection = Hero->InventoryItemCodes.IsValidIndex(Selected)", advisor)
        self.assertIn("bAdvisorHasSelection ? Hero->InventoryItemCodes[Selected] : 0", advisor)
        self.assertIn("bAdvisorHasSelection ? Hero->GetEquipmentUpgradeScore(Selected) : 0", advisor)
        self.assertIn("GEAR ADVISOR: no matching gear", advisor)
        self.assertIn("GEAR ADVISOR: select gear to compare", advisor)
        self.assertNotIn("Count > 0 ? Hero->InventoryItemCodes[Selected]", advisor)

    def test_primary_offense_uses_bounded_attribute_policy(self):
        self.assertEqual(self.source.count("MoonfallAttributes::SpellBonusBps(GetPrimaryAttributes().Intellect)"), 2)
        primary = self.source.split("MoonfallAttributes::FPrimary AMoonfallHeroPawn::GetPrimaryAttributes()", 1)[1].split("\n}", 1)[0]
        self.assertIn("Primary.Strength+=Runes.Strength", primary)
        self.assertIn("Primary.Intellect+=Runes.Intellect", primary)
        self.assertEqual(self.source.count("MoonfallAttributes::MeleeBonusBps(Primary)"), 1)
        spell = self.source.split("const float SpellDamage =", 1)[1].split("Enemy->TakeSpellDamage", 1)[0]
        melee = self.source.split("const float Damage = (18.f + Tier", 1)[1].split("Enemy->TakeMeleeDamage", 1)[0]
        self.assertIn("SpellBonusBps(GetPrimaryAttributes().Intellect)*0.0001f", spell)
        self.assertIn("MeleeBonusBps(Primary)*0.0001f", melee)
        self.assertIn("MeleeLevelBonusBps(Level)*0.0001f", melee)
        self.assertEqual(self.source.count("MeleeLevelBonusBps(Level)"), 1)
        for body in (spell, melee):
            self.assertIn("FMath::IsFinite(", body)

    def test_ranged_talents_use_hostile_spell_path(self):
        cast = self.source.split("AMoonfallHeroPawn::TryCast(", 1)[1].split("bool AMoonfallHeroPawn::TryPlayAuthoredSpellImpact", 1)[0]
        self.assertIn("FVector::Dist(GetActorLocation(),Enemy->GetActorLocation())", cast)
        self.assertIn("HostileSpellDamageMultiplier(Level,TalentRanks,TargetDistanceCm)", cast)
        self.assertLess(cast.index("if (School != 3) {"), cast.index("HostileSpellDamageMultiplier("))

    def test_primary_soft_cap_label(self):
        hud = SOURCE.with_name("MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        self.assertIn("PRIMARY ATTRIBUTES | * DIMINISHING RETURNS", hud)
        for stat in ("Strength", "Agility", "Intellect"):
            self.assertIn(f"PrimaryDRMark(Primary.{stat})", hud)
        self.assertNotIn("PrimaryDRMark(Primary.Stamina)", hud)

    def test_direct_gear_stat_preview(self):
        hud = SOURCE.with_name("MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        self.assertIn("MoonfallAttributes::GearDelta(SelectedSlot,EquippedTier,SelectedTier)", hud)
        self.assertIn("bValidSelection&&!bFlexibleRingCandidate&&!bAlreadyEquipped", hud)
        self.assertIn("CompactPowerCompareLine+TEXT(\" |\")+DirectStatDelta", hud)
        self.assertIn("BagText(StatCompareLine,", hud)

    def test_leech_uses_confirmed_damage_and_living_health(self):
        getter = self.source.split("AMoonfallHeroPawn::GetLeechBonus() const", 1)[1].split("\n}", 1)[0]
        self.assertIn("DecodeFullItem(GetEquipmentSlotCode(", getter)
        self.assertIn("EFullSlot::Wrists", getter)
        self.assertIn("EFullSlot::Hands", getter)
        self.assertIn("GearLeechBps(Wrists.Tier,Wrists.Rarity,Hands.Tier,Hands.Rarity)", getter)
        heal = self.source.split("AMoonfallHeroPawn::ApplyConfirmedLeech(float Damage)", 1)[1].split("\n}", 1)[0]
        for token in ("!FMath::IsFinite(Damage)", "Damage <= 0.f", "Health <= 0.f", "Health >= MaxHealth", "FMath::Min(MaxHealth-Health, Damage*GetLeechBonus())"):
            self.assertIn(token, heal)
        self.assertIn("ConfirmedLeechDamage = ActualSpellDamage;", self.source)
        self.assertIn("if (School != 3) ApplyConfirmedLeech(ConfirmedLeechDamage);", self.source)
        self.assertIn("if (bConnected) ApplyConfirmedLeech(Dealt);", self.source)

    def test_speed_uses_owned_boots_and_ground_movement(self):
        getter = self.source.split("AMoonfallHeroPawn::GetSpeedBonus() const", 1)[1].split("\n}", 1)[0]
        self.assertIn("DecodeFullItem(GetEquipmentSlotCode(", getter)
        self.assertIn("EFullSlot::Feet", getter)
        self.assertIn("GearSpeedBps(Feet.Tier,Feet.Rarity)", getter)
        validated = self.source.split("int32 AMoonfallHeroPawn::GetEquipmentSlotCode(", 1)[1].split("\n}", 1)[0]
        self.assertIn("GetValidatedEquippedTier(Slot) > 0 ? Code : 0", validated)
        self.assertIn("const float WalkSpeed = GetEffectiveWalkSpeed();", self.source)
        self.assertIn("WalkSpeed * FMath::Clamp(SprintSpeedMultiplier", self.source)
        self.assertIn("NormalWalkSpeed * MoonfallWaterRules::SurfaceSpeedScale", self.source)

    def test_stamina_uses_existing_health_progression(self):
        self.assertIn("MoonfallAttributes::LevelHealthGain(1)", self.source)
        self.assertEqual(self.source.count("MoonfallAttributes::LevelHealthGain(Reward.LevelsGained)"), 2)
        self.assertIn("MoonfallAttributes::ArmorHealthDelta(PreviousTier,Tier)", self.source)
        self.assertIn("MoonfallAttributes::ArmorHealthDelta(ArmorTier,DefeatedEquipmentSelection[1] % 1000)", self.source)

    def test_primary_preview_uses_validated_equipment(self):
        hero = self.source.split("AMoonfallHeroPawn::GetPrimaryAttributes() const", 1)[1].split("\n}", 1)[0]
        self.assertIn("RefreshValidatedEquipmentSnapshot();", hero)
        self.assertIn("const TArray<int32>& Codes=CachedValidatedEquipmentCodes;", hero)
        self.assertIn("MoonfallAttributes::BuildPrimary(Level", hero)
        self.assertIn("Codes.IsValidIndex(Slot)?ValidEquippedTier(Codes[Slot],Slot):0", hero)
        self.assertIn("BuildPrimary(Level,Tier(0),Tier(1),Tier(2))", hero)
        self.assertIn("Tier(3),Tier(4),Tier(6)", hero)
        hud = SOURCE.with_name("MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        self.assertIn("Hero->GetPrimaryAttributes()", hud)
        self.assertIn("Strength %d%s | Agility %d%s", hud)
        self.assertIn("Intellect %d%s | Stamina %d", hud)
        for stat in ("Strength", "Agility", "Intellect", "Stamina"):
            self.assertIn(f"Primary.{stat}", hud)

    def test_decoder_guards_corrupt_codes(self):
        body = self.source.split("bool DecodeEquippedItem(", 1)[1].split("int32 ValidEquippedTier(", 1)[0]
        self.assertIn("ExpectedSlot >= MoonfallEquipmentLayout::ActiveSlotCount", body)
        self.assertIn("MoonfallEquipmentLayout::ValidFullItem(Code, ExpectedSlot)", body)
        policy = SOURCE.with_name("MoonfallGearAdvisorPolicy.h").read_text(encoding="utf-8")
        for token in ("Code <= 0", "EncodedSlot == Slot", "Affix >= 0 && Affix <= 3",
                      "Rarity >= 0", "Rarity <= 5", "Tier >= 1", "Tier <= 25",
                      "(Rarity != 0 || Affix == 0)",
                      "Code == Affix * 100000 + Slot * 10000 + Rarity * 1000 + Tier",
                      "MoonfallGearAdvisor::Valid(Code-Slot*10000,0)"):
            self.assertIn(token, policy)
    def test_stat_bonuses_validate_ownership(self):
        getter = self.source.split("int32 AMoonfallHeroPawn::GetEquipmentSlotCode(", 1)[1].split("int32 AMoonfallHeroPawn::GetValidatedEquippedTier(", 1)[0]
        tier = self.source.split("int32 AMoonfallHeroPawn::GetValidatedEquippedTier(", 1)[1].split("int32 AMoonfallHeroPawn::GetItemPower(", 1)[0]
        self.assertIn("GetValidatedEquippedTier(Slot) > 0 ? Code : 0", getter)
        self.assertIn("RefreshValidatedEquipmentSnapshot();", tier)
        self.assertIn("ValidEquippedTier(CachedValidatedEquipmentCodes[Slot],Slot)", tier)
        snapshot = self.source.split("void AMoonfallHeroPawn::RefreshValidatedEquipmentSnapshot()", 1)[1].split("\n}", 1)[0]
        self.assertIn("Required&&Owned&&*Owned>=*Required", snapshot)
        self.assertIn("CachedValidatedEquipmentCodes[Slot]=Code", snapshot)
        self.assertIn("Slot < 0 || Slot >= MoonfallEquipmentLayout::ActiveSlotCount", tier)
        self.assertIn("GetRawEquipmentSlotCode(Slot)", getter)
        self.assertIn("GetRawEquipmentSlotCode(Slot)", snapshot)
        raw = self.source.split("int32 AMoonfallHeroPawn::GetRawEquipmentSlotCode(", 1)[1].split("int32 AMoonfallHeroPawn::GetEquipmentSlotCode(", 1)[0]
        for slot, field in enumerate(("EquippedWeaponCode", "EquippedArmorCode", "EquippedAccessoryCode")):
            self.assertIn(f"case {slot}: return {field};", raw)
        self.assertIn("Slot >= MoonfallEquipmentLayout::FullSlotCount) return 0;", raw)
        self.assertIn("Slot < MoonfallEquipmentLayout::LegacySlotCount", raw)
        self.assertIn("return ExtraEquippedCodes[Slot-MoonfallEquipmentLayout::LegacySlotCount];", raw)
        for name, slot, trait in (("Weapon", 0, 1), ("Armor", 1, 2), ("Accessory", 2, 3)):
            self.assertIn(f"Owned{name}Code = GetEquipmentSlotCode({slot})", self.source)
            self.assertIn(f"ValidEquippedTraitRarity(Owned{name}Code, {slot}, {trait})", self.source)
            self.assertIn(f"ValidEquippedTier(Owned{name}Code, {slot})", self.source)
        self.assertIn("const float Tier = static_cast<float>(GetValidatedEquippedTier(0));", self.source)
    def test_expanded_previews_use_all_slots_and_require_a_spare_ring_copy(self):
        source = self.source
        policy = SOURCE.with_name("MoonfallGearAdvisorPolicy.h").read_text(encoding="utf-8")
        self.assertIn("FullCandidateImprovement", policy)
        self.assertIn("FullWornCopies(Candidate,Worn,ActiveSlots)+1", policy)
        score = source.split("int32 AMoonfallHeroPawn::GetEquipmentUpgradeScore(", 1)[1].split(
            "int32 AMoonfallHeroPawn::GetRecommendedEquipmentIndex()", 1)[0]
        self.assertIn("FFullLoadout EquippedCodes", score)
        self.assertIn("GetValidatedEquipmentCodes(ValidatedCodes)", score)
        self.assertIn("GetRawEquipmentSlotCode(Slot)!=ValidatedCodes[Slot]", score)
        self.assertIn("FullCandidateImprovement(Candidate,EquippedCodes", score)
        self.assertIn("FullOwnedCopies(Candidate,InventoryItemCodes,Required)", score)
        self.assertNotIn("for(int32 Code:InventoryItemCodes)", score)
        recommended = source.split("int32 AMoonfallHeroPawn::GetRecommendedEquipmentIndex()", 1)[1].split(
            "int32 AMoonfallHeroPawn::EquipBestInventoryUpgrades()", 1)[0]
        self.assertIn("TMap<int32,int32> OwnedCounts", recommended)
        self.assertIn("FullCandidateImprovement(Code", recommended)
        self.assertLess(recommended.index("if(!Copies||*Copies<=0)continue;"), recommended.index("const int32 PhysicalCopies=*Copies;"))
        self.assertLess(recommended.index("const int32 PhysicalCopies=*Copies;"), recommended.index("*Copies=0;"))
        self.assertLess(recommended.index("*Copies=0;"), recommended.index("FullCandidateImprovement(Code"))
        self.assertIn("ActiveSlotCount,PhysicalCopies)", recommended)
        self.assertIn("if(Improvement>FullBestImprovement)", recommended)
        delta = source.split("int32 AMoonfallHeroPawn::GetItemPowerDelta(", 1)[1].split(
            "int32 AMoonfallHeroPawn::GetProjectedSetPieceCount(", 1)[0]
        self.assertIn("FullWornCopies(ItemCode,Worn", delta)
        self.assertIn("FullOwnedCopies(ItemCode,InventoryItemCodes,Required)", delta)
        self.assertNotIn("int32 Copies=0;for(int32 Code:InventoryItemCodes)", delta)
        self.assertIn("FullRingQuickEquipTarget(ItemCode,Worn", delta)
        self.assertIn("return Target<0?0:CandidatePower-GetItemPower(Worn[Target]);", delta)
        projected = source.split("int32 AMoonfallHeroPawn::GetProjectedSetPieceCount(", 1)[1].split(
            "bool AMoonfallHeroPawn::HasLegendaryPerk(", 1)[0]
        self.assertIn("FullWornCopies(CandidateCode,Worn", projected)
        self.assertIn("FullOwnedCopies(CandidateCode,InventoryItemCodes,Required)", projected)
        self.assertNotIn("int32 Copies=0;for(int32 Code:InventoryItemCodes)", projected)
        self.assertIn("FullRingQuickEquipTarget(CandidateCode,Worn", projected)
        self.assertIn("if(Target<0)return CurrentPieces;", projected)
        self.assertLess(projected.index("++CurrentPieces"), projected.index("FullOwnedCopies(CandidateCode,InventoryItemCodes,Required)"))
        self.assertIn("DecodeEquippedItem(Worn[Target],Target", projected)
        policy = SOURCE.with_name("MoonfallGearAdvisorPolicy.h").read_text(encoding="utf-8")
        self.assertIn("return FullRingQuickEquipTarget(Code,Worn,ActiveSlots,FullOwnedCopies(Code,Inventory));", policy)
    def test_validated_equipment_snapshot_counts_duplicates_in_one_pass(self):
        snapshot = self.source.split("void AMoonfallHeroPawn::GetValidatedEquipmentCodes(", 1)[1].split(
            "uint64 AMoonfallHeroPawn::GetEquipmentLoadoutFingerprint()", 1)[0]
        for token in ("CachedValidatedEquipmentCodes.Init(0,MoonfallEquipmentLayout::FullSlotCount)",
                      "TMap<int32,int32> OwnedCounts,RequiredCounts",
                      "for(int32 Code:InventoryItemCodes)", "RequiredCounts.FindOrAdd(Code)",
                      "OwnedCounts.Find(Code)", "*Owned>=*Required"):
            self.assertIn(token, snapshot)
        fingerprint = self.source.split("uint64 AMoonfallHeroPawn::GetEquipmentLoadoutFingerprint()", 1)[1].split(
            "int32 AMoonfallHeroPawn::GetEquipmentSlotCode(", 1)[0]
        self.assertIn("GetRawEquipmentSlotCode(Slot)", fingerprint)
        self.assertNotIn("InventoryItemCodes", fingerprint)
        power = self.source.split("int32 AMoonfallHeroPawn::GetEquipmentPower() const", 1)[1].split(
            "int32 AMoonfallHeroPawn::GetItemPowerDelta(", 1)[0]
        self.assertIn("RefreshValidatedEquipmentSnapshot();", power)
        self.assertIn("const TArray<int32>& Codes=CachedValidatedEquipmentCodes;", power)
        self.assertIn("Total+=GetItemPower(Codes[Slot]);", power)
    def test_equipment_snapshot_counts_only_worn_item_codes(self):
        snapshot = self.source.split("void AMoonfallHeroPawn::GetValidatedEquipmentCodes(", 1)[1].split(
            "uint64 AMoonfallHeroPawn::GetEquipmentLoadoutFingerprint()", 1)[0]
        self.assertIn("for(const auto& Required:RequiredCounts)OwnedCounts.Add(Required.Key,0);", snapshot)
        self.assertIn("if(!RequiredCounts.IsEmpty())", snapshot)
        self.assertIn("if(int32* Owned=OwnedCounts.Find(Code))++*Owned;", snapshot)
        self.assertNotIn("OwnedCounts.FindOrAdd(Code)", snapshot)
        self.assertLess(snapshot.index("RequiredCounts.FindOrAdd(Code)"), snapshot.index("for(int32 Code:InventoryItemCodes)"))

    def test_expanded_tier_refresh_uses_one_validated_loadout(self):
        body = self.source.split("void AMoonfallHeroPawn::RefreshEquipmentTier()", 1)[1].split("\n}\n", 1)[0]
        self.assertEqual(body.count("RefreshValidatedEquipmentSnapshot();"), 1)
        self.assertLess(body.index("RefreshValidatedEquipmentSnapshot();"), body.index("for(int32 Slot=0;"))
        self.assertIn("const TArray<int32>& Codes=CachedValidatedEquipmentCodes;", body)
        self.assertIn("Slot<MoonfallEquipmentLayout::ActiveSlotCount", body)
        self.assertIn("FMath::Max(EquipmentTier,ValidEquippedTier(Codes[Slot],Slot))", body)
        self.assertNotIn("GetValidatedEquippedTier(Slot)", body)
        self.assertNotIn("GetValidatedEquipmentCodes(", body)


    def test_expanded_tier_queries_reuse_validated_snapshot(self):
        tier = self.source.split("int32 AMoonfallHeroPawn::GetValidatedEquippedTier(", 1)[1].split(
            "int32 AMoonfallHeroPawn::GetCraftEquipmentSlot(", 1)[0]
        self.assertIn("RefreshValidatedEquipmentSnapshot();", tier)
        self.assertIn("CachedValidatedEquipmentCodes.IsValidIndex(Slot)?ValidEquippedTier(CachedValidatedEquipmentCodes[Slot],Slot):0", tier)
        self.assertNotIn("FullOwnedCopies(", tier)
        self.assertNotIn("InventoryItemCodes.Contains(", tier)
        self.assertNotIn("GetValidatedEquipmentCodes(", tier)

    def test_equipment_snapshot_cache_invalidates_on_inventory_mutation(self):
        header = HEADER.read_text(encoding="utf-8")
        self.assertIn("uint32 EquipmentInventoryRevision=1;", header)
        self.assertIn("mutable uint32 CachedValidatedInventoryRevision=0;", header)
        self.assertIn("mutable uint64 CachedValidatedLoadoutFingerprint=0;", header)
        snapshot = self.source.split("void AMoonfallHeroPawn::GetValidatedEquipmentCodes(", 1)[1].split(
            "uint64 AMoonfallHeroPawn::GetEquipmentLoadoutFingerprint()", 1)[0]
        self.assertIn("CachedValidatedInventoryRevision==EquipmentInventoryRevision", snapshot)
        self.assertIn("CachedValidatedLoadoutFingerprint==Fingerprint", snapshot)
        self.assertIn("mutable int32 CachedValidatedBagCount=INDEX_NONE;", header)
        self.assertIn("CachedValidatedBagCount==InventoryItemCodes.Num()", snapshot)
        self.assertEqual(snapshot.count("CachedValidatedBagCount=InventoryItemCodes.Num();"), 2)
        self.assertIn("OutCodes=CachedValidatedEquipmentCodes", snapshot)
        dirty = self.source.split("void AMoonfallHeroPawn::MarkEquipmentInventoryDirty()", 1)[1].split(
            "void AMoonfallHeroPawn::GetValidatedEquipmentCodes(", 1)[0]
        self.assertIn("++EquipmentInventoryRevision", dirty)
        for signature in ("bool AMoonfallHeroPawn::SalvageInventoryItem(",
                          "bool AMoonfallHeroPawn::UpgradeInventoryItem(",
                          "bool AMoonfallHeroPawn::ReforgeInventoryItemAffix(",
                          "bool AMoonfallHeroPawn::AscendInventoryItemRarity(",
                          "void AMoonfallHeroPawn::AwardEquipmentDrop(",
                          "bool AMoonfallHeroPawn::CollectGroundEquipmentCodeImpl(",
                          "bool AMoonfallHeroPawn::LoadWorldProgress(",
                          "bool AMoonfallHeroPawn::TradeCompanionGear("):
            body = self.source.split(signature, 1)[1].split("\n}\n", 1)[0]
            self.assertIn("MarkEquipmentInventoryDirty()", body, signature)

    def test_companion_trade_preflights_transaction_state_and_old_gear(self):
        body = self.source.split("bool AMoonfallHeroPawn::TradeCompanionGear(", 1)[1].split(
            "bool AMoonfallHeroPawn::CommitCompanionParty(", 1)[0]
        for guard in ("!GetWorld()", "IsActorBeingDestroyed()", "!FMath::IsFinite(Health)",
                      "Health<=0.f", "!bWorldProgressInitialized", "bWorldProgressLoadInProgress",
                      "bPersistentSaveWritesBlocked", "bEquipmentCraftInProgress",
                      "bEquipBestInProgress", "bTalentAllocationInProgress",
                      "Old!=0&&!MoonfallGearAdvisor::Valid(Old,Slot)"):
            self.assertLess(body.index(guard), body.index("const TArray<int32> PreviousBag"))
        self.assertIn("InventoryItemCodes=PreviousBag;", body)

    def test_ring_strip_hit_testing_matches_hud_and_consumes_clicks(self):
        hud = SOURCE.with_name("MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        hit = self.source.split("int32 AMoonfallHeroPawn::HitTestInventoryRingStrip()", 1)[1].split("\n}", 1)[0]
        for token in ("RingX=Left+18.f,RingY=Top+PanelHeight-HelpOffset+20.f",
                      "RingWidth=(PanelWidth-36.f)/MoonfallEquipmentLayout::RingSlotCount",
                      "RingWidth-2.f"):
            self.assertIn(token, hit)
            self.assertIn(token, hud)
        self.assertIn("if(PanelHeight<420.f)return INDEX_NONE;", hit)
        self.assertIn("ActiveSlotCount<=MoonfallEquipmentLayout::SlotCount", hit)
        self.assertIn("if(RingIndex!=INDEX_NONE)return;", self.source)
        self.assertIn("BeginRingPointerDrag(INDEX_NONE,RingIndex);", self.source)
        self.assertIn("BeginRingPointerDrag(HitIndex,INDEX_NONE);", self.source)
        release = self.source.split("void AMoonfallHeroPawn::ReleaseInventoryPointer()", 1)[1].split("\n}", 1)[0]
        self.assertIn("EquipInventoryRing(BagIndex,Target);", release)
        self.assertIn("MoveEquippedRing(FingerIndex,Target);", release)
        self.assertIn("UnequipRing(FingerIndex);", release)
        self.assertIn("else if(HitTestInventoryBagDropSurface())", release)
        drop = self.source.split("bool AMoonfallHeroPawn::HitTestInventoryBagDropSurface()", 1)[1].split("\n}", 1)[0]
        self.assertIn("MouseY<FirstY+Rows*Spacing", drop)
        self.assertIn("MouseX<Left+PanelWidth-16.f", drop)
        self.assertIn("!CanEditEquippedRings()", drop)
        self.assertIn("!FMath::IsFinite(MouseX)||!FMath::IsFinite(MouseY)", drop)
        self.assertNotIn("GetInventoryDisplayOrder()", drop)
        self.assertNotIn("InventoryItemCodes.Num()", drop)
        row = self.source.split("int32 AMoonfallHeroPawn::HitTestInventoryRow()", 1)[1].split("\n}", 1)[0]
        self.assertLess(row.index("!FMath::IsFinite(MouseY)"), row.index("FMath::FloorToInt("))
        self.assertIn("InventoryItemCodes[BagIndex]==Code", release)
        self.assertIn("Revision!=EquipmentInventoryRevision", release)
        self.assertIn("Fingerprint!=GetEquipmentLoadoutFingerprint()", release)
        self.assertLess(release.index("ClearRingPointerDrag();"), release.index("EquipInventoryRing("))
        self.assertIn("RINGS: drag to equip / swap | drag to bag to remove", hud)

    def test_ring_navigation_focus_consumes_existing_menu_actions(self):
        hud = SOURCE.with_name("MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        self.assertIn("(CurrentRow==0||DisplayOrder.IsEmpty())&&CanFocusRingNavigation()", self.source)
        self.assertIn("RingNavigationIndex=0;", self.source)
        self.assertIn("if(HasRingNavigationFocus()){if(RingNavigationSwapSource==INDEX_NONE)UnequipRing(RingNavigationIndex);return;}", self.source)
        self.assertIn("if(HasRingNavigationFocus()){ClearRingNavigationFocus();return;}", self.source)
        self.assertIn("if(HasRingNavigationFocus()){ArmOrCancelRingNavigationSwap();return;}", self.source)
        self.assertIn("if(HasRingNavigationFocus()){ConfirmRingNavigationAction();return;}", self.source)
        swap = self.source.split("void AMoonfallHeroPawn::ConfirmRingNavigationAction()", 1)[1].split("\n}", 1)[0]
        self.assertIn("RingNavigationSwapRevision==EquipmentInventoryRevision", swap)
        self.assertIn("!bRingNavigationSwapInterrupted&&CanEditEquippedRings()", swap)
        self.assertIn("RingNavigationSwapSource!=INDEX_NONE&&!bRingNavigationSwapInterrupted", self.source)
        self.assertIn("bRingNavigationSwapInterrupted=true;", self.source)
        clear_swap = self.source.split("void AMoonfallHeroPawn::ClearRingNavigationSwap()", 1)[1].split("\n}", 1)[0]
        self.assertIn("bRingNavigationSwapInterrupted=false;", clear_swap)
        self.assertIn("SWAP CANCELED | A/ENTER or UP dismiss", hud)
        self.assertIn("RingNavigationSwapFingerprint==GetEquipmentLoadoutFingerprint()", swap)
        self.assertLess(swap.index("ClearRingNavigationSwap();"), swap.index("MoveEquippedRing(Source,RingNavigationIndex);"))
        self.assertIn("if(bValid&&Source!=RingNavigationIndex)MoveEquippedRing(Source,RingNavigationIndex);", swap)
        self.assertIn("return; // Never fall through", swap)
        self.assertIn("Index==DragSource||Index==SwapSource", hud)
        self.assertIn("if(CanEditEquippedRings()&&IsInventorySelectionVisible())EquipInventoryRing(InventorySelection,RingNavigationIndex);", self.source)
        self.assertIn("if(Index==FocusedRing)BagRail", hud)
        self.assertIn("A/ENTER equip | UP pick up | X/DEL remove", hud)
        self.assertIn("A/ENTER confirm | UP cancel", hud)

    def test_ring_drag_feedback_is_read_only_and_validates_hovered_target(self):
        hud = SOURCE.with_name("MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        preview = self.source.split("bool AMoonfallHeroPawn::CanDropDraggedRingOnFinger(", 1)[1].split("\n}", 1)[0]
        self.assertIn("TryAssignFullRing(Code,Target,Worn", preview)
        self.assertIn("TryMoveFullRing(From,Target,Worn", preview)
        self.assertIn("InventoryItemCodes[RingDragBagIndex]!=Code", preview)
        self.assertNotIn("ExtraEquippedCodes[", preview)
        self.assertNotIn("RefreshEquipmentTier()", preview)
        self.assertIn("RingDragTargetCache[FingerIndex]", preview)
        self.assertIn("if(Cached!=0)return Cached>0;", preview)
        self.assertLess(preview.index("GetRingPointerDragCode()"), preview.index("RingDragTargetCache[FingerIndex]"))
        clear = self.source.split("void AMoonfallHeroPawn::ClearRingPointerDrag()", 1)[1].split("\n}", 1)[0]
        self.assertIn("RingDragTargetCache.fill(0);", clear)
        self.assertIn("else if(bWorn)BagRect", hud)
        self.assertIn("DragHover!=INDEX_NONE&&Hero->CanDropDraggedRingOnFinger(DragHover)", hud)
        self.assertNotIn('bDropAllowed?TEXT("+"):TEXT("X")', hud)
        self.assertIn("Index==DragHover&&bDropAllowed?SlotGold:QualityInk", hud)
        self.assertIn("const bool bBlockedHover=Index==DragHover&&!bDropAllowed;", hud)
        self.assertIn("const bool bDim=bRingLocked||bBlockedHover;", hud)
        self.assertIn("RingQualityColors[WornItem.Rarity]", hud)
        self.assertIn("RingQualityColors[DragItem.Rarity]", hud)
        self.assertIn("BagGearGlyph(GhostX+12.f", hud)
        self.assertIn('TEXT("RING T%d")', hud)
        self.assertIn("FMath::IsFinite(MX)&&FMath::IsFinite(MY)", hud)

    def test_inventory_pointer_coordinates_are_finite(self):
        for name in ("ScrollInventoryToMouseTrack", "HitTestInventoryCloseButton",
                     "HitTestInventorySortButton", "HitTestInventoryEquipButton", "HitTestInventoryRow"):
            with self.subTest(name=name):
                body = self.source.split("AMoonfallHeroPawn::" + name + "(", 1)[1].split("\n}", 1)[0]
                self.assertIn("!FMath::IsFinite(MouseX)", body)
                self.assertIn("!FMath::IsFinite(MouseY)", body)
                self.assertIn("!HasVisibleInventoryPointerSurface(Controller)", body)
                self.assertIn("bSpellBookOpen || bTalentWebOpen || bAtlasOpen || bResidentContextOpen", body)
        scroll = self.source.split("AMoonfallHeroPawn::ScrollInventoryToMouseTrack(", 1)[1].split("\n}", 1)[0]
        self.assertLess(scroll.index("!FMath::IsFinite(MouseY)"), scroll.index("FMath::RoundToInt("))
        self.assertIn("bSpellBookOpen || bTalentWebOpen || bAtlasOpen || bResidentContextOpen", scroll)
        self.assertLess(scroll.index("bResidentContextOpen"), scroll.index("bInventoryScrollbarDragging = true;"))
        self.assertIn("bInventoryScrollbarDragging = false;\n  return false;", scroll)
        row = self.source.split("AMoonfallHeroPawn::HitTestInventoryRow(", 1)[1].split("\n}", 1)[0]
        self.assertIn("!HasVisibleInventoryPointerSurface(Controller)", row)
        self.assertIn("bSpellBookOpen || bTalentWebOpen || bAtlasOpen", row)
        self.assertIn("MouseX >= Left + PanelWidth - 16.f", row)
        self.assertEqual(row.count("GetInventoryDisplayOrder()"), 1)
        self.assertLess(row.index("!FMath::IsFinite(MouseY)"), row.index("GetInventoryDisplayOrder()"))
        self.assertLess(row.index("if (DisplayPosition < Start || DisplayPosition >= End)"), row.index("Order[DisplayPosition]"))
        self.assertLess(row.index("Order.IsValidIndex(DisplayPosition)"), row.index("Order[DisplayPosition]"))

    def test_controller_buttons_cancel_inventory_pointer_gestures(self):
        for name in ("ControllerConfirm", "ControllerBack", "ControllerLootOrSalvage",
                     "ControllerLeftShoulder", "ControllerRightShoulder",
                     "ControllerLeftTrigger", "ControllerRightTrigger"):
            with self.subTest(name=name):
                body = self.source.split("void AMoonfallHeroPawn::" + name + "()", 1)[1].split("\n}", 1)[0]
                self.assertLess(body.index("ClearRingPointerDrag();"), body.index("if"))
                self.assertLess(body.index("bInventoryScrollbarDragging=false;"), body.index("if"))

    def test_controller_navigation_owns_inventory_gestures(self):
        for name in ("OptionsUp", "OptionsDown", "OptionsLeft", "OptionsRight"):
            with self.subTest(name=name):
                body = self.source.split("void AMoonfallHeroPawn::" + name + "()", 1)[1].split("\n}", 1)[0]
                self.assertLess(body.index("ClearRingPointerDrag();"), body.index("if(HasRingNavigationFocus())"))
                self.assertLess(body.index("bInventoryScrollbarDragging=false;"), body.index("if(HasRingNavigationFocus())"))
        stick = self.source.split("void AMoonfallHeroPawn::ControllerRightStickPress()", 1)[1].split("\n}", 1)[0]
        self.assertLess(stick.index("if(HasRingNavigationFocus())return;"), stick.index("ToggleAtlas();"))
        confirm = self.source.split("void AMoonfallHeroPawn::ControllerConfirm()", 1)[1].split("\n}", 1)[0]
        self.assertLess(confirm.index("if (bOptionsOpen) { ConfirmCelestialWait(); return; }"), confirm.index("ToggleSelectedQuestTracking();"))
        loot = self.source.split("void AMoonfallHeroPawn::ControllerLootOrSalvage()", 1)[1].split("\n}", 1)[0]
        self.assertLess(loot.index("if (bOptionsOpen || bTalentWebOpen || bResidentContextOpen || FocusedResident.IsValid()) return;"), loot.index("ToggleQuestLog();"))

    def test_bag_drop_surface_has_no_gold_highlight(self):
        hud = SOURCE.with_name("MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        self.assertNotIn("CanDropDraggedRingInBag()", hud)
        self.assertNotIn("DrawRect(SlotGold,BagX", hud)
        self.assertIn("else if(HitTestInventoryBagDropSurface())", self.source)

    def test_expanded_ring_equip_entry_points_share_transaction_guard(self):
        explicit = self.source.split("bool AMoonfallHeroPawn::EquipInventoryRing(", 1)[1].split("\n}", 1)[0]
        self.assertLess(explicit.index("if(!CanEditEquippedRings())return false;"), explicit.index("EquipInventoryItemWithPreviousTier("))
        self.assertIn("Target<0||Target>=MoonfallEquipmentLayout::ActiveSlotCount", explicit)
        equip = self.source.split("bool AMoonfallHeroPawn::EquipInventoryItemWithPreviousTier(", 1)[1].split("\n}", 1)[0]
        self.assertLess(equip.index("if(!bEquipmentCraftInProgress&&!CanEditEquippedRings())return false;"), equip.index("ExtraEquippedCodes[Target-"))
        self.assertIn("if(bEquipmentCraftInProgress){", equip)

    def test_native_ring_move_and_remove_are_guarded_and_bag_read_only(self):
        guard = self.source.split("bool AMoonfallHeroPawn::CanEditEquippedRings()", 1)[1].split(
            "bool AMoonfallHeroPawn::MoveEquippedRing(", 1)[0]
        for token in ("Health>0.f", "!IsRecentlyInCombatForAmbientAI()",
                      "!bEquipmentCraftInProgress", "!bEquipBestInProgress",
                      "!bPersistentSaveWritesBlocked", "!bWorldProgressLoadInProgress",
                      "ActiveSlotCount>MoonfallEquipmentLayout::SlotCount"):
            self.assertIn(token, guard)
        for name, policy in (("MoveEquippedRing", "TryMoveFullRing"),
                             ("UnequipRing", "TryRemoveFullRing")):
            body = self.source.split("bool AMoonfallHeroPawn::" + name + "(", 1)[1].split("\n}", 1)[0]
            self.assertIn("if(!CanEditEquippedRings())return false;", body)
            self.assertLess(body.index(policy), body.index("ExtraEquippedCodes["))
            self.assertLess(body.index("ExtraEquippedCodes["), body.index("RefreshEquipmentTier();"))
            for forbidden in ("InventoryItemCodes.Remove", "InventoryItemCodes.Add", "SaveWorldProgress("):
                self.assertNotIn(forbidden, body)

    def test_expanded_crafting_preflights_physical_copies(self):
        source = self.source
        helper = source.split("bool AMoonfallHeroPawn::CanCraftEquipmentCopy(", 1)[1].split(
            "int32 AMoonfallHeroPawn::GetLootComparisonTier(", 1)[0]
        self.assertIn("GetRawEquipmentSlotCode(I)", helper)
        self.assertIn("MoonfallEquipmentLayout::CanCraftFullCopy(", helper)
        self.assertIn("ActiveSlotCount<=MoonfallEquipmentLayout::SlotCount", helper)
        for name in ("UpgradeInventoryItem", "ReforgeInventoryItemAffix", "AscendInventoryItemRarity"):
            body = source.split("bool AMoonfallHeroPawn::" + name + "(", 1)[1].split("\n}", 1)[0]
            self.assertLess(body.index("if(!CanCraftEquipmentCopy(Code,Slot))return false;"),
                            body.index("InventoryItemCodes[InventoryIndex] = NewCode;"))

    def test_crafting_blocks_combat_at_entry_and_between_batch_steps(self):
        for name in ("UpgradeInventoryItem", "ReforgeInventoryItemAffix", "AscendInventoryItemRarity", "ForgeInventoryItemLevels"):
            body = self.source.split("AMoonfallHeroPawn::" + name + "(", 1)[1].split("\n}\n", 1)[0]
            self.assertLess(body.index("IsRecentlyInCombatForAmbientAI()"), body.index("InventoryItemCodes[InventoryIndex]"))
        batch = self.source.split("AMoonfallHeroPawn::ForgeInventoryItemLevels(", 1)[1].split("\n}\n", 1)[0]
        loop = batch.split("for (int32 Step = 0; Step < Limit; ++Step)", 1)[1]
        self.assertLess(loop.index("IsRecentlyInCombatForAmbientAI()"), loop.index("if (!UpgradeInventoryItem(InventoryIndex))"))
        hud = SOURCE.with_name("MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        self.assertIn("bCraftCombatLocked=Hero->IsRecentlyInCombatForAmbientAI()", hud)
        self.assertIn("Crafting: unavailable in combat", hud)
        self.assertIn("Reforge: unavailable in combat", hud)
        self.assertIn("Ascend: unavailable in combat", hud)
        self.assertIn("FORGE 5: UNAVAILABLE IN COMBAT", hud)
        self.assertIn("FPlan Plan = bCraftHealthLocked || bCraftCombatLocked", hud)
        self.assertIn("bCraftHealthLocked=!FMath::IsFinite(Hero->Health)||Hero->Health<=0.f", hud)
        for operation in ("Plan.Valid", "bReforgeable", "bAscendable", "bForgeable"):
            self.assertIn("!bCraftHealthLocked && !bCraftCombatLocked && " + operation, hud)
        self.assertIn("!bCraftCombatLocked && Plan.Valid && Plan.Upgrades > 0", hud)

    def test_crafting_rejects_invalid_health_capacity_and_equip_best_reentry(self):
        for name in ("UpgradeInventoryItem", "ReforgeInventoryItemAffix", "AscendInventoryItemRarity", "ForgeInventoryItemLevels"):
            body = self.source.split("AMoonfallHeroPawn::" + name + "(", 1)[1].split("\n}\n", 1)[0]
            for guard in ("bEquipBestInProgress", "!FMath::IsFinite(MaxHealth)", "MaxHealth < 1.f"):
                self.assertLess(body.index(guard), body.index("InventoryItemCodes[InventoryIndex]"))
        batch = self.source.split("AMoonfallHeroPawn::ForgeInventoryItemLevels(", 1)[1].split("\n}\n", 1)[0]
        loop = batch.split("for (int32 Step = 0; Step < Limit; ++Step)", 1)[1]
        for guard in ("bEquipBestInProgress", "!FMath::IsFinite(MaxHealth)", "MaxHealth < 1.f"):
            self.assertLess(loop.index(guard), loop.index("if (!UpgradeInventoryItem(InventoryIndex))"))
        hud = SOURCE.with_name("MoonfallCombatHUD.cpp").read_text(encoding="utf-8")
        self.assertIn("||!FMath::IsFinite(Hero->MaxHealth)||Hero->MaxHealth<1.f", hud)

    def test_save_restore_batches_equipment_cache_invalidation(self):
        load = self.source.split("bool AMoonfallHeroPawn::LoadWorldProgress(", 1)[1]
        rebuild = load.split("InventoryItemCodes.Reset();", 1)[1].split("const auto RestoreGear", 1)[0]
        self.assertEqual(rebuild.count("MarkEquipmentInventoryDirty();"), 1)
        self.assertIn("InventoryItemCodes.Reserve(LoadScanCount);", rebuild)
        self.assertIn("if (ValidMoonfallItemCode(Code)) InventoryItemCodes.Add(Code);", rebuild)
        self.assertLess(rebuild.index("InventoryItemCodes.Add(Code);"), rebuild.index("MarkEquipmentInventoryDirty();"))
        self.assertIn("RuneLedger=std::move(LoadedRunes)", rebuild)
        self.assertIn("RuneLedger.NextId=static_cast<uint64_t>(NextInventoryInstanceId);", rebuild)
        self.assertLess(rebuild.index("RuneLedger=std::move(LoadedRunes)"), rebuild.index("MarkEquipmentInventoryDirty();"))

    def test_ring_bonus_cache_tracks_inventory_revision_and_loadout_fingerprint(self):
        header = HEADER.read_text(encoding="utf-8")
        self.assertIn("mutable uint32 CachedRingBonusInventoryRevision=0;", header)
        self.assertIn("mutable uint64 CachedRingBonusLoadoutFingerprint=0;", header)
        self.assertIn("mutable MoonfallEquipmentLayout::FRingBonuses CachedNativeRingBonuses{};", header)
        self.assertLess(header.index('#include "MoonfallGearAdvisorPolicy.h"'), header.index('#include "MoonfallHeroPawn.generated.h"'))
        dirty = self.source.split("void AMoonfallHeroPawn::MarkEquipmentInventoryDirty()", 1)[1].split(
            "void AMoonfallHeroPawn::GetValidatedEquipmentCodes(", 1)[0]
        self.assertIn("CachedRingBonusInventoryRevision=0;", dirty)
        rings = self.source.split("FRingBonuses AMoonfallHeroPawn::GetNativeRingBonuses()", 1)[1].split(
            "float AMoonfallHeroPawn::GetRingLuckBonus()", 1)[0]
        self.assertIn("CachedRingBonusInventoryRevision==EquipmentInventoryRevision", rings)
        self.assertIn("CachedRingBonusLoadoutFingerprint==Fingerprint", rings)
        self.assertIn("mutable int32 CachedRingBonusBagCount=INDEX_NONE;", header)
        self.assertIn("CachedRingBonusBagCount==InventoryItemCodes.Num()", rings)
        self.assertEqual(rings.count("CachedRingBonusBagCount=InventoryItemCodes.Num();"), 2)
        self.assertIn("return CachedNativeRingBonuses;", rings)
        self.assertIn("CachedNativeRingBonuses=MoonfallEquipmentLayout::BuildRingBonusesValidated(", rings)
        self.assertIn("GetEquipmentLoadoutFingerprint()", rings)

    def test_ring_stats_respect_activation_ownership_and_global_caps(self):
        source = self.source
        rings = source.split("FRingBonuses AMoonfallHeroPawn::GetNativeRingBonuses()", 1)[1].split(
            "float AMoonfallHeroPawn::GetRingLuckBonus()", 1)[0]
        self.assertIn("ActiveSlotCount<=MoonfallEquipmentLayout::LegacySlotCount", rings)
        self.assertIn("GetRawEquipmentSlotCode(Slot)", rings)
        self.assertIn("RefreshValidatedEquipmentSnapshot();", rings)
        self.assertIn("const TArray<int32>& ValidatedCodes=CachedValidatedEquipmentCodes;", rings)
        self.assertIn("GetRawEquipmentSlotCode(Slot)!=ValidatedCodes[Slot]", rings)
        self.assertIn("BuildRingBonusesValidated(", rings)
        self.assertIn("Worn,MoonfallEquipmentLayout::ActiveSlotCount)", rings)
        for method, field, cap in (("GetCriticalChance", "CritBps", "0.25f"),
                                   ("GetHasteBonus", "HasteBps", "0.20f"),
                                   ("GetMasteryBonus", "MasteryBps", "0.16f"),
                                   ("GetVersatilityBonus", "VersatilityBps", "0.12f")):
            body = source.split(f"float AMoonfallHeroPawn::{method}() const", 1)[1].split("\n}", 1)[0]
            self.assertIn(f"GetNativeRingBonuses().{field} * 0.0001f", body)
            self.assertIn(cap, body)
            self.assertIn("MoonfallAttributes::SecondaryRating(", body)
        mastery = source.split("float AMoonfallHeroPawn::GetMasteryBonus() const", 1)[1].split("\n}", 1)[0]
        self.assertIn("MoonfallEquipmentLayout::IsRingSlot(Slot)", mastery)
        self.assertIn("GetNativeRingBonuses().LuckBps);", source)
        self.assertIn("MoonfallAttributes::LootRarityPrecise(Level,bEliteEnemy,bBossEnemy,LootRoll,", source)
        self.assertIn("GetNativeRingBonuses().LuckBps * 0.0001f", source)
    def test_expanded_equip_best_preserves_callback_ring_changes_and_health_guard(self):
        body = self.source.split("int32 AMoonfallHeroPawn::EquipBestExpandedLoadout()", 1)[1].split(
            "bool AMoonfallHeroPawn::EquipInventoryItem(", 1)[0]
        self.assertIn("!IsActorBeingDestroyed()&&GetWorld()", body)
        self.assertIn("FMath::IsFinite(MaxHealth)&&MaxHealth>=1.f", body)
        self.assertIn("BeforeRings[Slot]!=Initial[Slot]", body)
        self.assertIn("bRingSelectionChanged?MoonfallEquipmentLayout::FFullPlan{}", body)
        self.assertLess(body.index("if(!bRingSelectionChanged&&RingPlan.Changes>0"), body.index("=RingPlan.Codes[Slot]"))

    def test_expanded_equip_best_does_not_re_equip_retained_duplicate_copies(self):
        body = self.source.split("int32 AMoonfallHeroPawn::EquipBestExpandedLoadout()", 1)[1].split(
            "bool AMoonfallHeroPawn::EquipInventoryItem(", 1)[0]
        self.assertIn("const int32 PlannedIndex=FixedPlan.Indices[Slot];", body)
        self.assertIn("if(PlannedIndex<0||FixedPlan.Codes[Slot]<=0)continue;", body)
        self.assertLess(body.index("if(PlannedIndex<0"), body.index("BagInstanceIds.Find(Instance)"))

    def test_legacy_equip_best_revalidates_world_and_health_capacity(self):
        body = self.source.split("int32 AMoonfallHeroPawn::EquipBestInventoryUpgrades()", 1)[1].split(
            "int32 AMoonfallHeroPawn::EquipBestExpandedLoadout()", 1)[0]
        entry, loop = body.split("for (int32 Slot = 0; Slot < MoonfallEquipmentLayout::ActiveSlotCount; ++Slot)", 1)
        for guard in ("!GetWorld()", "!FMath::IsFinite(MaxHealth)", "MaxHealth < 1.f"):
            self.assertLess(entry.index(guard), entry.index("Planner.Finish()"))
            self.assertLess(loop.index(guard), loop.index("IsRecentlyInCombatForAmbientAI()"))

    def test_legacy_equip_best_recovers_only_planned_inventory_items(self):
        body = self.source.split("int32 AMoonfallHeroPawn::EquipBestInventoryUpgrades()", 1)[1].split(
            "int32 AMoonfallHeroPawn::EquipBestExpandedLoadout()", 1)[0]
        self.assertIn("const int32 PlannedIndex = Plan.Indices[Slot];", body)
        self.assertLess(body.index("if (PlannedIndex < 0 || Plan.Codes[Slot] <= 0) continue;"),
                        body.index("BagInstanceIds.Find(Instance)"))
        self.assertLess(body.index("BagInstanceIds.Find(Instance)"),
                        body.rindex("InventoryItemCodes[Index] != Plan.Codes[Slot]"))
        self.assertLess(body.rindex("InventoryItemCodes[Index] != Plan.Codes[Slot]"),
                        body.index("if (EquipInventoryItem(Index))"))

    def test_expanded_equip_best_recovers_shifted_inventory_indices(self):
        body = self.source.split("int32 AMoonfallHeroPawn::EquipBestExpandedLoadout()", 1)[1].split(
            "bool AMoonfallHeroPawn::EquipInventoryItem(", 1)[0]
        self.assertIn("const int32 PlannedIndex=FixedPlan.Indices[Slot];", body)
        self.assertIn("int32 Index=PlannedIndex;", body)
        self.assertIn("Index=BagInstanceIds.Find(Instance);", body)
        self.assertIn("InventoryItemCodes[Index]!=FixedPlan.Codes[Slot]", body)
        self.assertLess(body.index("if(PlannedIndex<0||FixedPlan.Codes[Slot]<=0)continue;"),
                        body.index("BagInstanceIds.Find(Instance)"))

    def test_equip_best_preserves_physical_item_and_rune_binding(self):
        for begin, end in (("int32 AMoonfallHeroPawn::EquipBestInventoryUpgrades()", "int32 AMoonfallHeroPawn::EquipBestExpandedLoadout()"),
                           ("int32 AMoonfallHeroPawn::EquipBestExpandedLoadout()", "bool AMoonfallHeroPawn::EquipInventoryItem(")):
            body=self.source.split(begin,1)[1].split(end,1)[0]
            for token in ("PlannedInstances[Slot]=GetBagItemInstanceId(",
                          "InitialBindings[Slot]=WornRuneInstanceIds[Slot]",
                          "WornRuneInstanceIds[Slot]!=InitialBindings[Slot]",
                          "if(Instance<=0)continue;",
                          "BagInstanceIds.Find(Instance)", "GetBagItemInstanceId(Index)!=Instance",
                          "HasAlignedInventoryInstances()", "GetWorld()->IsPaused()"):
                self.assertIn(token,body)
            self.assertNotIn("InventoryItemCodes.IndexOfByKey(",body)

    def test_expanded_equip_best_revalidates_and_commits_rings_atomically(self):
        source = self.source
        body = source.split("int32 AMoonfallHeroPawn::EquipBestExpandedLoadout()", 1)[1].split(
            "bool AMoonfallHeroPawn::EquipInventoryItem(", 1)[0]
        for token in ("TGuardValue<bool> BatchGuard", "IsFullLoadoutOwned(Initial",
                      "FFullPlanner Fixed", "ActiveSlotCount,true)",
                      "if(!CanContinue())break", "InventoryItemCodes[Index]!=FixedPlan.Codes[Slot]",
                      "GetRawEquipmentSlotCode(Slot)!=Initial[Slot]", "PlanFlexibleRings(BeforeRings",
                      "IsFullLoadoutOwned(RingPlan.Codes", "if(CanContinue()&&Health>0.f",
                      "ExtraEquippedCodes[Slot-MoonfallEquipmentLayout::LegacySlotCount]=RingPlan.Codes[Slot]"):
            self.assertIn(token, body)
        self.assertLess(body.index("IsFullLoadoutOwned(RingPlan.Codes"), body.index("=RingPlan.Codes[Slot]"))
        self.assertLess(body.index("=RingPlan.Codes[Slot]"), body.index("OnBestLoadoutEquipped(Applied)"))
if __name__ == "__main__":
    unittest.main()
