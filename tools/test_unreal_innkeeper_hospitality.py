"""Source-level integration checks for native inn hospitality (not gameplay tests)."""
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1] / "MoonfallUnreal/Source/MoonfallUnreal"
class InnkeeperIntegration(unittest.TestCase):
    def test_role_and_bounded_pulse(self):
        npc = (ROOT / "MoonfallWorldNPC.cpp").read_text()
        self.assertIn('SocialRole==FName(TEXT("Innkeeper"))', npc)
        self.assertIn("LivingIntent=InnActivity", npc)
        self.assertIn("bRoutineHome=true", npc)
        self.assertIn("if(bUsePersonalityRoutines||bSheltering||bHoldPost||bRoutineHome||bMaid||bCook||bInnkeeper||bVisiting||bReturningFromInn||bGuest||bGuide", npc)
        self.assertIn("PrimaryActorTick.bCanEverTick = false", npc)
        self.assertIn("if(IsProtectedResident())return 0.f", npc)

    def test_regional_service_identity_does_not_change_quest_whitelist(self):
        hero = (ROOT / "MoonfallHeroPawn.cpp").read_text()
        import re
        allowlist = hero.split("bool IsRegionalInnServiceResident(FName Id)",1)[1].split("bool AMoonfallHeroPawn::CanOpenInnServices()",1)[0]
        ids = re.findall(r'FName\(TEXT\("(inn_[a-z_]+)"\)\)', allowlist)
        self.assertEqual(len(ids), 11)
        self.assertEqual(len(set(ids)), 11)
        self.assertNotIn("inn_shiverwake", allowlist)
        gate = hero.split("bool AMoonfallHeroPawn::CanOpenInnServices() const",1)[1].split("int32 AMoonfallHeroPawn::GetActiveInnDrink()",1)[0]
        self.assertIn("IsNamedMoonfallResident(Resident->ResidentId)||IsRegionalInnServiceResident(Resident->ResidentId)", gate)
        self.assertIn('Resident->SocialRole==FName(TEXT("Innkeeper"))', gate)
        self.assertIn('!Resident->ActorHasTag(FName(TEXT("MoonfallIslandPreview")))', gate)
        journal = (ROOT / "MoonfallQuestJournal.h").read_text()
        self.assertIn("OriginalResidentCount=27", journal)
        self.assertIn("HospitalityContractCount=35", journal)

    def test_cook_duties_and_protection(self):
        npc = (ROOT / "MoonfallWorldNPC.cpp").read_text()
        self.assertIn('if(SocialRole==FName(TEXT("Cook")))return true;', npc)
        self.assertIn("LivingIntent=CookActivity", npc)
        self.assertIn("return CookActivity(Now", npc)
        for duty in ("Cooking Breakfast", "Cleaning Kitchen and Preparing Lunch", "Preparing Ingredients and Stock", "Cooking Supper", "Securing the Kitchen"):
            self.assertIn(duty, npc)
        self.assertIn("if(bUsePersonalityRoutines||bSheltering||bHoldPost||bRoutineHome||bMaid||bCook||bInnkeeper||bVisiting||bReturningFromInn||bGuest||bGuide", npc)

    def test_maid_duties_and_protection(self):
        npc = (ROOT / "MoonfallWorldNPC.cpp").read_text()
        self.assertIn('if(SocialRole==FName(TEXT("Maid")))return true;', npc)
        self.assertIn("LivingIntent=MaidActivity", npc)
        self.assertIn("return MaidActivity(Now", npc)
        for duty in ("Making Beds", "Cleaning Guest Rooms", "Washing Linens", "Serving Supper", "Serving Drinks", "Helping Guests Find Shelter"):
            self.assertIn(duty, npc)
        self.assertIn("if(bUsePersonalityRoutines||bSheltering||bHoldPost||bRoutineHome||bMaid||bCook||bInnkeeper||bVisiting||bReturningFromInn||bGuest||bGuide", npc)

    def test_transaction_order_and_confirmation(self):
        hero = (ROOT / "MoonfallHeroPawn.cpp").read_text()
        service = hero.split("bool AMoonfallHeroPawn::ChooseInnService(int32 Choice)",1)[1].split("bool AMoonfallHeroPawn::CanOpenCoinMerchant()",1)[0]
        for guard in ("HasAuthority()", "CanHeroInteract(this)", "IsRecentlyInCombatForAmbientAI()", "bWorldProgressSaveInProgress", "Candidate.Debit(Price(Choice))", "InnConfirmWallet!=WalletCopper", "InnConfirmResident!=Resident->ResidentId", "FPlatformTime::Seconds()<InnConfirmAfter"):
            self.assertIn(guard, service)
        self.assertLess(service.index("if(!SaveWorldProgress()){WalletCopper=Before;"), service.index("Health=NewHealth;Mana=NewMana;Stamina=NewStamina;"))
        self.assertIn("if(CanOpenInnServices())return 10;", hero)
        close = hero.split("void AMoonfallHeroPawn::CloseResidentContext() {",1)[1].split("void AMoonfallHeroPawn::OpenFocusedResidentContext()",1)[0]
        self.assertIn("Audio->StopDialogue(this)",close)
        self.assertIn("ClearInnConfirmation();bInnDrinksMenu=false;",close)
        self.assertLess(close.index("ClearInnConfirmation()"),close.index("if (!bResidentContextOpen && !FocusedResident.IsValid()) return;"))
        hud = (ROOT / "MoonfallCombatHUD.cpp").read_text()
        self.assertIn("Names[3]=Hero->GetInnServiceLabel(3)", hud)
        self.assertIn("Names[4]=Hero->GetInnServiceLabel(4)", hud)

    def test_paid_services_share_the_living_world_pantry(self):
        hero=(ROOT/"MoonfallHeroPawn.cpp").read_text()
        npc=(ROOT/"MoonfallWorldNPC.cpp").read_text()
        service=hero.split("bool AMoonfallHeroPawn::ChooseInnService(int32 Choice)",1)[1].split("bool AMoonfallHeroPawn::CanOpenCoinMerchant()",1)[0]
        for token in ("if(bInnServiceInProgress)return false;", "TGuardValue<bool> InnServiceGuard", "Choice==4?2:bDrink?1:IsArcaneMeal(Choice)?3:0", "PantryOwner=ResolveInnPantry()", "PantryOwner->GetInnPortions(DrinkNow)<MoonfallInn::Service(StockService).Portions", "TWeakObjectPtr<AMoonfallWorldNPC> Pantry"):
            self.assertIn(token,service)
        self.assertLess(service.index("GetInnPortions(DrinkNow)"),service.index("Candidate.Debit(Price(Choice))"))
        accounting="Owner->CommitInnService(StockService,DrinkNow"
        self.assertLess(service.index(accounting),service.index("if(!SaveWorldProgress())"))
        gate=service.index("if(!bPantryRecorded)return Fail(")
        self.assertLess(service.index("if(!SaveWorldProgress())"),gate)
        for reward in ("Health=NewHealth;", "UMoonfallSfxSubsystem::Emit(", "OnHealthChanged(Health,MaxHealth)", "Owner->OnInnServiceCompleted(StockService)"):
            self.assertLess(gate,service.index(reward))
        self.assertEqual(service.count(accounting),1)
        transaction=npc.split("bool AMoonfallWorldNPC::CommitInnService(",1)[1].split("void AMoonfallWorldNPC::AdvanceNutrition(",1)[0]
        self.assertLess(transaction.index("RecordInnService(Service,Now,false)"),transaction.index("if(!CommitPayment())"))
        self.assertIn("TGuardValue<bool> StockGuard",transaction)
        self.assertIn("InnStockCycle=PreviousCycle;InnPortionsRemaining=PreviousPortions;InnGuestsServed=PreviousGuests;",transaction)
        self.assertIn("if(bNotify)OnInnServiceCompleted(Service);",npc)
        self.assertIn("InnPortionsRemaining=Stock-MoonfallInn::Service(Service).Portions",npc)

    def test_arrived_patrons_consume_one_shared_serving_per_window(self):
        npc=(ROOT/"MoonfallWorldNPC.cpp").read_text()
        mode=(ROOT/"MoonfallUnrealGameMode.cpp").read_text()
        block=npc.split("const bool bOrderVisit=",1)[1].split("const FName PreviousEvent=",1)[0]
        for token in ("bAtInn&&(Patron==PatronActivity::Meal||Patron==PatronActivity::Drink)", "Day*4+Slot", "LastServedInnVisit!=Visit", "InnPantry->SettlementId==SettlementId", "InnPantry->RecordInnService(Patron==PatronActivity::Drink?1:0,Now,false)", "LastServedInnVisit=Visit", "else bWaitingForPantry=true"):
            self.assertIn(token,block)
        self.assertLess(block.index("RecordInnService("),block.index("LastServedInnVisit=Visit"))
        self.assertIn("Waiting for Inn Supplies",npc)
        self.assertIn("(!bAtInn||bWaitingForPantry)?NAME_None",npc)
        self.assertIn("if(bAtInn&&!bAmbientVisitor&&!bWaitingForPantry)",npc)
        self.assertIn("InnPantries.Add(Inn->SettlementId,Inn)",mode)
        self.assertIn("InnPantries.FindRef(NPC->SettlementId).Get()",mode)

    def test_served_patrons_finish_eating_and_drinking_without_another_order(self):
        npc=(ROOT/"MoonfallWorldNPC.cpp").read_text()
        policy=(ROOT/"MoonfallInnkeeperPolicy.h").read_text()
        block=npc.split("bool bWaitingForPantry=false,bWaitingForService=false;",1)[1].split("const FName PreviousEvent=",1)[0]
        self.assertLess(block.index("RecordInnService("),block.index("LastInnServingAt=Now;"))
        self.assertIn("LastServedInnVisit==Visit&&!bWaitingForPantry",block)
        self.assertIn("ServingPresentationActive(Patron,Now,LastInnServingAt)",block)
        self.assertEqual(block.count("RecordInnService("),1)
        self.assertIn('LivingIntent=TEXT("Relaxing after Inn Meal")',npc)
        self.assertIn('LivingIntent=TEXT("Socializing after Inn Drink")',npc)
        self.assertIn('bServingPresentation&&Patron==PatronActivity::Meal?FName(TEXT("Inn.Eat"))',npc)
        self.assertIn('bServingPresentation&&Patron==PatronActivity::Drink?FName(TEXT("Inn.Drink"))',npc)
        self.assertIn("Now-ServedAt<Duration",policy)
        self.assertIn("!ServingPresentationActive(PatronActivity::Meal,22.f,10.f)",policy)
        self.assertIn("!ServingPresentationActive(PatronActivity::Drink,18.f,10.f)",policy)

    def test_invalid_residents_do_not_advertise_live_pantry_or_routines(self):
        npc=(ROOT/"MoonfallWorldNPC.cpp").read_text()
        stock=npc.split("int32 AMoonfallWorldNPC::GetInnPortions(float Now) const",1)[1].split("bool AMoonfallWorldNPC::RecordInnService",1)[0]
        self.assertIn("!IsActorBeingDestroyed()&&!bResidentDefeated&&IsInnkeeper()",stock)
        routine=npc.split("void AMoonfallWorldNPC::AdvanceLivingRoutine(",1)[1].split("LastInnRoutineAt=Now;",1)[0]
        self.assertIn("!FMath::IsFinite(Now) || Now<0.f",routine)
        self.assertIn("LastInnRoutineAt=-1.f;",routine)
        activity=npc.split("FString AMoonfallWorldNPC::GetCurrentActivity() const {",1)[1]
        self.assertIn('if(bResidentDefeated)return TEXT("Defeated");',activity.splitlines()[1])

    def test_live_inn_activity_labels_follow_validated_recent_routines(self):
        npc=(ROOT/"MoonfallWorldNPC.cpp").read_text()
        activity=npc.split("FString AMoonfallWorldNPC::GetCurrentActivity() const {",1)[1].split("bool AMoonfallWorldNPC::SharesRaceWith(",1)[0]
        self.assertIn("LastInnRoutineAt>=0.f&&Now>=LastInnRoutineAt",activity)
        self.assertIn("Now-LastInnRoutineAt<=MoonfallInn::MaxCookPulseGap",activity)
        self.assertIn("GetWorld()&&!bResidentDefeated",activity)
        self.assertIn("Pantry->GetInnCookPrepRemaining(Now)>=0.f",activity)
        self.assertIn('return TEXT("Coordinating Kitchen Restock")',activity)
        self.assertIn("bInnVisitIntent&&bFreshInnRoutine",activity)
        self.assertIn("!bRegionalIntent && !bInnVisitIntent",activity)
        for label in ("Waiting for Inn Service","Waiting for Batch to Finish","Inn Service Delayed","Relaxing after Inn Meal","Socializing after Inn Drink","Resting in Lodging"):
            self.assertIn(label,activity)
        self.assertIn("ServingPresentationActive(MoonfallInnkeeper::PatronActivity::Meal,Now,LastInnServingAt)",activity)
        self.assertIn("ServingPresentationActive(MoonfallInnkeeper::PatronActivity::Drink,Now,LastInnServingAt)",activity)
        self.assertIn("LastInnRoutineAt=Now;",npc)
        self.assertIn("LastInnRoutineAt=-1.f;",npc)

    def test_interrupted_serving_cannot_restart_or_spill_after_expiration(self):
        npc=(ROOT/"MoonfallWorldNPC.cpp").read_text()
        routine=npc.split("void AMoonfallWorldNPC::AdvanceLivingRoutine(",1)[1]
        self.assertIn("LastInnServingAt=-1.f;LastPatronPresentationCue=NAME_None;",routine)
        self.assertIn("LastDangerAt<LastInnServingAt",routine)
        self.assertIn("ServingPresentationActive(PreviousServing,Now,LastInnServingAt)",routine)
        self.assertIn("if(!bServingPresentation)LastInnServingAt=-1.f;",routine)
        self.assertLess(routine.index("const bool bServingWasLive="),routine.index("if(!bServingPresentation)LastInnServingAt=-1.f;"))
        self.assertIn("bServingWasLive&&!bServingPresentation&&Alert!=",routine)
        self.assertEqual(routine.count("LastInnServingAt=Now;"),1)
        self.assertEqual(routine.count("LastServedInnVisit=Visit;"),1)
        self.assertNotIn("LastServedInnVisit=-1",routine)

    def test_confirmed_inn_servings_update_nutrition_only_after_stock_commit(self):
        npc=(ROOT/"MoonfallWorldNPC.cpp").read_text()
        nutrition=(ROOT/"MoonfallAINutrition.h").read_text()
        block=npc.split("bool bWaitingForPantry=false,bWaitingForService=false;",1)[1].split("const FName PreviousEvent=",1)[0]
        self.assertLess(block.index("auto CandidateNeed=Need"),block.index("RecordExternalServing(CandidateNeed"))
        self.assertLess(block.index("RecordExternalServing(CandidateNeed"),block.index("RecordInnService("))
        self.assertIn("if(bStockReady&&bNeedReady&&InnPantry->RecordInnService(",block)
        self.assertLess(block.index("RecordInnService("),block.index("LastServedInnVisit=Visit"))
        self.assertLess(block.index("LastServedInnVisit=Visit"),block.index("Need=CandidateNeed;"))
        self.assertEqual(block.count("RecordExternalServing("),1)
        self.assertIn("auto& Need=bDrinkOrder?Hydration:Nutrition",block)
        self.assertIn("if(!bEssence)",block)
        self.assertIn("DrinksTaken=static_cast<int32>(Hydration.Meals)",block)
        self.assertIn("MealsEaten=static_cast<int32>(Nutrition.Meals)",block)
        self.assertLess(block.index("Need=CandidateNeed;"),block.index("}else bWaitingForPantry=true"))
        helper=nutrition.split("inline bool RecordExternalServing(",1)[1].split("inline float Restore(",1)[0]
        for token in ("!std::isfinite(Now)", "S.Eating", "Now<S.Last", "Now+P.Interval<=Now", "S.Due=Now+P.Interval", "S.Meals<1000000u"):
            self.assertIn(token,helper)
        self.assertLess(helper.index("return false;"),helper.index("S.Due=Now+P.Interval"))

    def test_waiting_patrons_distinguish_supply_estimates_without_granting_food(self):
        npc=(ROOT/"MoonfallWorldNPC.cpp").read_text()
        policy=(ROOT/"MoonfallInnPolicy.h").read_text()
        block=npc.split("bool bWaitingForPantry=false,bWaitingForService=false;",1)[1].split("const FName PreviousEvent=",1)[0]
        self.assertIn("MoonfallInn::PatronWait(InnPantry->GetInnOrderWait(Now,1),VisitRemaining)",block)
        self.assertIn("Slot==0?9.f:Slot==1?14.f:Slot==2?20.f:22.f",block)
        self.assertIn("FMath::Clamp((WindowEnd-PatronHour)*30.f,0.f,60.f)",block)
        self.assertEqual(block.count("RecordInnService("),1)
        self.assertIn("bValidPantry&&InnPantry->GetInnPortions(Now)>=1",block)
        self.assertIn("if(bStockReady&&bNeedReady&&InnPantry->RecordInnService(",block)
        self.assertIn("bWaitingForService=bWaitingForPantry&&bStockReady",block)
        self.assertIn("if(bWaitingForPantry&&bValidPantry&&!bWaitingForService)",block)
        self.assertIn('if(bWaitingForService)LivingIntent=TEXT("Waiting for Inn Service");',npc)
        self.assertIn("Waiting for Batch to Finish",npc)
        self.assertIn("Waiting for Inn Restock",npc)
        self.assertIn("Inn Service Delayed",npc)
        self.assertIn("(!bAtInn||bWaitingForPantry)?NAME_None",npc)
        self.assertIn("ETA<VisitRemaining?EPatronWait::WithinVisit:EPatronWait::AfterVisit",policy)
        self.assertIn("PatronWait(20.f,20.f)==EPatronWait::AfterVisit",policy)

    def test_unavailable_visits_are_deferred_without_consuming_food(self):
        npc=(ROOT/"MoonfallWorldNPC.cpp").read_text()
        header=(ROOT/"MoonfallWorldNPC.h").read_text()
        self.assertIn("int64 LastDeferredInnVisit=-1;",header)
        mode=(ROOT/"MoonfallUnrealGameMode.cpp").read_text()
        self.assertIn("return LastDeferredInnVisit==Day*4+Slot;",npc)
        self.assertLess(mode.index("Guest->HasDeferredInnVisit(Now,"),mode.index("uint8& Occupied=InnOccupiedStations"))
        self.assertLess(mode.index("Guest->HasDeferredInnVisit(Now,"),mode.index("InnPlannedOrders.Add(Guest,VisitActivity)"))
        self.assertIn("if(bOrderVisit&&HasDeferredInnVisit(Now,Patron==PatronActivity::Drink))Patron=PatronActivity::None;",npc)
        block=npc.split("if(bWaitingForPantry&&PantryWait==MoonfallInn::EPatronWait::AfterVisit){",1)[1].split("}",1)[0]
        for token in ("LastDeferredInnVisit=Visit;", "bReturningFromInn=true;", "bVisiting=false;bAtInn=false;", "Patron=PatronActivity::None;"):
            self.assertIn(token,block)
        for token in ("LastServedInnVisit", "RecordInnService", "RecordExternalServing", "Need="):
            self.assertNotIn(token,block)
        self.assertLess(npc.index("LastDeferredInnVisit=Visit;"),npc.index("const FName PreviousEvent="))

    def test_pantry_preparation_estimate_rejects_stale_or_interrupted_cooks(self):
        npc=(ROOT/"MoonfallWorldNPC.cpp").read_text()
        hero=(ROOT/"MoonfallHeroPawn.cpp").read_text()
        query=npc.split("float AMoonfallWorldNPC::GetInnCookPrepRemaining(",1)[1].split("bool AMoonfallWorldNPC::ReplenishInnFromCook(",1)[0]
        for token in ("PantryActiveCook.Get()", "CanPrepareInnBatch(Now)", "Cook->PantryPrepOwner.Get()!=this", "Cook->PantryPrepCycle!=MoonfallInn::Cycle(Now)", "MoonfallInn::PrepContinuous", "Cook->LivingIntent!=TEXT", "return -1.f"):
            self.assertIn(token,query)
        self.assertIn("InnPantry->PantryActiveCook=this;",npc)
        self.assertIn("LastInnCookBatchCycle=Cycle;PantryActiveCook.Reset();",npc)
        self.assertIn("CookRemaining>=0.f&&CookRemaining<Seconds",hero)
        self.assertIn("Cooking ~%ds",hero)
        self.assertIn("Batch finishing",hero)

    def test_cooks_replenish_only_one_bounded_batch_after_safe_preparation(self):
        npc=(ROOT/"MoonfallWorldNPC.cpp").read_text()
        policy=(ROOT/"MoonfallInnPolicy.h").read_text()
        for token in ("CookBatch=3", "CookSeconds=12.f", "Current!=LastBatch", "StockValue<=2", "Now-Last<=MaxCookPulseGap"):
            self.assertIn(token,policy)
        replenish=npc.split("bool AMoonfallWorldNPC::ReplenishInnFromCook(",1)[1].split("void AMoonfallWorldNPC::AdvanceNutrition(",1)[0]
        for token in ("CanPrepareInnBatch(Now)", "Cook->SettlementId!=SettlementId", "Cook->ResidentId!=FName", "LastInnCookBatchCycle=Cycle", "FMath::Min(MoonfallInn::Capacity,Stock+Batch)"):
            self.assertIn(token,replenish)
        self.assertIn("!bInnStockTransactionInProgress&&MoonfallInn::Supplement",npc)
        self.assertIn("PantryPrepOwner.Get()!=InnPantry||PantryPrepCycle!=Cycle",npc)
        self.assertIn("!MoonfallInn::PrepContinuous(Now,PantryPrepStart,PantryPrepLast)",npc)
        self.assertIn("MoonfallInn::BatchReady(Now,PantryPrepStart,PantryPrepLast)",npc)
        self.assertLess(replenish.index("PantryActiveCook.Get()!=Cook||GetInnCookPrepRemaining(Now)!=0.f"),replenish.index("InnStockCycle=Cycle;"))
        self.assertIn("if(!bPreparingBatch){PantryPrepOwner.Reset();",npc)
        self.assertNotIn("OnInnServiceCompleted",replenish)

    def test_order_wait_is_bounded_and_never_reserves_stock_or_payment(self):
        npc=(ROOT/"MoonfallWorldNPC.cpp").read_text()
        hero=(ROOT/"MoonfallHeroPawn.cpp").read_text()
        policy=(ROOT/"MoonfallInnPolicy.h").read_text()
        wait=npc.split("float AMoonfallWorldNPC::GetInnOrderWait(",1)[1].split("void AMoonfallWorldNPC::AdvanceNutrition(",1)[0]
        for token in ("Portions<0||Portions>MoonfallInn::Capacity", "Stock>=Portions", "GetInnCookPrepRemaining(Now)", "MoonfallInn::BatchCanSupply", "FMath::Min(Restock,CookRemaining)", "return Restock;"):
            self.assertIn(token,wait)
        for forbidden in ("RecordInnService(", "CommitInnService(", "SaveWorldProgress(", "InnPortionsRemaining=", "SetTimer("):
            self.assertNotIn(forbidden,wait)
        self.assertIn("Cycle(Start)!=Cycle(Now)||Cycle(Last)!=Cycle(Now)",policy)
        self.assertIn("BatchReady(12.f,0.f,12.f)",policy)
        self.assertIn("!BatchReady(11.f,0.f,11.f)",policy)
        label=hero.split("FString AMoonfallHeroPawn::GetInnServiceLabel(",1)[1].split("bool AMoonfallHeroPawn::ChooseInnService(",1)[0]
        self.assertIn("Owner->GetInnOrderWait",label)
        self.assertIn("Sold out ~%ds",label)
        self.assertIn("Sold out, batch finishing",label)
        service=hero.split("bool AMoonfallHeroPawn::ChooseInnService(",1)[1].split("bool AMoonfallHeroPawn::CanOpenCoinMerchant(",1)[0]
        self.assertLess(service.index("PantryOwner->GetInnOrderWait"),service.index("Candidate.Debit("))
        self.assertIn("Pantry batch finishing. No coins spent.",service)

    def test_staff_coordinate_only_with_validated_active_batches(self):
        npc=(ROOT/"MoonfallWorldNPC.cpp").read_text()
        query=npc.split("float AMoonfallWorldNPC::GetInnCookPrepRemaining(",1)[1].split("bool AMoonfallWorldNPC::ReplenishInnFromCook(",1)[0]
        for token in ("Cook->LastDangerAt>=Cook->PantryPrepStart", "Cook->bEatingMeal", "Cook->bDrinking", "Cook->bCompanionDowned", "Cook->AuthoredHomeLocation.ContainsNaN()", "FVector::DistSquared2D(Cook->GetActorLocation(),Cook->AuthoredHomeLocation)", "FMath::Abs(Cook->GetActorLocation().Z-Cook->AuthoredHomeLocation.Z)>50.0"):
            self.assertIn(token,query)
        staff=npc.split("bool bPreparingBatch=false;",1)[1].split("switch(Work)",1)[0]
        self.assertIn("LastDangerAt<Now&&!bEatingMeal&&!bDrinking",staff)
        self.assertIn("LastDangerAt>=PantryPrepStart",staff)
        self.assertLess(staff.index("if(bPreparingBatch)"),staff.index('LivingIntent=TEXT("Preparing Pantry Supplies")'))
        self.assertLess(staff.index("ReplenishInnFromCook(this,Now)"),staff.index('LivingIntent=TEXT("Pantry Batch Ready")'))
        self.assertIn("Work=StaffWork(Staff,Duty,GetTypeHash(ResidentId),true);",staff)
        self.assertIn('GetInnCookPrepRemaining(Now)>=0.f?TEXT("Coordinating Kitchen Restock")',staff)
        self.assertIn('GetInnCookPrepRemaining(Now)>=0.f?TEXT("Setting Tables for Incoming Batch")',staff)

    def test_staff_respond_to_stock_only_during_safe_work(self):
        npc=(ROOT/"MoonfallWorldNPC.cpp").read_text()
        policy=(ROOT/"MoonfallInnkeeperPolicy.h").read_text()
        for token in ("StockAwareWork(StaffRole::Keeper,StaffAction::Serve,0)==StaffAction::Inspect", "StockAwareWork(StaffRole::Maid,StaffAction::Serve,0)==StaffAction::SetTables", "StockAwareWork(StaffRole::Cook,StaffAction::None,0)==StaffAction::None", "StockAwareWork(StaffRole::Cook,StaffAction::Clean,0)==StaffAction::Cook", "StockAwareWork(StaffRole::Cook,StaffAction::Clean,3)==StaffAction::Clean", "StockAwareWork(StaffRole::Keeper,StaffAction::Serve,3)==StaffAction::Serve"):
            self.assertIn(token,policy)
        self.assertIn("StockAwareWork(Staff,StaffWork(Staff,Duty,GetTypeHash(ResidentId),true),PantryStock)",npc)
        self.assertIn("InnPantry->SettlementId==SettlementId",npc)
        self.assertIn("Preparing Pantry Supplies",npc)
        self.assertIn("Preparing Tables for Restock",npc)

    def test_pantry_status_and_purchase_share_bounded_lookup(self):
        hero=(ROOT/"MoonfallHeroPawn.cpp").read_text()
        hud=(ROOT/"MoonfallCombatHUD.cpp").read_text()
        mode=(ROOT/"MoonfallUnrealGameMode.cpp").read_text()
        resolver=hero.split("AMoonfallWorldNPC* AMoonfallHeroPawn::ResolveInnPantry() const",1)[1].split("FString AMoonfallHeroPawn::GetInnPantryStatus()",1)[0]
        for token in ("CachedPantryFocus.Get()!=Resident", "NextPantryLookup=Now+0.5", "Cached->ResidentId==ParentInn", "Cached->SettlementId==Resident->SettlementId", "Mode->FindInnPantry(ParentInn,Resident->SettlementId)"):
            self.assertIn(token,resolver)
        self.assertNotIn("TActorIterator",resolver)
        lookup=mode.split("AMoonfallWorldNPC* AMoonfallUnrealGameMode::FindInnPantry(",1)[1].split("void AMoonfallUnrealGameMode::RegisterLivingResident",1)[0]
        self.assertIn("for(const auto& Ref:LivingResidents)",lookup)
        self.assertIn("if(Found)return nullptr",lookup)
        self.assertIn("Inn->ResidentId!=ResidentId||Inn->SettlementId!=SettlementId",lookup)
        label=hero.split("FString AMoonfallHeroPawn::GetInnServiceLabel(",1)[1].split("bool AMoonfallHeroPawn::ChooseInnService(",1)[0]
        self.assertIn("ResolveInnPantry()",label)
        self.assertIn("Sold out",label)
        self.assertLess(label.index("Sold out"),label.index("Confirm "))
        self.assertIn("PANTRY %d/%d | Restock %ds",hero)
        self.assertIn("DisplayContext=Hero->GetInnPantryStatus()",hud)
        self.assertIn("CachedInnPantry.Reset();CachedPantryFocus.Reset();",hero)

    def test_arcane_food_uses_paid_recovery_and_accessible_rows(self):
        hero=(ROOT/"MoonfallHeroPawn.cpp").read_text()
        policy=(ROOT/"MoonfallInnkeeperPolicy.h").read_text()
        hud=(ROOT/"MoonfallCombatHUD.cpp").read_text()
        service=hero.split("bool AMoonfallHeroPawn::ChooseInnService(int32 Choice)",1)[1].split("bool AMoonfallHeroPawn::CanOpenCoinMerchant()",1)[0]
        self.assertIn("IsArcaneMeal(Choice)",service)
        self.assertIn("ManaFraction(Choice)",service)
        self.assertIn("Candidate.Debit(Price(Choice))",service)
        self.assertLess(service.index("if(!SaveWorldProgress())"),service.index("OnArcaneMealServed(Resident,Choice)"))
        self.assertIn("ServiceForInnRow(Choice)",hero)
        self.assertIn("Names[6]=Hero->GetInnServiceLabel(8)",hud)
        self.assertIn("Names[7]=Hero->GetInnServiceLabel(9)",hud)
        self.assertIn("ManaFraction(8)==.45f&&ManaFraction(9)==.8f",policy)
        self.assertIn("!IsDrink(8)&&!IsDrink(9)",policy)
        self.assertIn("Names[8]=Hero->GetInnServiceLabel(10)",hud)
        self.assertIn("Names[9]=Hero->GetInnServiceLabel(11)",hud)
        self.assertIn("IsArcaneMeal(Choice)&&GetActiveArcaneMeal()!=INDEX_NONE",service)
        self.assertLess(service.index("if(!SaveWorldProgress())"),service.index("ActiveArcaneMeal=Choice"))
        self.assertIn("Nourishment(GetActiveArcaneMeal()).ManaRegen",hero)
        self.assertIn("Nourishment(GetActiveArcaneMeal()).StaminaRegen",hero)
        self.assertIn("Nourishment(GetActiveArcaneMeal()).SpellDamage",hero)
        self.assertIn("ActiveArcaneMeal=INDEX_NONE;ArcaneMealUntil=0.0;",hero)
        self.assertIn("GetArcaneMealStatus()",hud)
        self.assertIn("Nourishment(-1).Duration==0",policy)

    def test_native_arcane_kitchen_familiar_is_bounded_and_cosmetic(self):
        npc=(ROOT/"MoonfallWorldNPC.cpp").read_text()
        policy=(ROOT/"MoonfallInnkeeperPolicy.h").read_text()
        helper=npc.split("void AMoonfallWorldNPC::RefreshKitchenFamiliar(",1)[1].split("bool AMoonfallWorldNPC::AdvanceFollowerToward(",1)[0]
        self.assertIn("KitchenFamiliarPartCap=40",policy)
        self.assertIn("KitchenFamiliarRange=1100.0",policy)
        self.assertIn("KitchenFamiliarPartsPerChef=20",policy)
        self.assertIn("currentCount==2?700.0*700.0:600.0*600.0",policy)
        self.assertIn("KitchenChefCount",helper)
        self.assertIn("while(KitchenFamiliarParts.Num()>DesiredParts)",helper)
        self.assertIn("KitchenCylinderMesh.Get()",helper)
        self.assertIn("Chef*KitchenFamiliarPartsPerChef",helper)
        self.assertIn("KitchenStageAt(FMath::FloorToInt(Cycle))",helper)
        self.assertIn("Stage==KitchenStage::Infuse",helper)
        self.assertIn("Stage==KitchenStage::Serve",helper)
        self.assertIn("KitchenFamiliarParts[Base+13]",helper)
        self.assertIn("KitchenFamiliarParts[Base+14]",helper)
        self.assertIn("KitchenFamiliarPartCap==2*KitchenFamiliarPartsPerChef",policy)
        self.assertIn("KitchenStageAt(18)==KitchenStage::Prepare",policy)
        self.assertIn("if(!IsValid(Part.Get())){ClearKitchenFamiliar();break;}",helper)
        self.assertNotIn("SaveWorldProgress",helper)
        self.assertNotIn("WalletCopper",helper)
        for token in ("ShowKitchenFamiliar", "NM_DedicatedServer", "RF_Transient", "ECollisionEnabled::NoCollision", "SetGenerateOverlapEvents(false)", "SetCanEverAffectNavigation(false)", "SetCastShadow(false)", "SetCullDistance(1200.f)", "KitchenFamiliarParts.Num()!=DesiredParts"):
            self.assertIn(token,helper)
        self.assertNotIn("SpawnActor",helper)
        self.assertEqual(helper.count("SetTimer("),1)
        self.assertIn("IsTimerActive(KitchenAnimationTimer)",helper)
        self.assertIn("ClearTimer(KitchenAnimationTimer)",npc)
        self.assertIn("KitchenAnimationInterval=1.f/30.f",policy)
        self.assertIn("AnimateKitchenFamiliar()",helper)
        self.assertIn("Pose(6,",helper)
        self.assertIn("Pose(7,",helper)
        self.assertIn("Pose(18,",helper)
        self.assertIn("Blink=",helper)
        self.assertIn("SetRelativeLocationAndRotation",helper)
        self.assertIn("Part->DestroyComponent()",npc)
        self.assertIn("RefreshKitchenFamiliar(bCook&&StaffCue",npc)
        end_play=npc.split("void AMoonfallWorldNPC::EndPlay(const EEndPlayReason::Type EndPlayReason) {",1)[1].split("\n}",1)[0]
        self.assertEqual(end_play.count("ClearKitchenFamiliar();"),1)
        self.assertLess(end_play.index("ClearKitchenFamiliar();"),end_play.index("Super::EndPlay(EndPlayReason);"))
        self.assertIn("ClearForgeVisual();",end_play)
        self.assertIn("if(HasAuthority()&&EndPlayReason==EEndPlayReason::Destroyed)MoonfallAIFoodSource::Release(this,FoodPortion,bFoodGenerated);",end_play)
        self.assertLess(end_play.index("MoonfallAIFoodSource::Release("),end_play.index("Super::EndPlay(EndPlayReason);"))

    def test_existing_cooks_offer_arcane_food_only(self):
        hero=(ROOT/"MoonfallHeroPawn.cpp").read_text()
        hud=(ROOT/"MoonfallCombatHUD.cpp").read_text()
        npc=(ROOT/"MoonfallWorldNPC.cpp").read_text()
        arena=(ROOT/"MoonfallArena.cpp").read_text()
        policy=(ROOT/"MoonfallInnkeeperPolicy.h").read_text()
        gate=hero.split("bool AMoonfallHeroPawn::CanOpenCookServices() const",1)[1].split("int32 AMoonfallHeroPawn::GetActiveInnDrink()",1)[0]
        self.assertIn('SocialRole!=FName(TEXT("Cook"))',gate)
        self.assertIn('RemoveFromEnd(TEXT("_cook")',gate)
        self.assertIn("IsRegionalInnServiceResident(ParentInn)",gate)
        self.assertIn("CanOpenCookServices()&&IsArcaneMeal(Choice)",hero)
        self.assertIn("if(CanOpenCookServices())return 7;",hero)
        self.assertIn("ServiceForCookRow(Choice)",hero)
        self.assertIn("Names[3+I]=Hero->GetInnServiceLabel(8+I)",hud)
        self.assertIn("ServiceForCookRow(2)==-1",policy)
        self.assertIn("Ask me about magical meals",arena)
        self.assertIn("bWasArcane!=bIsArcane",npc)
        self.assertIn("OnArcaneKitchenChanged(bIsArcane)",npc)

    def test_twelve_inns_have_distinct_menus_without_repricing(self):
        hero = (ROOT / "MoonfallHeroPawn.cpp").read_text()
        import re
        menu = hero.split("const TCHAR* InnMenuName(",1)[1].split("bool IsRegionalInnServiceResident",1)[0]
        rows = re.findall(r'\{TEXT\("([^"]+)"\),TEXT\("([^"]+)"\),TEXT\("([^"]+)"\),TEXT\("([^"]+)"\),TEXT\("([^"]+)"\)\}', menu)
        self.assertEqual(len(rows), 12)
        self.assertEqual(len({row[0] for row in rows}), 12)
        for column in range(1, 5):
            self.assertEqual(len({row[column] for row in rows}), 12)
        label=hero.split("FString AMoonfallHeroPawn::GetInnServiceLabel(",1)[1].split("bool AMoonfallHeroPawn::ChooseInnService(",1)[0]
        self.assertIn("const TCHAR* Name=InnMenuName(FocusedResident->ResidentId,Choice);",label)
        self.assertIn("Name,MoonfallInnkeeper::Price(Choice)",label)
        self.assertIn("Candidate.Debit(Price(Choice))", hero)
        self.assertIn("InnConfirmResident!=Resident->ResidentId", hero)

    def test_spill_visual_lifetime_and_ground_projection(self):
        mode = (ROOT / "MoonfallUnrealGameMode.cpp").read_text()
        visual = mode.split("UStaticMeshComponent* AMoonfallUnrealGameMode::CreateInnSpillVisual(",1)[1].split("void AMoonfallUnrealGameMode::PruneInnSpills(",1)[0]
        for guard in ("NM_DedicatedServer", "LineTraceSingleByChannel", "Ground.ImpactNormal.Z<.95", "AddIgnoredActor", "ECollisionEnabled::NoCollision", "SetCanEverAffectNavigation(false)", "SetCastShadow(false)", "RF_Transient"):
            self.assertIn(guard, visual)
        self.assertNotIn("SpawnActor", visual)
        self.assertIn("Incident.Visual=CreateInnSpillVisual(Position,bDrink)", mode)
        prune = mode.split("void AMoonfallUnrealGameMode::PruneInnSpills(",1)[1].split("void AMoonfallUnrealGameMode::RecordInnSpill(",1)[0]
        self.assertLess(prune.index("Visual->DestroyComponent()"), prune.index("It.RemoveCurrent()"))
        clean = mode.split("bool AMoonfallUnrealGameMode::CleanInnSpill(",1)[1].split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[0]
        self.assertLess(clean.index("Visual->DestroyComponent()"), clean.index("InnSpills.Remove(Settlement)"))
        end = mode.split("void AMoonfallUnrealGameMode::EndPlay(",1)[1].split("void AMoonfallUnrealGameMode::ShareNearbyResidentRumor(",1)[0]
        self.assertIn("InnSpills.Empty()", end)
        self.assertIn("Visual->DestroyComponent()", end)

    def test_cleanup_requires_sustained_work_before_removal(self):
        mode = (ROOT / "MoonfallUnrealGameMode.cpp").read_text()
        npc = (ROOT / "MoonfallWorldNPC.cpp").read_text()
        begin = mode.split("bool AMoonfallUnrealGameMode::BeginInnSpillCleanup(",1)[1].split("bool AMoonfallUnrealGameMode::CleanInnSpill(",1)[0]
        for token in ("Incident->Cleaner.Get()!=Maid", "FMath::Square(150.0)", "Incident->CleaningStartedAt=-1.0;return false;", "Incident->CleaningStartedAt=Now"):
            self.assertIn(token, begin)
        clean = mode.split("bool AMoonfallUnrealGameMode::CleanInnSpill(",1)[1].split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[0]
        self.assertLess(clean.index("Claim->CleaningStartedAt<0.0"), clean.index("InnSpills.Remove(Settlement)"))
        self.assertIn("(Claim->bDrink?8.0:12.0)", clean)
        self.assertLess(npc.index("Mode->BeginInnSpillCleanup(SettlementId,this)"), npc.index("Mode->CleanInnSpill(SettlementId,this)"))

    def test_nearby_spill_reactions_are_local_and_edge_triggered(self):
        npc = (ROOT / "MoonfallWorldNPC.cpp").read_text()
        header = (ROOT / "MoonfallWorldNPC.h").read_text()
        reaction = npc.split("// A nearby spill may prompt a brief reaction",1)[1].split("if(bAtInn){UpdateActivityPose(true,false);return;}",1)[0]
        for guard in ("bPatronRole||bInnkeeper||bCook||bMaid", "bSafePatron", "NM_DedicatedServer", "GetInnSpill(SettlementId", "FMath::Square(250.0)", "bNearbySpill&&!bNoticedNearbyInnSpill", "bNoticedNearbyInnSpill=bNearbySpill", "OnNearbyInnSpill(bDrinkSpill)"):
            self.assertIn(guard, reaction)
        self.assertNotIn("SpawnActor", reaction)
        self.assertNotIn("SetActorLocation", reaction)
        self.assertIn("void OnNearbyInnSpill(bool bDrink);", header)
        self.assertLess(npc.index("OnNearbyInnSpill(bDrinkSpill)"), npc.index("if(bAtInn){UpdateActivityPose(true,false);return;}"))
        safety = npc.split("const bool bSafePatron=",1)[1].split("const float PatronHour=",1)[0]
        self.assertIn("!MoonfallLivingSimulation::Severe(Weather)", safety)

    def test_conversation_topic_menu_is_read_only_and_accessible(self):
        hero = (ROOT / "MoonfallHeroPawn.cpp").read_text()
        hud = (ROOT / "MoonfallCombatHUD.cpp").read_text()
        reply = hero.split("FString AMoonfallHeroPawn::GetResidentTopicReply(",1)[1].split("int32 AMoonfallHeroPawn::GetResidentContextRowCount()",1)[0]
        for token in ("CanOpenResidentTopics()", "Topic<0||Topic>=MoonfallConversationFollowup::TopicCount", "GetCurrentActivity()", "GetRegionalDanger(Region)", "GetBondWithHero(this)", "GetFactionReputation", "GetMoralityAlignment()", "GetTotalDefeatedDungeonBosses()"):
            self.assertIn(token, reply)
        for token in ("SaveWorldProgress", "ChangeResidentBond", "ChangeFactionReputation", "WalletCopper", "ResolvedMoralityChoices.Add"):
            self.assertNotIn(token, reply)
        self.assertIn("return MoonfallConversationFollowup::ValidTopic(ResidentActiveTopic)?4:MoonfallConversationFollowup::TopicCount+1;", hero)
        action = hero.split("bool AMoonfallHeroPawn::ChooseResidentContextAction(",1)[1].split("if(bInnDrinksMenu)",1)[0]
        self.assertIn("if(Choice==TopicCount){bResidentTopicsMenu=false", action)
        self.assertIn("ResidentFeedbackMessage=GetResidentTopicReply(Choice)", action)
        self.assertIn("if(!CanOpenResidentTopics()){CloseResidentContext();return false;}", action)
        self.assertIn("bResidentTopicsMenu=false;", hero.split("void AMoonfallHeroPawn::CloseResidentContext()",1)[1].split("void AMoonfallHeroPawn::OpenFocusedResidentContext()",1)[0])
        for label in ("Ask about daily life", "Ask about local news", "Ask how they see you", "Ask about their story", "Ask about regional lore", "Ask about remembered deeds", "Back to conversation"):
            self.assertIn(label, hud)
        self.assertIn("Hero->bResidentTopicsMenu&&!Hero->ResidentFeedbackMessage.IsEmpty()", hud)
        self.assertIn("ParseIntoArrayWS(Words)", hud)
        self.assertIn("bResidentTopicsMenu?48.f:0.f", hero)
        self.assertIn("MoonfallInnPersonalDialogue::Find(Id.Get())", reply)
        self.assertIn("ResolveResidentMemory", reply)

    def test_conversation_followup_branches(self):
        hero = (ROOT / "MoonfallHeroPawn.cpp").read_text()
        hud = (ROOT / "MoonfallCombatHUD.cpp").read_text()
        catalog = (ROOT / "MoonfallConversationFollowup.h").read_text()
        self.assertIn("TopicCount=8", catalog)
        self.assertIn("AnswerCount=2", catalog)
        self.assertIn("ValidTopic(topic)&&ValidChoice(choice)", catalog)
        self.assertIn("ResidentActiveTopic=Choice;ResidentContextSelection=0;", hero)
        self.assertIn("if(Choice==2){ResidentActiveTopic=INDEX_NONE", hero)
        self.assertIn("ResidentFeedbackMessage=GetResidentFollowupReply(Choice)", hero)
        self.assertIn("MoonfallConversationFollowup::Question(Hero->ResidentActiveTopic,0)", hud)
        self.assertIn('Names[2]=TEXT("Change topic")', hud)
        reply = hero.split("FString AMoonfallHeroPawn::GetResidentFollowupReply(",1)[1].split("int32 AMoonfallHeroPawn::GetResidentContextRowCount()",1)[0]
        self.assertIn("!CanOpenResidentTopics()", reply)
        self.assertNotIn("SaveWorldProgress", reply)
        self.assertNotIn("ChangeResidentBond", reply)
        self.assertIn("PersonalReply(Role.Get(),Perspective::Work)", reply)
        self.assertIn("PersonalReply(Role.Get(),Perspective::Values)", reply)
        self.assertIn("PersonalReply(Role.Get(),Perspective::Hopes)", reply)
        self.assertIn("ResidentMemory::ThreatenedButHelped", reply)
        self.assertIn("Bond>=60", reply)
        self.assertIn("PerspectiveCoverage()", catalog)
        self.assertIn("TemperamentCoverage()", catalog)
        self.assertIn("TemperamentReply(Temperament.Get(),TemperamentTopic::Trust)", reply)
        self.assertIn("TemperamentReply(Temperament.Get(),TemperamentTopic::Company)", reply)
        self.assertIn("TemperamentReply(Temperament.Get(),TemperamentTopic::Reconciliation)", reply)
        self.assertLess(reply.index("ResidentMemory::ThreatenedButHelped"), reply.index("TemperamentReply("))
        self.assertLess(reply.index("Bond>=60"), reply.index("TemperamentReply("))

    def test_named_personal_dialogue_and_context(self):
        import re
        import shutil
        import subprocess
        import tempfile
        catalog = (ROOT / "MoonfallInnPersonalDialogue.h").read_text()
        npc = (ROOT / "MoonfallWorldNPC.cpp").read_text()
        entries = re.findall(r'\{"([^"]+)","([^"]+)","([^"]+)"\}', catalog)
        self.assertEqual(len(entries), 87)
        self.assertEqual(len({entry[0] for entry in entries}), 87)
        self.assertEqual(len({entry[2] for entry in entries}), 87)
        self.assertEqual(sum(entry[0].startswith("inn_shiverwake_") for entry in entries), 16)
        context = npc.split("static const FActivityLine ActivityLines[]={",1)[1].split("};",1)[0]
        self.assertEqual(len(re.findall(r'\{TEXT\("', context)), 20)
        self.assertIn("MoonfallInnPersonalDialogue::Find(Id.Get())", npc)
        self.assertIn("InteractionCount%4==0&&!PersonalLine", npc)
        self.assertIn("else if(const char* Line=PersonalLine?PersonalLine:", npc)
        compiler = shutil.which("g++") or shutil.which("clang++")
        if compiler:
            with tempfile.TemporaryDirectory() as folder:
                source = Path(folder) / "dialogue.cpp"
                source.write_text('#include "MoonfallResidentDialogue.h"\n#include "MoonfallInnPersonalDialogue.h"\n#include "MoonfallConversationFollowup.h"\nint main(){return MoonfallInnPersonalDialogue::Find("inn_shiverwake_anchor")?0:1;}\n')
                binary = Path(folder) / "dialogue"
                subprocess.run([compiler, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pedantic", "-I", str(ROOT), str(source), "-o", str(binary)], check=True)
                subprocess.run([str(binary)], check=True)

    def test_resident_dialogue_rotation_and_priority(self):
        catalog = (ROOT / "MoonfallResidentDialogue.h").read_text()
        npc = (ROOT / "MoonfallWorldNPC.cpp").read_text()
        import re
        groups = re.findall(r'constexpr const char\* Lines\[\]=\{([^}]+)\}', catalog)
        self.assertEqual(len(groups), 12)
        lines = [line for group in groups for line in re.findall(r'"([^"]+)"', group)]
        self.assertEqual(len(lines), 120)
        self.assertEqual(len(set(lines)), 120)
        self.assertTrue(all(len(re.findall(r'"([^"]+)"', group)) == 10 for group in groups))
        regions = re.findall(r'constexpr const char\* Reflections\[\]=\{([^}]+)\}', catalog)
        self.assertEqual(len(regions), 6)
        reflections = [line for group in regions for line in re.findall(r'"([^"]+)"', group)]
        self.assertEqual(len(reflections), 60)
        self.assertEqual(len(set(reflections)), 60)
        self.assertTrue(all(len(re.findall(r'"([^"]+)"', group)) == 10 for group in regions))
        self.assertIn("if(conversation<2u)return nullptr;", catalog)
        self.assertIn("(conversation-2u)%LineCount", catalog)
        block = npc.split("// Optional small talk on repeat visits",1)[1].split("LastSpokenLine = Reaction;",1)[0]
        for guard in ("!bWarningSpoken", "!bMemorySpoken", "!bActiveCompanion", "RegionalDanger<65", "!Hero->IsRecentlyInCombatForAmbientAI()", "Hero->GetResidentQuestState(ResidentId)==2"):
            self.assertIn(guard, block)
        self.assertIn("Reaction.ToString()+TEXT", block)
        self.assertNotIn("SaveWorldProgress", block)

    def test_cleanup_has_one_worker_and_a_progress_lease(self):
        mode = (ROOT / "MoonfallUnrealGameMode.cpp").read_text()
        npc = (ROOT / "MoonfallWorldNPC.cpp").read_text()
        claim = mode.split("bool AMoonfallUnrealGameMode::ClaimInnSpill(",1)[1].split("void AMoonfallUnrealGameMode::ReleaseInnSpill(",1)[0]
        for guard in ("Incident->Cleaner.Get()!=Maid", "Incident->ClaimUntil>Now", "DistanceSq+FMath::Square(20.0)<Incident->BestDistanceSq", "Incident->ClaimUntil=Now+24.0", "Incident->StalledCleaner.Get()==Maid&&Incident->StalledUntil>Now","Incident->StalledUntil=Now+16.0"):
            self.assertIn(guard, claim)
        clean = mode.split("bool AMoonfallUnrealGameMode::CleanInnSpill(",1)[1].split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[0]
        self.assertIn("Claim->Cleaner.Get()!=Maid", clean)
        self.assertIn("Claim->ClaimUntil<=GetWorld()->GetTimeSeconds()", clean)
        self.assertIn("Mode->ClaimInnSpill(SettlementId,this)", npc)
        self.assertIn("if(bMaid&&(!bSafePatron||!bUsePersonalityRoutines))", npc)
        self.assertIn("Mode->ReleaseInnSpill(SettlementId,this)", npc)

    def test_spill_incidents_are_bounded_and_cleaned_by_nearby_maids(self):
        mode = (ROOT / "MoonfallUnrealGameMode.cpp").read_text()
        npc = (ROOT / "MoonfallWorldNPC.cpp").read_text()
        hero = (ROOT / "MoonfallHeroPawn.cpp").read_text()
        record = mode.split("void AMoonfallUnrealGameMode::RecordInnSpill(",1)[1].split("bool AMoonfallUnrealGameMode::GetInnSpill(",1)[0]
        for guard in ("!HasAuthority()", "Settlement.IsNone()", "Position.ContainsNaN()", "bNearInn", "InnSpills.Contains(Settlement)", "InnSpills.Num()>=24", "Now+120.0"):
            self.assertIn(guard, record)
        clean = mode.split("bool AMoonfallUnrealGameMode::CleanInnSpill(",1)[1].split("void AMoonfallUnrealGameMode::PulseLivingWorld()",1)[0]
        self.assertIn('Maid->SocialRole!=FName(TEXT("Maid"))', clean)
        self.assertIn("FMath::Square(150.0)", clean)
        self.assertIn("InnSpills.Remove(Settlement)>0", clean)
        self.assertIn("if(bMaid&&bSafePatron&&bUsePersonalityRoutines)", npc)
        self.assertIn("if(bCleanup)Target=CleanupTarget;", npc)
        self.assertIn("OnInnSpillCleaned(bDrinkSpill)", npc)
        self.assertIn("RecordInnSpill(Resident->SettlementId", hero)
        self.assertNotIn("SpawnActor", record)

    def test_spills_are_cosmetic_and_edge_triggered(self):
        policy = (ROOT / "MoonfallInnkeeperPolicy.h").read_text()
        npc = (ROOT / "MoonfallWorldNPC.cpp").read_text()
        hero = (ROOT / "MoonfallHeroPawn.cpp").read_text()
        self.assertIn("starting&&seed%16u==0u", policy)
        self.assertIn("!CanSpill(true,false,false,16)", policy)
        for cue in ("Inn.Serve","Inn.Cook","Inn.Prep","Inn.Eat","Inn.Drink"):
            self.assertIn(cue, npc)
        self.assertIn("if(StaffCue!=LastStaffPresentationCue)", npc)
        self.assertIn("if(PatronCue!=LastPatronPresentationCue)", npc)
        self.assertIn("bInterrupted&&CarryingStaff(Previous)", npc)
        self.assertIn("bInterrupted&&CarryingPatron(Previous)", npc)
        service = hero.split("bool AMoonfallHeroPawn::ChooseInnService(int32 Choice)",1)[1].split("bool AMoonfallHeroPawn::CanOpenCoinMerchant()",1)[0]
        self.assertLess(service.index("if(!SaveWorldProgress())"), service.index("OnInnSpill(bDrink)"))
        self.assertLess(service.index("Health=NewHealth"), service.index("OnInnSpill(bDrink)"))
        self.assertIn("CanSpill(IsMeal(Choice)||bDrink,true,false", service)
        for name in ("MoonfallHeroPawn.h","MoonfallWorldNPC.h"):
            self.assertIn("void OnInnSpill(bool bDrink);", (ROOT / name).read_text())

    def test_drinks_menu_and_intoxication(self):
        hero = (ROOT / "MoonfallHeroPawn.cpp").read_text()
        hud = (ROOT / "MoonfallCombatHUD.cpp").read_text()
        policy = (ROOT / "MoonfallInnkeeperPolicy.h").read_text()
        for token in ("if(bInnDrinksMenu)return 4;", "ChooseInnService(Choice+5)", "IsDrink(Choice)!=bInnDrinksMenu", "bDrink&&GetActiveInnDrink()!=INDEX_NONE", "WalkScale(GetActiveInnDrink())", "RegenScale(GetActiveInnDrink())", "ActiveInnDrink=INDEX_NONE;InnDrinkUntil=0.0;"):
            self.assertIn(token, hero)
        self.assertIn('Names[5]=TEXT("Drinks menu")', hud)
        self.assertIn("GetInnDrinkStatus()", hud)
        self.assertIn("DrinkDuration(5)<DrinkDuration(6)", policy)
        self.assertIn("WalkScale(7)<WalkScale(6)", policy)

    def test_guest_rest_presentation_requires_arrival(self):
        npc = (ROOT / "MoonfallWorldNPC.cpp").read_text()
        gate = npc.split("const bool bAtGuestLodging=",1)[1].split("const FName PatronCue=",1)[0]
        for guard in ("bGuest", "!bVisiting", "!bReturningFromInn", "bSafePatron", 'LivingIntent==TEXT("Resting in Lodging")', "FMath::Square(38.0)", "AuthoredHomeLocation.Z"):
            self.assertIn(guard, gate)
        self.assertIn('bAtGuestLodging?FName(TEXT("Inn.Rest"))', npc)
        self.assertIn("else if(bReturningFromInn||bGuest)Target=AuthoredHomeLocation", npc)

    def test_guest_checks_in_before_room_and_tavern_use(self):
        npc=(ROOT/"MoonfallWorldNPC.cpp").read_text()
        header=(ROOT/"MoonfallWorldNPC.h").read_text()
        policy=(ROOT/"MoonfallInnkeeperPolicy.h").read_text()
        mode=(ROOT/"MoonfallUnrealGameMode.cpp").read_text()
        self.assertIn("GuestCheckInSeconds=3.f",policy)
        self.assertIn("GuestArrival(false,true,13.f,10.f)==GuestArrivalStage::Assigned",policy)
        self.assertIn("bool bGuestRoomAssigned=false;",header)
        self.assertIn("if(AtPoint(Entrance))bGuestReachedEntrance=true;",npc)
        self.assertIn("bAtGuestReception=bGuestReachedEntrance&&AtPoint(Reception);",npc)
        self.assertIn("if(bGuestCheckingIn)Target=GuestArrivalTarget;",npc)
        self.assertIn("GuestArrival(false,bAtGuestReception,Now,GuestCheckInStartedAt)",npc)
        self.assertIn("bGuestRoomAssigned=true;",npc)
        self.assertIn("OnGuestRoomAssigned();",npc)
        self.assertIn("(!bGuest||bGuestRoomAssigned)",npc)
        self.assertIn("const bool bAtGuestLodging=bGuest&&bGuestRoomAssigned",npc)
        self.assertIn('if(Role==FName(TEXT("Guest"))&&!Guest->bGuestRoomAssigned)continue;',mode)
        self.assertLess(mode.index("!Guest->bGuestRoomAssigned"),mode.index("InnStations.Add(Guest,Target)"))

    def test_guest_changes_clothes_only_at_safe_lodging(self):
        npc=(ROOT/"MoonfallWorldNPC.cpp").read_text()
        policy=(ROOT/"MoonfallInnkeeperPolicy.h").read_text()
        header=(ROOT/"MoonfallWorldNPC.h").read_text()
        self.assertIn("LodgingChangeSeconds=4.f",policy)
        self.assertIn("LodgingAt(false,14.f,10.f)==LodgingStage::Dressed",policy)
        self.assertIn("LodgingAt(true,14.f,10.f)==LodgingStage::Relaxing",policy)
        self.assertIn("LodgingAt(true,20.f,10.f)==LodgingStage::Resting",policy)
        self.assertIn("LodgingAt(bAtGuestLodging,Now,LodgingChangeStartedAt)",npc)
        self.assertIn("if(!bAtGuestLodging)LodgingChangeStartedAt=-1.f;",npc)
        self.assertIn("SetLodgingNightwear(LodgingStage==MoonfallInnkeeper::LodgingStage::Resting||LodgingStage==MoonfallInnkeeper::LodgingStage::Relaxing)",npc)
        self.assertIn('bRelaxingBeforeBed?FName(TEXT("Inn.Relax"))',npc)
        self.assertIn('bChangingForBed?FName(TEXT("Inn.ChangeForBed"))',npc)
        self.assertIn("OnLodgingNightwearChanged(bool bNightwear)",header)
        self.assertLess(npc.index("SetLodgingNightwear(LodgingStage=="),npc.index("const FName PatronCue="))

    def test_gathering_station_allocation_is_bounded_and_prioritizes_guests(self):
        mode = (ROOT / "MoonfallUnrealGameMode.cpp").read_text()
        station = mode.split("TMap<FName,uint8> InnOccupiedStations;",1)[1].split("const int32 ResidentCountAtStart",1)[0]
        self.assertIn("for(int32 Pass=0;Pass<2;++Pass)", station)
        self.assertIn('if((Role==FName(TEXT("Guest")))!=(Pass==0))continue;', station)
        self.assertIn("if(Occupied&Bit)continue;", station)
        self.assertIn("Guest->bResidentDefeated",station)
        self.assertLess(station.index("if(ScheduledPatron==MoonfallInnkeeper::PatronActivity::None)continue;"),station.index("Occupied|=Bit;"))
        self.assertLess(station.index("MoonfallWorldPolicy::DailyEveningChoice(VisitorSeed,VisitDay"),station.index("Occupied|=Bit;"))
        self.assertLess(station.index("MoonfallWorldPolicy::EveningChoice::StayHome)continue;"),station.index("Occupied|=Bit;"))
        self.assertIn("Occupied|=Bit;", station)
        self.assertIn("Attempt<UE_ARRAY_COUNT(Stations)", station)
        self.assertIn("FMath::Square(900.0)", station)
        self.assertIn("!bCombatNearby&&!Hero->bResidentContextOpen", station)
        self.assertNotIn("TActorIterator", station)
        import re
        slots = re.findall(r'FVector\((-?\d+),(-?\d+),0\)', station)
        self.assertEqual(len(set(slots)), 8)
        for i, (x,y) in enumerate(slots):
            for ox,oy in slots[:i]:
                self.assertGreaterEqual((int(x)-int(ox))**2+(int(y)-int(oy))**2, 200**2)

    def test_planned_inn_orders_defer_only_matching_personal_nutrition(self):
        mode=(ROOT/"MoonfallUnrealGameMode.cpp").read_text()
        npc=(ROOT/"MoonfallWorldNPC.cpp").read_text()
        nutrition=(ROOT/"MoonfallAINutrition.h").read_text()
        self.assertIn("InnPlannedOrders.Add(Guest,VisitActivity)",mode)
        self.assertIn("InnStations.Contains(NPC)&&IsValid(OrderPantry)",mode)
        self.assertIn("OrderPantry->GetInnPortions(Now)>0",mode)
        self.assertIn("bInnReady&&PlannedOrder==MoonfallInnkeeper::PatronActivity::Meal",mode)
        self.assertIn("bInnReady&&PlannedOrder==MoonfallInnkeeper::PatronActivity::Drink",mode)
        self.assertIn("EveningChoice==MoonfallWorldPolicy::EveningChoice::Socialize)VisitActivity",mode)
        self.assertIn("DeferPersonalServing(Nutrition,Now,bOrdinaryDiet&&bPreferInnMeal)",npc)
        self.assertIn("DeferPersonalServing(Hydration,Now,bOrdinaryDiet&&bPreferInnDrink)",npc)
        self.assertIn("bSafe&&!bDeferMeal",npc)
        self.assertIn("bSafe&&!bEatingMeal&&!bFinished&&!bDeferDrink",npc)
        self.assertIn("InnServingGrace=24.f",nutrition)
        self.assertIn("InnReady&&!S.Eating",nutrition)

    def test_patron_visits_use_existing_budget_and_validated_movement(self):
        npc = (ROOT / "MoonfallWorldNPC.cpp").read_text()
        mode = (ROOT / "MoonfallUnrealGameMode.cpp").read_text()
        policy = (ROOT / "MoonfallInnkeeperPolicy.h").read_text()
        for token in ("PatronFor(PatronHour", "bSafePatron", "if(bVisiting)Target=*InnGatheringPoint", "else if(bReturningFromInn||bGuest)Target=AuthoredHomeLocation", "if(bAtInn){UpdateActivityPose(true,false);return;}", "StopPresentationCue(Previous)", "FMath::Square(900.0)"):
            self.assertIn(token, npc)
        for token in ("TMap<FName,FVector> InnHomes", "InnHomes.Find(Guest->SettlementId)", "InnStations.Find(NPC)", "Bond,bGuide,bHold,GatheringPoint", "ProcessNearbyResidents("):
            self.assertIn(token, mode)
        self.assertIn("PatronFor(21,2,true,false)==PatronActivity::None", policy)
        self.assertIn("PatronFor(21,2,false,true)==PatronActivity::None", policy)

    def test_community_events_use_existing_arrival_and_social_budget(self):
        policy=(ROOT/"MoonfallInnkeeperPolicy.h").read_text()
        npc=(ROOT/"MoonfallWorldNPC.cpp").read_text()
        mode=(ROOT/"MoonfallUnrealGameMode.cpp").read_text()
        hero=(ROOT/"MoonfallHeroPawn.cpp").read_text()
        for token in ("CommunityEvent::MusicNight","CommunityEvent::StoryCircle","CommunityEvent::CommunityToast","CommunityEvent::HarvestSupper","EventAttendance","EventFor(22"):
            self.assertIn(token,policy)
        self.assertIn("if(bAtInn&&!bAmbientVisitor&&!bWaitingForPantry)",npc)
        self.assertIn("EventAttendance(Event,Patron,bAtInn)",npc)
        self.assertIn("CurrentInnCommunityEvent=NAME_None",npc)
        self.assertIn("SpeakerEvent==Other->GetInnCommunityEvent()",mode)
        self.assertIn('TEXT("CommunityGathering")',mode)
        self.assertIn("Tonight's gathering is %s",hero)

    def test_entertainment_leads_and_audience_use_existing_station_budget(self):
        policy=(ROOT/"MoonfallInnkeeperPolicy.h").read_text()
        npc=(ROOT/"MoonfallWorldNPC.cpp").read_text()
        mode=(ROOT/"MoonfallUnrealGameMode.cpp").read_text()
        for token in ("EntertainmentRole::Musician","EntertainmentRole::Storyteller","EntertainmentRole::Dancing","EntertainmentRole::Listening","EntertainmentRole::ToastLeader","EntertainmentRole::CelebrationHost"):
            self.assertIn(token,policy)
        self.assertIn("if(!InnEventLeads.Contains(Guest->SettlementId)||Rank>InnEventLeadRanks.FindRef(Guest->SettlementId))",mode)
        self.assertIn("InnEventLeads.FindRef(NPC->SettlementId)==NPC",mode)
        self.assertIn("const auto ScheduledPatron=MoonfallInnkeeper::PatronFor(EventHour,EventPatronSeed,true,true);",mode)
        self.assertIn("ScheduledPatron==MoonfallInnkeeper::PatronActivity::Socialize||ScheduledPatron==MoonfallInnkeeper::PatronActivity::Drink",mode)
        self.assertIn("if(!MoonfallWorldPolicy::EveningPerformerEligible(Seed,Day,ScheduledPatron==MoonfallInnkeeper::PatronActivity::Drink))break;",mode)
        self.assertLess(mode.index("if(!MoonfallWorldPolicy::EveningPerformerEligible("),mode.index("InnEventLeads.Add(Guest->SettlementId,Guest)"))
        self.assertIn("DailyEveningChoice(ChoiceSeed,Day,Patron==PatronActivity::Drink)",npc)
        self.assertIn("lead=lead&&activity==PatronActivity::Socialize",policy)
        self.assertIn("EntertainmentFor(Event,Patron,bAtInn,bInnEventLead,PatronSeed)",npc)
        self.assertIn("PreviousEntertainment!=CurrentInnEntertainmentRole",npc)
        self.assertIn("OnInnEntertainmentChanged(CurrentInnCommunityEvent,CurrentInnEntertainmentRole)",npc)
        self.assertIn("GetInnCommunityEvent().IsNone()?NAME_None:CurrentInnEntertainmentRole",npc)

    def test_regional_traditions_and_performer_preferences(self):
        policy=(ROOT/"MoonfallInnkeeperPolicy.h").read_text()
        npc=(ROOT/"MoonfallWorldNPC.cpp").read_text()
        mode=(ROOT/"MoonfallUnrealGameMode.cpp").read_text()
        hero=(ROOT/"MoonfallHeroPawn.cpp").read_text()
        self.assertIn("RegionalTraditions[6][4]",policy)
        self.assertIn("PerformerRank(bMatching,Seed,Day)",mode)
        self.assertIn("Interest==MoonfallWorldPolicy::Interest::Music",mode)
        self.assertIn("Interest==MoonfallWorldPolicy::Interest::Storytelling",mode)
        self.assertIn("GetInnkeeperScheduledEvent()",npc)
        self.assertIn("GetInnRegionalTradition()",hero)
        self.assertIn("GetInnkeeperScheduledEvent()",hero)
        self.assertIn('SettlementId==FName(TEXT("Firstlight"))',npc)

if __name__ == "__main__":
    unittest.main()
