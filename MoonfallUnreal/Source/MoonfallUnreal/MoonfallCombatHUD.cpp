#include "MoonfallCombatHUD.h"
#include "MoonfallResidentNames.h"
#include "MoonfallVoiceDialoguePolicy.h"
#include "MoonfallGeneratedRecipes.h"
#include "MoonfallMasterMenu.h"
#include "MoonfallJourneyMenu.h"
#include "MoonfallCurrencyLayout.h"
#include "MoonfallCharacterPresentation.h"
#include "MoonfallTalentWeb.h"
#include "MoonfallLivingSimulation.h"
#include "MoonfallLunarCombat.h"
#include "MoonfallChampionLegacy.h"
#include "MoonfallSanctuarySeal.h"
#include "MoonfallLivingWorldPolicy.h"
#include "MoonfallUnrealGameMode.h"
#include "MoonfallChronicle.h"
#include "MoonfallChronicleUI.h"
#include "MoonfallSpellBook.h"
#include "MoonfallForgeForecast.h"
#include "MoonfallGearAdvisorPolicy.h"
#include "MoonfallWorldQuest.h"
#include "MoonfallQuestJournal.h"
#include "MoonfallQuestXP.h"
#include "MoonfallHeroPawn.h"
#include "MoonfallPhysiqueRules.h"
#include "MoonfallWaterRules.h"
#include "MoonfallAquaticProfiles.h"
#include "MoonfallAquaticAlertPolicy.h"
#include "MoonfallAttackTellVisual.h"
#include "MoonfallOceanCycle.h"
#include "MoonfallNorthPreviewGameMode.h"
#include "MoonfallNorthContinentLayout.h"
#include "MoonfallRegionalAtlas.h"
#include "MoonfallStrongholdTravel.h"
#include "MoonfallProfessionUI.h"
#include "MoonfallEnemy.h"
#include "MoonfallDivineAbilities.h"
#include "MoonfallWorldNPC.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "RHI.h"
#include "DynamicRHI.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Math/RotationMatrix.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/Texture2D.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
namespace {
   const TCHAR* const InventorySlotNames[] = {TEXT("Weapon"),TEXT("Armor"),TEXT("Accessory"),
     TEXT("Head"),TEXT("Shoulders"),TEXT("Hands"),TEXT("Legs"),TEXT("Feet"),
     TEXT("Ring 1"),TEXT("Neck"),TEXT("Back"),TEXT("Wrists"),TEXT("Waist"),
     TEXT("Ring 2"),TEXT("Trinket 2"),TEXT("Off-hand"),TEXT("Ring 3"),
     TEXT("Ring 4"),TEXT("Ring 5"),TEXT("Ring 6"),TEXT("Ring 7"),
     TEXT("Ring 8"),TEXT("Ring 9"),TEXT("Ring 10")};
   static_assert(UE_ARRAY_COUNT(InventorySlotNames)==MoonfallEquipmentLayout::FullSlotCount,"Inventory slot labels must match the full layout");
   const TCHAR* const InventoryRarityNames[] = {TEXT("Common"), TEXT("Uncommon"), TEXT("Rare"), TEXT("Epic"), TEXT("Emerald"), TEXT("Legendary")};
   const TCHAR* const InventoryTraitNames[] = {TEXT("None"), TEXT("Force"), TEXT("Ward"), TEXT("Focus")};
   const FLinearColor InventoryRarityColors[] = {FLinearColor(0.90f,0.90f,0.90f),
     FLinearColor(0.25f,0.69f,1.f), FLinearColor(0.96f,0.79f,0.25f),
     FLinearColor(0.72f,0.35f,0.96f), FLinearColor(0.23f,0.84f,0.42f),
     FLinearColor(1.f,0.52f,0.12f)};
}
namespace {
bool CharacterPresentationPreviewEnabled(){
#if WITH_EDITOR
 return FParse::Param(FCommandLine::Get(),TEXT("MoonfallCharacterPreview"))
     ||FParse::Param(FCommandLine::Get(),TEXT("MoonfallMasteryPreview"));
#else
 return false;
#endif
}
}
void AMoonfallCombatHUD::ReleaseCharacterPreview(){
 if(IsValid(CharacterCapture)){
  CharacterCapture->TextureTarget=nullptr;
  CharacterCapture->DestroyComponent();
 }
 CharacterCapture=nullptr;
 CharacterTarget=nullptr;
 PreviewMesh.Reset();
 PreviewAsset.Reset();
 NextCharacterCaptureAt=-1.0;
 PortraitView={};bPortraitViewDirty=false;
}
UTexture2D* AMoonfallCombatHUD::ResolveDivineBossPortrait(const AMoonfallEnemy* Boss)
{
 if(!IsValid(Boss)||!Boss->bBoss)return nullptr;
 const FName Id=Boss->DivineBossId;
 if(Id!=FName(TEXT("z_void_reaper"))&&Id!=FName(TEXT("nyra_eclipse_queen")))return nullptr;
 if(const TObjectPtr<UTexture2D>* Cached=DivinePortraitCache.Find(Id))return Cached->Get();
 UTexture2D* Texture=Boss->GetDivinePortrait().LoadSynchronous();
 DivinePortraitCache.Add(Id,Texture);
 return Texture;
}

void AMoonfallCombatHUD::EndPlay(const EEndPlayReason::Type EndPlayReason){
 ReleaseCharacterPreview();
 DivinePortraitCache.Reset();
 Super::EndPlay(EndPlayReason);
}
bool AMoonfallCombatHUD::HandleCharacterPreviewPointer(const AMoonfallHeroPawn* Hero,float X,float Y,int32 Width,int32 Height){
 if(!CharacterPresentationPreviewEnabled()||!IsValid(Hero)||!Hero->IsLocallyControlled()
    ||!Hero->bInventoryOpen||!Hero->bCharacterStatsOpen||Hero->bCharacterRacePageOpen
    ||Hero->bCharacterRepPageOpen||Hero->bCharacterProfessionsPageOpen||Hero->bTalentWebOpen
    ||Hero->bOptionsOpen||Hero->bAtlasOpen||Hero->bResidentContextOpen||Hero->bSpellBookOpen||Hero->bQuestLogOpen)
  return false;
 namespace C=MoonfallCharacterPresentation;
 const auto V=MoonfallMenuScale::Viewport(float(Width),float(Height));
 const auto L=C::Resolve(V.Width,V.Height,Hero->GetSkillMasteryXP(0)>=0,true);
 const auto Action=C::HitView(L,V.ToLogical(X),V.ToLogical(Y));
 if(Action==C::ViewAction::None)return false;
 PortraitView=C::Apply(PortraitView,Action);bPortraitViewDirty=true;return true;
}
bool AMoonfallCombatHUD::UpdateCharacterPreview(const AMoonfallHeroPawn* Hero){
 if(!CharacterPresentationPreviewEnabled()||!IsValid(Hero)||!GetWorld()
    ||GetNetMode()!=NM_Standalone||!Hero->IsLocallyControlled()||!GDynamicRHI){
  ReleaseCharacterPreview();return false;
 }
 auto* Mesh=Hero->GetMesh();
 auto* Asset=IsValid(Mesh)?Mesh->GetSkeletalMeshAsset():nullptr;
 if(!IsValid(Asset)||!Mesh->IsVisible()||Mesh->bHiddenInGame){
  ReleaseCharacterPreview();return false;
 }
 const FBoxSphereBounds B=Mesh->Bounds;
 if(B.Origin.ContainsNaN()||B.BoxExtent.ContainsNaN()||!FMath::IsFinite(B.SphereRadius)
    ||B.SphereRadius<1.f||B.SphereRadius>10000.f){
  ReleaseCharacterPreview();return false;
 }
 if(PreviewMesh.Get()!=Mesh||PreviewAsset.Get()!=Asset)ReleaseCharacterPreview();
 if(!IsValid(CharacterTarget)||!IsValid(CharacterCapture)){
  ReleaseCharacterPreview();
  CharacterTarget=NewObject<UTextureRenderTarget2D>(this,NAME_None,RF_Transient);
  CharacterCapture=NewObject<USceneCaptureComponent2D>(this,NAME_None,RF_Transient);
  if(!IsValid(CharacterTarget)||!IsValid(CharacterCapture)){
   ReleaseCharacterPreview();return false;
  }
  CharacterTarget->ClearColor=FLinearColor(0.025f,0.03f,0.045f,1.f);
  CharacterTarget->InitCustomFormat(384,576,PF_B8G8R8A8,false);
  CharacterTarget->UpdateResourceImmediate(true);
  CharacterCapture->bCaptureEveryFrame=false;
  CharacterCapture->bCaptureOnMovement=false;
  CharacterCapture->bAlwaysPersistRenderingState=false;
  CharacterCapture->PrimitiveRenderMode=ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
  CharacterCapture->CaptureSource=ESceneCaptureSource::SCS_FinalColorLDR;
  CharacterCapture->FOVAngle=32.f;
  CharacterCapture->ShowFlags.SetMotionBlur(false);
  CharacterCapture->ShowFlags.SetFog(false);
  CharacterCapture->ShowFlags.SetAtmosphere(false);
  CharacterCapture->TextureTarget=CharacterTarget;
  CharacterCapture->ShowOnlyComponent(Mesh);
  CharacterCapture->RegisterComponentWithWorld(GetWorld());
  PreviewMesh=Mesh;PreviewAsset=Asset;
 }
 const double Now=FPlatformTime::Seconds();
 if(!FMath::IsFinite(Now))return false;
 // Static snapshot in reduced-motion mode; otherwise at most four captures/sec.
 const uint64 Loadout=Hero->GetEquipmentLoadoutFingerprint();
 const bool bLoadoutChanged=Loadout!=PreviewLoadoutHash;
 if(NextCharacterCaptureAt>=0.0&&Now<NextCharacterCaptureAt)return true;
 if(NextCharacterCaptureAt>=0.0&&Hero->bReduceMotion&&!bLoadoutChanged&&!bPortraitViewDirty)return true;
 const FVector Direction=(Hero->GetActorForwardVector()+Hero->GetActorRightVector()*0.32f).GetSafeNormal()
     .RotateAngleAxis(PortraitView.Angle*30.f,FVector::UpVector);
 if(Direction.ContainsNaN()||Direction.IsNearlyZero())return false;
 // Fit the complete bounding sphere inside the narrow portrait's horizontal
 // field of view. Use the smaller axis even if engine aspect policy differs.
 const float HalfFov=FMath::DegreesToRadians(16.f);
 const double Distance=FMath::Clamp(B.SphereRadius*1.10/FMath::Sin(FMath::Atan(FMath::Tan(HalfFov)*2.f/3.f)),30.0,65000.0);
 const FVector CameraLocation=B.Origin+Direction*(Distance*MoonfallCharacterPresentation::DistanceScale(PortraitView))+FVector(0,0,B.SphereRadius*0.06f);
 CharacterCapture->SetWorldLocationAndRotation(CameraLocation,(B.Origin-CameraLocation).Rotation());
 CharacterCapture->CaptureScene();
 PreviewLoadoutHash=Loadout;
 bPortraitViewDirty=false;
 NextCharacterCaptureAt=Now+0.25;
 return true;
}
static const TCHAR* MoralityRankLabel(MoonfallWorldPolicy::MoralityRank Rank)
{
 using MoonfallWorldPolicy::MoralityRank;
 return Rank==MoralityRank::Abyssal?TEXT("Abyssal"):
        Rank==MoralityRank::Celestial?TEXT("Celestial"):
        Rank==MoralityRank::Demonic?TEXT("Demonic"):
        Rank==MoralityRank::Fallen?TEXT("Fallen"):
        Rank==MoralityRank::Corrupted?TEXT("Corrupted"):
        Rank==MoralityRank::Awakening?TEXT("Awakening"):
        Rank==MoralityRank::Divine?TEXT("Divine"):
        Rank==MoralityRank::Ascendant?TEXT("Ascendant"):
        Rank==MoralityRank::Virtuous?TEXT("Virtuous"):TEXT("Neutral");
}
void AMoonfallCombatHUD::DrawHUD()
{
 Super::DrawHUD();
 if (!Canvas) {ReleaseCharacterPreview();return;}
 const AMoonfallHeroPawn* Hero = Cast<AMoonfallHeroPawn>(UGameplayStatics::GetPlayerPawn(this,0));
 if (!IsValid(Hero)) { bAdvisorScoreCached = false; ReleaseCharacterPreview();return; }
 const bool bProfilePage=Hero->bInventoryOpen&&Hero->bCharacterStatsOpen
    &&!Hero->bCharacterRacePageOpen&&!Hero->bCharacterRepPageOpen&&!Hero->bCharacterProfessionsPageOpen
    &&!Hero->bTalentWebOpen&&!Hero->bOptionsOpen&&!Hero->bAtlasOpen&&!Hero->bResidentContextOpen
    &&!Hero->bSpellBookOpen&&!Hero->bQuestLogOpen&&CharacterPresentationPreviewEnabled();
 const auto ProfileViewport=MoonfallMenuScale::Viewport(Canvas->SizeX,Canvas->SizeY);
 const auto Profile=MoonfallCharacterPresentation::Resolve(ProfileViewport.Width,ProfileViewport.Height,
    bProfilePage&&Hero->GetSkillMasteryXP(0)>=0,bProfilePage);
 const bool bPortraitSpace=Profile.PortraitWidth>0.f;
 if(!bPortraitSpace)ReleaseCharacterPreview();
 if(Hero->bInventoryOpen||Hero->bCharacterStatsOpen)
  Hero->GetValidatedEquipmentCodes(CachedValidatedEquipmentCodes);
 // A hidden bag/character sheet must not retain a previously computed score.
 // Reopening the bag always recomputes advice for its current contents.
 if (!Hero->bInventoryOpen || Hero->bCharacterStatsOpen) bAdvisorScoreCached = false;
 // Menus do not pause the hostile world. Indicate actual incoming HP damage
 // behind every modal, without an extra HUD message or a gameplay-time pause.
 // This drawing is constant-cost and never scans nearby actors.
 // Draw AFTER the menu contents. Drawing a tint before a nearly opaque
 // modal lets that panel hide the warning from the player.
 const auto DrawLiveMenuHitCue = [this, Hero]() {
 const int32 MenuPage=Hero->GetMasterMenuPage();
 const int32 FocusPage=Hero->GetMasterMenuFocusPage();
 const bool bTabFocus=MoonfallMasterMenu::ValidPage(FocusPage);
 const auto Tabs=bTabFocus?MoonfallMasterMenu::FocusLayout(Canvas->SizeX,Canvas->SizeY):MoonfallMasterMenu::Resolve(Canvas->SizeX,Canvas->SizeY,MenuPage);
 if(Tabs.Valid){
  static const TCHAR* Names[]={TEXT("ABILITIES"),TEXT("SKILLS"),TEXT("INVENTORY"),TEXT("CHARACTER"),TEXT("WORLD"),TEXT("QUESTS")};
  static const TCHAR* ShortNames[]={TEXT("SPELLS"),TEXT("SKILLS"),TEXT("BAG"),TEXT("HERO"),TEXT("WORLD"),TEXT("QUESTS")};
  static const TCHAR* Shortcuts[]={TEXT("P"),TEXT("K"),TEXT("B / I"),TEXT("C"),TEXT("J"),TEXT("L")};
  static const TCHAR* Descriptions[]={
   TEXT("Review spells and assign your magical abilities."),
   TEXT("Explore talent branches and spend earned skill points."),
   TEXT("Inspect gear, manage items, and improve equipment."),
   TEXT("Review attributes, ancestry, reputation and professions."),
   TEXT("Explore the atlas, discovered locations and travel routes."),
   TEXT("Review active objectives and manage quest tracking.")};
  // Only the open navigation selector evaluates attention indicators.
  const int TalentPoints=bTabFocus?FMath::Max(0,Hero->GetAvailableTalentPoints()):0;
  const auto BagSpace=bTabFocus?MoonfallMoney::BagSpaceStatus(Hero->InventoryItemCodes.Num(),Hero->BagCapacity):MoonfallMoney::BagSpace::Normal;
  if(bTabFocus){
   DrawRect(FLinearColor(0.012f,0.022f,0.033f,0.92f),0.f,0.f,Canvas->SizeX,Canvas->SizeY);
   const float Span=Tabs.W*Tabs.Columns-4.f*Tabs.Scale;
   const auto FitText=[this,&Tabs](const FString& Label,const FLinearColor& Color,float X,float Y,float Width,float BaseSize){
    if(Width<=0.f)return;
    float TW=0,TH=0,Size=BaseSize*Tabs.Scale;
    GetTextSize(Label,TW,TH,nullptr,Size);
    if(TW>Width&&TW>0.f)Size*=Width/TW;
    DrawText(Label,Color,X,Y,nullptr,Size);
   };
   const FLinearColor Pale(0.85f,0.89f,0.94f);
   const FLinearColor Accent(0.94f,0.84f,0.61f);
   DrawRect(FLinearColor(0.38f,0.50f,0.52f,0.98f),Tabs.X,Tabs.Y-4.f*Tabs.Scale,Span,1.f*Tabs.Scale);
   // Reuse notice values and read the highlighted page's remaining live state.
   // No extra actor scans, timers or saved UI counters.
   FString Summary;
   switch(FocusPage){
    case MoonfallMasterMenu::Abilities:{
     const auto HandLabel=[Hero](bool Left){
      if(!Left&&!Hero->bRightHandSpellReadied)return FString(TEXT("Not readied"));
      if(Hero->GetEquippedSageTechnique(Left)>0)return FString(TEXT("Sage technique"));
      const int School=Left?Hero->LeftSpell:Hero->RightSpell;
      return MoonfallSpellBook::IsValid(School)
       ?FString(UTF8_TO_TCHAR(MoonfallSpellBook::Spells[School].Name)):FString(TEXT("Unavailable"));
     };
     Summary=FString::Printf(TEXT("Left: %s  |  Right: %s"),*HandLabel(true),*HandLabel(false));break;
    }
    case MoonfallMasterMenu::Skills:
     Summary=FString::Printf(TEXT("Available talent points: %d"),TalentPoints);break;
    case MoonfallMasterMenu::Inventory:{
     const int Used=Hero->InventoryItemCodes.Num(),Capacity=Hero->BagCapacity;
     const auto Space=BagSpace;
     if(Space==MoonfallMoney::BagSpace::Invalid)Summary=TEXT("Bag unavailable");
     else if(Space==MoonfallMoney::BagSpace::OverCapacity)Summary=TEXT("Bag over capacity");
     else Summary=FString::Printf(TEXT("Bag: %d / %d occupied  |  %d free"),Used,Capacity,Capacity-Used);
     break;
    }
    case MoonfallMasterMenu::Character:
     Summary=FString::Printf(TEXT("Level %d  |  %s"),Hero->Level,*Hero->GetRaceName());break;
    case MoonfallMasterMenu::World:
     Summary=FString::Printf(TEXT("Dungeon bosses defeated: %d"),Hero->GetTotalDefeatedDungeonBosses());break;
    case MoonfallMasterMenu::Quests:{
     const auto Active=Hero->GetActiveQuestMask(),Tracked=Hero->GetTrackedQuestMask();
     Summary=FString::Printf(TEXT("Active: %d  |  Tracked: %d"),MoonfallQuestJournal::Count(Active),MoonfallQuestJournal::Count(Tracked&Active));break;
    }
   }
   const auto Detail=MoonfallMasterMenu::FocusDetails(Tabs);
   if(Detail.W>0.f){
    DrawRect(FLinearColor(0.035f,0.075f,0.10f,0.98f),Detail.X,Detail.Y,Detail.W,Detail.H);
    DrawRect(Accent,Detail.X,Detail.Y,3.f*Tabs.Scale,Detail.H);
    const float TextX=Detail.X+12.f*Tabs.Scale,TextW=Detail.W-24.f*Tabs.Scale;
    FitText(FString::Printf(TEXT("MOONFALL  /  %s"),Names[FocusPage]),Accent,TextX,Detail.Y+8.f*Tabs.Scale,TextW,1.05f);
    FitText(Descriptions[FocusPage],Pale,TextX,Detail.Y+28.f*Tabs.Scale,TextW,0.78f);
    FitText(Summary,Accent,TextX,Detail.Y+46.f*Tabs.Scale,TextW,0.80f);
    FitText(FString::Printf(TEXT("Current: %s    |    Direct shortcut: %s"),Names[MenuPage],Shortcuts[FocusPage]),
        Pale,TextX,Detail.Y+64.f*Tabs.Scale,TextW,0.68f);
   }else{
    FitText(FString::Printf(TEXT("MOONFALL  /  %s"),Names[FocusPage]),Accent, Tabs.X,Tabs.Y-36.f*Tabs.Scale,Span,0.88f);
    FitText(Summary,Pale,Tabs.X,Tabs.Y-19.f*Tabs.Scale,Span,0.68f);
   }
   const float HintY=Tabs.Y+Tabs.H*(MoonfallMasterMenu::Count/Tabs.Columns);
   FitText(TEXT("D-pad / LB-RB / PgUp-PgDn / Home-End"),Pale,Tabs.X,HintY+10.f*Tabs.Scale,Span,0.70f);
   FitText(TEXT("A / Enter: open   B / Esc: back"),Pale,Tabs.X,HintY+26.f*Tabs.Scale,Span,0.70f);
  }
  const FLinearColor Gold(0.91f,0.77f,0.47f,1.f);
  const auto* PC=GetOwningPlayerController();
  float MX=0,MY=0;
  const int32 Hover=PC&&PC->bShowMouseCursor&&PC->GetMousePosition(MX,MY)?Tabs.Hit(MX,MY):-1;
  for(int32 I=0;I<MoonfallMasterMenu::Count;++I){
   const auto B=Tabs.Button(I);
   const bool Selected=I==MenuPage;
   const bool Focused=bTabFocus&&I==FocusPage;
   DrawRect(Focused?FLinearColor(0.20f,0.34f,0.37f,1.f):Selected?FLinearColor(0.10f,0.25f,0.28f,0.99f):FLinearColor(0.025f,0.05f,0.075f,0.97f),B.X,B.Y,B.W,B.H);
   if(Focused){
    DrawRect(Gold,B.X,B.Y,3.f*Tabs.Scale,B.H);
    DrawRect(Gold,B.X+B.W-3.f*Tabs.Scale,B.Y,3.f*Tabs.Scale,B.H);
   }
   DrawRect(Selected?Gold:FLinearColor(0.22f,0.32f,0.37f,1.f),B.X,B.Y+B.H-3.f*Tabs.Scale,B.W,3.f*Tabs.Scale);
   if(Hover==I||Focused)DrawRect(Gold,B.X,B.Y,B.W,2.f*Tabs.Scale);
   const FString Label=Focused?FString::Printf(TEXT("> %s <"),Names[I]):FString(Tabs.Vertical?ShortNames[I]:Names[I]);
   using Notice=MoonfallMasterMenu::Notice;
   const auto Attention=MoonfallMasterMenu::PageNotice(I,TalentPoints,BagSpace);
   FString NoticeText;
   switch(Attention){
    case Notice::TalentPoints:NoticeText=FString::Printf(TEXT("%d POINTS"),TalentPoints);break;
    case Notice::BagNearFull:NoticeText=TEXT("NEAR FULL");break;
    case Notice::BagFull:NoticeText=TEXT("FULL");break;
    case Notice::BagOverCapacity:NoticeText=TEXT("OVER CAP");break;
    case Notice::BagInvalid:NoticeText=TEXT("UNAVAILABLE");break;
    default:break;
   }
   const bool bNotice=bTabFocus&&!NoticeText.IsEmpty();
   float TW=0,TH=0;
   float Size=(Tabs.Vertical?0.63f:0.88f)*Tabs.Scale;
   GetTextSize(Label,TW,TH,nullptr,Size);
   if(TW>B.W-8.f*Tabs.Scale&&TW>0){Size*=(B.W-8.f*Tabs.Scale)/TW;GetTextSize(Label,TW,TH,nullptr,Size);}
   DrawText(Label,Selected||Focused?Gold:FLinearColor(0.81f,0.87f,0.92f,1.f),B.X+(B.W-TW)*0.5f,B.Y+(B.H-TH)*0.5f-(bNotice?8.f*Tabs.Scale:0.f),nullptr,Size);
   if(bNotice){
    float NW=0,NH=0,NS=0.65f*Tabs.Scale;
    GetTextSize(NoticeText,NW,NH,nullptr,NS);
    if(NW>B.W-10.f*Tabs.Scale&&NW>0.f){NS*=(B.W-10.f*Tabs.Scale)/NW;GetTextSize(NoticeText,NW,NH,nullptr,NS);}
    const bool bUrgent=Attention==Notice::BagFull||Attention==Notice::BagOverCapacity||Attention==Notice::BagInvalid;
    DrawText(NoticeText,bUrgent?FLinearColor(1.f,0.48f,0.48f):Gold,
        B.X+(B.W-NW)*.5f,B.Y+B.H-8.f*Tabs.Scale-NH,nullptr,NS);
   }
  }
 }
 const bool bLiveMenuOpen = Hero->bTalentWebOpen || Hero->bOptionsOpen
     || Hero->bInventoryOpen || Hero->bAtlasOpen || Hero->bResidentContextOpen
     || Hero->bCharacterStatsOpen || Hero->bSpellBookOpen || Hero->bQuestLogOpen;
 if (bLiveMenuOpen && GetWorld() && FMath::IsFinite(Hero->LastRealDamageAt)) {
  const float Now=GetWorld()->GetTimeSeconds();
  const float Age=Now-Hero->LastRealDamageAt;
  if (FMath::IsFinite(Age) && Age>=0.f && Age<0.8f) {
   // Reduce Motion opts out of animation; both paths avoid strobing.
   const float Alpha=Hero->bReduceMotion ? 0.12f
       : 0.20f*(1.f-Age/0.8f);
   const FLinearColor HitRed(0.78f,0.035f,0.06f,Alpha);
   DrawRect(HitRed,0.f,0.f,Canvas->SizeX,Canvas->SizeY);
   const float Border=FMath::Min(14.f, FMath::Min(Canvas->SizeX,Canvas->SizeY)*0.03f);
   DrawRect(HitRed,0.f,0.f,Canvas->SizeX,Border);
   DrawRect(HitRed,0.f,Canvas->SizeY-Border,Canvas->SizeX,Border);
   DrawRect(HitRed,0.f,0.f,Border,Canvas->SizeY);
   DrawRect(HitRed,Canvas->SizeX-Border,0.f,Border,Canvas->SizeY);
  }
 }
 // Keep critical breath warnings visible above menus, without a flashing effect.
 if (bLiveMenuOpen && Hero->bWaterSwimming && Hero->bWaterSubmerged
     && !Hero->bInsideAirPocket && Hero->WaterTonicRemaining<=0.f && FMath::IsFinite(Hero->Oxygen)
     && Hero->Oxygen <= 20.f && Canvas->SizeX >= 300 && Canvas->SizeY >= 120) {
  const float X = (Canvas->SizeX - 260.f)*0.5f;
  const int32 Seconds = FMath::CeilToInt(FMath::Max(0.f,Hero->Oxygen)
      / MoonfallWaterRules::EffectiveDrain(Hero->WaterBreathScale,Hero->WaterBreathExertion));
  DrawRect(FLinearColor(0.16f,0.025f,0.04f,0.96f),X,8.f,260.f,32.f);
  DrawText(Seconds == 0 ? FString(TEXT("DROWNING | CLOSE MENU"))
      : FString::Printf(TEXT("LOW BREATH %ds | CLOSE MENU"),Seconds),
      FLinearColor::White,X+8.f,14.f,nullptr,0.85f);
 }
 };
 // One bag label policy for the inventory and live HUD.
 const auto GetBagCurrencyLabel=[Hero](){
  const int32 BagCount=Hero->InventoryItemCodes.Num();
  const auto BagSpace=MoonfallMoney::BagSpaceStatus(BagCount,Hero->BagCapacity);
  if(BagSpace==MoonfallMoney::BagSpace::Invalid)return FString(TEXT("Bag unavailable"));
  if(BagSpace==MoonfallMoney::BagSpace::OverCapacity)return FString(TEXT("Bag over capacity"));
  const int32 Free=Hero->BagCapacity-BagCount;
  return Free==0?FString(TEXT("Bag full (0 free)")):FString::Printf(TEXT("Bag %d free"),Free);
 };
 const auto GetBagTint=[Hero](){
  const auto Space=MoonfallMoney::BagSpaceStatus(Hero->InventoryItemCodes.Num(),Hero->BagCapacity);
  return Space==MoonfallMoney::BagSpace::Normal?FLinearColor(0.82f,0.84f,0.90f):
   Space==MoonfallMoney::BagSpace::NearFull?FLinearColor(1.f,0.76f,0.32f):FLinearColor(1.f,0.40f,0.40f);
 };
 // Shared currency strip: explicit denomination labels, not color alone.
 const auto DrawCurrencyStrip=[this,Hero,GetBagTint](float X,float Y,float Width,float Height,float MaxScale,const FString& Prefix,bool bRightAlign=false,float UIScale=1.f){
  if(!FMath::IsFinite(Width)||Width<=0.f)return;
  const MoonfallMoney::FWallet Wallet{MoonfallMoney::Valid(Hero->WalletCopper)?Hero->WalletCopper:0};
  if(!bCurrencyLabelsCached||CachedCurrencyCopper!=Wallet.Copper||CachedCurrencySalvage!=Hero->Salvage){
   CachedCurrencyLabels[0]=FString(UTF8_TO_TCHAR(MoonfallCurrencyLayout::FormatAmount(Wallet.Gold()).c_str()))+TEXT("g");
   CachedCurrencyLabels[1]=FString(UTF8_TO_TCHAR(MoonfallCurrencyLayout::FormatAmount(Wallet.Silver()).c_str()))+TEXT("s");
   CachedCurrencyLabels[2]=FString(UTF8_TO_TCHAR(MoonfallCurrencyLayout::FormatAmount(Wallet.LooseCopper()).c_str()))+TEXT("c");
   CachedCurrencyLabels[3]=FString(TEXT("Salvage "))+UTF8_TO_TCHAR(MoonfallCurrencyLayout::FormatAmount(Hero->Salvage).c_str());
   CachedCurrencyCopper=Wallet.Copper;
   CachedCurrencySalvage=Hero->Salvage;
   bCurrencyLabelsCached=true;
   bCurrencyMetricsCached=false;
  }
  const FString* Labels[]={&Prefix,&CachedCurrencyLabels[0],&CachedCurrencyLabels[1],
   &CachedCurrencyLabels[2],&CachedCurrencyLabels[3]};
  const FLinearColor Colors[]={GetBagTint(),
   FLinearColor(1.f,0.83f,0.38f),FLinearColor(0.82f,0.86f,0.93f),
   FLinearColor(0.95f,0.60f,0.36f),FLinearColor(0.60f,0.90f,0.85f)};
  UFont* Font=GEngine?GEngine->GetSmallFont():nullptr;
  if(!IsValid(Font))return;
  const FIntPoint Viewport(Canvas->SizeX,Canvas->SizeY);
  const int32 First=Prefix.IsEmpty()?1:0;
  if(!bCurrencyMetricsCached||CachedCurrencyFont.Get()!=Font||
     CachedCurrencyViewport!=Viewport||CachedCurrencyPrefix!=Prefix){
   CachedCurrencyTextHeight=0.f;
   for(int32 I=0;I<5;++I)CachedCurrencyWidths[I]=0.f;
   for(int32 I=First;I<5;++I){
    float LabelHeight=0.f;
    GetTextSize(*Labels[I],CachedCurrencyWidths[I],LabelHeight,Font,1.f);
    CachedCurrencyTextHeight=FMath::Max(CachedCurrencyTextHeight,LabelHeight);
   }
   CachedCurrencyFont=Font;
   CachedCurrencyViewport=Viewport;
   CachedCurrencyPrefix=Prefix;
   bCurrencyMetricsCached=FMath::IsFinite(CachedCurrencyTextHeight)&&CachedCurrencyTextHeight>0.f;
   for(int32 I=First;I<5;++I)
    bCurrencyMetricsCached=bCurrencyMetricsCached&&FMath::IsFinite(CachedCurrencyWidths[I])&&CachedCurrencyWidths[I]>0.f;
  }
  if(!bCurrencyMetricsCached)return;
  const auto Layout=MoonfallCurrencyLayout::Resolve(CachedCurrencyWidths,CachedCurrencyTextHeight,Width,Height,MaxScale,First==0);
  if(!Layout.Valid)return;
  if(bRightAlign)X+=FMath::Max(0.f,Width-Layout.Width);
  for(int32 I=First;I<5;++I){
   if(UIScale==1.f)DrawText(*Labels[I],Colors[I],X+Layout.X[I],Y+Layout.Y[I],Font,Layout.Scale);
   else DrawText(*Labels[I],Colors[I],(X+Layout.X[I])*UIScale,(Y+Layout.Y[I])*UIScale,Font,Layout.Scale*UIScale);
  }
 };
 // Shared, fixed-cost panel frame for all major Unreal menus.
 // Painting accents does not change mouse hit targets, layouts, or controls.
 const auto DrawModalChrome = [this](float L,float T,float W,float H,
                                      const FLinearColor& Accent) {
  if (!FMath::IsFinite(L) || !FMath::IsFinite(T)
      || !FMath::IsFinite(W) || !FMath::IsFinite(H)
      || W < 48.f || H < 48.f) return;
  const FLinearColor Edge(0.61f,0.53f,0.40f,0.90f);
  DrawRect(Accent,L,T,W,4.f);
  DrawRect(Edge,L,T,2.f,H);
  DrawRect(Edge,L+W-2.f,T,2.f,H);
  DrawRect(Edge,L,T+H-2.f,W,2.f);
  DrawRect(FLinearColor(0.59f,0.51f,0.36f,0.65f),L+12.f,T+44.f,
      FMath::Max(0.f,W-24.f),1.f);
  // Original Moonfall engraving: four forged-corner chevrons, inner
  // filigree rails and an eclipse diamond. All inside the panel border.
  // Decorations have no click targets or art/mesh dependencies.
  const float Inset=7.f, Corner=11.f;
  const FLinearColor Foil(0.66f,0.53f,0.32f,0.72f);
  DrawRect(Foil,L+Inset,T+Inset,Corner,1.f);
  DrawRect(Foil,L+Inset,T+Inset,1.f,Corner);
  DrawRect(Foil,L+W-Inset-Corner,T+Inset,Corner,1.f);
  DrawRect(Foil,L+W-Inset-1.f,T+Inset,1.f,Corner);
  DrawRect(Foil,L+Inset,T+H-Inset-1.f,Corner,1.f);
  DrawRect(Foil,L+Inset,T+H-Inset-Corner,1.f,Corner);
  DrawRect(Foil,L+W-Inset-Corner,T+H-Inset-1.f,Corner,1.f);
  DrawRect(Foil,L+W-Inset-1.f,T+H-Inset-Corner,1.f,Corner);
  if (H>=170.f && W>=300.f) {
   const float LowerY=T+H-11.f;
   Canvas->K2_DrawLine(FVector2D(L+W-30.f,LowerY),
     FVector2D(L+W-25.f,LowerY-5.f),1.f,Foil);
   Canvas->K2_DrawLine(FVector2D(L+W-25.f,LowerY-5.f),
     FVector2D(L+W-20.f,LowerY),1.f,Foil);
   Canvas->K2_DrawLine(FVector2D(L+W-20.f,LowerY),
     FVector2D(L+W-25.f,LowerY+5.f),1.f,Foil);
   Canvas->K2_DrawLine(FVector2D(L+W-25.f,LowerY+5.f),
     FVector2D(L+W-30.f,LowerY),1.f,Foil);
   // Forged relief: opposing side motifs and a second inset border, all
   // confined to the decorative margins so labels stay unobstructed.
   const FLinearColor Etch(0.38f,0.42f,0.52f,0.54f);
   DrawRect(Etch,L+5.f,T+59.f,1.f,FMath::Max(0.f,H-76.f));
   DrawRect(Etch,L+W-6.f,T+59.f,1.f,FMath::Max(0.f,H-76.f));
   // Hand-engraved double side rails, with four tiny rivets per frame.
   for (int32 K=1;K<=4;++K) {
    const float RivetY=T+H*float(K)/5.f;
    DrawRect(Accent,L+4.f,RivetY,2.f,2.f);
    DrawRect(Accent,L+W-6.f,RivetY,2.f,2.f);
   }
   const float MidY=T+H*0.5f;
   Canvas->K2_DrawLine(FVector2D(L+3.f,MidY-13.f),
     FVector2D(L+10.f,MidY),1.f,Foil);
   Canvas->K2_DrawLine(FVector2D(L+10.f,MidY),
     FVector2D(L+3.f,MidY+13.f),1.f,Foil);
   Canvas->K2_DrawLine(FVector2D(L+W-3.f,MidY-13.f),
     FVector2D(L+W-10.f,MidY),1.f,Foil);
   Canvas->K2_DrawLine(FVector2D(L+W-10.f,MidY),
     FVector2D(L+W-3.f,MidY+13.f),1.f,Foil);
  }
 };
 // Original vector sigil language: etched eclipse, ward, crown and compass.
 // A fixed 12-segment halo and up to seven lines per glyph. No textures,
 // actors, transient meshes, frame animation or new save dependencies.
 const auto DrawMoonfallSigil = [this](
    float Cx,float Cy,float Radius,const FLinearColor& Ink,int32 Type) {
  if (!Canvas || !FMath::IsFinite(Cx) || !FMath::IsFinite(Cy)
      || !FMath::IsFinite(Radius) || Radius<3.f || Radius>35.f) return;
  constexpr int32 Segments=12;
  for (int32 I=0;I<Segments;++I) {
   const float A=float(I)*2.f*PI/float(Segments);
   const float B=float(I+1)*2.f*PI/float(Segments);
   Canvas->K2_DrawLine(
     FVector2D(Cx+FMath::Cos(A)*Radius,Cy+FMath::Sin(A)*Radius),
     FVector2D(Cx+FMath::Cos(B)*Radius,Cy+FMath::Sin(B)*Radius),
     1.1f,Ink);
  }
  const auto Stroke=[this,&Ink](float X0,float Y0,float X1,float Y1) {
   Canvas->K2_DrawLine(FVector2D(X0,Y0),FVector2D(X1,Y1),1.4f,Ink);
  };
  const float R=Radius*0.72f;
  switch (Type%4) {
   case 0: // Eclipse: twin crescents cradling a central star.
    Stroke(Cx-R,Cy,Cx,Cy-R);
    Stroke(Cx,Cy-R,Cx+R,Cy);
    Stroke(Cx+R,Cy,Cx,Cy+R);
    Stroke(Cx,Cy+R,Cx-R,Cy);
    Stroke(Cx-R*0.42f,Cy,Cx+R*0.42f,Cy);
    break;
   case 1: // Wayfinder compass.
    Stroke(Cx,Cy-R,Cx,Cy+R);
    Stroke(Cx-R,Cy,Cx+R,Cy);
    Stroke(Cx-R*0.45f,Cy-R*0.45f,Cx+R*0.45f,Cy+R*0.45f);
    Stroke(Cx+R*0.45f,Cy-R*0.45f,Cx-R*0.45f,Cy+R*0.45f);
    break;
   case 2: // Protective shield rune.
    Stroke(Cx-R*0.7f,Cy-R*0.7f,Cx+R*0.7f,Cy-R*0.7f);
    Stroke(Cx-R*0.7f,Cy-R*0.7f,Cx-R*0.62f,Cy+R*0.35f);
    Stroke(Cx+R*0.7f,Cy-R*0.7f,Cx+R*0.62f,Cy+R*0.35f);
    Stroke(Cx-R*0.62f,Cy+R*0.35f,Cx,Cy+R);
    Stroke(Cx+R*0.62f,Cy+R*0.35f,Cx,Cy+R);
    Stroke(Cx,Cy-R*0.5f,Cx,Cy+R*0.6f);
    break;
   default: // Four-point talisman for the grimoire and rare equipment.
    Stroke(Cx,Cy-R,Cx+R*0.38f,Cy);
    Stroke(Cx+R*0.38f,Cy,Cx,Cy+R);
    Stroke(Cx,Cy+R,Cx-R*0.38f,Cy);
    Stroke(Cx-R*0.38f,Cy,Cx,Cy-R);
    Stroke(Cx-R,Cy,Cx+R,Cy);
    break;
  }
 };
 // Six hand-drawn school emblems tied to MoonfallSpellBook::Spells order:
 // Ember, Frost, Eclipse, Mending, Storm and Thorn. Pure fixed-cost artwork.
 const auto DrawSpellGlyph = [this](float Cx,float Cy,float R,int32 School) {
  if (!Canvas || School<0 || School>=6 || !FMath::IsFinite(Cx)
      || !FMath::IsFinite(Cy) || !FMath::IsFinite(R)
      || R<4.f || R>20.f) return;
  const FLinearColor Ink[] = {
   FLinearColor(1.f,0.55f,0.27f),FLinearColor(0.50f,0.87f,0.99f),
   FLinearColor(0.78f,0.56f,0.98f),FLinearColor(0.65f,0.98f,0.72f),
   FLinearColor(0.46f,0.74f,1.f),FLinearColor(0.58f,0.89f,0.47f)
  };
  const auto Line = [this,&Ink,School](float X1,float Y1,float X2,float Y2) {
   Canvas->K2_DrawLine(FVector2D(X1,Y1),FVector2D(X2,Y2),1.6f,Ink[School]);
  };
  DrawRect(FLinearColor(0.05f,0.07f,0.14f,0.96f),
    Cx-R-2.f,Cy-R-2.f,2.f*R+4.f,2.f*R+4.f);
  // Octagonal enamel seal surrounding the six school glyphs.
  for (int32 I=0;I<8;++I) {
   const float A=PI*float(I)/4.f, B=PI*float(I+1)/4.f;
   Line(Cx+R*FMath::Cos(A),Cy+R*FMath::Sin(A),
        Cx+R*FMath::Cos(B),Cy+R*FMath::Sin(B));
  }
  // Four narrow cardinal marks make schools recognizable in compact layouts.
  Line(Cx-R,Cy,Cx-R*0.76f,Cy);
  Line(Cx+R*0.76f,Cy,Cx+R,Cy);
  Line(Cx,Cy-R,Cx,Cy-R*0.76f);
  Line(Cx,Cy+R*0.76f,Cx,Cy+R);
  const float P=R*0.67f;
  switch (School) {
   case 0: // Ember: rising flame, three forked tongues.
    Line(Cx,Cy+P,Cx-P*0.6f,Cy-P*0.2f);
    Line(Cx-P*0.6f,Cy-P*0.2f,Cx,Cy-P);
    Line(Cx,Cy-P,Cx+P*0.72f,Cy+P*0.18f);
    Line(Cx+P*0.72f,Cy+P*0.18f,Cx,Cy+P);
    Line(Cx,Cy+P,Cx,Cy-P*0.14f);
    break;
   case 1: // Frost: six-armed flake.
    for (int32 I=0;I<6;++I) {
     const float A=2.f*PI*I/6.f;
     const float X=Cx+FMath::Cos(A)*P;
     const float Y=Cy+FMath::Sin(A)*P;
     Line(Cx,Cy,X,Y);
    }
    break;
   case 2: // Eclipse: crescent and lance.
    Line(Cx-P*0.73f,Cy-P*0.8f,Cx-P*0.25f,Cy);
    Line(Cx-P*0.25f,Cy,Cx-P*0.73f,Cy+P*0.8f);
    Line(Cx+P*0.42f,Cy-P,Cx+P*0.42f,Cy+P);
    Line(Cx+P*0.1f,Cy-P*0.42f,Cx+P*0.75f,Cy-P*0.42f);
    break;
   case 3: // Restoration: rising four-leaf bloom.
    Line(Cx,Cy-P,Cx,Cy+P);
    Line(Cx-P,Cy,Cx+P,Cy);
    Line(Cx-P*0.65f,Cy-P*0.65f,Cx+P*0.65f,Cy+P*0.65f);
    Line(Cx+P*0.65f,Cy-P*0.65f,Cx-P*0.65f,Cy+P*0.65f);
    break;
   case 4: // Storm: cracked bolt.
    Line(Cx+P*0.3f,Cy-P,Cx-P*0.55f,Cy);
    Line(Cx-P*0.55f,Cy,Cx+P*0.2f,Cy);
    Line(Cx+P*0.2f,Cy,Cx-P*0.35f,Cy+P);
    break;
   default: // Thorn: stem and twin sharpened leaves.
    Line(Cx-P*0.55f,Cy+P,Cx+P*0.25f,Cy-P);
    Line(Cx+P*0.25f,Cy-P,Cx+P*0.65f,Cy-P*0.55f);
    Line(Cx+P*0.65f,Cy-P*0.55f,Cx+P*0.1f,Cy-P*0.35f);
    Line(Cx-P*0.32f,Cy+P*0.45f,Cx-P*0.75f,Cy);
    Line(Cx-P*0.75f,Cy,Cx-P*0.07f,Cy+P*0.1f);
    break;
  }
 };
 // Gear-slot iconography preserves the existing three original glyphs.
 // Expanded armor and ring slots reuse the established visual family.
 const auto DrawGearGlyph = [this](float Cx,float Cy,float R,
                                  int32 Slot,const FLinearColor& Ink) {
  if (!Canvas || Slot<0 || Slot>=MoonfallEquipmentLayout::ActiveSlotCount || !FMath::IsFinite(Cx)
      || !FMath::IsFinite(Cy) || !FMath::IsFinite(R)
      || R<4.f || R>19.f) return;
  const auto Line=[this,&Ink](float X0,float Y0,float X1,float Y1) {
   Canvas->K2_DrawLine(FVector2D(X0,Y0),FVector2D(X1,Y1),1.7f,Ink);
  };
  // Rarity-colored metal setting behind each real equipment slot glyph.
  DrawRect(FLinearColor(0.06f,0.055f,0.095f,0.94f),Cx-R,Cy-R,2.f*R,2.f*R);
  const float K=R*0.94f;
  Line(Cx-K,Cy-K*0.5f,Cx-K*0.5f,Cy-K);
  Line(Cx+K*0.5f,Cy-K,Cx+K,Cy-K*0.5f);
  Line(Cx+K,Cy+K*0.5f,Cx+K*0.5f,Cy+K);
  Line(Cx-K*0.5f,Cy+K,Cx-K,Cy+K*0.5f);
  if(MoonfallEquipmentLayout::IsRingSlot(Slot)){
   constexpr int32 RingSegments=8;
   for(int32 I=0;I<RingSegments;++I){
    const float A=2.f*PI*float(I)/float(RingSegments);
    const float B=2.f*PI*float(I+1)/float(RingSegments);
    Line(Cx+R*0.48f*FMath::Cos(A),Cy+R*0.48f*FMath::Sin(A),
         Cx+R*0.48f*FMath::Cos(B),Cy+R*0.48f*FMath::Sin(B));
   }
   Line(Cx-R*0.24f,Cy-R*0.40f,Cx,Cy-R*0.75f);
   Line(Cx,Cy-R*0.75f,Cx+R*0.24f,Cy-R*0.40f);
   return;
  }
  switch (Slot) {
   case 0:
    Line(Cx-R*0.18f,Cy+R*0.8f,Cx+R*0.52f,Cy-R*0.88f);
    Line(Cx+R*0.52f,Cy-R*0.88f,Cx+R*0.68f,Cy-R*0.34f);
    Line(Cx-R*0.42f,Cy+R*0.22f,Cx+R*0.23f,Cy+R*0.47f);
    Line(Cx-R*0.22f,Cy+R*0.65f,Cx-R*0.48f,Cy+R);
    break;
   case 1: case 3: case 4: case 5: case 6: case 7:
    Line(Cx-R*0.80f,Cy-R*0.84f,Cx+R*0.80f,Cy-R*0.84f);
    Line(Cx-R*0.80f,Cy-R*0.84f,Cx-R*0.72f,Cy+R*0.38f);
    Line(Cx+R*0.80f,Cy-R*0.84f,Cx+R*0.72f,Cy+R*0.38f);
    Line(Cx-R*0.72f,Cy+R*0.38f,Cx,Cy+R);
    Line(Cx+R*0.72f,Cy+R*0.38f,Cx,Cy+R);
    Line(Cx,Cy-R*0.64f,Cx,Cy+R*0.53f);
    break;
   default:
    Line(Cx,Cy-R,Cx+R*0.74f,Cy);
    Line(Cx+R*0.74f,Cy,Cx,Cy+R);
    Line(Cx,Cy+R,Cx-R*0.74f,Cy);
    Line(Cx-R*0.74f,Cy,Cx,Cy-R);
    Line(Cx-R*0.40f,Cy,Cx+R*0.40f,Cy);
    break;
  }
 };
 // Distinct original heraldry for the six ACTUAL regions in Atlas order:
 // Ashen Wilds, Moonveil Forest, Hollow Depths, Iron Foundry,
 // Frostbound Reach and Eclipse Wastes. Region IDs carry no hidden map data.
 const auto DrawRegionEmblem = [this](float X,float Y,float R,int32 Region,
                                      const FLinearColor& Color) {
  if (!Canvas || Region<0 || Region>=6 || !FMath::IsFinite(X)
      || !FMath::IsFinite(Y) || !FMath::IsFinite(R)
      || R<5.f || R>24.f) return;
  // Inner medallion frame: octagon and cardinal gilded studs, no animation.
  for (int32 I=0;I<4;++I) {
   const float A=PI*float(I)*0.5f;
   const float DX=FMath::Cos(A)*R*0.88f, DY=FMath::Sin(A)*R*0.88f;
   DrawRect(Color,X+DX-1.f,Y+DY-1.f,2.f,2.f);
  }
  constexpr int32 Edges=8;
  for (int32 I=0;I<Edges;++I) {
   const float A=2.f*PI*float(I)/float(Edges)-PI*0.5f;
   const float B=2.f*PI*float(I+1)/float(Edges)-PI*0.5f;
   Canvas->K2_DrawLine(FVector2D(X+FMath::Cos(A)*R,Y+FMath::Sin(A)*R),
     FVector2D(X+FMath::Cos(B)*R,Y+FMath::Sin(B)*R),1.2f,Color);
  }
  const auto Stroke=[this,&Color](float X0,float Y0,float X1,float Y1) {
   Canvas->K2_DrawLine(FVector2D(X0,Y0),FVector2D(X1,Y1),1.7f,Color);
  };
  const float P=R*0.72f;
  switch (Region) {
   case 0: // Ashen Wilds: five-point volcanic spire.
    Stroke(X-P*0.85f,Y+P,X-P*0.30f,Y-P*0.25f);
    Stroke(X-P*0.30f,Y-P*0.25f,X,Y+P*0.12f);
    Stroke(X,Y+P*0.12f,X+P*0.28f,Y-P);
    Stroke(X+P*0.28f,Y-P,X+P*0.84f,Y+P);
    Stroke(X-P*0.85f,Y+P,X+P*0.84f,Y+P);
    break;
   case 1: // Moonveil Forest: ancient tree and twin boughs.
    Stroke(X,Y+P,X,Y-P);
    Stroke(X,Y-P*0.65f,X-P*0.74f,Y);
    Stroke(X,Y-P*0.65f,X+P*0.74f,Y);
    Stroke(X-P*0.74f,Y,X-P*0.45f,Y-P*0.57f);
    Stroke(X+P*0.74f,Y,X+P*0.45f,Y-P*0.57f);
    Stroke(X-P*0.42f,Y+P,X+P*0.42f,Y+P);
    break;
   case 2: // Hollow Depths: descending cavern strata.
    Stroke(X-P,Y-P*0.47f,X,Y-P*0.08f);
    Stroke(X,Y-P*0.08f,X+P,Y-P*0.47f);
    Stroke(X-P,Y+P*0.04f,X,Y+P*0.42f);
    Stroke(X,Y+P*0.42f,X+P,Y+P*0.04f);
    Stroke(X-P*0.42f,Y+P*0.74f,X+P*0.42f,Y+P*0.74f);
    break;
   case 3: // Iron Foundry: toothed forge anvil.
    Stroke(X-P,Y-P*0.47f,X+P,Y-P*0.47f);
    Stroke(X-P,Y-P*0.47f,X-P*0.55f,Y+P*0.13f);
    Stroke(X+P,Y-P*0.47f,X+P*0.54f,Y+P*0.13f);
    Stroke(X-P*0.55f,Y+P*0.13f,X+P*0.54f,Y+P*0.13f);
    Stroke(X,Y+P*0.13f,X,Y+P*0.85f);
    Stroke(X-P*0.53f,Y+P*0.85f,X+P*0.53f,Y+P*0.85f);
    break;
   case 4: // Frostbound Reach: six-rayed glacial star.
    for (int32 I=0;I<6;++I) {
     const float A=PI*float(I)/3.f;
     Stroke(X,Y,X+FMath::Cos(A)*P,Y+FMath::Sin(A)*P);
    }
    break;
   default: // Eclipse Wastes: split moon over a horizon.
    Stroke(X-P,Y+P*0.44f,X+P,Y+P*0.44f);
    Stroke(X-P*0.76f,Y-P*0.44f,X,Y-P);
    Stroke(X,Y-P,X+P*0.76f,Y-P*0.44f);
    Stroke(X-P*0.76f,Y-P*0.44f,X-P*0.25f,Y+P*0.20f);
    Stroke(X+P*0.76f,Y-P*0.44f,X+P*0.25f,Y+P*0.20f);
    break;
  }
 };
 // Five faction crests in the same order as the real save-backed
 // Reputation ledger. A purely decorative identity, never a reputation award.
 const auto DrawFactionCrest = [this](float X,float Y,float R,int32 Faction,
                                      const FLinearColor& Ink) {
  if (!Canvas || Faction<0 || Faction>=5 || !FMath::IsFinite(X)
      || !FMath::IsFinite(Y) || !FMath::IsFinite(R)
      || R<5.f || R>21.f) return;
  const auto Stroke=[this,&Ink](float A,float B,float C,float D) {
   Canvas->K2_DrawLine(FVector2D(A,B),FVector2D(C,D),1.7f,Ink);
  };
  const float P=R*0.72f;
  DrawRect(FLinearColor(0.07f,0.10f,0.15f,0.93f),
    X-R,Y-R,2.f*R,2.f*R);
  // Heraldic escutcheon behind the existing faction-specific engraving.
  Stroke(X-R,Y-R,X+R,Y-R);
  Stroke(X-R,Y-R,X-R,Y+R*0.38f);
  Stroke(X+R,Y-R,X+R,Y+R*0.38f);
  Stroke(X-R,Y+R*0.38f,X,Y+R);
  Stroke(X+R,Y+R*0.38f,X,Y+R);
  switch(Faction) {
   case 0: // Wanderers: converging roads / wayfinder.
    Stroke(X-P,Y+P,X,Y-P);
    Stroke(X+P,Y+P,X,Y-P);
    Stroke(X-P*0.38f,Y+P*0.25f,X+P*0.38f,Y+P*0.25f);
    Stroke(X,Y-P,X,Y-P*0.45f);
    break;
   case 1: // Verdant Circle: three branches and a seed.
    Stroke(X,Y+P,X,Y-P);
    Stroke(X,Y-P*0.25f,X-P*0.83f,Y-P*0.76f);
    Stroke(X,Y+P*0.15f,X+P*0.83f,Y-P*0.46f);
    Stroke(X-P*0.80f,Y+P*0.66f,X+P*0.80f,Y+P*0.66f);
    break;
   case 2: // Stone Hearth: protective mountain and centered flame.
    Stroke(X-P,Y+P*0.45f,X-P*0.32f,Y-P);
    Stroke(X-P*0.32f,Y-P,X+P*0.15f,Y+P*0.06f);
    Stroke(X+P*0.15f,Y+P*0.06f,X+P*0.42f,Y-P*0.51f);
    Stroke(X+P*0.42f,Y-P*0.51f,X+P,Y+P*0.45f);
    Stroke(X-P,Y+P*0.45f,X+P,Y+P*0.45f);
    break;
   case 3: // Moon Coven: opposing lunar blades.
    Stroke(X-P*0.72f,Y-P,X-P*0.13f,Y);
    Stroke(X-P*0.13f,Y,X-P*0.72f,Y+P);
    Stroke(X+P*0.72f,Y-P,X+P*0.13f,Y);
    Stroke(X+P*0.13f,Y,X+P*0.72f,Y+P);
    Stroke(X-P*0.28f,Y,X+P*0.28f,Y);
    break;
   default: // Ashen Clans: three pronged forge fire.
    Stroke(X,Y-P,X-P*0.65f,Y+P);
    Stroke(X,Y-P,X+P*0.65f,Y+P);
    Stroke(X-P*0.65f,Y+P,X+P*0.65f,Y+P);
    Stroke(X-P*0.35f,Y-P*0.35f,X,Y+P*0.35f);
    Stroke(X+P*0.35f,Y-P*0.35f,X,Y+P*0.35f);
    break;
  }
 };
 // High-contrast rail marks the focused choice independently of text color.
 // Eight original accessibility/graphics symbols in the actual option order.
 const auto DrawOptionGlyph=[this](float X,float Y,int32 Option,const FLinearColor& Ink) {
  if (!Canvas || Option<0 || Option>=MoonfallPerformance::OptionCount || !FMath::IsFinite(X) || !FMath::IsFinite(Y))return;
  const auto S=[this,X,Y,&Ink](float A,float B,float C,float D) {
   DrawLine(X+A*7.f,Y+B*7.f,X+C*7.f,Y+D*7.f,Ink,1.3f);
  };
  switch(Option) {
   case 0: // Resolution: screen
    S(-.85f,-.6f,.85f,-.6f); S(.85f,-.6f,.85f,.5f); S(.85f,.5f,-.85f,.5f);
    S(-.85f,.5f,-.85f,-.6f); S(0,.5f,0,.85f); S(-.4f,.85f,.4f,.85f); break;
   case 1: // Render scale: expanding corners
    S(-.8f,0,-.8f,-.8f); S(-.8f,-.8f,0,-.8f);
    S(.8f,0,.8f,.8f); S(.8f,.8f,0,.8f); S(-.8f,-.8f,.8f,.8f); break;
   case 2: // Quality: faceted jewel
    S(0,-.9f,.85f,-.25f); S(.85f,-.25f,0,.9f); S(0,.9f,-.85f,-.25f);
    S(-.85f,-.25f,0,-.9f); S(-.85f,-.25f,.85f,-.25f); break;
   case 3: // Frame generation: paired chevrons
    S(-.85f,-.65f,-.1f,0); S(-.1f,0,-.85f,.65f);
    S(.05f,-.65f,.8f,0); S(.8f,0,.05f,.65f); break;
   case 4: // Reduced motion: still waves
    S(-.9f,-.45f,.9f,-.45f); S(-.9f,0,.9f,0); S(-.9f,.45f,.9f,.45f); break;
   case 5: // Combat text: letter T
    S(-.85f,-.65f,.85f,-.65f); S(0,-.65f,0,.8f);
    S(-.35f,.8f,.35f,.8f); break;
   case 6: // Boss alerts: warning triangle
    S(0,-.85f,.9f,.7f); S(.9f,.7f,-.9f,.7f); S(-.9f,.7f,0,-.85f);
    S(0,-.35f,0,.15f); S(0,.4f,0,.45f); break;
   case 8: // FPS cap: gauge
    S(-.85f,.5f,-.65f,-.4f);S(-.65f,-.4f,0,-.8f);S(0,-.8f,.65f,-.4f);S(.65f,-.4f,.85f,.5f);S(0,.35f,.45f,-.35f);break;
   case 9: // Camera field of view: expanding view cone
    S(-.8f,-.7f,.8f,-.7f);S(-.8f,-.7f,0,.8f);S(.8f,-.7f,0,.8f);S(-.35f,.15f,.35f,.15f);break;
   case 10: // Camera shoulder: offset viewpoint
    S(-.8f,-.6f,.8f,-.6f);S(-.8f,.6f,.8f,.6f);S(0,-.8f,0,.8f);S(-.7f,0,-.2f,0);S(.2f,0,.7f,0);break;
   case 11: // Dynamic FOV: expanding view
    S(-.85f,-.65f,-.25f,0);S(-.25f,0,-.85f,.65f);S(.85f,-.65f,.25f,0);S(.25f,0,.85f,.65f);break;
   default: // Display mode: window
    S(-.85f,-.8f,.85f,-.8f); S(.85f,-.8f,.85f,.8f);
    S(.85f,.8f,-.85f,.8f); S(-.85f,.8f,-.85f,-.8f);
    S(-.85f,-.35f,.85f,-.35f); break;
  }
 };
 const auto DrawSelectionRail = [this](float L,float T,float H) {
  if (!FMath::IsFinite(L)||!FMath::IsFinite(T)||!FMath::IsFinite(H)
      || H <= 0.f) return;
  DrawRect(FLinearColor(1.f,0.80f,0.37f,0.98f),L,T,4.f,H);
 };
 // A single cursor query serves every native Canvas menu. The hover
 // indicator is visual only and uses the EXISTING click geometry.
 float PanelPointerX=-1.f,PanelPointerY=-1.f;
 const APlayerController* PanelPC=Cast<APlayerController>(Hero->GetController());
 const bool bPanelPointerVisible=PanelPC && PanelPC->bShowMouseCursor
   && PanelPC->GetMousePosition(PanelPointerX,PanelPointerY)
   && FMath::IsFinite(PanelPointerX) && FMath::IsFinite(PanelPointerY);
 const auto DrawHoverFrame = [this,bPanelPointerVisible,PanelPointerX,PanelPointerY](
     float X,float Y,float W,float H) {
  if (!bPanelPointerVisible || !FMath::IsFinite(X) || !FMath::IsFinite(Y)
      || !FMath::IsFinite(W) || !FMath::IsFinite(H)
      || W <= 0.f || H <= 0.f || PanelPointerX < X || PanelPointerX > X+W
      || PanelPointerY < Y || PanelPointerY > Y+H) return;
  // Constant four rects, no animation, no pointer capture, no input binding.
  const FLinearColor Focus(0.97f,0.80f,0.43f,0.98f);
  DrawRect(Focus,X,Y,W,2.f);
  DrawRect(Focus,X,Y+H-2.f,W,2.f);
  DrawRect(Focus,X,Y,2.f,H);
  DrawRect(Focus,X+W-2.f,Y,2.f,H);
 };
 if (Hero->bTalentWebOpen) {
  // Original 141-node classless tree. Shared, deterministic layout is used
  // by mouse and keyboard/controller input; nothing pauses the live world.
  const auto P=MoonfallTalentWeb::ForViewport(Canvas->SizeX,Canvas->SizeY,
      Hero->TalentWebFirstTier);
  if (!P.Valid) {
   DrawText(TEXT("TALENTS | Enlarge window | K / ESC: close"),
       FLinearColor(0.90f,0.83f,0.70f),12.f,14.f,nullptr,0.8f);
   DrawLiveMenuHitCue();
   return;
  }
  const float TalentScale=P.Scale;
  const auto TalentRect=[this,TalentScale](const FLinearColor& Ink,float X,float Y,float W,float H){
   this->DrawRect(Ink,X*TalentScale,Y*TalentScale,W*TalentScale,H*TalentScale);
  };
  const auto TalentText=[this,TalentScale](const FString& Label,const FLinearColor& Ink,float X,float Y,UFont* Font,float Size){
   this->DrawText(Label,Ink,X*TalentScale,Y*TalentScale,Font,Size*TalentScale);
  };
  const auto TalentLine=[this,TalentScale](float X1,float Y1,float X2,float Y2,const FLinearColor& Ink,float Thickness){
   this->DrawLine(X1*TalentScale,Y1*TalentScale,X2*TalentScale,Y2*TalentScale,Ink,Thickness*TalentScale);
  };
  const auto TalentHover=[&DrawHoverFrame,TalentScale](float X,float Y,float W,float H){
   DrawHoverFrame(X*TalentScale,Y*TalentScale,W*TalentScale,H*TalentScale);
  };
  const auto TalentChrome=[&DrawModalChrome,TalentScale](float X,float Y,float W,float H,const FLinearColor& Ink){
   DrawModalChrome(X*TalentScale,Y*TalentScale,W*TalentScale,H*TalentScale,Ink);
  };
  const auto TalentSigil=[&DrawMoonfallSigil,TalentScale](float X,float Y,float R,const FLinearColor& Ink,int32 Kind){
   DrawMoonfallSigil(X*TalentScale,Y*TalentScale,R*TalentScale,Ink,Kind);
  };
  const auto TalentRail=[&TalentRect,&DrawSelectionRail,TalentScale](float X,float Y,float H){
   if(TalentScale==1.f)DrawSelectionRail(X,Y,H);
   else TalentRect(FLinearColor(1.f,0.80f,0.37f,0.98f),X,Y,4.f,H);
  };
  const float L=float(P.Panel.X),T=float(P.Panel.Y),W=float(P.Panel.W),H=float(P.Panel.H);
  const int Branch=FMath::Clamp(Hero->TalentWebBranch,0,2);
  const int Points=Hero->GetAvailableTalentPoints();
  const bool FullRanks=true; // fixed-size rank ledger validated by save loader
  TalentRect(FLinearColor(0.035f,0.032f,0.065f,0.97f),L,T,W,H);
  TalentRect(FLinearColor(0.53f,0.34f,0.74f,1.f),L,T,W,5.f);
  TalentChrome(L,T,W,H,FLinearColor(0.57f,0.37f,0.73f,0.98f));
  if (W>=420.f) TalentSigil(L+W-65.f,T+25.f,10.f,FLinearColor(0.87f,0.69f,0.98f),3);
  TalentText(TEXT("MOONFALL | CONSTELLATION WEB"),
      FLinearColor(0.95f,0.86f,0.99f),L+20.f,T+14.f,nullptr,
      P.ToLogical(Canvas->SizeX)<850.f ? 0.92f : 1.20f);
  TalentText(FString::Printf(TEXT("LEVEL %d  |  TALENT POINTS: %d"),
      Hero->Level,Points),FLinearColor(0.88f,0.85f,0.71f),
      L+20.f,T+87.f,nullptr,0.82f);
  const auto Close=MoonfallTalentWeb::CloseRect(P);
  TalentRect(FLinearColor(0.36f,0.17f,0.23f,0.95f),
      float(Close.X),float(Close.Y),float(Close.W),float(Close.H));
  TalentHover(float(Close.X),float(Close.Y),float(Close.W),float(Close.H));
  TalentText(TEXT("X"),FLinearColor::White,float(Close.X+9),float(Close.Y+5),nullptr,0.84f);
  static const TCHAR* BranchNames[3]={TEXT("MIGHT"),TEXT("AGILITY"),TEXT("ARCANA")};
  static const FLinearColor BranchColors[3]={
    FLinearColor(0.83f,0.38f,0.38f),FLinearColor(0.38f,0.74f,0.60f),
    FLinearColor(0.63f,0.44f,0.91f)};
  for(int B=0;B<3;++B) {
   const auto Tab=MoonfallTalentWeb::BranchTab(P,B);
   TalentRect(B==Branch?BranchColors[B]:FLinearColor(0.13f,0.12f,0.19f,0.94f),
      float(Tab.X),float(Tab.Y),float(Tab.W),float(Tab.H));
   if (B==Branch) TalentRail(float(Tab.X),float(Tab.Y),float(Tab.H));
   if (Tab.W>=115) TalentSigil(float(Tab.X+Tab.W-13),
     float(Tab.Y+Tab.H/2),7.f,BranchColors[B],B);
   TalentHover(float(Tab.X),float(Tab.Y),float(Tab.W),float(Tab.H));
   TalentText(FString(BranchNames[B]),B==Branch?FLinearColor::Black:FLinearColor::White,
       float(Tab.X+13.f),float(Tab.Y+6.f),nullptr,0.86f);
  }
  for(int Col=0;Col<P.VisibleTiers;++Col) {
   TalentText(FString::Printf(TEXT("TIER %d"),P.FirstTier+Col),
       FLinearColor(0.65f,0.63f,0.76f),
       float(L+22.0+Col*(P.TileWidth+12.0)),T+108.f,nullptr,0.67f);
  }
  // Draw dependency connections beneath the nodes. Off-screen predecessors
  // remain locked by the canonical prerequisite rule; no phantom edges.
  for(int I=0;I<MoonfallTalents::NodeCount;++I) {
   if(MoonfallTalentWeb::BranchOf(I)!=Branch)continue;
   const auto Dest=MoonfallTalentWeb::NodeRect(P,I,Branch);
   if(Dest.W<=0)continue;
   const auto& N=MoonfallTalents::Nodes[I];
   const int Parents[2]={N.RequiresA,N.RequiresB};
   for(const int Parent:Parents) {
    const auto Source=MoonfallTalentWeb::NodeRect(P,Parent,Branch);
    if(Source.W<=0)continue;
    TalentLine(float(Source.X+Source.W),float(Source.Y+Source.H/2),
        float(Dest.X),float(Dest.Y+Dest.H/2),
        FLinearColor(0.53f,0.43f,0.68f,0.72f),1.4f);
   }
  }
  // Six original engraved stat runes. Fixed-cost, static Canvas artwork.
  const auto DrawTalentRune=[&TalentLine](float X,float Y,MoonfallTalents::Stat Stat,
                                   const FLinearColor& Ink) {
   const auto S=[&TalentLine,X,Y,&Ink](float A,float B,float C,float D) {
    TalentLine(X+A*7.f,Y+B*7.f,X+C*7.f,Y+D*7.f,Ink,1.35f);
   };
   S(0,-1,1,0); S(1,0,0,1); S(0,1,-1,0); S(-1,0,0,-1);
   switch (Stat) {
    case MoonfallTalents::Stat::Health: // Heart
     S(-.65f,-.2f,-.35f,-.55f); S(-.35f,-.55f,0,-.25f);
     S(0,-.25f,.35f,-.55f); S(.35f,-.55f,.65f,-.2f);
     S(.65f,-.2f,0,.65f); S(0,.65f,-.65f,-.2f); break;
    case MoonfallTalents::Stat::Mana: // Lunar droplet
     S(0,-.65f,.5f,.15f); S(.5f,.15f,0,.65f);
     S(0,.65f,-.5f,.15f); S(-.5f,.15f,0,-.65f); break;
    case MoonfallTalents::Stat::Stamina: // Lightning
     S(.25f,-.7f,-.45f,.03f); S(-.45f,.03f,.35f,.03f);
     S(.35f,.03f,-.25f,.7f); break;
    case MoonfallTalents::Stat::MeleeDamage: // Blade
     S(-.45f,.65f,.45f,-.65f); S(.45f,-.65f,.55f,-.22f);
     S(-.4f,.05f,.2f,.45f); break;
    case MoonfallTalents::Stat::RangedDamage: // Arrow
     S(-.5f,.5f,.55f,-.55f); S(.05f,-.55f,.55f,-.55f);
     S(.55f,-.55f,.55f,-.05f); break;
    case MoonfallTalents::Stat::MagicDamage: // Four-point star
     S(0,-.65f,0,.65f); S(-.65f,0,.65f,0);
     S(-.4f,-.4f,.4f,.4f); S(-.4f,.4f,.4f,-.4f); break;
    default: break;
   }
  };
  for(int I=0;I<MoonfallTalents::NodeCount;++I) {
   if(MoonfallTalentWeb::BranchOf(I)!=Branch)continue;
   const auto NodeRect=MoonfallTalentWeb::NodeRect(P,I,Branch);
   if(NodeRect.W<=0)continue;
   const auto& Node=MoonfallTalents::Nodes[I];
   const int Rank=FullRanks?Hero->GetTalentRank(I):0;
   const bool LevelOK=Hero->Level>=Node.MinLevel;
   const bool ParentsOK=(Node.RequiresA<0 || (FullRanks && Hero->GetTalentRank(Node.RequiresA)>0))
     && (Node.RequiresB<0 || (FullRanks && Hero->GetTalentRank(Node.RequiresB)>0));
   const bool CanBuy=LevelOK && ParentsOK && Rank<Node.MaxRank && Points>0;
   const bool Selected=Hero->TalentWebSelected==I;
   const FLinearColor Fill=Selected?FLinearColor(0.42f,0.31f,0.64f,0.97f)
     : Rank>0?FLinearColor(0.17f,0.32f,0.27f,0.97f)
     : CanBuy?FLinearColor(0.19f,0.19f,0.31f,0.96f)
     : FLinearColor(0.095f,0.095f,0.125f,0.95f);
   TalentRect(Fill,float(NodeRect.X),float(NodeRect.Y),
      float(NodeRect.W),float(NodeRect.H));
   TalentRect(Selected?FLinearColor(0.96f,0.79f,0.40f):BranchColors[Branch],
      float(NodeRect.X),float(NodeRect.Y),4.f,float(NodeRect.H));
   // Reserve the lower-right corner for stat artwork, away from title and rank.
   if (NodeRect.W>=132 && NodeRect.H>=36) {
    const FLinearColor RuneInk=Selected?FLinearColor(0.98f,0.82f,0.43f)
       : Rank>0?FLinearColor(0.72f,0.94f,0.77f):BranchColors[Branch];
    DrawTalentRune(float(NodeRect.X+NodeRect.W-14),
      float(NodeRect.Y+NodeRect.H-12),Node.AffectedStat,RuneInk);
   }
   if (Selected) TalentHover(float(NodeRect.X),float(NodeRect.Y),
       float(NodeRect.W),float(NodeRect.H));
   const FString Name=FString(UTF8_TO_TCHAR(Node.Title)).Left(P.TileWidth<148?16:22);
   TalentText(Name,Selected?FLinearColor::White:FLinearColor(0.87f,0.86f,0.89f),
      float(NodeRect.X+9),float(NodeRect.Y+5),nullptr,
      P.TileWidth<148?0.65f:0.77f);
   TalentText(FString::Printf(TEXT("%d/%d | LV %d"),Rank,Node.MaxRank,Node.MinLevel),
      FLinearColor(0.72f,0.71f,0.79f),float(NodeRect.X+9),
      float(NodeRect.Y+NodeRect.H-20),nullptr,0.65f);
  }
  const int Chosen=FMath::Clamp(Hero->TalentWebSelected,0,MoonfallTalents::NodeCount-1);
  const auto& Selected=MoonfallTalents::Nodes[Chosen];
  const int CurrentRank=FullRanks?Hero->GetTalentRank(Chosen):0;
  // Always describe the selected effect before spending points. The stat
  // names come from the canonical 141-node catalog, never weapon artwork.
  const TCHAR* EffectName=TEXT("HEALTH");
  switch (Selected.AffectedStat) {
   case MoonfallTalents::Stat::Health: EffectName=TEXT("HEALTH"); break;
   case MoonfallTalents::Stat::Mana: EffectName=TEXT("MANA"); break;
   case MoonfallTalents::Stat::Stamina: EffectName=TEXT("STAMINA"); break;
   case MoonfallTalents::Stat::MeleeDamage: EffectName=TEXT("MELEE DAMAGE"); break;
   case MoonfallTalents::Stat::RangedDamage: EffectName=TEXT("RANGED SPELL"); break;
   case MoonfallTalents::Stat::MagicDamage: EffectName=TEXT("MAGIC DAMAGE"); break;
   default: break;
  }
  const double DisplayPerRank=Selected.AmountPerRank*(Selected.IsPercent?100.0:1.0);
  const FString Detail=Selected.AffectedStat==MoonfallTalents::Stat::MeleeDamage
     ? FString::Printf(TEXT("%s  |  MELEE DAMAGE +%.1f%%/RANK  |  RANK %d/%d"),
         UTF8_TO_TCHAR(Selected.Title),DisplayPerRank,CurrentRank,Selected.MaxRank)
     : FString::Printf(TEXT("%s  |  %s +%.1f%s/RANK  |  RANK %d/%d  |  LV %d"),
         UTF8_TO_TCHAR(Selected.Title),EffectName,DisplayPerRank,
         Selected.IsPercent?TEXT("%"):TEXT(""),CurrentRank,Selected.MaxRank,
         Selected.MinLevel);
  const FString BalancedDetail=Selected.AffectedStat==MoonfallTalents::Stat::RangedDamage
     ? FString::Printf(TEXT("%s | +%.1f%%/RANK at 9m+ | RANK %d/%d"),
         UTF8_TO_TCHAR(Selected.Title),DisplayPerRank*0.5,CurrentRank,Selected.MaxRank)
     : Selected.IsPercent?Detail+TEXT(" | RAW"):Detail;
  TalentText(BalancedDetail,FLinearColor(0.91f,0.83f,0.63f),
     L+20.f,T+H-117.f,nullptr,0.79f);
  const auto Path=MoonfallTalentWeb::PurchasePath(Chosen,[Hero](int I){return Hero->GetTalentRank(I);});
  FString PathText=TEXT("Talent route unavailable");
  if(Path.Valid){
   if(Path.Maxed)PathText=TEXT("MAX RANK");
   else if(Path.FirstMissing>=0){
    const FString First=FString(UTF8_TO_TCHAR(MoonfallTalents::Nodes[Path.FirstMissing].Title)).Left(22);
    PathText=FString::Printf(TEXT("Route: %d pts | LV %d | First: %s"),Path.PointsNeeded,Path.RequiredLevel,*First);
   }else if(Hero->Level<Path.RequiredLevel)PathText=FString::Printf(TEXT("Unlock at level %d | 1 point"),Path.RequiredLevel);
   else PathText=Points>0?TEXT("Next rank ready | 1 point"):TEXT("Next rank needs 1 talent point");
  }
  TalentText(PathText,FLinearColor(0.78f,0.88f,0.83f),L+20.f,T+H-91.f,nullptr,
     W<760.f?0.60f:0.76f);
  if(W>=760.f)TalentText(TEXT("Page: row | Home or End: tier | D-pad | Wheel"),
     FLinearColor(0.75f,0.74f,0.84f),L+W-330.f,T+87.f,nullptr,0.58f);
  const bool Arm=Hero->bTalentRespecArmed;
  TalentText(Arm?TEXT("Reset all talents? Enter/A: confirm   LT: cancel"):TEXT("K/ESC: close   Enter/A: spend   LT: reset"),
     FLinearColor(0.75f,0.74f,0.84f),L+20.f,T+H-69.f,nullptr,
     W<760.f?0.54f:0.69f);
  const auto Spend=MoonfallTalentWeb::SpendRect(P);
  const auto Respec=MoonfallTalentWeb::RespecRect(P);
  TalentRect(Arm?FLinearColor(0.56f,0.26f,0.18f,0.96f):FLinearColor(0.16f,0.36f,0.27f,0.98f),
      float(Spend.X),float(Spend.Y),float(Spend.W),float(Spend.H));
  TalentHover(float(Spend.X),float(Spend.Y),float(Spend.W),float(Spend.H));
  TalentText(Arm?TEXT("CONFIRM RESET"):TEXT("SPEND POINT"),FLinearColor::White,
      float(Spend.X+15),float(Spend.Y+6),nullptr,0.75f);
  TalentRect(Arm?FLinearColor(0.56f,0.26f,0.18f,0.96f)
      :FLinearColor(0.28f,0.18f,0.26f,0.96f),
      float(Respec.X),float(Respec.Y),float(Respec.W),float(Respec.H));
  TalentHover(float(Respec.X),float(Respec.Y),float(Respec.W),float(Respec.H));
  TalentText(Arm?TEXT("CANCEL"):TEXT("RESET TALENTS"),
      FLinearColor::White,float(Respec.X+13),float(Respec.Y+6),nullptr,0.75f);
  DrawLiveMenuHitCue();
  return;
 }
 // Native Canvas resident menu. Matching click bounds are in HeroPawn.
 if (const AMoonfallWorldNPC* Resident = Hero->FocusedResident.Get()) {
  const float InteractionRange = IsValid(Resident) && FMath::IsFinite(Resident->InteractRange)
      ? FMath::Clamp(Resident->InteractRange, 50.f, 400.f) : 0.f;
  if (Hero->Health > 0.f && IsValid(Resident) && InteractionRange > 0.f &&
      !Hero->GetActorLocation().ContainsNaN() &&
      !Resident->GetActorLocation().ContainsNaN() &&
      FVector::DistSquared(Hero->GetActorLocation(), Resident->GetActorLocation()) <=
          FMath::Square(InteractionRange)) {
   if (!Hero->HasResidentContextPointerSurface(Canvas->SizeX,Canvas->SizeY)) {
    DrawText(TEXT("NPC | Enlarge window | ESC / RMB: close"),
      FLinearColor(1.f,0.87f,0.70f),12.f,14.f,nullptr,0.72f);
    DrawLiveMenuHitCue();
    return;
   }
   const auto ResidentViewport=MoonfallMenuScale::Viewport(Canvas->SizeX,Canvas->SizeY);
   const float ResidentScale=ResidentViewport.Scale;
   const auto& PhysicalChrome=DrawModalChrome;
   const auto& PhysicalHover=DrawHoverFrame;
   const auto& PhysicalSigil=DrawMoonfallSigil;
   const auto& PhysicalCrest=DrawFactionCrest;
   const auto& PhysicalRail=DrawSelectionRail;
   const auto DrawRect=[this,ResidentScale](const FLinearColor& Ink,float X,float Y,float W,float H){
    this->DrawRect(Ink,X*ResidentScale,Y*ResidentScale,W*ResidentScale,H*ResidentScale);
   };
   const auto DrawText=[this,ResidentScale](const FString& Label,const FLinearColor& Ink,float X,float Y,UFont* Font,float Size){
    this->DrawText(Label,Ink,X*ResidentScale,Y*ResidentScale,Font,Size*ResidentScale);
   };
   const auto DrawModalChrome=[&](float X,float Y,float W,float H,const FLinearColor& Ink){
    PhysicalChrome(X*ResidentScale,Y*ResidentScale,W*ResidentScale,H*ResidentScale,Ink);
   };
   const auto DrawHoverFrame=[&](float X,float Y,float W,float H){
    PhysicalHover(X*ResidentScale,Y*ResidentScale,W*ResidentScale,H*ResidentScale);
   };
   const auto DrawMoonfallSigil=[&](float X,float Y,float R,const FLinearColor& Ink,int32 Kind){
    PhysicalSigil(X*ResidentScale,Y*ResidentScale,R*ResidentScale,Ink,Kind);
   };
   const auto DrawFactionCrest=[&](float X,float Y,float R,int32 Faction,const FLinearColor& Ink){
    PhysicalCrest(X*ResidentScale,Y*ResidentScale,R*ResidentScale,Faction,Ink);
   };
   const auto DrawSelectionRail=[&](float X,float Y,float H){
    if(ResidentScale==1.f)PhysicalRail(X,Y,H);
    else DrawRect(FLinearColor(1.f,0.80f,0.37f,0.98f),X,Y,4.f,H);
   };
   const float W = FMath::Min(490.f, FMath::Max(260.f, ResidentViewport.Width - 24.f));
   const float H = Hero->GetResidentContextPanelHeight(ResidentViewport.Height);
   const float L = (ResidentViewport.Width - W) * 0.5f, T = (ResidentViewport.Height - H) * 0.5f;
   DrawRect(FLinearColor(0.025f, 0.028f, 0.07f, 0.96f), L, T, W, H);
   DrawRect(FLinearColor(0.42f, 0.28f, 0.68f, 0.90f), L, T, W, 5.f);
   DrawModalChrome(L,T,W,H,FLinearColor(0.55f,0.38f,0.70f,0.98f));
   if (W>=420.f) DrawMoonfallSigil(L+W-65.f,T+25.f,10.f,FLinearColor(0.85f,0.73f,0.98f),0);
   // Standard close X in every interactive Moonfall panel.
   const float NpcCloseX = L + W - 42.f;
   DrawRect(FLinearColor(0.37f,0.16f,0.22f,0.96f), NpcCloseX, T + 12.f, 28.f, 28.f);
   DrawHoverFrame(NpcCloseX,T+12.f,28.f,28.f);
   DrawText(TEXT("X"), FLinearColor::White, NpcCloseX + 9.f, T + 16.f, nullptr, 0.9f);
   // One unique heraldic marker for social interaction, never a replacement
   // of the NPC portrait or the authored Z/Nyra character art.
   const int32 ResidentFactionArt =
     Resident->FactionId == FName(TEXT("Wanderers")) ? 0
     : Resident->FactionId == FName(TEXT("VerdantCircle")) ? 1
     : Resident->FactionId == FName(TEXT("StoneHearth")) ? 2
     : Resident->FactionId == FName(TEXT("MoonCoven")) ? 3
     : Resident->FactionId == FName(TEXT("AshenClans")) ? 4 : INDEX_NONE;
   if (W>=390.f) {
    if (ResidentFactionArt!=INDEX_NONE)
     DrawFactionCrest(L+W-67.f,T+75.f,10.f,ResidentFactionArt,
       FLinearColor(0.81f,0.64f,0.94f));
    else DrawMoonfallSigil(L+W-67.f,T+75.f,10.f,
       FLinearColor(0.81f,0.64f,0.94f),2);
   }
   DrawText(Resident->DisplayName.ToString(), FLinearColor::White,
     L + 18.f, T + 16.f, nullptr, ResidentViewport.Width < 900.f ? 0.95f : 1.25f);
   // Keep absolute values visible in both the choice list and confirmation.
   // Use the same bounded values as the consequence previews below.
   if(Hero->bResidentMoralMenu){
    DrawText(FString::Printf(TEXT("Morality %+d | Trust %+d"),
      MoonfallWorldPolicy::ClampAlignment(Hero->GetMoralityAlignment()),
      Hero->GetResidentBond(Resident->ResidentId)),FLinearColor(0.70f,0.83f,0.98f),
      L+18.f,T+53.f,nullptr,W<440.f?0.76f:0.90f);
   } else if (!(MoonfallOceanCrafting::ValidRecipe(Hero->OceanRecipePage) &&
       Resident->ActorHasTag(FName(TEXT("MoonfallIslandPreview"))) &&
       Resident->ResidentId==FName(TEXT("MoonwatchTrader"))))
   DrawText(FString::Printf(TEXT("%s  |  %s  |  Trust %d"),
     *Resident->GetRaceName(), *Resident->GetSocialDisposition(Hero),
     Resident->GetBondWithHero(Hero)), FLinearColor(0.70f,0.83f,0.98f),
     L + 18.f, T + 53.f, nullptr, 0.90f);
   // Story-only, designer-placed residents must not advertise an unfinishable
   // quest. Firstlight and Crossroads known IDs keep their saveable contracts.
   const bool bNoContract = Resident->bAmbientVisitor ||
       !Hero->SupportsResidentContract(Resident->ResidentId);
   const int32 Quest = Resident->bAmbientVisitor ? 2
       : bNoContract ? 2 : Hero->GetResidentQuestState(Resident->ResidentId);
   const int32 ContractCost=bNoContract?0:Resident->GetContractSalvageCost();
   const auto QuestReward=MoonfallQuestXP::Preview(ContractCost,Hero->Level,
       Hero->Experience,Hero->ExperienceToNextLevel);
   const bool bQuestRewardVisible=!bNoContract && Quest<2 && !Hero->bResidentMoralMenu && !Hero->bResidentCompanionMenu && !Hero->bResidentMerchantMenu;
   const auto* IslandPreview=GetWorld()?GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>():nullptr;
   const bool bIslandTrader=IsValid(IslandPreview) && Resident->ActorHasTag(FName(TEXT("MoonfallIslandPreview")))
       && Resident->ResidentId==FName(TEXT("MoonwatchTrader"));
   const FString QuestAction = bIslandTrader
       ? FString::Printf(TEXT("Buy breath tonic (%d credits)"),IslandPreview->GetIslandTonicPrice())
       : bNoContract ? TEXT("No contract")
     : Quest == 0 ? TEXT("Accept contract")
     : Quest == 1 ? (Hero->Salvage<ContractCost ? TEXT("Need salvage") : TEXT("Turn in salvage")) : TEXT("Completed");
   FString Names[9] = { TEXT("Talk"),
     Quest == 1 && Hero->bResidentTurnInPending && Hero->GetWorld()
       && Hero->GetWorld()->GetTimeSeconds() <= Hero->ResidentTurnInConfirmUntil
       ? FString(TEXT("Confirm turn-in")) : QuestAction,
     TEXT("Close"), TEXT("Report deeds"), TEXT("Talents") };
   if(Hero->CanOfferResidentMoralChoice())Names[3]=TEXT("Moral decision");
   if(Hero->CanOpenCoinMerchant())Names[3]=!Hero->CanTradeNewMerchantStock()?TEXT("Recover sold items"):Resident->SocialRole==FName(TEXT("Merchant"))?TEXT("Trade equipment"):TEXT("Trade at family market");
   if(Hero->bResidentMerchantMenu){
    const int32 Mode=Hero->MerchantTradeMode;
    const FString Quote=Hero->GetMerchantTradeQuoteText();
    Names[0]=Mode==2?TEXT("Previous sold item"):Mode==1?TEXT("Previous stock item"):TEXT("Previous bag item");
    Names[1]=Mode==2?TEXT("Next sold item"):Mode==1?TEXT("Next stock item"):TEXT("Next bag item");
    Names[2]=FString::Printf(TEXT("%s%s | %s"),Hero->IsMerchantConfirmationCurrent()?TEXT("Confirm "):TEXT(""),Mode==0?TEXT("Sell"):Mode==1?TEXT("Buy"):TEXT("Buy back"),*Quote);
    Names[3]=Mode==0?TEXT("Switch to buy"):Mode==1?TEXT("Switch to buyback"):TEXT("Switch to sell");
    Names[4]=TEXT("Back");
    Names[5]=Hero->GetBagUpgradeText();
    Names[6]=TEXT("Storage vault");
    if(!Hero->CanTradeNewMerchantStock()){
     Names[3]=TEXT("Buyback only");Names[5]=TEXT("Market closed");Names[6]=TEXT("Market closed");
    }
    if(Mode==0){Names[0]=TEXT("Prev item");Names[1]=TEXT("Next item");Names[7]=TEXT("Previous 25 bag items");Names[8]=TEXT("Next 25 bag items");
     if(W<420.f){Names[7]=TEXT("Prev 25");Names[8]=TEXT("Next 25");}}
    if(Hero->bResidentVaultMenu){
     Names[0]=TEXT("Previous item");Names[1]=TEXT("Next item");
     Names[2]=Hero->CanTransferVaultItem()?FString::Printf(TEXT("%s%s"),Hero->IsVaultConfirmationCurrent()?TEXT("Confirm "):TEXT(""),Hero->bVaultWithdraw?TEXT("Withdraw"):TEXT("Deposit")):Hero->GetVaultTransferStatusText();
     Names[3]=Hero->bVaultWithdraw?TEXT("Browse bag"):TEXT("Browse vault");Names[4]=TEXT("Back to merchant");
     Names[5]=TEXT("Previous 25 items");Names[6]=TEXT("Next 25 items");
    }
   }
   const int32 RecipePage=bIslandTrader?Hero->OceanRecipePage:-1;
   const bool bRecipeDetail=MoonfallOceanCrafting::ValidRecipe(RecipePage);
   const auto DetailQuote=bRecipeDetail?IslandPreview->GetOceanRecipeQuote(RecipePage):MoonfallOceanCrafting::FQuote{};
   const bool bWorkshopCombatLocked=bIslandTrader&&RecipePage!=-1&&Hero->IsRecentlyInCombatForAmbientAI();
   const bool bRecipeReady=DetailQuote.Ready()&&!bWorkshopCombatLocked;
   const bool bProvisionRow=bRecipeDetail&&MoonfallOceanCrafting::MealYield(RecipePage)>0;
   const auto ProvisionState=bProvisionRow?MoonfallOceanCrafting::CanEatProvision(IslandPreview->GetProvisions(),Hero->Health,Hero->MaxHealth,bWorkshopCombatLocked):MoonfallOceanCrafting::ProvisionReadiness::Invalid;
   const int32 DetailSuggestedQuantity=bRecipeReady&&MoonfallOceanCrafting::Generated(RecipePage)?IslandPreview->GetOceanRecommendedQuantity(RecipePage,DetailQuote):0;
   const bool bFormulaBrowser=RecipePage==-3;
   const bool bFormulaLearned=bFormulaBrowser&&IslandPreview->IsOceanRecipeLearned(Hero->OceanGeneratedRecipe);
   const auto FormulaQuote=bFormulaLearned?IslandPreview->GetOceanRecipeQuote(Hero->OceanGeneratedRecipe):MoonfallOceanCrafting::FQuote{};
   const int32 SuggestedQuantity=bFormulaLearned?IslandPreview->GetOceanRecommendedQuantity(Hero->OceanGeneratedRecipe,FormulaQuote):0;
   const TCHAR* RecipeNames[]={TEXT("Water-breathing tonic"),TEXT("Tidebound accessory"),TEXT("Tidebound footwear"),TEXT("Moonkelp bait"),TEXT("Moonfish provisions"),TEXT("Tidebound leg armor"),TEXT("Pearl fishing tackle"),TEXT("Coral master tackle"),TEXT("Pearl infusion"),TEXT("Salted moonfish feast"),TEXT("Abyssal bait"),TEXT("Master angler bait")};
   static_assert(UE_ARRAY_COUNT(RecipeNames)==MoonfallOceanCrafting::RecipeCount,"Workshop recipe labels match catalog");
   static_assert(UE_ARRAY_COUNT(Names)>=MoonfallOceanCrafting::RecipeListRows,"Workshop rows fit resident menu");
   const auto FormulaName=[](int32 Id){
    const TCHAR* Family[]={TEXT("Cooking feast"),TEXT("Alchemy infusion"),TEXT("Smithing tackle"),TEXT("Fishing bait"),TEXT("Herbalist supplies"),TEXT("Mining supplies"),TEXT("Gathering supplies")};
    const int32 F=MoonfallOceanCrafting::FormulaFamily(Id);
    return F>=0?FString::Printf(TEXT("%s #%d"),Family[F],MoonfallOceanCrafting::FormulaVariant(Id)+1):FString(TEXT("Invalid formula"));
   };
   if(bIslandTrader){
    Names[3]=TEXT("Crafting workshop");Names[5]=TEXT("Learned workshop formulas");
    Names[4]=IslandPreview->GetRegionalDeliveryGuidance(true);
    if(RecipePage==-3){
     Names[0]=!bFormulaLearned?TEXT("Select learned formula"):bWorkshopCombatLocked?FString(TEXT("Inspect | combat")):FormulaQuote.Ready()
       ?FString::Printf(TEXT("Inspect | x%d / +%d output"),SuggestedQuantity,SuggestedQuantity*FormulaQuote.OutputPerCraft)
       :FString(TEXT("Inspect | not ready"));Names[1]=FString::Printf(TEXT("Recently learned (%d)"),MoonfallProfessionProgress::CountBits(IslandPreview->GetRecentLearnedTreasureMask(MoonfallOceanCrafting::FormulaFamily(Hero->OceanGeneratedRecipe))));Names[2]=FString::Printf(TEXT("Learned treasure (%d)"),MoonfallProfessionProgress::CountBits(MoonfallOceanCrafting::LearnedTreasureMask(MoonfallOceanCrafting::FormulaFamily(Hero->OceanGeneratedRecipe),MoonfallProfessionProgress::RecipeRankLimit(IslandPreview->GetDiscoveredProfessionRecipes()),IslandPreview->GetFormulaDiscoveryMask())));
     Names[3]=TEXT("Previous same profession");Names[4]=TEXT("Next same profession");
     const int32 TrainingTarget=IslandPreview->GetOceanTrainingTarget(Hero->OceanGeneratedRecipe);
     Names[5]=TrainingTarget>0?FString::Printf(IslandPreview->IsOceanMasteryTrainingTarget(Hero->OceanGeneratedRecipe)?TEXT("Mastery | %d actions left"):IslandPreview->IsOceanTrainingBankedTarget(Hero->OceanGeneratedRecipe)?TEXT("Bank %d actions"):TEXT("Rank | %d actions left"),TrainingTarget):FString(TEXT("Find best ready batch"));const int32 NextTierRecipe=MoonfallOceanCrafting::BrowseTierPosition(Hero->OceanGeneratedRecipe,MoonfallProfessionProgress::RecipeRankLimit(IslandPreview->GetDiscoveredProfessionRecipes()),IslandPreview->GetFormulaDiscoveryMask());Names[6]=NextTierRecipe>=0?FString::Printf(TEXT("Jump to learned rank %d | %d"),MoonfallOceanCrafting::FormulaRank(NextTierRecipe),
      MoonfallOceanCrafting::LearnedTierCount(MoonfallOceanCrafting::FormulaFamily(NextTierRecipe),MoonfallOceanCrafting::FormulaRank(NextTierRecipe),IslandPreview->GetFormulaDiscoveryMask())):FString(TEXT("No other learned rank"));Names[7]=TEXT("Next profession");Names[8]=TEXT("Back to merchant");
    }else if(RecipePage==-2){
     using namespace MoonfallOceanCrafting;
     for(int32 Row=0;Row<RecipesPerPage;++Row){
      const int32 I=IslandPreview->LearnedOceanRecipeAt(Hero->OceanRecipeListPage*RecipesPerPage+Row);
      if(I<0){Names[Row]=TEXT("--");continue;}
      const auto RowQuote=IslandPreview->GetOceanRecipeQuote(I);
      Names[Row]=FString::Printf(TEXT("%s | %s"),RecipeNames[I],bWorkshopCombatLocked?TEXT("Combat"):RowQuote.Ready()?TEXT("Ready"):*IslandPreview->GetOceanRecipeBlocker(I,RowQuote,Hero->HasRegionalWaypoint()?Hero->RegionalWaypoint:-2));
     }
     Names[RecipesPerPage]=Hero->OceanRecipeListPage>0?TEXT("Previous recipes"):TEXT("Previous | unavailable");
     Names[RecipesPerPage+1]=Hero->OceanRecipeListPage+1<IslandPreview->LearnedOceanPageCount()?TEXT("Next recipes"):TEXT("Next | unavailable");
     Names[RecipesPerPage+2]=TEXT("Back to merchant");
    } else if(bRecipeDetail){
     Names[0]=bWorkshopCombatLocked?FString(TEXT("Cannot craft in combat")):bRecipeReady?FString(TEXT("Craft / Upgrade")):IslandPreview->GetOceanRecipeBlocker(RecipePage,DetailQuote,Hero->HasRegionalWaypoint()?Hero->RegionalWaypoint:-2);
     if(DetailSuggestedQuantity==1)Names[0]+=TEXT(" | suggested");
     Names[1]=TEXT("Back to recipes");
     Names[2]=TEXT("Close");
     if(bProvisionRow){
      using MoonfallOceanCrafting::ProvisionReadiness;
      Names[3]=ProvisionState==ProvisionReadiness::Ready?FString::Printf(TEXT("Eat provision (+%d%% HP) | %d"),IslandPreview->GetProvisionHealPercent(),IslandPreview->GetProvisions()):
       ProvisionState==ProvisionReadiness::Combat?TEXT("Eat | combat"):ProvisionState==ProvisionReadiness::Empty?TEXT("Eat | no provisions"):ProvisionState==ProvisionReadiness::FullHealth?TEXT("Eat | health full"):TEXT("Eat | unavailable");
     }
     if(MoonfallOceanCrafting::BatchRecipe(RecipePage)) {
      const auto& Quote=DetailQuote;
      for(int32 Row=MoonfallOceanCrafting::FirstBatchRow(RecipePage);Row<MoonfallOceanCrafting::DetailRowCount(RecipePage);++Row){
       const int32 Count=MoonfallOceanCrafting::BatchQuantityForRow(RecipePage,Row);
       const int32 Limit=MoonfallOceanCrafting::EmptyStorageBatchLimit(RecipePage);
       Names[Row]=Count>Limit?FString::Printf(TEXT("x%d | max x%d"),Count,Limit):
           bWorkshopCombatLocked?FString::Printf(TEXT("Craft x%d | combat"),Count):Count<=Quote.Available?FString::Printf(TEXT("Craft x%d | +%d%s"),Count,Count*Quote.OutputPerCraft,
           MoonfallOceanCrafting::BaitYield(RecipePage)>0?TEXT(" bait"):TEXT(" output")):
           FString::Printf(TEXT("Craft x%d | unavailable"),Count);
       if(Count==DetailSuggestedQuantity)Names[Row]+=TEXT(" | suggested");
      }
     }
    }
   }
   FString MoralReview,MoralTransition;
   if(Hero->bResidentMoralMenu){
    using namespace MoonfallWorldPolicy;
    static const TCHAR* Labels[]={TEXT("Give supplies"),TEXT("Decline"),TEXT("Threaten"),TEXT("Emergency aid"),TEXT("Community relief")};
    static_assert(UE_ARRAY_COUNT(Labels)==ResidentMoralDecisionCount,"Moral menu labels");
    const int32 Current=ClampAlignment(Hero->GetMoralityAlignment());
    const int32 Bond=Hero->GetResidentBond(Resident->ResidentId);
    const int32 Rep=Hero->GetFactionReputation(Resident->FactionId);
    for(int32 Row=0;Row<ResidentMoralDecisionCount;++Row){
     const auto Decision=ResidentMoralDecisionFor(Row);
     const int32 Delta=AlignmentAfterChoice(Current,Decision.Outcome,true,false)-Current;
     const int32 BondDelta=ResidentMoralBondAfter(Bond,Row)-Bond;
     const int32 RepDelta=ResidentMoralFactionAfter(Rep,Row)-Rep;
     Names[Row]=Decision.Cost>0?FString::Printf(TEXT("%s: %d%s | M%+d B%+d F%+d"),Labels[Row],Decision.Cost,Hero->Salvage<Decision.Cost?TEXT(" (short)"):TEXT(""),Delta,BondDelta,RepDelta):
       FString::Printf(TEXT("%s | M%+d B%+d F%+d"),Labels[Row],Delta,BondDelta,RepDelta);
    }
    Names[ResidentMoralDecisionCount]=TEXT("Back");
    if(ValidResidentMoralDecision(Hero->PendingResidentMoralChoice)){
     const int32 Pending=Hero->PendingResidentMoralChoice;
     MoralReview=Names[Pending];
     const int32 After=AlignmentAfterChoice(Current,ResidentMoralDecisionFor(Pending).Outcome,true,false);
     const auto Transition=PreviewAlignmentTransition(Current,After);
     if(Transition.RankChanged){
      MoralTransition=FString::Printf(TEXT("%s > %s"),MoralityRankLabel(RankForAlignment(Current)),MoralityRankLabel(RankForAlignment(After)));
      if(Transition.WingsLost)MoralTransition+=TEXT(" -Wings");
      if(Transition.CrownLost)MoralTransition+=TEXT(" -Crown");
      if(Transition.WingsGained)MoralTransition+=TEXT(" +Wings");
      if(Transition.CrownGained)MoralTransition+=TEXT(" +Crown");
     }
     if(After!=Current&&W>=550.f)
      MoralReview+=FString::Printf(TEXT(" | %+d"),After);
     Names[0]=Hero->Salvage<ResidentMoralDecisionFor(Pending).Cost?TEXT("Need more salvage"):TEXT("Confirm permanent decision");
     Names[1]=TEXT("Return to choices");
    }
   }
   for(int32 Row=0;Row<Hero->GetResidentContextRowCount()&&Row<UE_ARRAY_COUNT(Names);++Row){
    const FString TreatyLabel=Hero->GetDiplomaticChoiceText(Row);
    if(!TreatyLabel.IsEmpty())Names[Row]=TreatyLabel;
   }
   if(Resident->bAmbientVisitor){
    const auto* Mode=GetWorld()?GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>():nullptr;
    if(IsValid(Mode)){
     if(Mode->CanOfferSupplyEscort(Resident))Names[3]=TEXT("Escort supply trader");
     else if(Mode->IsSupplyEscortActive(Resident))Names[3]=TEXT("Escort underway");
    }
   }
   // Mouse hover and gamepad selection share row geometry.
   float CursorX = -1.f, CursorY = -1.f;
   bool bCursorInMenu = false;
   if (const APlayerController* PC = Cast<APlayerController>(Hero->GetController()))
    bCursorInMenu = PC->bShowMouseCursor && PC->GetMousePosition(CursorX, CursorY)
       && FMath::IsFinite(CursorX) && FMath::IsFinite(CursorY);
   CursorX=ResidentViewport.ToLogical(CursorX);CursorY=ResidentViewport.ToLogical(CursorY);
   const float Pitch=Hero->GetResidentContextRowPitch(H);
   for (int32 Row = 0; Row < Hero->GetResidentContextRowCount(); ++Row) {
    const FBox2D Bounds=Hero->GetResidentContextActionBounds(Row,W,H);
    const float X=L+Bounds.Min.X,Y=T+Bounds.Min.Y;
    const float ActionW=Bounds.Max.X-Bounds.Min.X,ActionH=Bounds.Max.Y-Bounds.Min.Y;
    const bool bHover=bCursorInMenu&&Bounds.IsInsideOrOn(FVector2D(CursorX-L,CursorY-T));
    DrawRect((bHover || Row == Hero->ResidentContextSelection)
        ? FLinearColor(0.24f,0.22f,0.43f,0.98f)
        : FLinearColor(0.10f,0.10f,0.18f,0.94f), X, Y, ActionW, ActionH);
    if (Row == Hero->ResidentContextSelection)
     DrawSelectionRail(X,Y,ActionH);
    DrawHoverFrame(X,Y,ActionW,ActionH);
    const int32 BatchOption=bRecipeDetail?MoonfallOceanCrafting::BatchQuantityForRow(RecipePage,Row):0;
    DrawText(Names[Row], (bFormulaBrowser&&Row==0&&!bFormulaLearned) || (bProvisionRow&&Row==3&&ProvisionState!=MoonfallOceanCrafting::ProvisionReadiness::Ready) || (bRecipeDetail && ((Row==0 && !bRecipeReady)||(BatchOption>0&&(bWorkshopCombatLocked||BatchOption>DetailQuote.Available)))) || (!Hero->bResidentMoralMenu && !Hero->bResidentCompanionMenu && !Hero->bResidentMerchantMenu && Row == 1 && !bIslandTrader && (Resident->bAmbientVisitor || Quest == 2))
        ? FLinearColor(0.64f,0.66f,0.72f) : FLinearColor::White,
        X + 11.f, Y + 4.f, nullptr, ActionW<225.f?0.62f:Pitch<40.f?0.75f:1.f);
   }
   const FString ContractStatus = bNoContract ? TEXT("None")
     : Quest == 0 ? TEXT("Available")
     : Quest == 1 ? TEXT("Active") : TEXT("Completed");
   const FString ContextStatus=bIslandTrader ? FString::Printf(TEXT("Credits %d | Tonics %d/3 | Rep %d"),IslandPreview->GetIslandCredits(),IslandPreview->GetBreathingTonicCharges(),IslandPreview->GetIslandReputation())
     : FString::Printf(TEXT("Contract: %s  |  Faction %s"),*ContractStatus,*Resident->FactionId.ToString());
   FString DisplayContext=ContextStatus;
   if(Hero->bResidentMerchantMenu)DisplayContext=Hero->bResidentVaultMenu?Hero->GetVaultSelectionText():Hero->GetMerchantTradeItemText();
   if(RecipePage==-2) DisplayContext=FString::Printf(TEXT("WORKSHOP | Recipes %d/%d"),Hero->OceanRecipeListPage+1,IslandPreview->LearnedOceanPageCount());
   if(RecipePage==-3){
    DisplayContext=TEXT("Learned formulas");
    if(bFormulaLearned){
     DisplayContext=FormulaName(Hero->OceanGeneratedRecipe)+FString::Printf(TEXT(" | Rank %d"),MoonfallOceanCrafting::FormulaRank(Hero->OceanGeneratedRecipe));
     const FString Discovery=IslandPreview->GetFormulaDiscoveryLabel(Hero->OceanGeneratedRecipe);
     if(!Discovery.IsEmpty())DisplayContext+=TEXT(" | ")+Discovery;
     const FString Advancement=IslandPreview->GetOceanAdvancementSummary(Hero->OceanGeneratedRecipe);
     if(!Advancement.IsEmpty())DisplayContext+=TEXT(" | ")+Advancement;
    }
   }
   if(bRecipeDetail) DisplayContext=FString::Printf(TEXT("%s | %s"),MoonfallOceanCrafting::Generated(RecipePage)?*FormulaName(RecipePage):RecipeNames[RecipePage],bRecipeReady?TEXT("READY"):TEXT("UNAVAILABLE"));
   if(Hero->bResidentMoralMenu)DisplayContext=MoralReview.IsEmpty()?FString::Printf(TEXT("Salvage %d | M / Bond / Faction"),Hero->Salvage):MoralTransition.IsEmpty()?TEXT("REVIEW | This decision is permanent"):FString::Printf(TEXT("Permanent | %s"),*MoralTransition);
   const bool bShowLocalWelfare=!bNoContract&&!bIslandTrader&&!Resident->bAmbientVisitor
      &&Resident->bUsePersonalityRoutines&&!Hero->bResidentMoralMenu&&!Hero->bResidentMerchantMenu
      &&!Hero->bResidentCompanionMenu&&DisplayContext==ContextStatus;
   if(bShowLocalWelfare){
    using MoonfallWorldPolicy::SettlementWelfare;
    const TCHAR* WelfareLabel=TEXT("Stable");
    switch(MoonfallWorldPolicy::WelfareForDeeds(Resident->LocalWelfareScore)){
     case SettlementWelfare::Distressed:WelfareLabel=TEXT("Distressed");break;
     case SettlementWelfare::Strained:WelfareLabel=TEXT("Strained");break;
     case SettlementWelfare::Recovering:WelfareLabel=TEXT("Recovering");break;
     case SettlementWelfare::Thriving:WelfareLabel=TEXT("Thriving");break;
     default:break;
    }
    DisplayContext=W>=580.f?DisplayContext+FString::Printf(TEXT(" | Local: %s"),WelfareLabel)
      :FString::Printf(TEXT("Contract: %s | Local: %s"),*ContractStatus,WelfareLabel);
   }
   DrawText(DisplayContext,
     FLinearColor(0.83f,0.81f,0.94f), L + 18.f, T + 77.f, nullptr, (Hero->bResidentMoralMenu||bShowLocalWelfare)&&W<440.f?0.60f:0.76f);
   const FString VoiceStatus=Hero->GetResidentVoiceStatus();
   if(!VoiceStatus.IsEmpty()){
    using namespace MoonfallVoiceDialogue;
    DrawRect(FLinearColor(0.08f,0.18f,0.24f,0.96f),L+ButtonLeft,T+ButtonTop,ButtonWidth,ButtonHeight);
    DrawHoverFrame(L+ButtonLeft,T+ButtonTop,ButtonWidth,ButtonHeight);
    DrawText(VoiceStatus,FLinearColor(0.65f,0.92f,0.96f),L+18.f,T+38.f,nullptr,0.66f);
    DrawRect(FLinearColor(0.08f,0.18f,0.24f,0.96f),L+TextButtonLeft,T+ButtonTop,TextButtonWidth,ButtonHeight);
    DrawHoverFrame(L+TextButtonLeft,T+ButtonTop,TextButtonWidth,ButtonHeight);
    DrawText(TEXT("CHAT"),FLinearColor(0.65f,0.92f,0.96f),L+TextButtonLeft+3.f,T+38.f,nullptr,0.65f);
   }
   if(H>=337.f+53.f*(Hero->GetResidentContextVisualRowCount()-3)){
    if(Hero->bResidentMoralMenu)DrawText(FString::Printf(TEXT("Available salvage: %d"),Hero->Salvage),FLinearColor(0.76f,0.87f,0.68f),L+18.f,T+H-58.f,nullptr,0.72f);
    else if(Hero->bResidentMerchantMenu)DrawCurrencyStrip(L+18.f,T+H-58.f,W-36.f,24.f,W<440.f?0.72f:0.86f,FString(),false,ResidentScale);
    else DrawText(bIslandTrader ? FString::Printf(TEXT("Materials %d | Fish %d | Loan gear only"),IslandPreview->GetAvailableOceanMaterials(),IslandPreview->GetAvailableOceanFish()) : Resident->bAmbientVisitor
       ? TEXT("Road encounter  |  Talk to hear their story")
       : bNoContract ? TEXT("Talk to hear this resident's story")
       : FString::Printf(TEXT("Salvage: %d / %d"),
           Hero->Salvage, Resident->GetContractSalvageCost()),
       FLinearColor(0.76f,0.87f,0.68f), L + 18.f, T + H - 58.f, nullptr, 0.86f);
   }
   if (bRecipeDetail) {
    FString Reagents;
    const TCHAR* ReagentNames[]={TEXT("Kelp"),TEXT("Pearl"),TEXT("Coral"),TEXT("Salt")};
    const unsigned Mask=MoonfallOceanCrafting::MaterialMask(RecipePage);
    for(int32 I=0;I<4;++I)if(Mask&(1u<<I))Reagents+=FString::Printf(TEXT("%s%s %d/%d"),Reagents.IsEmpty()?TEXT(""):TEXT(" | "),ReagentNames[I],IslandPreview->GetOceanMaterialStock(I),MoonfallOceanCrafting::MaterialCost(RecipePage,I));
    if(MoonfallOceanCrafting::NeedsFish(RecipePage))Reagents+=FString::Printf(TEXT(" | Fish %d/1"),IslandPreview->GetAvailableOceanFish());
    const TCHAR* Ranks[]={TEXT("Common"),TEXT("Uncommon"),TEXT("Rare"),TEXT("Epic"),TEXT("Emerald"),TEXT("Legendary")};
    const int32 Piece=MoonfallOceanCrafting::ArmorPiece(RecipePage);
    const int32 Rank=Piece>=0?IslandPreview->GetGrottoGearRarity(Piece):-1;
    const FString Output=MoonfallOceanCrafting::FieldFormula(RecipePage)?FString::Printf(TEXT("Field supplies %d/20 | +%d | up to -%ds"),IslandPreview->GetFieldKitStock(MoonfallOceanCrafting::FieldType(RecipePage)),MoonfallOceanCrafting::FieldYield(RecipePage),15+int(MoonfallOceanGathering::SpecialistKitBonus(IslandPreview->GetEffectiveProfessionActions(MoonfallOceanCrafting::ProfessionTrack(RecipePage)),MoonfallOceanCrafting::FieldType(RecipePage)<2))):MoonfallOceanCrafting::MealYield(RecipePage)>0?FString::Printf(TEXT("Provisions %d/5 | craft +%d"),IslandPreview->GetProvisions(),MoonfallOceanCrafting::MealYield(RecipePage)):MoonfallOceanCrafting::BaitYield(RecipePage)>0?FString::Printf(TEXT("Bait %d/20 | craft +%d"),IslandPreview->GetFishingBaitCount(),MoonfallOceanCrafting::BaitYield(RecipePage)):MoonfallOceanCrafting::TonicYield(RecipePage)>0?FString::Printf(TEXT("Tonics %d/3 | +%d | %ds"),IslandPreview->GetBreathingTonicCharges(),MoonfallOceanCrafting::TonicYield(RecipePage),IslandPreview->GetTonicDurationSeconds()):
      Rank<1||Rank>5?FString(TEXT("Requires Tidebound loan gear")):
      Rank==5?FString(TEXT("Maximum rarity reached")):
      FString::Printf(TEXT("%s -> %s"),Ranks[Rank],Ranks[Rank+1]);
    const auto& CraftQuote=DetailQuote;
    const int32 SelectedBatch=MoonfallOceanCrafting::BatchQuantityForRow(RecipePage,Hero->ResidentContextSelection);
    const int32 PreviewCount=SelectedBatch>0?SelectedBatch:Hero->ResidentContextSelection==0?1:0;
    const auto Batch=PreviewCount>0&&!bWorkshopCombatLocked?IslandPreview->GetOceanBatchPreview(RecipePage,PreviewCount,DetailQuote):MoonfallOceanCrafting::FBatchPreview{};
    if(SelectedBatch>0){
     const auto Need=IslandPreview->GetOceanBatchRequirements(RecipePage,SelectedBatch);
     Reagents=FString::Printf(TEXT("x%d:"),SelectedBatch);
     const TCHAR* MatNames[]={TEXT("kelp"),TEXT("pearl"),TEXT("coral"),TEXT("salt")};
     for(int I=0;I<4;++I)if(Need.Required[I]>0){
      Reagents+=FString::Printf(TEXT(" %d/%d %s"),IslandPreview->GetOceanMaterialStock(I),Need.Required[I],MatNames[I]);
     }
     if(Need.FishRequired>0){
      Reagents+=FString::Printf(TEXT(" %d/%d fish"),IslandPreview->GetAvailableOceanFish(),Need.FishRequired);
      if(Batch.Ready){
       const TCHAR* FishNames[]={TEXT("silverfin"),TEXT("eel"),TEXT("moonperch")};
       for(int I=0;I<3;++I)if(Batch.FishCost[I]>0)Reagents+=FString::Printf(TEXT(" %dx %s"),Batch.FishCost[I],FishNames[I]);
      }
     }
    }
    Reagents+=FString::Printf(TEXT(" | R%d/%d"),CraftQuote.Rank,CraftQuote.Required);
    FString NextBatchNote;
    if(Batch.Ready&&PreviewCount>0&&MoonfallOceanCrafting::BatchRecipe(RecipePage)){
     if(Batch.NextMissingSpace>0)NextBatchNote+=TEXT(" space");
     if(Batch.NextMissingFish)NextBatchNote+=TEXT(" fish");
     const TCHAR* NextNames[]={TEXT(" kelp"),TEXT(" pearl"),TEXT(" coral"),TEXT(" salt")};
     for(int I=0;I<4;++I)if(Batch.NextMissingMaterials&(1u<<I))NextBatchNote+=NextNames[I];
     if(!NextBatchNote.IsEmpty())NextBatchNote=TEXT(" | Next needs:")+NextBatchNote;
    }
    DrawText(Reagents,(!bWorkshopCombatLocked&&(SelectedBatch>0?Batch.Ready:bRecipeReady))?FLinearColor(0.45f,0.94f,0.60f):FLinearColor(0.95f,0.65f,0.38f),L+18.f,T+53.f,nullptr,W<440.f?0.72f:0.88f);
    if (!(Hero->GetWorld() && Hero->GetWorld()->GetTimeSeconds()<Hero->ResidentFeedbackUntil))
     DrawText(bWorkshopCombatLocked?FString(TEXT("Cannot craft in combat")):Batch.Ready&&PreviewCount>0&&MoonfallOceanCrafting::BatchRecipe(RecipePage)?FString::Printf(TEXT("Output +%d | Stock %d"),Batch.Output,Batch.ResultStock)+IslandPreview->GetOceanBatchMasteryPreview(RecipePage,Batch.ProfessionActions)+NextBatchNote:SelectedBatch>0?IslandPreview->GetOceanBatchBlocker(RecipePage,SelectedBatch,CraftQuote,Hero->HasRegionalWaypoint()?Hero->RegionalWaypoint:-2):Output,FLinearColor(0.85f,0.78f,0.98f),L+18.f,T+99.f,nullptr,0.72f);
   }
   if (Hero->GetWorld() && Hero->GetWorld()->GetTimeSeconds() < Hero->ResidentFeedbackUntil)
    DrawText(Hero->ResidentFeedbackMessage, FLinearColor(0.96f,0.78f,0.41f),
        L + 18.f, T + 99.f, nullptr, W<390.f?0.60f:0.72f);
   else if(!Hero->GetResidentVoiceCaption().IsEmpty()&&Hero->CanUseResidentVoice()){
    const int32 CaptionLimit=FMath::Max(20,FMath::FloorToInt((W-36.f)/7.f));
    const FString Caption=Hero->GetResidentVoiceCaption();
    DrawText(Caption.Len()>CaptionLimit?Caption.Left(CaptionLimit-3)+TEXT("..."):Caption,
      FLinearColor(0.65f,0.92f,0.96f),L+18.f,T+99.f,nullptr,0.72f);
   }
   else if(Hero->bResidentVaultMenu){
     DrawText(FString::Printf(TEXT("Bag %d/%d | Vault %d/%d"),Hero->InventoryItemCodes.Num(),Hero->BagCapacity,Hero->VaultItemCodes.Num(),MoonfallMoney::VaultMax),FLinearColor(0.85f,0.78f,0.98f),L+18.f,T+99.f,nullptr,W<390.f?0.60f:0.72f);
    }
    else if(Hero->bResidentMerchantMenu) {
    DrawText(Hero->GetMerchantTradeStatusText(),FLinearColor(0.85f,0.78f,0.98f),L+18.f,T+99.f,nullptr,W<390.f?0.60f:0.72f);
   }
   else if(Hero->bResidentMoralMenu){
    DrawText(MoralReview.IsEmpty()?FString(TEXT("Choose an outcome to review")):MoralReview,FLinearColor(0.96f,0.82f,0.58f),L+18.f,T+99.f,nullptr,W<440.f?0.60f:0.72f);
   }
   else if(bFormulaBrowser&&bFormulaLearned){
    FString Summary;
    if(Hero->ResidentContextSelection==6)Summary=IslandPreview->GetOceanMasterySummary(Hero->OceanGeneratedRecipe);
    else if(Hero->ResidentContextSelection==3||Hero->ResidentContextSelection==4){
     using namespace MoonfallOceanCrafting;
     const int Family=FormulaFamily(Hero->OceanGeneratedRecipe);
     const int Rank=MoonfallProfessionProgress::RecipeRankLimit(IslandPreview->GetDiscoveredProfessionRecipes());
     const unsigned Mask=IslandPreview->GetFormulaDiscoveryMask();
     const int Learned=LearnedFamilyCount(Family,Rank,Mask);
     const int Treasure=MoonfallProfessionProgress::CountBits(LearnedTreasureMask(Family,Rank,Mask));
     const int Position=LearnedFormulaPosition(Hero->OceanGeneratedRecipe,Rank,Mask);
     const int Tier=FormulaRank(Hero->OceanGeneratedRecipe);
     const int TierPosition=LearnedTierPosition(Hero->OceanGeneratedRecipe,Tier,Mask);
     const int TierCount=LearnedTierCount(Family,Tier,Mask);
     Summary=W>=540.f?FString::Printf(TEXT("Recipe %d/%d | R%d %d/%d | %d treasure"),Position,Learned,Tier,TierPosition,TierCount,Treasure):
      FString::Printf(TEXT("Recipe %d/%d | R%d %d/%d"),Position,Learned,Tier,TierPosition,TierCount);
    }
    else if(bWorkshopCombatLocked)Summary=TEXT("Cannot craft in combat");
    else if(!FormulaQuote.Ready())Summary=IslandPreview->GetOceanRecipeBlocker(Hero->OceanGeneratedRecipe,FormulaQuote,Hero->HasRegionalWaypoint()?Hero->RegionalWaypoint:-2);
    else{
     const auto Need=IslandPreview->GetOceanBatchRequirements(Hero->OceanGeneratedRecipe,SuggestedQuantity);
     const TCHAR* MatNames[]={TEXT("kelp"),TEXT("pearl"),TEXT("coral"),TEXT("salt")};
     Summary=FString::Printf(TEXT("x%d cost:"),SuggestedQuantity);
     for(int I=0;I<4;++I)if(Need.Required[I]>0)Summary+=FString::Printf(TEXT(" %d %s"),Need.Required[I],MatNames[I]);
     if(Need.FishRequired>0)Summary+=FString::Printf(TEXT(" %d fish"),Need.FishRequired);
    }
    DrawText(Summary,FormulaQuote.Ready()&&!bWorkshopCombatLocked?FLinearColor(0.45f,0.94f,0.60f):FLinearColor(0.95f,0.65f,0.38f),L+18.f,T+99.f,nullptr,W<440.f?0.60f:0.72f);
   }
   else if (bQuestRewardVisible&&!bRecipeDetail&&!bFormulaBrowser) {
    FString RewardLabel=FString::Printf(TEXT("%d salvage | +%d XP"),ContractCost,QuestReward.RewardXP);
    if (Hero->Level==100) RewardLabel=FString::Printf(TEXT("%d salvage | MAX LEVEL"),ContractCost);
    else if (QuestReward.LevelsGained>0) RewardLabel+=FString::Printf(TEXT(" | Lv %d"),QuestReward.FinalLevel);
    RewardLabel+=FString::Printf(TEXT(" | +%lldc"),static_cast<long long>(MoonfallMoney::ContractCredit(ContractCost,Hero->Level,Hero->WalletCopper)));
    if (W>=480.f) RewardLabel+=FString::Printf(TEXT(" | %s"),UTF8_TO_TCHAR(MoonfallQuestXP::RankName(ContractCost)));
    DrawText(RewardLabel, FLinearColor(0.85f,0.78f,0.98f),L+18.f,T+99.f,nullptr,W<390.f?0.65f:0.76f);
   }
   if(H>=337.f+53.f*(Hero->GetResidentContextVisualRowCount()-3)) DrawText(TEXT("Click choice  |  D-pad up/down + A  |  Esc / RMB: close"),
       FLinearColor(0.80f,0.79f,0.92f), L + 18.f, T + H - 31.f, nullptr,
       ResidentViewport.Width < 850.f ? 0.65f : 0.78f);
   DrawLiveMenuHitCue();
   return;
  }
 }
 if (Hero->bAtlasOpen) {
  const auto AtlasViewport=MoonfallMenuScale::Viewport(Canvas->SizeX,Canvas->SizeY);
  const float AtlasScale=AtlasViewport.Scale;
  const auto& PhysicalChrome=DrawModalChrome;
  const auto& PhysicalHover=DrawHoverFrame;
  const auto& PhysicalSigil=DrawMoonfallSigil;
  const auto& PhysicalRegionEmblem=DrawRegionEmblem;
  const auto DrawRect=[this,AtlasScale](const FLinearColor& Ink,float X,float Y,float W,float H){
   this->DrawRect(Ink,X*AtlasScale,Y*AtlasScale,W*AtlasScale,H*AtlasScale);
  };
  const auto DrawText=[this,AtlasScale](const FString& Label,const FLinearColor& Ink,float X,float Y,UFont* Font,float Size){
   this->DrawText(Label,Ink,X*AtlasScale,Y*AtlasScale,Font,Size*AtlasScale);
  };
  const auto DrawLine=[this,AtlasScale](float X1,float Y1,float X2,float Y2,const FLinearColor& Ink,float Thickness){
   this->DrawLine(X1*AtlasScale,Y1*AtlasScale,X2*AtlasScale,Y2*AtlasScale,Ink,Thickness*AtlasScale);
  };
  const auto DrawModalChrome=[&](float X,float Y,float W,float H,const FLinearColor& Ink){
   PhysicalChrome(X*AtlasScale,Y*AtlasScale,W*AtlasScale,H*AtlasScale,Ink);
  };
  const auto DrawHoverFrame=[&](float X,float Y,float W,float H){
   PhysicalHover(X*AtlasScale,Y*AtlasScale,W*AtlasScale,H*AtlasScale);
  };
  const auto DrawMoonfallSigil=[&](float X,float Y,float R,const FLinearColor& Ink,int32 Kind){
   PhysicalSigil(X*AtlasScale,Y*AtlasScale,R*AtlasScale,Ink,Kind);
  };
  const auto DrawRegionEmblem=[&](float X,float Y,float R,int32 Region,const FLinearColor& Ink){
   PhysicalRegionEmblem(X*AtlasScale,Y*AtlasScale,R*AtlasScale,Region,Ink);
  };
  // Graceful fallback on tiny windows instead of negative panel dimensions.
  if (AtlasViewport.Width < 300.f || AtlasViewport.Height < 240.f) {
   DrawText(TEXT("ATLAS | Enlarge window | J / ESC: close"),
       FLinearColor(0.91f, 0.84f, 0.68f), 12.f, 14.f, nullptr, 0.75f);
   DrawLiveMenuHitCue();
   return;
  }
  if(!Hero->bQuestLogOpen && Hero->HasWaterProfessionsPage()) {
   const auto* Preview=GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>();
   if(IsValid(Preview)) {
    const float W=FMath::Min(900.f,AtlasViewport.Width-24.f),H=FMath::Min(650.f,AtlasViewport.Height-24.f);
    const float L=(AtlasViewport.Width-W)*.5f,T=(AtlasViewport.Height-H)*.5f;
    DrawRect(FLinearColor(.045f,.055f,.075f,.98f),L,T,W,H);
    DrawModalChrome(L,T,W,H,FLinearColor(.55f,.46f,.30f,.98f));
    DrawText(TEXT("NORTHERN WATERS | DISCOVERY ATLAS"),FLinearColor(.95f,.82f,.58f),L+12,T+12,nullptr,W<480?.65f:1.f);
    DrawRect(FLinearColor(.37f,.16f,.22f),L+W-42,T+12,28,28);
    DrawText(TEXT("X"),FLinearColor::White,L+W-33,T+16,nullptr,.9f);
    DrawText(FString::Printf(TEXT("%d/9 visited | %d/9 mastered | %d/9 delivered"),Preview->GetRegionalVisited(),Preview->GetRegionalCompleted(),Preview->GetRegionalContractCount()),
     FLinearColor::White,L+12,T+40,nullptr,W<480?.55f:.72f);
    const int32 Origin=Hero->GetCurrentRegionalWaterProvince();
    const int32 Goal=Hero->HasRegionalWaypoint()?Hero->RegionalWaypoint:-1;
    const auto Route=MoonfallRegionalAtlas::KnownRoute(Origin,Goal,Hero->RegionalWaypointAvailable);
    FVector2D Nodes[MoonfallNorth::ZoneCount];
    for(int I=0;I<MoonfallNorth::ZoneCount;++I) {
     const auto R=MoonfallRegionalAtlas::Node(I,W,H);
     Nodes[I]=FVector2D(L+R.X+R.W*.5f,T+R.Y+11.f);
    }
    for(int I=0;I<MoonfallNorth::ZoneCount;++I)
     for(int J=I+1;J<MoonfallNorth::ZoneCount;++J)
      if(MoonfallNorth::Linked(I,J)&&Preview->HasVisitedRegionalWater(I)&&Preview->HasVisitedRegionalWater(J))
       {
        const bool OnRoute=MoonfallRegionalAtlas::RouteEdge(Route,I,J);
        Canvas->K2_DrawLine(Nodes[I]*AtlasScale,Nodes[J]*AtlasScale,(OnRoute?3.f:1.f)*AtlasScale,
         OnRoute?FLinearColor(.95f,.78f,.35f):FLinearColor(.40f,.45f,.52f,.7f));
       }
    const TCHAR* Names[]={TEXT("Shiverwake"),TEXT("Wolfsong"),TEXT("Palehorn"),TEXT("Gravewind"),TEXT("Verdant Rift"),TEXT("Skyshard"),TEXT("Sunken Crown"),TEXT("Starveil"),TEXT("Nightspire")};
    for(int I=0;I<MoonfallNorth::ZoneCount;++I) {
     const int N=Preview->GetRegionalMilestones(I);
     const bool Visited=Preview->HasVisitedRegionalWater(I);
     const FLinearColor Ink=N==3?FLinearColor(.94f,.78f,.34f):Visited?FLinearColor(.36f,.85f,.65f):FLinearColor(.55f,.59f,.65f);
     const float X=Nodes[I].X,Y=Nodes[I].Y;
     const auto R=MoonfallRegionalAtlas::Node(I,W,H);
     const bool Available=(Hero->RegionalWaypointAvailable&(1u<<I))!=0;
     DrawRect(Hero->RegionalWaypoint==I?FLinearColor(.19f,.32f,.44f):FLinearColor(.08f,.12f,.18f,.99f),L+R.X,T+R.Y,R.W,R.H);
     if(Available) DrawHoverFrame(L+R.X,T+R.Y,R.W,R.H);
     if(Hero->RegionalWaypoint==I) DrawRect(FLinearColor(.95f,.78f,.35f),L+R.X,T+R.Y,3,R.H);
     DrawText(FString::Printf(TEXT("%s %d/3%s"),Names[I],N,I==Origin?TEXT(" *"):TEXT("")),Ink,X-W*.22f+5,Y-8,nullptr,W<480?.55f:.8f);
     // Fixed V/F/G positions: a fishing milestone never masquerades as a visit.
     const unsigned Milestones=Preview->GetRegionalMilestoneBits(I);
     const TCHAR* Symbols[]={TEXT("V"),TEXT("F"),TEXT("G"),TEXT("D")};
     for(int K=0;K<4;++K) {
      const bool Done=K==3?Preview->HasDeliveredRegionalContract(I):(Milestones&(1u<<K))!=0;
      DrawText(Done?FString::Printf(TEXT("%s+"),Symbols[K]):FString(Symbols[K]),Done?FLinearColor(.48f,.93f,.66f):FLinearColor(.52f,.55f,.61f),
          X-32.f+K*18.f,Y+3.f,nullptr,.48f);
     }
    }
    if(Goal>=0&&H>=360.f){
     const FString Supply=Preview->GetRegionalResourceForecast(Goal,W<620.f);
     if(!Supply.IsEmpty())DrawText(Supply,FLinearColor(.65f,.85f,.76f),L+12,T+H-58,nullptr,W<620.f?.48f:.64f);
    }
    if(Goal>=0&&H>=320.f){
     const unsigned M=Preview->GetRegionalMilestoneBits(Goal);
     FString Detail=FString::Printf(TEXT("%s | "),Names[Goal]);
     if(Route.Length>1)Detail+=FString::Printf(TEXT("%d links | "),Route.Length-1);
     else if(Route.Length==1)Detail+=TEXT("Here | ");
     else Detail+=TEXT("Waypoint | ");
     if(Preview->HasDeliveredRegionalContract(Goal))Detail+=TEXT("Delivered");
     else if((M&7u)==7u)Detail+=TEXT("Delivery supplies");
     else {if(!(M&1u))Detail+=TEXT("Visit ");if(!(M&2u))Detail+=TEXT("Fish ");if(!(M&4u))Detail+=TEXT("Gather");}
     DrawText(Detail,FLinearColor(.95f,.78f,.35f),L+12,T+H-40,nullptr,W<480?.55f:.72f);
    }
    DrawText(W<480?TEXT("V Visit  F Fish  G Gather  D Deliver | J/Esc"):
       TEXT("V Visit | F Fish | G Gather | D Deliver | Click/up-down: waypoint | J/Esc"),
       FLinearColor(.74f,.78f,.86f),L+12,T+H-21,nullptr,W<480?.49f:.68f);
    DrawLiveMenuHitCue();
    return;
   }
  }
  if(Hero->bQuestLogOpen) {
   namespace J=MoonfallQuestJournal;
   namespace W=MoonfallWorldQuest;
   const float Width=FMath::Min(900.f,AtlasViewport.Width-24.f);
   const float Height=FMath::Min(650.f,AtlasViewport.Height-24.f);
   const float Left=(AtlasViewport.Width-Width)*0.5f,Top=(AtlasViewport.Height-Height)*0.5f;
   if(Hero->bJourneyPageOpen){
    const float Scale=FMath::Clamp(Width/540.f,.50f,1.f);
    const auto& Progress=Hero->GetJourneyProgress();
    const unsigned Available=Hero->GetJourneyAvailableMask();
    DrawRect(FLinearColor(.045f,.043f,.049f,.98f),Left,Top,Width,Height);
    DrawModalChrome(Left,Top,Width,Height,FLinearColor(.55f,.46f,.30f,.98f));
    DrawText(TEXT("MOONFALL | JOURNEY REWARDS"),FLinearColor(.95f,.82f,.58f),Left+12,Top+12,nullptr,Scale);
    DrawRect(FLinearColor(.37f,.16f,.22f),Left+Width-42,Top+12,28,28);
    DrawText(TEXT("X"),FLinearColor::White,Left+Width-33,Top+16,nullptr,.9f);
    DrawText(FString::Printf(TEXT("Boss %u/12 | Sites %u/12 | Runes %u/12"),Progress.Counts[0],Progress.Counts[1],Progress.Counts[2]),FLinearColor::White,Left+12,Top+34,nullptr,Scale*.8f);
    const unsigned ReadyCount=((Available&1u)?1u:0u)+((Available&2u)?1u:0u)+((Available&4u)?1u:0u);
    DrawText(FString::Printf(TEXT("%u ready | Champs %d/6 | Relics %d/6 | Seals %d/6"),ReadyCount,MoonfallChampionLegacy::Count(Hero->GetLunarChampionWonMask()),MoonfallChampionLegacy::Count(Hero->GetLunarChampionPaidMask()),MoonfallChampionLegacy::Count(Hero->GetLunarSanctuarySealMask())),FLinearColor::White,Left+12,Top+49,nullptr,Scale*.75f);
    const TCHAR* Names[]={TEXT("Weapon"),TEXT("Chest"),TEXT("Trinket")};
    for(int I=0;I<9;++I){
     const auto R=MoonfallJourneyUI::Cell(Width,Height,I);
     const int M=I/3;
     const bool Ready=(Available&(1u<<M))!=0, Claimed=(Progress.Claimed&(1u<<M))!=0;
     const auto Ink=Ready?FLinearColor(.63f,.92f,.71f):FLinearColor(.7f,.73f,.78f);
     DrawRect(I==Hero->JourneyMenuSelection?FLinearColor(.31f,.26f,.38f):FLinearColor(.10f,.12f,.17f),Left+R.X,Top+R.Y,R.W,R.H);
     DrawHoverFrame(Left+R.X,Top+R.Y,R.W,R.H);
     DrawText(FString::Printf(TEXT("%u | %s"),MoonfallJourney::Thresholds[M],Names[I%3]),Ink,Left+R.X+4,Top+R.Y+1,nullptr,Scale*.75f);
     const int Code=Hero->GetJourneyRewardCode(M,I%3);
     const FString State=Claimed?FString(TEXT("CLAIMED")):Ready&&Code>0?FString::Printf(TEXT("READY T%d"),Code%1000):FString(TEXT("LOCKED"));
     DrawText(State,Ink,Left+R.X+4,Top+R.Y+15,nullptr,Scale*.68f);
    }
    const int Selection=FMath::Clamp(Hero->JourneyMenuSelection,0,8);
    const int PreviewCode=Hero->GetJourneyRewardCode(Selection/3,Selection%3);
    const TCHAR* RewardRarities[]={TEXT("Common"),TEXT("Uncommon"),TEXT("Rare"),TEXT("Epic"),TEXT("Emerald"),TEXT("Legendary")};
    const int WornCode=Hero->GetEquipmentSlotCode(Selection%3);
    const int PowerDelta=PreviewCode>0?Hero->GetItemPower(PreviewCode)-Hero->GetItemPower(WornCode):0;
    const unsigned Goal=MoonfallJourney::Thresholds[Selection/3];
    const unsigned Best=FMath::Max(Progress.Counts[0],FMath::Max(Progress.Counts[1],Progress.Counts[2]));
    const unsigned Remaining=Goal>Best?Goal-Best:0u;
    const FString Hint=PreviewCode>0?FString::Printf(TEXT("%s T%d | Power %+d | A/End"),RewardRarities[FMath::Clamp((PreviewCode/1000)%10,0,5)],PreviewCode%1000,PowerDelta):
       (Progress.Claimed&(1u<<(Selection/3)))?FString(TEXT("Milestone already claimed")):
       Remaining>0?FString::Printf(TEXT("%u more in your leading track"),Remaining):FString(TEXT("Reward unavailable"));
    DrawText(Hero->JourneyMenuFeedback.IsEmpty()?Hint:Hero->JourneyMenuFeedback,FLinearColor::White,Left+12,Top+174,nullptr,Scale*.68f);
    if(Height>=330.f){
     const int Seals=Hero->GetLunarSanctuarySealMask(),Paid=Hero->GetLunarChampionPaidMask();
     DrawText(MoonfallSanctuarySeal::MysteryComplete(Seals,Paid)?TEXT("THE SIXFOLD COVENANT | REVEALED"):TEXT("THE SIXFOLD COVENANT | RECOVERED INSCRIPTIONS"),
       FLinearColor(.85f,.72f,1.f),Left+12,Top+196,nullptr,Scale*.78f);
     if(MoonfallSanctuarySeal::MysteryComplete(Seals,Paid)){
      for(int I=0;I<3;++I)DrawText(UTF8_TO_TCHAR(MoonfallSanctuarySeal::Revelation(Seals,Paid,I)),
       FLinearColor::White,Left+12,Top+215+I*15,nullptr,Scale*.68f);
     }else if(Height>=390.f){
      int Row=0;
      for(int R=0;R<6;++R){
       const char* Line=MoonfallSanctuarySeal::Inscription(R,Seals);
       if(Line[0])DrawText(UTF8_TO_TCHAR(Line),FLinearColor::White,Left+12,Top+215+Row++*15,nullptr,Scale*.68f);
      }
     }
    }
    // Full-height Journey panels can show all six next steps without
    // displacing reward cells, earned inscriptions or the action buttons.
    if(Height>=480.f&&Width>=350.f&&Hero->IsCompanionPartyRestoreReady()){
     static const TCHAR* JourneyRegions[6]={TEXT("Ashen Wilds"),TEXT("Moonveil Forest"),TEXT("Hollow Depths"),
       TEXT("Iron Foundry"),TEXT("Frostbound Reach"),TEXT("Eclipse Wastes")};
     DrawText(TEXT("LUNAR RESTORATION"),FLinearColor(.85f,.72f,1.f),Left+12,Top+315,nullptr,Scale*.78f);
     for(int R=0;R<6;++R){
      bool bKnown=false;
      for(int D=0;D<5&&!bKnown;++D)bKnown=Hero->HasDiscoveredDungeon(R,D);
      for(int Y=0;Y<7&&!bKnown;++Y)for(int X=0;X<8&&!bKnown;++X)bKnown=Hero->HasExploredAtlasCell(R,X,Y);
      const auto Stage=MoonfallSanctuarySeal::Roadmap(R,Hero->Level,Hero->GetDefeatedDungeonBossCount(R),
        Hero->GetLunarChampionWonMask(),Hero->GetLunarChampionPaidMask(),Hero->GetLunarSanctuarySealMask(),bKnown);
      const FString Row=FString::Printf(TEXT("%s | %s"),JourneyRegions[R],UTF8_TO_TCHAR(MoonfallSanctuarySeal::RoadmapLabel(Stage)));
      const float RowScale=Scale*.68f;
      float TW=0.f,TH=0.f;
      GetTextSize(Row,TW,TH,nullptr,RowScale);
      const float Fit=TW>0.f?FMath::Min(RowScale,RowScale*(Width-24.f)/TW):RowScale;
      DrawText(Row,Stage==MoonfallSanctuarySeal::ERoadmapStage::Restored?FLinearColor(.63f,.92f,.71f):FLinearColor(.85f,.87f,.91f),
        Left+12,Top+333+R*16,nullptr,Fit);
     }
    }
    const auto T=MoonfallJourneyUI::Toggle(Width,Height);
    DrawRect(FLinearColor(.20f,.30f,.40f),Left+T.X,Top+T.Y,T.W,T.H);
    DrawHoverFrame(Left+T.X,Top+T.Y,T.W,T.H);
    DrawText(TEXT("QUESTS"),FLinearColor::White,Left+T.X+10,Top+T.Y+3,nullptr,.7f);
    const auto Claim=MoonfallJourneyUI::Claim(Width,Height);
    if(Claim.W>0){
     DrawRect(PreviewCode>0?FLinearColor(.18f,.37f,.26f):FLinearColor(.13f,.14f,.17f),Left+Claim.X,Top+Claim.Y,Claim.W,Claim.H);
     if(PreviewCode>0)DrawHoverFrame(Left+Claim.X,Top+Claim.Y,Claim.W,Claim.H);
     DrawText(TEXT("CLAIM"),PreviewCode>0?FLinearColor::White:FLinearColor::Gray,Left+Claim.X+12,Top+Claim.Y+3,nullptr,.7f);
    }
    DrawLiveMenuHitCue();
    return;
   }
   const auto Active=Hero->GetActiveQuestMask(),Tracked=Hero->GetTrackedQuestMask();
   const int Count=J::Count(Active),Rows=J::PageRows(AtlasViewport.Height);
   const int Selected=FMath::Clamp(Hero->QuestLogSelection,0,FMath::Max(0,Count-1));
   const int Start=J::PageStart(Selected,Rows);
   const float Scale=FMath::Clamp(Width/650.f,0.48f,1.f);
   DrawRect(FLinearColor(0.045f,0.043f,0.049f,0.98f),Left,Top,Width,Height);
   DrawModalChrome(Left,Top,Width,Height,FLinearColor(0.55f,0.46f,0.30f,0.98f));
   DrawText(TEXT("MOONFALL | QUEST LOG"),FLinearColor(0.95f,0.82f,0.58f),Left+18.f,Top+13.f,nullptr,Scale*1.15f);
   DrawRect(FLinearColor(0.37f,0.16f,0.22f),Left+Width-42.f,Top+12.f,28.f,28.f);
   DrawText(TEXT("X"),FLinearColor::White,Left+Width-33.f,Top+16.f,nullptr,0.9f);
   const int Accepted=J::CountContracts(Active);
   const int ActivePath=J::PathForAlignment(Hero->GetMoralityAlignment());
   const int Diplomatic=Hero->GetActiveDiplomaticQuest();
   const int PathQuests=(Active.Has(J::PathStart+ActivePath)?1:0)+(Diplomatic>=0?1:0);
   DrawText(FString::Printf(TEXT("%d/%d CONTRACTS | %d REGIONAL | %d PATH | %d/7 TRACKED"),
       Accepted,J::MaxActive,Count-Accepted-PathQuests,PathQuests,J::Count(Tracked)),
       FLinearColor(0.82f,0.9f,0.95f),Left+18.f,Top+36.f,nullptr,Scale*0.72f);
   DrawText(FString::Printf(TEXT("%s | PAGE %d/%d"),Hero->bManualQuestTracking?TEXT("MANUAL"):TEXT("AUTO"),
       Rows>0?Start/Rows+1:1,Rows>0?FMath::Max(1,(Count+Rows-1)/Rows):1),
       FLinearColor(0.82f,0.9f,0.95f),Left+18.f,Top+51.f,nullptr,Scale*0.68f);
   const auto Buttons=J::HeaderButtons(Width);
   if(Buttons.Width>0.f) {
    DrawRect(Hero->bManualQuestTracking?FLinearColor(0.20f,0.24f,0.30f):FLinearColor(0.20f,0.38f,0.28f),Left+Buttons.AutoX,Top+46.f,Buttons.Width,20.f);
    DrawHoverFrame(Left+Buttons.AutoX,Top+46.f,Buttons.Width,20.f);
    DrawText(Width>=480.f?TEXT("AUTO TRACK"):TEXT("AUTO"),FLinearColor::White,Left+Buttons.AutoX+7.f,Top+48.f,nullptr,0.65f);
    DrawRect(FLinearColor(0.20f,0.24f,0.30f),Left+Buttons.MapX,Top+46.f,Buttons.Width,20.f);
    DrawHoverFrame(Left+Buttons.MapX,Top+46.f,Buttons.Width,20.f);
    DrawText(TEXT("MAP"),FLinearColor::White,Left+Buttons.MapX+9.f,Top+48.f,nullptr,0.72f);
   }
   const bool bSlotsFull=J::Count(Tracked)>=J::MaxTracked;
   const bool bSelectedTracked=Tracked.Has(J::EntryAt(Active,Selected));
   DrawText(bSlotsFull&&!bSelectedTracked
       ? TEXT("7/7 TRACKED | Untrack another quest first | Home: auto")
       : TEXT("PgUp/PgDn or D-pad: row | LB/RB: page | A/End/click: track"),
       bSlotsFull&&!bSelectedTracked?FLinearColor(0.95f,0.78f,0.45f):FLinearColor(0.75f,0.79f,0.85f),
       Left+18.f,Top+67.f,nullptr,Scale*0.60f);
   if(Count==0) DrawText(TEXT("No active quests."),FLinearColor::White,Left+18.f,Top+93.f,nullptr,Scale);
   for(int Row=0;Row<Rows&&Start+Row<Count;++Row) {
    const int Id=J::EntryAt(Active,Start+Row);
    if(Id<0) continue;
    const bool bTracked=Tracked.Has(Id);
    const float Y=Top+88.f+Row*30.f;
    DrawRect(Start+Row==Selected?FLinearColor(0.22f,0.24f,0.32f):FLinearColor(0.09f,0.10f,0.15f),Left+12.f,Y,Width-24.f,28.f);
    DrawHoverFrame(Left+12.f,Y,Width-24.f,28.f);
    const FLinearColor Ink=bTracked?FLinearColor(0.52f,0.95f,0.68f):FLinearColor(0.85f,0.88f,0.92f);
    FString Title,Detail;
    if(Id<J::ResidentCount) {
     const auto& Entry=J::Residents[Id];
     Title=FString::Printf(TEXT("%s | %s"),UTF8_TO_TCHAR(Entry.Location),UTF8_TO_TCHAR(Entry.QuestTitle));
     const int Cost=J::Cost(Id);
     const auto Reward=MoonfallQuestXP::Preview(Cost,Hero->Level,Hero->Experience,Hero->ExperienceToNextLevel);
     const FString RewardLabel=Hero->Level>=100 ? TEXT("MAX LEVEL")
       : FString::Printf(TEXT("+%d XP%s"),Reward.RewardXP,
           Reward.LevelsGained>0?TEXT(" | LEVEL UP"):TEXT(""));
     Detail=FString::Printf(TEXT("%s | Salvage %d/%d | %s"),UTF8_TO_TCHAR(MoonfallResidentNames::FullNameOr(Entry.Id,Entry.Name)),
       FMath::Clamp(Hero->Salvage,0,Cost),Cost,*RewardLabel);
     Detail+=FString::Printf(TEXT(" | +%lldc"),static_cast<long long>(MoonfallMoney::ContractCredit(Cost,Hero->Level,Hero->WalletCopper)));
    } else if(Id>=J::DiplomacyStart&&Id<J::EntryCount) {
     const int Border=Id-J::DiplomacyStart;
     Title=FString::Printf(TEXT("DIPLOMACY | %s"),UTF8_TO_TCHAR(J::DiplomacyTitles[Border]));
     Detail=FString::Printf(TEXT("%d/2 signatures | %s / %s"),
       J::DiplomacyProgress(Hero->RegionalTreatyMask,Border),
       UTF8_TO_TCHAR(MoonfallChronicle::RegionalDelegates[Border].Name),
       UTF8_TO_TCHAR(MoonfallChronicle::RegionalDelegates[Border+1].Name));
    } else if(Id>=J::PathStart&&Id<J::DiplomacyStart) {
     const int Path=Id-J::PathStart;
     Title=FString::Printf(TEXT("MORAL PATH | %s"),UTF8_TO_TCHAR(J::PathTitles[Path]));
     Detail=FString::Printf(TEXT("%d/%d %s"),Hero->GetMoralityPathQuestProgress(Path),J::PathTarget(Path),UTF8_TO_TCHAR(J::PathObjectives[Path]));
    } else {
     const int Goal=Id-J::ResidentCount,Zone=Goal/2;
     int Progress=0;
     for(int D=0;D<5;++D) Progress+=(Goal%2?Hero->HasDefeatedDungeonBoss(Zone,D):Hero->HasDiscoveredDungeon(Zone,D))?1:0;
     Title=FString::Printf(TEXT("%s | %s"),UTF8_TO_TCHAR(W::RegionNames[Zone]),UTF8_TO_TCHAR(W::GoalTitles[Goal]));
     Detail=FString::Printf(TEXT("%d/5 %s"),Progress,UTF8_TO_TCHAR(W::Type(Goal)));
    }
    DrawText(FString::Printf(TEXT("%s %s"),bTracked?TEXT("[X]"):TEXT("[ ]"),*Title),Ink,Left+18.f,Y+1.f,nullptr,Scale*0.75f);
    DrawText(Detail,FLinearColor(0.80f,0.84f,0.90f),Left+38.f,Y+15.f,nullptr,Scale*0.66f);
   }
   const auto Pages=J::PageButtons(Width,Height);
   if(Pages.Width>0.f) {
    const bool CanPrev=Start>0,CanNext=Rows>0&&Rows<Count-Start;
    const FLinearColor Enabled(0.20f,0.30f,0.40f),Disabled(0.12f,0.13f,0.16f);
    DrawRect(CanPrev?Enabled:Disabled,Left+Pages.PrevX,Top+Pages.Y,Pages.Width,22.f);
    DrawRect(CanNext?Enabled:Disabled,Left+Pages.NextX,Top+Pages.Y,Pages.Width,22.f);
    if(CanPrev) DrawHoverFrame(Left+Pages.PrevX,Top+Pages.Y,Pages.Width,22.f);
    if(CanNext) DrawHoverFrame(Left+Pages.NextX,Top+Pages.Y,Pages.Width,22.f);
    DrawText(TEXT("< PREV"),CanPrev?FLinearColor::White:FLinearColor::Gray,Left+Pages.PrevX+8.f,Top+Pages.Y+3.f,nullptr,0.7f);
    DrawText(TEXT("NEXT >"),CanNext?FLinearColor::White:FLinearColor::Gray,Left+Pages.NextX+8.f,Top+Pages.Y+3.f,nullptr,0.7f);
   }
   const auto JourneyToggle=MoonfallJourneyUI::Toggle(Width,Height);
   if(JourneyToggle.W>0){
    DrawRect(FLinearColor(.20f,.30f,.40f),Left+JourneyToggle.X,Top+JourneyToggle.Y,JourneyToggle.W,JourneyToggle.H);
    DrawHoverFrame(Left+JourneyToggle.X,Top+JourneyToggle.Y,JourneyToggle.W,JourneyToggle.H);
    DrawText(TEXT("JOURNEY"),FLinearColor::White,Left+JourneyToggle.X+7,Top+JourneyToggle.Y+3,nullptr,.7f);
   }
   DrawLiveMenuHitCue();
   return;
  }
  // Wide illustrated Atlas inspired by ink-wash/hand-drawn cartography.
  // Artwork is procedural and schematic, never a claim of surveyed terrain.
  static const TCHAR* AtlasRegions[6] = {TEXT("Ashen Wilds"), TEXT("Moonveil Forest"), TEXT("Hollow Depths"), TEXT("Iron Foundry"), TEXT("Frostbound Reach"), TEXT("Eclipse Wastes")};
  // Original Moonfall place names: one stable title for each of 30 dungeons.
  // Titles identify discovered destinations only; never reveal unknown markers.
  static const TCHAR* AtlasDungeonTitles[30] = {
   TEXT("Emberfall Crypt"), TEXT("Cinderwatch Bastion"), TEXT("Ashen Reliquary"),
   TEXT("Pyreborn Hollow"), TEXT("Sable Furnace"),
   TEXT("Briarshade Grotto"), TEXT("Moonpetal Ruins"), TEXT("Weepingroot Sanctum"),
   TEXT("Veilwood Depths"), TEXT("Thornbound Chapel"),
   TEXT("Blackwater Ossuary"), TEXT("Echoing Chasm"), TEXT("Buried Choir"),
   TEXT("Gloamstone Vault"), TEXT("Abyssal Watch"),
   TEXT("Rustglass Foundry"), TEXT("Brassfang Works"), TEXT("Broken Crucible"),
   TEXT("Furnaceheart Keep"), TEXT("Ironwake Vault"),
   TEXT("Shiverpeak Cairn"), TEXT("Winterglass Tomb"), TEXT("Frostmourn Hollows"),
   TEXT("Glacierwatch Ruins"), TEXT("Coldstar Bastion"),
   TEXT("Umbral Scar"), TEXT("Nightfall Reliquary"), TEXT("Duskspire Ruins"),
   TEXT("Black Sun Sanctuary"), TEXT("Eclipse Throne")
  };
  static_assert(UE_ARRAY_COUNT(AtlasDungeonTitles) == 30, "Each Moonfall dungeon must have a name");
  static const FLinearColor AtlasZoneInk[6] = {
   FLinearColor(0.43f, 0.34f, 0.28f), FLinearColor(0.28f, 0.38f, 0.32f),
   FLinearColor(0.35f, 0.33f, 0.43f), FLinearColor(0.48f, 0.33f, 0.25f),
   FLinearColor(0.35f, 0.43f, 0.47f), FLinearColor(0.39f, 0.34f, 0.39f)
  };
  const float Width = FMath::Min(900.f, AtlasViewport.Width - 24.f);
  const float Height = FMath::Min(650.f, AtlasViewport.Height - 24.f);
  const float Left = (AtlasViewport.Width - Width) * 0.5f;
  const float Top = (AtlasViewport.Height - Height) * 0.5f;
  DrawRect(FLinearColor(0.045f, 0.043f, 0.049f, 0.98f), Left, Top, Width, Height);
  DrawRect(FLinearColor(0.45f, 0.38f, 0.28f, 0.96f), Left + 8.f, Top + 8.f, Width - 16.f, 1.f);
  DrawModalChrome(Left,Top,Width,Height,FLinearColor(0.55f,0.46f,0.30f,0.98f));
  if (Width>=480.f) DrawMoonfallSigil(Left+Width-67.f,Top+24.f,11.f,FLinearColor(0.92f,0.75f,0.42f),1);
  const float Scale = FMath::Clamp(Width / 900.f, 0.48f, 1.f);
  DrawText(TEXT("MOONFALL | CARTOGRAPHER'S ATLAS"), FLinearColor(0.91f, 0.84f, 0.68f), Left + 18.f, Top + 13.f, nullptr, Scale * 1.32f);
  // Atlas close remains independent of the quest-log navigation button.
  const float AtlasCloseX = Left + Width - 42.f;
  DrawRect(FLinearColor(0.37f, 0.16f, 0.22f, 0.96f), AtlasCloseX, Top + 12.f, 28.f, 28.f);
  DrawHoverFrame(AtlasCloseX,Top+12.f,28.f,28.f);
  DrawText(TEXT("X"), FLinearColor::White, AtlasCloseX + 9.f, Top + 16.f, nullptr, 0.9f);
  const bool bCompactAtlasHeader=Width<480.f;
  DrawText(bCompactAtlasHeader
      ? (Hero->bAtlasChronicleFocus ? TEXT("Arrows: region / chapter") : TEXT("Arrows: region / pan"))
      : (Hero->bAtlasChronicleFocus
         ? TEXT("J/ESC close | Up/Down: region | Left/Right: chapter")
         : TEXT("J/ESC close | Arrows: region / pan | Wheel: zoom")),
    FLinearColor(0.82f, 0.77f, 0.67f), Left + 18.f, Top + 49.f,
    nullptr, Scale * 0.75f);
  DrawText(Hero->bAtlasChronicleFocus
      ? TEXT("Tab / R3: map | Mouse: chapter tabs | Wheel: zoom")
      : TEXT("Mouse: select a region or pan the chart | Tab / R3: read"),
    FLinearColor(0.71f, 0.69f, 0.62f), Left + 18.f, Top + 70.f,
    nullptr, Scale * 0.72f);
  const auto QuestButtons=MoonfallQuestJournal::HeaderButtons(Width);
  if(QuestButtons.Width>0.f) {
   DrawRect(FLinearColor(0.20f,0.24f,0.30f),Left+QuestButtons.MapX,Top+46.f,QuestButtons.Width,20.f);
   DrawHoverFrame(Left+QuestButtons.MapX,Top+46.f,QuestButtons.Width,20.f);
   DrawText(bCompactAtlasHeader?TEXT("QUESTS"):TEXT("QUESTS [L]"),FLinearColor::White,Left+QuestButtons.MapX+7.f,Top+48.f,nullptr,0.65f);
  }
  const float AtlasSidebarWidth = FMath::Clamp(Width * 0.27f, 132.f, 238.f);
  const float AtlasRowGap = FMath::Clamp((Height - 145.f) / 6.f, 24.f, 78.f);
  const bool bCompactAtlasRows = AtlasRowGap < 55.f;
  const float AtlasSideTextScale = FMath::Clamp(AtlasSidebarWidth / 230.f, 0.50f, 1.f);
  const int32 Selected = FMath::Clamp(Hero->AtlasSelectedRegion, 0, 5);
  const auto* DangerMode=GetWorld()?GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>():nullptr;
  DrawRect(FLinearColor(0.09f, 0.08f, 0.08f, 0.95f),
      Left + 10.f, Top + 102.f, AtlasSidebarWidth - 16.f, Height - 132.f);
  for (int32 Zone = 0; Zone < 6; ++Zone) {
   const float Y = Top + 110.f + Zone * AtlasRowGap;
   const float RowHeight = FMath::Max(20.f, AtlasRowGap - 4.f);
   if (Zone == Selected) {
    DrawRect(FLinearColor(0.24f, 0.21f, 0.18f, 0.95f),
        Left + 13.f, Y - 4.f, AtlasSidebarWidth - 22.f, RowHeight);
    DrawRect(AtlasZoneInk[Zone], Left + 13.f, Y - 4.f, 4.f, RowHeight);
   }
   DrawHoverFrame(Left+13.f,Y-4.f,AtlasSidebarWidth-22.f,RowHeight);
   // Six different illustrated biome seals, one per authored Atlas region.
   // They identify region names already visible, never hidden geography.
   if (AtlasSidebarWidth>=210.f && RowHeight>=33.f)
    DrawRegionEmblem(Left+AtlasSidebarWidth-25.f,Y+RowHeight*0.5f-3.f,
      9.f,Zone,AtlasZoneInk[Zone]);
   int32 Discovered = 0, Defeated = 0, Revealed = 0;
   for (int32 Dungeon = 0; Dungeon < 5; ++Dungeon) {
    if (Hero->HasDiscoveredDungeon(Zone, Dungeon)) ++Discovered;
    if (Hero->HasDefeatedDungeonBoss(Zone, Dungeon)) ++Defeated;
   }
   for (int32 FogRow = 0; FogRow < 7; ++FogRow)
    for (int32 FogColumn = 0; FogColumn < 8; ++FogColumn)
     if (Hero->HasExploredAtlasCell(Zone, FogColumn, FogRow)) ++Revealed;
   DrawText(FString(AtlasRegions[Zone]), Zone == Selected ? FLinearColor(1.f, 0.88f, 0.70f)
       : FLinearColor(0.75f, 0.73f, 0.66f),
       Left + 23.f, Y, nullptr, Scale * AtlasSideTextScale * 0.91f);
   // Expose residual corruption only for known regions and when the text
   // fits without competing with the biome emblem or compact row layout.
   const int32 Lunar=IsValid(DangerMode)?DangerMode->GetRegionalLunarCorruption(Zone):-1;
   const FString LunarProgress=FString::Printf(TEXT("D %d/5 | B %d/5 | LUNAR +%d"),Discovered,Defeated,Lunar);
   const float ProgressScale=Scale*AtlasSideTextScale*0.73f;
   float ProgressW=0.f,ProgressH=0.f;
   const bool bShowLunar=(Discovered>0||Revealed>0)&&!bCompactAtlasRows
       &&AtlasSidebarWidth>=205.f&&Lunar>=0&&IsValid(DangerMode)&&DangerMode->GetRegionalDanger(Zone)>=0;
   if(bShowLunar)GetTextSize(LunarProgress,ProgressW,ProgressH,nullptr,ProgressScale);
   if(bShowLunar&&ProgressW>0.f&&ProgressW<=AtlasSidebarWidth-62.f)
    DrawText(LunarProgress,FLinearColor(0.72f,0.79f,0.76f),Left+23.f,Y+19.f,nullptr,ProgressScale);
   else
   DrawText(FString::Printf(TEXT("DUNGEONS %d/5 | BOSSES %d/5"), Discovered, Defeated),
       FLinearColor(0.72f, 0.79f, 0.76f), Left + 23.f, Y + 19.f,
       nullptr, Scale * AtlasSideTextScale * 0.73f);
   if (!bCompactAtlasRows) {
    const int32 Danger=IsValid(DangerMode)?DangerMode->GetRegionalDanger(Zone):-1;
    const int32 MarketGovernment=MoonfallChronicle::RecordedEnding(Hero->RecordedChronicleEnding,
        static_cast<uint32>(Hero->DiscoveredDungeonMask),static_cast<uint32>(Hero->DefeatedDungeonBossMask))
        ?Hero->RecordedChronicleEnding:0;
    const auto Supply=MoonfallLivingSimulation::MarketSupply(Zone,MarketGovernment,Danger,
        MarketGovernment?Hero->RegionalTreatyMask:0,IsValid(DangerMode)?DangerMode->GetRegionalTradeStrain(Zone):0);
    const int32 Surcharge=MoonfallLivingSimulation::SupplyPricePercent(Supply)-100;
    const bool bKnownMarket=(Revealed>0||Discovered>0)&&Supply!=MoonfallLivingSimulation::ESupply::Unknown;
    const FString ExplorationLabel=bKnownMarket&&Surcharge>0&&AtlasSidebarWidth>=205.f
       ?FString::Printf(TEXT("EXPLORED %d%% | %s +%d%%"),FMath::RoundToInt(100.f*Revealed/56.f),
          Supply==MoonfallLivingSimulation::ESupply::Critical?TEXT("CRITICAL"):TEXT("SCARCE"),Surcharge)
       :bKnownMarket&&Supply==MoonfallLivingSimulation::ESupply::Connected&&AtlasSidebarWidth>=205.f
       ?FString::Printf(TEXT("EXPLORED %d%% | TRADE LINKED"),FMath::RoundToInt(100.f*Revealed/56.f))
       :Danger>=0&&AtlasSidebarWidth>=205.f
       ?FString::Printf(TEXT("EXPLORED %d%% | %s"),FMath::RoundToInt(100.f*Revealed/56.f),
         UTF8_TO_TCHAR(MoonfallLivingSimulation::RegionalDangerName(Danger)))
       :FString::Printf(TEXT("EXPLORED %d%%"),FMath::RoundToInt(100.f*Revealed/56.f));
    DrawText(ExplorationLabel,
        FLinearColor(0.72f, 0.66f, 0.55f), Left + 23.f, Y + 38.f,
        nullptr, Scale * AtlasSideTextScale * 0.75f);
    // Preserve the danger and fog line; use spare vertical space for preview mastery.
    if (AtlasRowGap >= 72.f && AtlasSidebarWidth >= 175.f) {
     const int32 Orbs=Hero->GetRegionMasteryOrbCount(Zone);
     const int32 Trails=Hero->GetCompletedMasteryTrails(Zone);
     if (Orbs>=0 && Orbs<=MoonfallSkillMastery::RouteOrbsPerRegion &&
         Trails>=0 && Trails<=MoonfallSkillMastery::TrailsPerRegion) {
      const bool bRegionMasteryComplete=Orbs==MoonfallSkillMastery::RouteOrbsPerRegion
          && Trails==MoonfallSkillMastery::TrailsPerRegion;
      const FString MasteryProgress=bRegionMasteryComplete
          ?FString::Printf(TEXT("COMPLETE %d/%d | %d/%d"),Orbs,
              MoonfallSkillMastery::RouteOrbsPerRegion,Trails,MoonfallSkillMastery::TrailsPerRegion)
          :FString::Printf(TEXT("ORBS %d/%d | TRAILS %d/%d"),Orbs,
              MoonfallSkillMastery::RouteOrbsPerRegion,Trails,MoonfallSkillMastery::TrailsPerRegion);
      DrawText(MasteryProgress,
          FLinearColor(0.95f,0.80f,0.49f),Left+23.f,Y+55.f,nullptr,Scale*AtlasSideTextScale*0.65f);
      // Three separated four-segment strips show trail progress without revealing
      // individual orb positions. Leave the row border and compact layout intact.
      if(AtlasRowGap>=78.f && AtlasSidebarWidth>=210.f){
       for(int32 Trail=0;Trail<MoonfallSkillMastery::TrailsPerRegion;++Trail){
        const int32 Count=Hero->GetMasteryTrailOrbCount(Zone,Trail);
        if(Count<0||Count>MoonfallSkillMastery::OrbsPerTrail)continue;
        for(int32 Segment=0;Segment<MoonfallSkillMastery::OrbsPerTrail;++Segment){
         const float X=Left+23.f+Trail*47.f+Segment*10.f;
         DrawRect(Segment<Count?FLinearColor(0.95f,0.80f,0.49f):FLinearColor(0.24f,0.22f,0.19f),
             X,Y+66.f,8.f,3.f);
        }
       }
      }
     }
    }
   }
  }
  // Read-only worldwide Chronicle progress on the Atlas sidebar footer.
  // Keep the compact label within the sidebar on smaller window sizes.
  const uint32 ChronicleDiscovered = static_cast<uint32>(Hero->DiscoveredDungeonMask);
  const uint32 ChronicleDefeated = static_cast<uint32>(Hero->DefeatedDungeonBossMask);
  const auto WorldChronicle = MoonfallChronicle::SummarizeWorld(
      ChronicleDiscovered, ChronicleDefeated);
  const auto TravelButton=MoonfallStrongholdTravel::Button(Width,Height);
  if(TravelButton.W>0.f){
   const bool bTravelAction=Hero->CanRequestStrongholdTravel(Selected);
   const float TX=Left+TravelButton.X,TY=Top+TravelButton.Y;
   DrawRect(bTravelAction?FLinearColor(0.15f,0.32f,0.23f,0.95f):FLinearColor(0.16f,0.15f,0.13f,0.95f),TX,TY,TravelButton.W,TravelButton.H);
   if(bTravelAction)DrawHoverFrame(TX,TY,TravelButton.W,TravelButton.H);
   DrawText(Hero->GetStrongholdTravelLabel(Selected),FLinearColor::White,TX+5.f,TY+2.f,nullptr,Scale*0.70f);
  }
  if (WorldChronicle.Valid) {
   const FString WorldLabel = AtlasSidebarWidth < 175.f
      ? FString::Printf(TEXT("%d/42 | %d/6 ACTS"),
          WorldChronicle.ChaptersRevealed, WorldChronicle.ActsCompleted)
      : FString::Printf(TEXT("STORY %d/42 | ACTS %d/6"),
          WorldChronicle.ChaptersRevealed, WorldChronicle.ActsCompleted);
   DrawText(WorldLabel, FLinearColor(0.91f, 0.80f, 0.60f),
       Left + 14.f, Top + Height - 24.f,
       nullptr, Scale * AtlasSideTextScale * 0.79f);
  }
  // Large, readable map viewport. Match the pointer hit tests in HeroPawn.
  const float MapLeft = Left + AtlasSidebarWidth + 19.f;
  const float MapWidth = FMath::Max(40.f, Width - AtlasSidebarWidth - 36.f);
  const float MapTop = Top + 105.f;
  const float MapHeight = FMath::Max(74.f, Height - 141.f);
  DrawRect(FLinearColor(0.09f, 0.087f, 0.087f, 1.f),
      MapLeft - 3.f, MapTop - 3.f, MapWidth + 6.f, MapHeight + 6.f);
  DrawRect(FLinearColor(0.054f, 0.053f, 0.055f, 1.f), MapLeft, MapTop, MapWidth, MapHeight);
  const float MapCenterX = (static_cast<float>(Selected * 5 + 2) - 14.5f) * 1350.f;
  const float SafeAtlasZoom = FMath::Clamp(FMath::IsFinite(Hero->AtlasZoom) ? Hero->AtlasZoom : 1.f, 0.8f, 1.8f);
  const float SafeAtlasPanY = FMath::Clamp(FMath::IsFinite(Hero->AtlasPanY) ? Hero->AtlasPanY : -2500.f, -12000.f, 12000.f);
  const float VisibleHalfSpan = 21000.f / SafeAtlasZoom;
  const auto ProjectX = [&](float WorldX) {
   return MapLeft + MapWidth * (0.5f + (WorldX - MapCenterX) / (2.f * VisibleHalfSpan));
  };
  const float VisibleHalfY = 6500.f / SafeAtlasZoom;
  const auto ProjectY = [&](float WorldY) {
   return MapTop + MapHeight * (0.5f - (WorldY - SafeAtlasPanY) / (2.f * VisibleHalfY));
  };
  // V12 geographic fog: only cells the hero physically entered gain
  // subdued terrain shading. Do not reveal empty world coordinates or roads.
  // Bound both iteration (336 cells) and draw area to this Atlas viewport.
  const float FogCellW = 6750.f / 8.f;
  const float FogCellH = 24000.f / 7.f;
  for (int32 Zone = 0; Zone < 6; ++Zone) {
   const float ZoneMinX = -20250.f + Zone * 6750.f;
   for (int32 Row = 0; Row < 7; ++Row) {
    const float CellMinY = -12000.f + Row * FogCellH;
    for (int32 Column = 0; Column < 8; ++Column) {
     if (!Hero->HasExploredAtlasCell(Zone, Column, Row)) continue;
     const float CellMinX = ZoneMinX + Column * FogCellW;
     const float CellLeft = FMath::Max(MapLeft, ProjectX(CellMinX));
     const float CellRight = FMath::Min(MapLeft + MapWidth, ProjectX(CellMinX + FogCellW));
     const float CellTop = FMath::Max(MapTop, ProjectY(CellMinY + FogCellH));
     const float CellBottom = FMath::Min(MapTop + MapHeight, ProjectY(CellMinY));
     if (CellRight > CellLeft + 0.5f && CellBottom > CellTop + 0.5f) {
      // Ink-wash pigments suggest biome character without inventing topography.
      const float InkVariation = 0.84f + 0.04f * float((Column * 3 + Row * 5) % 5);
      DrawRect(AtlasZoneInk[Zone] * InkVariation, CellLeft, CellTop,
          CellRight - CellLeft, CellBottom - CellTop);
      // Subtle engraved contours only in revealed cells; bounded to 3 lines.
      if (CellRight - CellLeft > 14.f && CellBottom - CellTop > 15.f) {
       const FLinearColor Etch = AtlasZoneInk[Zone] * 0.64f;
       const float EtchInset = FMath::Min(7.f, (CellRight - CellLeft) * 0.12f);
       for (int32 EtchLine = 1; EtchLine <= 3; ++EtchLine) {
        const float EtchY = CellTop + (CellBottom - CellTop) * float(EtchLine) / 4.f;
        const float EtchOffset = float((Column + Row + EtchLine) % 3) * 2.f;
        DrawRect(Etch, CellLeft + EtchInset + EtchOffset, EtchY,
            FMath::Max(0.f, CellRight - CellLeft - EtchInset * 2.f - EtchOffset), 1.f);
       }
      }
     }
    }
   }
  }
  // A static compass rose belongs to the map paper, not the world data.
  // Drawing it reveals no unexplored dungeons, roads, shrines or fog cells.
  if (MapWidth>=260.f && MapHeight>=170.f) {
   const float CompassX=MapLeft+MapWidth-29.f;
   const float CompassY=MapTop+35.f;
   DrawMoonfallSigil(CompassX,CompassY,13.f,
     FLinearColor(0.86f,0.76f,0.51f),1);
   // Four engraved compass points, purely decorative and fog independent.
   for (int32 I=0;I<4;++I) {
    const float A=PI*float(I)*0.5f;
    const float DX=FMath::Cos(A), DY=FMath::Sin(A);
    DrawLine(CompassX+DX*14.f,CompassY+DY*14.f,
             CompassX+DX*19.f,CompassY+DY*19.f,
             FLinearColor(0.86f,0.76f,0.51f),1.1f);
   }
   DrawText(TEXT("N"),FLinearColor(0.92f,0.83f,0.59f),
     CompassX-4.f,CompassY-27.f,nullptr,0.63f);
  }
  // Named region caption is public knowledge; geographic details stay fogged.
  DrawText(FString(AtlasRegions[Selected]), FLinearColor(0.90f, 0.81f, 0.66f),
      MapLeft + 10.f, MapTop + 10.f, nullptr, Scale * 0.82f);
  // Do not reveal the complete road through unexplored territory.
  // Show only road segments around previously discovered dungeons.
  const float RoadY = ProjectY(-2500.f);
  bool bNamedRoadRevealed = false;
  if (RoadY >= MapTop && RoadY <= MapTop + MapHeight - 4.f) {
   for (int32 Slot = 0; Slot < 30; ++Slot) {
    const int32 Zone = Slot / 5;
    const int32 Dungeon = Slot % 5;
    if (!Hero->HasDiscoveredDungeon(Zone, Dungeon) && !Hero->HasDefeatedDungeonBoss(Zone, Dungeon)) continue;
    const float WorldX = (static_cast<float>(Slot) - 14.5f) * 1350.f;
    const float RoadStart = FMath::Max(MapLeft, ProjectX(WorldX - 600.f));
    const float RoadEnd = FMath::Min(MapLeft + MapWidth, ProjectX(WorldX + 600.f));
    if (RoadEnd > RoadStart) {
     bNamedRoadRevealed = true;
     DrawRect(FLinearColor(0.22f, 0.25f, 0.31f), RoadStart, RoadY, RoadEnd - RoadStart, 4.f);
    }
   }
  }
  // Road title appears only after at least one discovered segment is visible.
  if (bNamedRoadRevealed && MapHeight >= 95.f)
   DrawText(TEXT("DUNGEON ROAD"), FLinearColor(0.76f, 0.72f, 0.64f),
       MapLeft + 10.f, FMath::Clamp(RoadY - 14.f, MapTop + 24.f, MapTop + MapHeight - 20.f),
       nullptr, Scale * 0.59f);
  // One pointer lookup per Atlas frame. Tooltips do not perform world traces
  // or expose any undiscovered coordinates.
  float AtlasPointerX = 0.f, AtlasPointerY = 0.f;
  bool bAtlasPointerInsideMap = false;
  if (APlayerController* AtlasPC = Cast<APlayerController>(Hero->GetController())) {
   if (AtlasPC->bShowMouseCursor && AtlasPC->GetMousePosition(AtlasPointerX, AtlasPointerY)
       && FMath::IsFinite(AtlasPointerX) && FMath::IsFinite(AtlasPointerY)) {
    AtlasPointerX=AtlasViewport.ToLogical(AtlasPointerX);
    AtlasPointerY=AtlasViewport.ToLogical(AtlasPointerY);
    bAtlasPointerInsideMap = AtlasPointerX >= MapLeft && AtlasPointerX <= MapLeft + MapWidth
        && AtlasPointerY >= MapTop && AtlasPointerY <= MapTop + MapHeight;
   }
  }
  int32 HoveredDungeonSlot = INDEX_NONE;
  bool bHoveredShrine = false;
  bool bHoveredActiveRespawn = false;
  FString HoveredShrineTitle;
  // Map wayfinding: mark only the nearest known, unfinished dungeon in the
  // selected region. Distances are straight-line estimates, NOT traversable routes.
  const FVector HeroPosition = Hero->GetActorLocation();
  const bool bValidHeroXY = FMath::IsFinite(HeroPosition.X) && FMath::IsFinite(HeroPosition.Y);
  int32 NearestKnownDungeonSlot = INDEX_NONE;
  float NearestKnownDungeonDistanceSq = 1.0e20f;
  if (bValidHeroXY) {
   for (int32 Dungeon = 0; Dungeon < 5; ++Dungeon) {
    if (!Hero->HasDiscoveredDungeon(Selected, Dungeon)
        || Hero->HasDefeatedDungeonBoss(Selected, Dungeon)) continue;
    const int32 Slot = Selected * 5 + Dungeon;
    const float WorldX = (static_cast<float>(Slot) - 14.5f) * 1350.f;
    const float DistanceSq = FMath::Square(HeroPosition.X - WorldX)
        + FMath::Square(HeroPosition.Y + 2500.f);
    if (FMath::IsFinite(DistanceSq) && DistanceSq < NearestKnownDungeonDistanceSq) {
     NearestKnownDungeonSlot = Slot;
     NearestKnownDungeonDistanceSq = DistanceSq;
    }
   }
  }
  for (int32 Slot = 0; Slot < 30; ++Slot) {
   const float WorldX = (static_cast<float>(Slot) - 14.5f) * 1350.f;
   const float MarkerX = ProjectX(WorldX);
   if (MarkerX < MapLeft + 5.f || MarkerX > MapLeft + MapWidth - 5.f) continue;
   const int32 Zone = Slot / 5;
   const int32 Dungeon = Slot % 5;
   const bool bFound = Hero->HasDiscoveredDungeon(Zone, Dungeon);
   const bool bCleared = Hero->HasDefeatedDungeonBoss(Zone, Dungeon);
   const float MarkerY = ProjectY(-2500.f);
   if (MarkerY < MapTop + 5.f || MarkerY > MapTop + MapHeight - 5.f) continue;
   // Undiscovered dungeon locations remain hidden instead of exposing coordinates.
   if (!bFound && !bCleared) continue;
   if (bAtlasPointerInsideMap && FMath::Abs(AtlasPointerX - MarkerX) <= 10.f
       && FMath::Abs(AtlasPointerY - MarkerY) <= 10.f)
    HoveredDungeonSlot = Slot;
   if (Slot == NearestKnownDungeonSlot)
    DrawRect(FLinearColor(0.96f, 0.72f, 0.33f), MarkerX - 7.f, MarkerY - 7.f, 14.f, 14.f);
   DrawRect(bCleared ? FLinearColor(0.24f, 0.65f, 0.46f)
     : FLinearColor(0.33f, 0.58f, 0.86f),
     MarkerX - 4.f, MarkerY - 4.f, 8.f, 8.f);
  }
  // World-space shrine icons are cached when J opens the Atlas.
  // Only discovered shrine actors appear. The active respawn is violet,
  // while other permanently discovered shrines remain cyan.
  int32 AtlasShrineIndex = 0;
  for (const FVector& ShrinePos : Hero->AtlasDiscoveredShrineLocations) {
   const FString ShrineTitle = Hero->AtlasDiscoveredShrineNames.IsValidIndex(AtlasShrineIndex)
       ? Hero->AtlasDiscoveredShrineNames[AtlasShrineIndex] : FString(TEXT("Discovered Shrine"));
   ++AtlasShrineIndex;
   if (!FMath::IsFinite(ShrinePos.X) || !FMath::IsFinite(ShrinePos.Y)) continue;
   const float ShrineX = ProjectX(ShrinePos.X);
   const float ShrineY = ProjectY(ShrinePos.Y);
   if (ShrineX < MapLeft + 6.f || ShrineX > MapLeft + MapWidth - 6.f
       || ShrineY < MapTop + 6.f || ShrineY > MapTop + MapHeight - 6.f) continue;
   const bool bActiveRespawn = Hero->bAtlasHasActiveRespawnShrineLocation
       && FVector::DistSquared2D(ShrinePos, Hero->AtlasActiveRespawnShrineLocation) <= 1.f;
   if (bAtlasPointerInsideMap && FMath::Abs(AtlasPointerX - ShrineX) <= 11.f
       && FMath::Abs(AtlasPointerY - ShrineY) <= 11.f) {
    bHoveredShrine = true;
    bHoveredActiveRespawn = bActiveRespawn;
    HoveredShrineTitle = ShrineTitle;
   }
   DrawRect(bActiveRespawn ? FLinearColor(0.70f, 0.49f, 0.95f) : FLinearColor(0.32f, 0.91f, 0.91f),
       ShrineX - 5.f, ShrineY - 5.f, 10.f, 10.f);
   DrawRect(FLinearColor(0.025f, 0.035f, 0.085f), ShrineX - 2.f, ShrineY - 2.f, 4.f, 4.f);
  }
  if (bValidHeroXY) {
   const float HeroX = ProjectX(HeroPosition.X);
   const float HeroY = ProjectY(HeroPosition.Y);
   // Never pin a phantom "YOU" label to an edge when the hero is off-screen.
   if (HeroX >= MapLeft + 4.f && HeroX <= MapLeft + MapWidth - 4.f
       && HeroY >= MapTop + 4.f && HeroY <= MapTop + MapHeight - 4.f) {
    DrawRect(FLinearColor(1.f, 0.87f, 0.30f), HeroX - 4.f, HeroY - 4.f, 8.f, 8.f);
    if (MapWidth >= 150.f && MapHeight >= 95.f)
     DrawText(TEXT("YOU"), FLinearColor(1.f, 0.90f, 0.48f),
         FMath::Clamp(HeroX + 10.f, MapLeft + 5.f, MapLeft + MapWidth - 28.f),
         FMath::Clamp(HeroY - 12.f, MapTop + 28.f, MapTop + MapHeight - 17.f),
         nullptr, Scale * 0.67f);
   }
  }
  // Full six-act, seven-chapter-per-act Chronicle. The same geometry is
  // shared with ResidentContextMouseClick: tabs NEVER pan the map behind.
  // All 42 chapter titles and prose are gated by saved dungeon discovery.
  const MoonfallChronicle::FProgress Chronicle = MoonfallChronicle::Summarize(
    Selected, ChronicleDiscovered, ChronicleDefeated);
  const bool bPoliticsUnlocked=MoonfallChronicle::RecordedEnding(Hero->RecordedChronicleEnding,ChronicleDiscovered,ChronicleDefeated)!=nullptr;
  const bool bPoliticalPage=bPoliticsUnlocked&&Hero->AtlasChronicleChapter==MoonfallChronicle::BeatsPerAct;
  const MoonfallChronicleUI::FCard ChronicleCard = MoonfallChronicleUI::Layout(
    MapLeft, MapTop, MapWidth, MapHeight, Hero->bAtlasChronicleFocus,bPoliticsUnlocked);
  const int32 ChapterIndex = Hero->AtlasChronicleChapter >= 0
    && Hero->AtlasChronicleChapter < MoonfallChronicle::BeatsPerAct
    ? Hero->AtlasChronicleChapter : Chronicle.FeaturedBeat;
  const MoonfallChronicle::FBeat* ChronicleBeat = Chronicle.Valid
    ? MoonfallChronicle::RevealedBeat(Selected, ChapterIndex,
        ChronicleDiscovered, ChronicleDefeated)
    : nullptr;
  // The final chapter uses the recorded ending only after all six acts finish.
  if(Selected==5&&ChapterIndex==6&&ChronicleBeat){
   if(const auto* Ending=MoonfallChronicle::RecordedEnding(Hero->RecordedChronicleEnding,ChronicleDiscovered,ChronicleDefeated))
    ChronicleBeat=Ending;
  }
  // Local chapter-seven aftermath is visible only with a validated recorded ending.
  if(Selected>=0&&Selected<5&&ChapterIndex==6&&ChronicleBeat){
   if(const auto* Aftermath=MoonfallChronicle::RecordedRegionalAftermath(Selected,Hero->RecordedChronicleEnding,ChronicleDiscovered,ChronicleDefeated))
    ChronicleBeat=Aftermath;
  }
  const bool bChroniclePointer = bAtlasPointerInsideMap
    && MoonfallChronicleUI::HitCard(ChronicleCard, AtlasPointerX, AtlasPointerY);
  if (Chronicle.Valid && ChronicleCard.Visible) {
   const float CL = ChronicleCard.Left, CT = ChronicleCard.Top;
   const float CW = ChronicleCard.Width, CH = ChronicleCard.Height;
   DrawRect(FLinearColor(0.038f, 0.041f, 0.067f, 0.97f), CL, CT, CW, CH);
   DrawRect(FLinearColor(0.73f, 0.56f, 0.32f, 0.96f), CL, CT, 3.f, CH);
   const FString ActLabel = FString::Printf(TEXT("ACT %d/6  |  %s"),
     Selected + 1, UTF8_TO_TCHAR(MoonfallChronicle::ActNames[Selected]));
   DrawText(ActLabel.Left(MapWidth < 420.f ? 24 : 44),
     FLinearColor(0.96f, 0.84f, 0.62f),
     CL + 10.f, CT + 5.f, nullptr, Scale * 0.74f);
   // Reading focus can also be toggled by Tab/controller R3. Mouse tabs
   // directly select any of seven chapters, including a redacted locked one.
   DrawRect(Hero->bAtlasChronicleFocus ? FLinearColor(0.33f, 0.27f, 0.17f)
       : FLinearColor(0.16f, 0.19f, 0.27f),
     ChronicleCard.ToggleLeft, ChronicleCard.ToggleTop,
     ChronicleCard.ToggleWidth, ChronicleCard.ToggleHeight);
   DrawText(Hero->bAtlasChronicleFocus ? TEXT("MAP") : TEXT("READ"),
     FLinearColor::White, ChronicleCard.ToggleLeft + 8.f,
     ChronicleCard.ToggleTop + 2.f, nullptr, Scale * 0.66f);
   for (int32 Chapter = 0; Chapter < ChronicleCard.TabCount; ++Chapter) {
    const auto ChapterState = Chapter==MoonfallChronicle::BeatsPerAct
      ?MoonfallChronicle::EBeatState::Cleared:MoonfallChronicle::BeatState(
      Selected, Chapter, ChronicleDiscovered, ChronicleDefeated);
    const bool bSelected = bPoliticalPage?Chapter==MoonfallChronicle::BeatsPerAct:Chapter==ChapterIndex;
    const FLinearColor ChapterInk =
      ChapterState == MoonfallChronicle::EBeatState::Hidden
        ? FLinearColor(0.29f, 0.29f, 0.32f)
        : ChapterState == MoonfallChronicle::EBeatState::Cleared
          ? FLinearColor(0.23f, 0.58f, 0.45f)
          : FLinearColor(0.67f, 0.48f, 0.24f);
    const float TabX = ChronicleCard.TabLeft + ChronicleCard.TabWidth * Chapter;
    DrawRect(bSelected ? ChapterInk : ChapterInk * 0.48f,
      TabX + 1.f, ChronicleCard.TabTop,
      ChronicleCard.TabWidth - 2.f, ChronicleCard.TabHeight);
    if (bSelected)
     DrawRect(FLinearColor(0.98f, 0.90f, 0.70f),
       TabX + 1.f, ChronicleCard.TabTop + ChronicleCard.TabHeight - 2.f,
       ChronicleCard.TabWidth - 2.f, 2.f);
    DrawText(Chapter==MoonfallChronicle::BeatsPerAct?FString(TEXT("GOV")):FString::FromInt(Chapter + 1),
      ChapterState == MoonfallChronicle::EBeatState::Hidden
        ? FLinearColor(0.77f, 0.76f, 0.75f) : FLinearColor::White,
      TabX + (ChronicleCard.TabWidth - 11.f) * 0.5f,
      ChronicleCard.TabTop + 2.f, nullptr, Scale * 0.75f);
   }
   const auto SelectedState = MoonfallChronicle::BeatState(
     Selected, ChapterIndex, ChronicleDiscovered, ChronicleDefeated);
   const TCHAR* ChapterStatus =
     SelectedState == MoonfallChronicle::EBeatState::Hidden ? TEXT("LOCKED")
       : SelectedState == MoonfallChronicle::EBeatState::Cleared ? TEXT("CLEARED")
       : TEXT("DISCOVERED");
   const FString ChapterLabel = bPoliticalPage?FString(TEXT("REGIONAL GOVERNMENT")):ChronicleBeat
     ? FString::Printf(TEXT("CHAPTER %d/7  |  %s"),
          ChapterIndex + 1, UTF8_TO_TCHAR(ChronicleBeat->Title))
     : FString::Printf(TEXT("CHAPTER %d/7  |  UNDISCOVERED"),
          ChapterIndex + 1);
   DrawText(ChapterLabel.Left(MapWidth < 400.f ? 38 : 59),
     FLinearColor::White, CL + 10.f, CT + 51.f, nullptr, Scale * 0.77f);
   // Never touch Acts[][] for unrevealed chapters. The text must not leak
   // via titles, labels, pointer tooltips or automatic next-page selection.
   FString Lore = ChronicleBeat
     ? FString(UTF8_TO_TCHAR(ChronicleBeat->Lore))
     : ChapterIndex == 6
       ? FString(TEXT("Defeat all five regional dungeon bosses to reveal this chapter."))
       : FString(TEXT("Discover the corresponding dungeon entrance to reveal this chapter."));
   if(bPoliticalPage){
    using namespace MoonfallLivingSimulation;
    const auto* Government=MoonfallChronicle::RegionalGovernment(Selected,Hero->RecordedChronicleEnding,ChronicleDiscovered,ChronicleDefeated);
    const int32 Danger=IsValid(DangerMode)?DangerMode->GetRegionalDanger(Selected):-1;
    const auto Supply=MarketSupply(Selected,Hero->RecordedChronicleEnding,Danger,Hero->RegionalTreatyMask,
        IsValid(DangerMode)?DangerMode->GetRegionalTradeStrain(Selected):0);
    const int Rank=DiplomaticInfluenceRank(Hero->RegionalTreatyMask);
    const int Privilege=RegionalTradePrivilege(Hero->RegionalTreatyMask,Selected);
    FString Lines[5];
    Lines[0]=FString::Printf(TEXT("%s | %s"),UTF8_TO_TCHAR(Government->Office),UTF8_TO_TCHAR(MoonfallChronicle::RegionalDelegates[Selected].Name));
    Lines[1]=FString::Printf(TEXT("%s %d/5 | Supply: %s"),UTF8_TO_TCHAR(InfluenceTitle(Rank)),Rank,UTF8_TO_TCHAR(SupplyLabel(Supply)));
    FString Borders;
    if(Selected>0)Borders+=FString::Printf(TEXT("W: %s "),UTF8_TO_TCHAR(DiplomacyLabel(TreatyRelation(BorderRelation(Selected,Selected-1,Hero->RecordedChronicleEnding,Danger,IsValid(DangerMode)?DangerMode->GetRegionalDanger(Selected-1):-1),Hero->RegionalTreatyMask,Selected-1))));
    if(Selected<RegionCount-1)Borders+=FString::Printf(TEXT("E: %s"),UTF8_TO_TCHAR(DiplomacyLabel(TreatyRelation(BorderRelation(Selected,Selected+1,Hero->RecordedChronicleEnding,Danger,IsValid(DangerMode)?DangerMode->GetRegionalDanger(Selected+1):-1),Hero->RegionalTreatyMask,Selected))));
    Lines[2]=Borders+FString::Printf(TEXT(" | Pact -%d%%"),Privilege);
    const int32 Development=Hero->RegionalDevelopmentRanks.IsValidIndex(Selected)?Hero->RegionalDevelopmentRanks[Selected]:0;
    const auto Security=RegionalSecurity(Hero->RecordedChronicleEnding,Selected,Danger,Hero->RegionalTreatyMask,
      MoonfallMoney::DevelopmentWelfare(Development,Hero->RecordedChronicleEnding),Hero->RegionalEscortRewardMask);
    const auto Territory=TerritoryControl(Hero->RecordedChronicleEnding,Selected,Security,Hero->RegionalTreatyMask,
      MoonfallMoney::DevelopmentWelfare(Development,Hero->RecordedChronicleEnding),Hero->RegionalEscortRewardMask);
    Lines[3]=Security.Capacity<0?FString(TEXT("Security unknown")):FString::Printf(TEXT("%s | Guard %d | Unrest %d"),
      UTF8_TO_TCHAR(SecurityLabel(Security)),Security.Capacity,Security.Unrest);
    Lines[1]+=Territory.Influence<0?FString():FString::Printf(TEXT(" | %s"),UTF8_TO_TCHAR(OutpostLabel(OutpostStage(Territory))));
    Lines[2]+=FString::Printf(TEXT(" | W%+d"),Hero->GetRegionalPoliticalWelfare(Selected));
    if(Territory.Influence>=0)Lines[3]=FString::Printf(TEXT("%s %d | Defense %d | Unrest %d"),
       UTF8_TO_TCHAR(TerritoryLabel(Territory)),Territory.Influence,Territory.Defense,Security.Unrest);
    Lines[4]=UTF8_TO_TCHAR(Government->Authority);
    if(Hero->RecordedChronicleEnding==2&&Hero->RegionalTreasuryCopper.IsValidIndex(Selected)&&Hero->RegionalDevelopmentRanks.IsValidIndex(Selected)){
     const MoonfallMoney::FWallet Reserve{Hero->RegionalTreasuryCopper[Selected]};
     Lines[4]=FString::Printf(TEXT("Levy reserve: %lldg %llds %lldc | Public works: %d/3"),
       static_cast<long long>(Reserve.Gold()),static_cast<long long>(Reserve.Silver()),static_cast<long long>(Reserve.LooseCopper()),Hero->RegionalDevelopmentRanks[Selected]);
    }
    const auto Upgrade=OutpostUpgrade(Territory);
    if(Upgrade.Next!=EOutpost::Unrecorded&&OutpostStage(Territory)!=EOutpost::Bastion){
     const FString NextTier=FString::Printf(TEXT("%s: DEF +%d INF +%d"),
       UTF8_TO_TCHAR(OutpostLabel(Upgrade.Next)),Upgrade.DefenseNeeded,Upgrade.InfluenceNeeded);
     // Keep the next milestone first so compact cards retain the requirements.
     Lines[1]=NextTier+TEXT(" | ")+Lines[1];
    }
    const int32 VisibleLines=FMath::Min(ChronicleCard.LoreLines,5);
    for(int32 Line=0;Line<VisibleLines;++Line)
     DrawText(Lines[Line].Left(MapWidth>=480.f?78:48),FLinearColor(0.79f,0.84f,0.93f),CL+10.f,CT+72.f+Line*17.f,nullptr,Scale*0.66f);
   }else{
   const int32 LoreLineLimit = MapWidth >= 480.f ? 78 : 48;
   const int32 LoreLines = ChronicleCard.LoreLines;
   int32 LoreCursor = 0;
   for (int32 Line = 0; Line < LoreLines && LoreCursor < Lore.Len(); ++Line) {
    int32 End = FMath::Min(LoreCursor + LoreLineLimit, Lore.Len());
    if (End < Lore.Len()) {
     int32 WordEnd = End;
     while (WordEnd > LoreCursor + LoreLineLimit / 2
         && Lore[WordEnd] != TCHAR(' ')) --WordEnd;
     if (WordEnd > LoreCursor + LoreLineLimit / 2) End = WordEnd;
    }
    FString Segment = Lore.Mid(LoreCursor, End - LoreCursor);
    if (Line == LoreLines - 1 && End < Lore.Len())
     Segment = Segment.Left(FMath::Max(0, Segment.Len() - 3)) + TEXT("...");
    DrawText(Segment, FLinearColor(0.79f, 0.84f, 0.93f),
       CL + 10.f, CT + 72.f + Line * 17.f, nullptr, Scale * 0.68f);
    LoreCursor = End;
    while (LoreCursor < Lore.Len() && Lore[LoreCursor] == TCHAR(' '))
     ++LoreCursor;
   }
   }
   DrawText(FString::Printf(TEXT("%d/7 REVEALED  |  %d/5 BOSSES  |  %s"),
       Chronicle.Revealed, Chronicle.BossesDefeated, ChapterStatus),
     FLinearColor(0.66f, 0.86f, 0.78f),
     CL + 10.f, CT + CH - 19.f, nullptr, Scale * 0.67f);
  }
  // Hover cards are purely informational and keep the mouse optional.
  // Only known markers qualify, and cards remain inside the chart bounds.
  if (bAtlasPointerInsideMap && !bChroniclePointer
      && MapWidth >= 150.f && MapHeight >= 95.f
      && (bHoveredShrine || HoveredDungeonSlot != INDEX_NONE)) {
   const float TooltipW = FMath::Min(260.f, MapWidth - 12.f);
   // Clip very long authored titles to the information card width.
   const int32 TooltipNameChars = TooltipW < 200.f ? 20 : 29;
   const float TooltipH = 53.f;
   const float TooltipX = FMath::Clamp(AtlasPointerX + 12.f,
       MapLeft + 4.f, MapLeft + MapWidth - TooltipW - 4.f);
   const float TooltipY = FMath::Clamp(AtlasPointerY - TooltipH - 12.f,
       MapTop + 4.f, MapTop + MapHeight - TooltipH - 4.f);
   DrawRect(FLinearColor(0.045f, 0.044f, 0.052f, 0.98f),
       TooltipX, TooltipY, TooltipW, TooltipH);
   DrawRect(FLinearColor(0.58f, 0.48f, 0.33f),
       TooltipX, TooltipY, TooltipW, 2.f);
   if (bHoveredShrine) {
    DrawText(HoveredShrineTitle.Left(TooltipNameChars),
        FLinearColor(0.95f, 0.82f, 0.65f), TooltipX + 7.f, TooltipY + 6.f,
        nullptr, Scale * 0.77f);
    DrawText(bHoveredActiveRespawn ? TEXT("Active respawn shrine") : TEXT("Discovered Shrine"),
        FLinearColor(0.82f, 0.80f, 0.75f), TooltipX + 7.f, TooltipY + 22.f,
        nullptr, Scale * 0.68f);
    DrawText(TEXT("Permanent discovery"), FLinearColor(0.76f, 0.76f, 0.72f),
        TooltipX + 7.f, TooltipY + 37.f, nullptr, Scale * 0.60f);
   } else {
    const bool bDungeonCleared = Hero->HasDefeatedDungeonBoss(
        HoveredDungeonSlot / 5, HoveredDungeonSlot % 5);
    DrawText(FString(AtlasDungeonTitles[HoveredDungeonSlot]).Left(TooltipNameChars),
        FLinearColor(0.95f, 0.82f, 0.65f), TooltipX + 7.f, TooltipY + 6.f,
        nullptr, Scale * 0.77f);
    DrawText(FString::Printf(TEXT("%s | Dungeon %02d"),
        AtlasRegions[HoveredDungeonSlot / 5], HoveredDungeonSlot + 1).Left(42),
        FLinearColor(0.82f, 0.80f, 0.75f), TooltipX + 7.f, TooltipY + 22.f,
        nullptr, Scale * 0.65f);
    int TreasureStates[12]{};
    for(int Chamber=1;Chamber<=12;++Chamber)
     TreasureStates[Chamber-1]=Hero->GetDungeonTreasureState(HoveredDungeonSlot/5,HoveredDungeonSlot%5,Chamber);
    const auto Treasure=MoonfallWorldQuest::KnownTreasure(TreasureStates,12);
    FString DungeonStatus=bDungeonCleared?TEXT("Boss defeated"):TEXT("Boss pending");
    if(Treasure.Unclaimed>0)
     DungeonStatus+=FString::Printf(TEXT(" | Loot left: %d"),Treasure.Unclaimed);
    else if(Treasure.Claimed>0)
     DungeonStatus+=FString::Printf(TEXT(" | Loot taken: %d"),Treasure.Claimed);
    DrawText(DungeonStatus,
        FLinearColor(0.76f, 0.76f, 0.72f), TooltipX + 7.f, TooltipY + 37.f,
        nullptr, Scale * 0.60f);
   }
  }
  // Fixed compass: Unreal's +Y world axis points up on this XY projection.
  DrawText(TEXT("N"), FLinearColor(0.91f, 0.78f, 0.52f),
      MapLeft + MapWidth - 22.f, MapTop + 8.f, nullptr, Scale * 0.88f);
  DrawRect(FLinearColor(0.91f, 0.78f, 0.52f),
      MapLeft + MapWidth - 19.f, MapTop + 27.f, 2.f, 12.f);
  // Readable in every region, including ones with no discovered entrances.
  DrawText(MapWidth >= 430.f ? TEXT("Gold: hero / goal | cyan: shrine | violet: respawn")
      : TEXT("Gold: hero / goal | cyan: shrine"),
      FLinearColor(0.82f, 0.77f, 0.67f), MapLeft, MapTop + MapHeight + 5.f,
      nullptr, Scale * 0.68f);
  if (NearestKnownDungeonSlot != INDEX_NONE) {
   const int32 Meters = FMath::Clamp(
       FMath::RoundToInt(FMath::Sqrt(NearestKnownDungeonDistanceSq) * 0.01f), 0, 999999);
   const FString GoalName = FString(AtlasDungeonTitles[NearestKnownDungeonSlot])
       .Left(MapWidth >= 500.f ? 28 : 17);
   const FString GoalText = MapWidth >= 315.f
       ? FString::Printf(TEXT("%s | D%02d | %d m straight line"),
           *GoalName, NearestKnownDungeonSlot + 1, Meters)
       : FString::Printf(TEXT("D%02d | %d m direct"),
           NearestKnownDungeonSlot + 1, Meters);
   DrawText(GoalText, FLinearColor(0.97f, 0.81f, 0.57f),
       MapLeft, MapTop + MapHeight + 20.f, nullptr, Scale * 0.66f);
  } else {
   DrawText(TEXT("No discovered, uncleared dungeon in selected region"),
       FLinearColor(0.70f, 0.70f, 0.66f), MapLeft, MapTop + MapHeight + 20.f,
       nullptr, Scale * 0.66f);
  }
  DrawLiveMenuHitCue();
  return;
 }
 if (Hero->bOptionsOpen) {
  const auto OptionsViewport=MoonfallMenuScale::Viewport(Canvas->SizeX,Canvas->SizeY);
  const float MenuScale=OptionsViewport.Scale;
  const auto& OriginalChrome=DrawModalChrome;
  const auto& OriginalSigil=DrawMoonfallSigil;
  const auto& OriginalHover=DrawHoverFrame;
  const auto& OriginalRail=DrawSelectionRail;
  const auto& OriginalGlyph=DrawOptionGlyph;
  const auto DrawRect=[this,MenuScale](const FLinearColor& Ink,float X,float Y,float W,float H){
   this->DrawRect(Ink,X*MenuScale,Y*MenuScale,W*MenuScale,H*MenuScale);
  };
  const auto DrawText=[this,MenuScale](const FString& Label,const FLinearColor& Ink,float X,float Y,UFont* Font,float Size){
   this->DrawText(Label,Ink,X*MenuScale,Y*MenuScale,Font,Size*MenuScale);
  };
  const auto DrawModalChrome=[&](float X,float Y,float W,float H,const FLinearColor& Ink){
   OriginalChrome(X*MenuScale,Y*MenuScale,W*MenuScale,H*MenuScale,Ink);
  };
  const auto DrawMoonfallSigil=[&](float X,float Y,float R,const FLinearColor& Ink,int32 Kind){
   OriginalSigil(X*MenuScale,Y*MenuScale,R*MenuScale,Ink,Kind);
  };
  const auto DrawHoverFrame=[&](float X,float Y,float W,float H){
   OriginalHover(X*MenuScale,Y*MenuScale,W*MenuScale,H*MenuScale);
  };
  const auto DrawSelectionRail=[&](float X,float Y,float H){
   if(MenuScale==1.f)OriginalRail(X,Y,H);
   else DrawRect(FLinearColor(1.f,0.80f,0.37f,0.98f),X,Y,4.f,H);
  };
  const auto DrawOptionGlyph=[&](float X,float Y,int32 I,const FLinearColor& Ink){
   OriginalGlyph(X*MenuScale,Y*MenuScale,I,Ink);
  };
  if (OptionsViewport.Width < 264.f || OptionsViewport.Height < 304.f) {
   DrawText(TEXT("OPTIONS | Enlarge window | ESC to close"),
     FLinearColor(1.f,0.87f,0.70f),12.f,14.f,nullptr,0.75f);
   DrawLiveMenuHitCue();
   return;
  }
  const float MenuWidth = FMath::Min(560.f, FMath::Max(240.f, OptionsViewport.Width - 24.f));
  const float MenuHeight = FMath::Min(550.f, FMath::Max(280.f, OptionsViewport.Height - 24.f));
  const float MenuLeft = OptionsViewport.Width * 0.5f - MenuWidth * 0.5f;
  const float MenuTop = OptionsViewport.Height * 0.5f - MenuHeight * 0.5f;
  const auto OptionRows=MoonfallPerformance::OptionLayout(MenuWidth,MenuHeight,Hero->OptionsSelection);
  const float MenuRowGap=OptionRows.Gap;
  const float RowHeight=OptionRows.Height;
  const float FirstRowY = MenuTop + 63.f;
  const bool bCompactOptions = MenuWidth < 420.f;
  DrawRect(FLinearColor(0.04f,0.03f,0.11f,0.94f), MenuLeft, MenuTop, MenuWidth, MenuHeight);
  DrawModalChrome(MenuLeft,MenuTop,MenuWidth,MenuHeight,FLinearColor(0.35f,0.52f,0.70f,0.98f));
  if (MenuWidth>=480.f) DrawMoonfallSigil(MenuLeft+MenuWidth-66.f,MenuTop+25.f,10.f,FLinearColor(0.52f,0.77f,0.95f),2);
  const float OptionsCloseX = MenuLeft + MenuWidth - 42.f;
  DrawRect(FLinearColor(0.37f,0.16f,0.22f,0.96f), OptionsCloseX, MenuTop + 12.f, 28.f, 28.f);
  DrawHoverFrame(OptionsCloseX,MenuTop+12.f,28.f,28.f);
  DrawText(TEXT("X"), FLinearColor::White, OptionsCloseX + 9.f, MenuTop + 16.f, nullptr, 0.9f);
  if(Hero->bCelestialWaitOpen){
   const float Center=MenuLeft+MenuWidth*0.5f;
   const int32 Current=MoonfallLivingSimulation::CelestialMinute(Hero->GetCelestialClockSeconds());
   const int32 Target=(Current+Hero->CelestialWaitHours*60)%1440;
   DrawText(TEXT("CELESTIAL WAIT"),FLinearColor::White,MenuLeft+18.f,MenuTop+17.f,nullptr,0.85f);
   DrawText(FString::Printf(TEXT("%02d:%02d  >  %02d:%02d"),Current/60,Current%60,Target/60,Target%60),
     FLinearColor::White,Center-75.f,MenuTop+54.f,nullptr,0.85f);
   const auto WaitButton=[&](float X,float Y,float W,float H,const TCHAR* Label){
    DrawRect(FLinearColor(0.20f,0.29f,0.41f,0.98f),X,Y,W,H);
    DrawHoverFrame(X,Y,W,H);
    DrawText(Label,FLinearColor::White,X+10.f,Y+10.f,nullptr,0.8f);
   };
   WaitButton(Center-105.f,MenuTop+90.f,50.f,44.f,TEXT("-"));
   WaitButton(Center+55.f,MenuTop+90.f,50.f,44.f,TEXT("+"));
   DrawText(FString::Printf(TEXT("%d h"),Hero->CelestialWaitHours),FLinearColor::White,Center-20.f,MenuTop+100.f,nullptr,0.95f);
   WaitButton(Center-105.f,MenuTop+170.f,100.f,40.f,TEXT("WAIT"));
   WaitButton(Center+5.f,MenuTop+170.f,100.f,40.f,TEXT("CANCEL"));
   DrawText(TEXT("Home/End or D-pad: hours"),FLinearColor::White,MenuLeft+12.f,MenuTop+218.f,nullptr,0.65f);
   DrawText(TEXT("Enter/A: wait | Esc/B: back"),FLinearColor::White,MenuLeft+12.f,MenuTop+238.f,nullptr,0.65f);
   DrawText(Hero->CelestialWaitStatus,FLinearColor(1.f,0.68f,0.48f),MenuLeft+12.f,MenuTop+257.f,nullptr,0.62f);
   DrawLiveMenuHitCue();
   return;
  }
  DrawRect(FLinearColor(0.18f,0.29f,0.37f,0.98f),MenuLeft+10.f,MenuTop+42.f,80.f,18.f);
  DrawHoverFrame(MenuLeft+10.f,MenuTop+42.f,80.f,18.f);
  DrawText(TEXT("WAIT [A]"),FLinearColor::White,MenuLeft+14.f,MenuTop+43.f,nullptr,0.65f);
  DrawText(bCompactOptions ? TEXT("MOONFALL | OPTIONS") : TEXT("MOONFALL | GRAPHICS & ACCESSIBILITY"),
      FLinearColor::White, MenuLeft + 18.f, MenuTop + 17.f, nullptr, bCompactOptions ? 0.83f : 1.05f);
  const float ReportX=MenuLeft+MenuWidth-150.f;
  DrawRect(FLinearColor(0.18f,0.29f,0.37f,0.98f),ReportX,MenuTop+42.f,140.f,18.f);
  DrawHoverFrame(ReportX,MenuTop+42.f,140.f,18.f);
  const FString ReportLabel=Hero->GetBugReportStatus().IsEmpty()
      ? TEXT("REPORT [F8/R3]") : Hero->GetBugReportStatus();
  DrawText(ReportLabel,FLinearColor::White,ReportX+5.f,MenuTop+43.f,nullptr,0.65f);
  UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr;
  if (Settings) {
   float ScalePct = 100.f, ScaleNormalized = 0.f, ScaleMin = 50.f, ScaleMax = 100.f;
   Settings->GetResolutionScaleInformationEx(ScalePct, ScaleNormalized, ScaleMin, ScaleMax);
   const FIntPoint Res = Settings->GetScreenResolution();
   // Short, readable values leave room for real mouse +/- targets on every row.
   const FString ResLabel = Res == FIntPoint(1280,720) ? TEXT("720p")
     : Res == FIntPoint(1920,1080) ? TEXT("1080p")
     : Res == FIntPoint(2560,1440) ? TEXT("1440p")
     : Res == FIntPoint(3840,2160) ? TEXT("4K UHD")
     : FString::Printf(TEXT("%dx%d"), Res.X, Res.Y);
   const int32 Quality = Settings->GetOverallScalabilityLevel();
   const FString QualityName[] = {TEXT("Low"), TEXT("Med"), TEXT("High"), TEXT("Epic")};
   const FString FrameStatus = Hero->FrameGenerationPreference == 0 ? TEXT("Off")
     : Hero->FrameGenerationPreference == 1 ? TEXT("Auto") : TEXT("On");
   const FString Names[] = {TEXT("Resolution"), TEXT("Render scale"), TEXT("Quality"),
     TEXT("Frame gen"), TEXT("Reduced motion"), TEXT("Combat text"), TEXT("Boss alerts"),
     TEXT("Display mode"), TEXT("FPS limit"), TEXT("Camera FOV"), TEXT("Camera shoulder"), TEXT("Dynamic FOV")};
   const FString CompactNames[] = {TEXT("Res"), TEXT("Scale"), TEXT("Quality"),
     TEXT("Frame"), TEXT("Motion"), TEXT("Text"), TEXT("Alerts"), TEXT("Mode"), TEXT("FPS cap"), TEXT("FOV"), TEXT("Shoulder"), TEXT("FOV FX")};
   const FString Values[] = {ResLabel, FString::Printf(TEXT("%.0f%%"), ScalePct),
     Quality>=0&&Quality<4 ? QualityName[Quality] : FString(TEXT("Custom")), FrameStatus, Hero->bReduceMotion ? TEXT("On") : TEXT("Off"),
     FString::Printf(TEXT("%.0f%%"), Hero->CombatTextScale * 100.f),
     FString::Printf(TEXT("%.0f%%"), Hero->BossWarningScale * 100.f),
     Settings->GetFullscreenMode() == EWindowMode::Windowed ? TEXT("Windowed") : Settings->GetFullscreenMode() == EWindowMode::WindowedFullscreen ? TEXT("Borderless") : TEXT("Fullscreen"),
     Settings->GetFrameRateLimit()>0.f?FString::Printf(TEXT("%.0f FPS"),Settings->GetFrameRateLimit()):FString(TEXT("Uncapped")),
     FString::Printf(TEXT("%.0f deg"),FMath::IsFinite(Hero->CameraBaseFov)?FMath::Clamp(Hero->CameraBaseFov,60.f,120.f):90.f),
     Hero->CameraShoulder<0?TEXT("Left"):Hero->CameraShoulder>0?TEXT("Right"):TEXT("Center"),
     Hero->CameraFovMode<=0?TEXT("Fixed"):Hero->CameraFovMode==1?TEXT("Subtle"):Hero->CameraFovMode==2?TEXT("Normal"):TEXT("Wide")};
   const float MinusX = MenuLeft + MenuWidth - 145.f;
   const float PlusX = MenuLeft + MenuWidth - 37.f;
   // Options mouse hover is visual only; clicks still choose and adjust explicitly.
   float OptionsCursorX = -1.f, OptionsCursorY = -1.f;
   bool bOptionsCursorVisible = false;
   if (const APlayerController* PC = Cast<APlayerController>(Hero->GetController()))
    bOptionsCursorVisible = PC->bShowMouseCursor
      && PC->GetMousePosition(OptionsCursorX, OptionsCursorY);
   OptionsCursorX=OptionsViewport.ToLogical(OptionsCursorX);
   OptionsCursorY=OptionsViewport.ToLogical(OptionsCursorY);
   for (int32 Row=0; Row<OptionRows.Count; ++Row) {
    const int32 i=OptionRows.First+Row;
    const float Y = FirstRowY + Row * MenuRowGap;
    const bool bSelected = Hero->OptionsSelection == i;
    const bool bHoveredRow = bOptionsCursorVisible
      && OptionsCursorX >= MenuLeft + 10.f && OptionsCursorX <= MenuLeft + MenuWidth - 10.f
      && OptionsCursorY >= Y && OptionsCursorY <= Y + RowHeight;
    DrawRect(bSelected ? FLinearColor(0.22f,0.18f,0.36f,0.98f)
                       : bHoveredRow ? FLinearColor(0.15f,0.18f,0.29f,0.96f)
                       : FLinearColor(0.09f,0.08f,0.16f,0.94f),
       MenuLeft + 10.f, Y, MenuWidth - 20.f, RowHeight);
    if (bSelected) DrawSelectionRail(MenuLeft+10.f,Y,RowHeight);
    DrawHoverFrame(MenuLeft+10.f,Y,MenuWidth-20.f,RowHeight);
    if (!bCompactOptions && MenuWidth>=480.f && RowHeight>=24.f)
     DrawOptionGlyph(MenuLeft+25.f,Y+RowHeight*0.5f,i,
       bSelected?FLinearColor(0.98f,0.83f,0.47f):FLinearColor(0.54f,0.73f,0.91f));
    const float OptionTextFit=FMath::Clamp(RowHeight/22.f,.45f,1.f);
    DrawText(bCompactOptions ? CompactNames[i] : Names[i], bSelected ? FLinearColor(0.96f,0.86f,0.56f) : FLinearColor::White,
       MenuLeft + (bCompactOptions?17.f:38.f), Y + 3.f, nullptr, (bCompactOptions ? 0.65f : 0.85f)*OptionTextFit);
    const float ButtonHeight = FMath::Min(26.f, RowHeight);
    const bool bMinusHover = bOptionsCursorVisible && OptionsCursorX >= MinusX
      && OptionsCursorX <= MinusX + 25.f && OptionsCursorY >= Y
      && OptionsCursorY <= Y + ButtonHeight;
    const bool bPlusHover = bOptionsCursorVisible && OptionsCursorX >= PlusX
      && OptionsCursorX <= PlusX + 25.f && OptionsCursorY >= Y
      && OptionsCursorY <= Y + ButtonHeight;
    const FLinearColor IdleButton(0.20f,0.25f,0.37f,0.98f);
    const FLinearColor HoverButton(0.35f,0.45f,0.60f,0.98f);
    DrawRect(bMinusHover ? HoverButton : IdleButton, MinusX, Y, 25.f, ButtonHeight);
    DrawRect(bPlusHover ? HoverButton : IdleButton, PlusX, Y, 25.f, ButtonHeight);
    DrawHoverFrame(MinusX,Y,25.f,ButtonHeight);
    DrawHoverFrame(PlusX,Y,25.f,ButtonHeight);
    DrawText(TEXT("-"), FLinearColor::White, MinusX + 9.f, Y + 2.f, nullptr, 0.95f);
    DrawText(TEXT("+"), FLinearColor::White, PlusX + 7.f, Y + 2.f, nullptr, 0.95f);
    DrawText(Values[i], FLinearColor(0.75f,0.90f,1.f), MinusX + 31.f, Y + 3.f,
      nullptr, (bCompactOptions ? 0.57f : 0.72f)*OptionTextFit);
   }
  }
  if(OptionRows.Paged){
   const float PageY=MenuTop+MenuHeight-88.f;
   DrawRect(FLinearColor(.18f,.29f,.37f,.98f),MenuLeft+10.f,PageY,MenuWidth-20.f,26.f);
   DrawHoverFrame(MenuLeft+10.f,PageY,MenuWidth-20.f,26.f);
   DrawText(OptionRows.First==0?TEXT("NEXT PAGE  1/2 >"):TEXT("< PREVIOUS PAGE  2/2"),FLinearColor::White,MenuLeft+17.f,PageY+4.f,nullptr,.75f);
  }
  // Show concise, setting-specific help without covering the rows on small screens.
  const FString SettingHelp[] = {
    TEXT("Choose an available screen resolution"),
    TEXT("Adjust image sharpness and performance"),
    TEXT("Higher quality may reduce frame rate"),
    TEXT("Frame generation is a preference only; no runtime integration."),
    TEXT("Reduce impact shake and camera motion"),
    TEXT("Scale damage numbers in combat"),
    TEXT("Scale the visibility of boss warnings"),
    TEXT("Choose Windowed, Borderless or Fullscreen"),
    TEXT("Limit FPS for steadier frame delivery; zero is uncapped"),
    TEXT("Set base FOV at 16:9: 60 to 120 degrees"),
    TEXT("Choose left, centered or right third-person framing"),
    TEXT("Adjust automatic FOV changes; Reduced Motion takes priority")
  };
  const FString CompactHelp[] = {
    TEXT("Screen resolution"), TEXT("Render scaling"), TEXT("Graphics preset"),
    TEXT("FG preference only (inactive)"), TEXT("Less camera motion"),
    TEXT("Damage text size"), TEXT("Boss alert size"), TEXT("Window mode"), TEXT("Limit FPS; zero is uncapped"), TEXT("Camera view angle"), TEXT("Left / Center / Right"), TEXT("Automatic FOV strength")
  };
  const int32 HelpIndex = FMath::Clamp(Hero->OptionsSelection, 0, MoonfallPerformance::OptionCount-1);
  FString HelpText = bCompactOptions ? CompactHelp[HelpIndex] : SettingHelp[HelpIndex];
  // Clarify 4K UHD's 3840x2160 output size and how render scale affects cost.
  // This is guidance, never a hidden automatic graphics-setting change.
  if (Settings && Settings->GetScreenResolution() == FIntPoint(3840,2160)) {
   if (HelpIndex == 0)
    HelpText = bCompactOptions ? TEXT("4K UHD: 3840x2160") : TEXT("4K UHD: 3840 x 2160 output; use render scale for performance");
   else if (HelpIndex == 1)
    HelpText = bCompactOptions ? TEXT("4K render scale: quality vs FPS")
      : TEXT("4K render scale: 100% is sharpest; reduce for performance");
  }
  // Static hardware inventory only; no per-frame WMI, benchmark or settings change.
  if (MenuWidth>=480.f && MenuHeight>=460.f) {
   static const uint64 RAMGiB=FPlatformMemory::GetConstants().TotalPhysical/(1024ull*1024ull*1024ull);
   static const int32 Threads=FPlatformMisc::NumberOfCoresIncludingHyperthreads();
   const int64 VideoBytes=Hero->GetAuditDedicatedVideoMemory();
   const FString VRAM=VideoBytes>0
      ? FString::Printf(TEXT("%.1f GiB VRAM"),double(VideoBytes)/(1024.0*1024.0*1024.0))
      : TEXT("VRAM unknown");
   const FString Audit=FString::Printf(TEXT("PC AUDIT | %llu GiB RAM | %d CPU threads | %s"),
       static_cast<unsigned long long>(RAMGiB), Threads,*VRAM);
   DrawText(Audit,FLinearColor(0.68f,0.84f,0.91f),MenuLeft+15.f,MenuTop+MenuHeight-67.f,nullptr,0.65f);
   if (MenuHeight>=510.f) {
    const auto& Sample=Hero->GetPerformanceAudit();
    const bool bFreshSample=MoonfallPerformance::FreshSample(Hero->GetPerformanceSampleAge(FPlatformTime::Seconds()));
    float CurrentScale=100.f, Normalized=0.f, MinScale=50.f, MaxScale=100.f;
    if (Settings) Settings->GetResolutionScaleInformationEx(CurrentScale,Normalized,MinScale,MaxScale);
    const auto Action=bFreshSample?MoonfallPerformance::Recommend(Sample,
      Settings?Settings->GetOverallScalabilityLevel():-1,CurrentScale,FMath::Max(50.f,MinScale),Settings?Settings->GetFrameRateLimit():0.f)
      :MoonfallPerformance::EAction::Collect;
    const TCHAR* Hint=Sample.Ready&&!bFreshSample?TEXT("Stale - resume play"):
      Action==MoonfallPerformance::EAction::LowerPreset?TEXT("Lower preset"):
      Action==MoonfallPerformance::EAction::LowerRenderScale?TEXT("Lower scale"):
      Action==MoonfallPerformance::EAction::AtMinimum?TEXT("Try lower resolution"):
      Action==MoonfallPerformance::EAction::ReviewHitches?TEXT("Review stutters"):
      Action==MoonfallPerformance::EAction::Keep?TEXT("Keep & monitor"):TEXT("Collecting");
    const auto Stage=bFreshSample?MoonfallPerformance::LikelyStage(Hero->GetStageAudit(),Sample):MoonfallPerformance::EStage::Unknown;
    const TCHAR* StageLabel=Stage==MoonfallPerformance::EStage::GPU?TEXT("GPU"):
      Stage==MoonfallPerformance::EStage::Game?TEXT("Game CPU"):
      Stage==MoonfallPerformance::EStage::Render?TEXT("Render CPU"):
      Stage==MoonfallPerformance::EStage::Balanced?TEXT("Mixed"):TEXT("Unknown");
    const FString Timing=Sample.Ready
      ? FString::Printf(TEXT("%.0f FPS | 1%% low %.0f | %u hitches | %s"),
           Sample.AverageFPS,Sample.OnePercentLowFPS,Sample.Hitches,Hint)
      : TEXT("PC AUDIT | Play to collect frame timing");
    DrawText(Timing,FLinearColor(0.68f,0.84f,0.91f),MenuLeft+15.f,MenuTop+MenuHeight-85.f,nullptr,0.65f);
    // Report the active RHI, not a guessed adapter from Windows enumeration.
    // Names are bounded for layout; absence of a renderer is explicitly unknown.
    if (MenuHeight>=540.f) {
     const FString Adapter=GRHIAdapterName.IsEmpty()?TEXT("Unknown GPU"):GRHIAdapterName.Left(40);
     const FString API=GDynamicRHI?FString(GDynamicRHI->GetName()).Left(12):TEXT("Unknown");
     const FString Renderer=FString::Printf(TEXT("%s | %s | likely: %s"),*Adapter,*API,StageLabel);
     // Texture pool data is available in the audit getters, never presented
     // as total GPU allocation or as evidence of sufficient VRAM.
     DrawText(Renderer.Left(50),FLinearColor(0.68f,0.84f,0.91f),MenuLeft+15.f,MenuTop+42.f,nullptr,0.55f);
    }
   }
  }
  const bool bExitArmed=Hero->IsCharacterExitArmed();
  const FString SaveHelp=bExitArmed?FString(TEXT("Confirm exit again; Esc/B cancels")):
      Hero->GetCharacterSaveStatus().IsEmpty()?HelpText:Hero->GetCharacterSaveStatus();
  DrawText(SaveHelp,FLinearColor(0.74f,0.81f,0.91f),MenuLeft+15.f,
     MenuTop+MenuHeight-48.f,nullptr,bCompactOptions?0.60f:0.72f);
  const float Half=MenuWidth*0.5f,SaveY=MenuTop+MenuHeight-28.f;
  DrawRect(FLinearColor(.18f,.32f,.26f,.98f),MenuLeft+10.f,SaveY,Half-13.f,22.f);
  DrawHoverFrame(MenuLeft+10.f,SaveY,Half-13.f,22.f);
  DrawText(TEXT("SAVE [F5/X]"),FLinearColor::White,MenuLeft+15.f,SaveY+3.f,nullptr,.65f);
  DrawRect(bExitArmed?FLinearColor(.52f,.27f,.15f,.98f):FLinearColor(.30f,.22f,.25f,.98f),MenuLeft+Half+3.f,SaveY,Half-13.f,22.f);
  DrawHoverFrame(MenuLeft+Half+3.f,SaveY,Half-13.f,22.f);
  DrawText(bExitArmed?TEXT("CONFIRM EXIT"):TEXT("EXIT [F2/Y]"),FLinearColor::White,MenuLeft+Half+8.f,SaveY+3.f,nullptr,.60f);
  DrawLiveMenuHitCue();
  return;
 }
 if (Hero->bInventoryOpen) {
  if (Canvas->SizeX < 304.f || Canvas->SizeY < 304.f) {
   DrawText(Hero->bCharacterStatsOpen
     ? TEXT("CHARACTER | Enlarge window | ESC: back")
     : TEXT("INVENTORY | Enlarge window | B / ESC: close"),
     FLinearColor(1.f,0.87f,0.70f),12.f,14.f,nullptr,0.72f);
   DrawLiveMenuHitCue();
   return;
  }
  if(Hero->IsRunePanelOpen()){
   using namespace MoonfallRuneSockets;
   const auto RuneLayout=MoonfallMenuScale::RunePanel(Canvas->SizeX,Canvas->SizeY);
   const float PW=RuneLayout.Width,L=RuneLayout.Left,T=RuneLayout.Top,S=RuneLayout.View.Scale;
   const auto OriginalChrome=DrawModalChrome;
   const auto DrawRect=[this,S](const FLinearColor& Ink,float X,float Y,float W,float H){this->DrawRect(Ink,X*S,Y*S,W*S,H*S);};
   const auto DrawText=[this,S](const FString& Label,const FLinearColor& Ink,float X,float Y,UFont* Font,float Size){this->DrawText(Label,Ink,X*S,Y*S,Font,Size*S);};
   const auto DrawModalChrome=[&OriginalChrome,S](float X,float Y,float W,float H,const FLinearColor& Ink){OriginalChrome(X*S,Y*S,W*S,H*S,Ink);};
   const float Scale=PW<400.f?0.63f:0.82f;
   const auto Ink=[](Color C)->FLinearColor{
    switch(C){
     case Color::Red:return {0.94f,0.30f,0.34f};
     case Color::Yellow:return {0.96f,0.82f,0.30f};
     case Color::Blue:return {0.38f,0.64f,0.98f};
     case Color::Orange:return {0.96f,0.52f,0.24f};
     case Color::Purple:return {0.75f,0.47f,0.95f};
     case Color::Green:return {0.40f,0.85f,0.50f};
     case Color::Prismatic:return {0.51f,0.93f,0.89f};
     case Color::Meta:return {0.83f,0.85f,0.94f};
     default:return {0.38f,0.40f,0.45f};
    }
   };
   DrawRect(FLinearColor(0.035f,0.04f,0.075f,0.99f),L,T,PW,280.f);
   DrawModalChrome(L,T,PW,280.f,FLinearColor(0.55f,0.48f,0.76f,1.f));
   DrawText(TEXT("RUNES  |  RUNECRAFTING"),FLinearColor::White,L+12.f,T+12.f,nullptr,Scale);
   DrawRect(FLinearColor(0.36f,0.16f,0.22f),L+PW-40.f,T+10.f,30.f,30.f);
   DrawText(TEXT("X"),FLinearColor::White,L+PW-30.f,T+16.f,nullptr,0.8f);
   const int32 Mode=Hero->bRuneFormulaMode?3:Hero->bRuneForgeMode?(Hero->bRuneCraftableOnly?2:1):0;
   for(int I=0;I<4;++I){
    const float X=L+I*PW/4.f;
    DrawRect(Mode==I?FLinearColor(0.28f,0.23f,0.48f):FLinearColor(0.12f,0.15f,0.22f),X,T+46.f,PW/4.f-2.f,32.f);
    DrawText(I==0?TEXT("SOCKETS"):I==1?TEXT("RECIPES"):I==2?TEXT("CRAFTABLE"):TEXT("FORMULAS"),FLinearColor::White,X+5.f,T+53.f,nullptr,Scale*0.78f);
   }
   const int32 Index=Hero->GetRunePanelBagIndex();
   const auto Quote=Hero->GetRuneForgeQuote();
   const auto Formula=Hero->bRuneFormulaMode&&Hero->IsRuneFormulaKnown(Hero->RuneFormulaId)?MoonfallGeneratedRecipes::Decode(Hero->RuneFormulaId):MoonfallGeneratedRecipes::Formula{};
   if(!Hero->bRuneForgeMode){
    for(int I=0;I<3;++I){
     const float X=L+I*PW/3.f;
     const auto C=static_cast<Color>(Hero->GetRunePanelSocketColor(I));
     const auto R=static_cast<Rune>(Hero->GetBagSocketRune(Index,I));
     const auto Tint=Ink(C);
     DrawRect(FLinearColor(Tint.R*0.25f,Tint.G*0.25f,Tint.B*0.25f,1.f),X+3.f,T+86.f,PW/3.f-6.f,40.f);
     if(I==Hero->RunePanelSocket)DrawRect(Tint,X+3.f,T+86.f,PW/3.f-6.f,3.f);
     DrawText(C==Color::None?TEXT("LOCKED"):ValidRune(R)?TEXT("FILLED"):TEXT("EMPTY"),Tint,X+8.f,T+93.f,nullptr,Scale);
     if(ValidRune(R))DrawText(FString(ANSI_TO_TCHAR(Catalog[int(R)].Name)).Left(PW<400.f?12:22),FLinearColor::White,X+8.f,T+109.f,nullptr,Scale*0.8f);
    }
   }else{
    const int32 Rank=Hero->GetJewelcraftingRank();
    const int32 Progress=Hero->GetJewelcraftingRankProgress();
    const FString RankLine=Rank==10?FString(TEXT("RUNECRAFTING 10 / 10 MAX")):
        Quote.Ready()&&Quote.ResultRank>Rank?FString::Printf(TEXT("Rank %d -> %d | %d/5"),Rank,Quote.ResultRank,Quote.ResultRankProgress):
        FString::Printf(TEXT("RUNECRAFTING %d / 10 | %d/5"),Rank,Progress);
    const float InfoWidth=PW-124.f;
    DrawText(RankLine.Left(PW<400.f?26:40),FLinearColor(0.85f,0.75f,0.97f),L+12.f,T+86.f,nullptr,Scale*0.82f);
    DrawRect(FLinearColor(0.16f,0.17f,0.23f),L+12.f,T+101.f,InfoWidth,4.f);
    DrawRect(FLinearColor(0.78f,0.56f,0.94f),L+12.f,T+101.f,InfoWidth*Progress/5.f,4.f);
    const FString FundsLine=Quote.Ready()?FString::Printf(TEXT("Salvage %d -> %d"),Hero->Salvage,Quote.ResultSalvage):
        FString::Printf(TEXT("Salvage: %d | Qty %d"),Hero->Salvage,Hero->RuneForgeQuantity);
    DrawText(FundsLine,FLinearColor::White,L+12.f,T+109.f,nullptr,Scale*0.75f);
    const int32 QuantityLimit=Hero->bRuneCraftableOnly?FMath::Max(1,Quote.Available):MaxForgeBatch;
    const FLinearColor QuantityEnabled(0.24f,0.28f,0.39f),QuantityDisabled(0.14f,0.16f,0.20f);
    DrawRect(Hero->RuneForgeQuantity>1?QuantityEnabled:QuantityDisabled,L+PW-100.f,T+86.f,48.f,40.f);
    DrawRect(Hero->RuneForgeQuantity<QuantityLimit?QuantityEnabled:QuantityDisabled,L+PW-50.f,T+86.f,48.f,40.f);
    DrawText(TEXT("-"),FLinearColor::White,L+PW-84.f,T+97.f,nullptr,Scale);
    DrawText(TEXT("+"),FLinearColor::White,L+PW-34.f,T+97.f,nullptr,Scale);
    const int32 NextUnlock=Hero->GetNextRuneUnlockRank();
    const int32 Unlocked=Hero->GetUnlockedRuneRecipeCount();
    const FString UnlockLine=NextUnlock>0?(Quote.Ready()&&Quote.NewRecipes>0?
        FString::Printf(TEXT("Recipes %d -> %d/%d (+%d)"),Unlocked,Unlocked+Quote.NewRecipes,RuneCount-1,Quote.NewRecipes):
        NextUnlock>Hero->GetRunecraftingRecipeRankLimit()?FString::Printf(TEXT("Find rank recipe | Dungeon treasure (%d/9)"),Hero->GetRunecraftingRecipeRankLimit()-1):
        FString::Printf(TEXT("Recipes %d/%d | R%d in %d crafts"),Unlocked,RuneCount-1,NextUnlock,Hero->GetCraftsUntilJewelcraftingRank(NextUnlock))):
        FString::Printf(TEXT("Recipes %d/%d unlocked"),Unlocked,RuneCount-1);
    DrawText(Hero->bRuneFormulaMode?(!Formula.Valid()?FString(TEXT("No learned recipe selected")):Hero->RuneFormulaStep==MoonfallGeneratedRecipes::StepCount+1?
      FString::Printf(TEXT("Learned treasure | %s"),*Hero->GetRuneFormulaDiscoveryLabel(Hero->RuneFormulaId)):Hero->RuneFormulaStep==MoonfallGeneratedRecipes::StepCount?
      FString::Printf(TEXT("Formula #%d | SMART"),Hero->RuneFormulaId+1):
      FString::Printf(TEXT("Formula #%d | %s"),Hero->RuneFormulaId+1,
        Hero->RuneFormulaStep==MoonfallGeneratedRecipes::StepCount-1?TEXT("H: find craftable"):*FString::Printf(TEXT("Jump %d"),MoonfallGeneratedRecipes::StepSize(Hero->RuneFormulaStep)))):UnlockLine,FLinearColor(0.78f,0.82f,0.94f),L+12.f,T+126.f,nullptr,Scale*0.72f);
   }
   const Rune SelectedRune=static_cast<Rune>(Hero->RunePanelChoice);
   const Rune R=Hero->bRuneFormulaMode?(Formula.Valid()?Formula.Output:Rune::Empty):
     Hero->bRuneForgeMode&&ForgeRecipe(SelectedRune).RequiredRank>Hero->GetRunecraftingRecipeRankLimit()?Rune::Empty:SelectedRune;
   DrawRect(FLinearColor(0.17f,0.20f,0.30f),L,T+138.f,PW,34.f);
   DrawText(TEXT("<"),FLinearColor::White,L+12.f,T+146.f,nullptr,1.f);
   DrawText(TEXT(">"),FLinearColor::White,L+PW-25.f,T+146.f,nullptr,1.f);
   const FString Name=ValidRune(R)?FString(ANSI_TO_TCHAR(Catalog[int(R)].Name)):
       FString(Hero->bRuneForgeMode?TEXT("No craftable recipes"):TEXT("Remove rune"));
   DrawText(Name.Left(PW<400.f?24:44),ValidRune(R)?Ink(RuneColor(R)):FLinearColor::White,L+48.f,T+146.f,nullptr,Scale);
   if(Hero->bRuneFormulaMode&&Formula.Valid()){
    const auto Base=ForgeRecipe(Formula.Output);
    const int32 N=Hero->RuneForgeQuantity;
    const int32 Mastery=MoonfallGeneratedRecipes::MasteryDiscount(Hero->GetJewelcraftingRank());
    FString Costs=FString::Printf(TEXT("R%d | %d salvage (-%d%% mastery)"),Formula.RequiredRank,
      MoonfallGeneratedRecipes::MasteryCost(Formula.Salvage,Hero->GetJewelcraftingRank())*N,Mastery);
    if(Base.Copies>0)Costs+=FString::Printf(TEXT(" | Base %d/%d"),Hero->GetLooseRuneCount(int(Base.Input)),Base.Copies*N);
    DrawText(Costs,FLinearColor::White,L+12.f,T+174.f,nullptr,Scale*0.82f);
    for(int I=0;I<3;++I){
     const int32 Have=Hero->GetLooseRuneCount(int(Formula.Catalyst[I])),Need=Formula.Copies[I]*N;
     DrawText(FString::Printf(TEXT("%s %d/%d"),ANSI_TO_TCHAR(Catalog[int(Formula.Catalyst[I])].Name),Have,Need),Have>=Need?FLinearColor(0.50f,0.92f,0.64f):FLinearColor(0.98f,0.73f,0.42f),L+12.f,T+186.f+I*8.f,nullptr,Scale*0.65f);
    }
   }else if(Hero->bRuneForgeMode&&!Hero->bRuneFormulaMode&&ValidRune(R)){
    const auto Recipe=ForgeRecipe(R);
    const int32 Owned=Hero->GetLooseRuneCount(int(R));
    const FString CostLine=Quote.Ready()?FString::Printf(TEXT("R%d | %d salvage | Owned %d -> %d"),Recipe.RequiredRank,Quote.SalvageCost,Owned,Quote.ResultOwned):
        Quote.MaterialPlan.Valid?(Quote.ChainProgress.MissingRankRecipes>0?
         FString::Printf(TEXT("Chain %d sal | Find %d rank recipes"),Quote.MaterialPlan.TotalSalvage,Quote.ChainProgress.MissingRankRecipes):
         Quote.ChainProgress.Valid&&Quote.ChainProgress.ExtraTrainingCrafts>0?
         FString::Printf(TEXT("Chain %d sal | +%d rank crafts"),Quote.MaterialPlan.TotalSalvage,Quote.ChainProgress.ExtraTrainingCrafts):
         Quote.MissingChainSalvage>0?FString::Printf(TEXT("Chain %d sal | Need %d more"),Quote.MaterialPlan.TotalSalvage,Quote.MissingChainSalvage):
         FString::Printf(TEXT("Chain: %d salvage | %d prep crafts"),Quote.MaterialPlan.TotalSalvage,Quote.MaterialPlan.PrerequisiteCrafts)):
        FString::Printf(TEXT("Rank %d | %d salvage | %d owned"),Recipe.RequiredRank,Recipe.Salvage*Hero->RuneForgeQuantity,Owned);
    const bool bChainBlocked=Quote.MaterialPlan.Valid&&(Quote.MissingChainSalvage>0||Quote.ChainProgress.ExtraTrainingCrafts>0||Quote.ChainProgress.MissingRankRecipes>0);
    DrawText(CostLine.Left(PW<400.f?36:58),bChainBlocked?FLinearColor(0.98f,0.73f,0.42f):FLinearColor::White,L+12.f,T+176.f,nullptr,Scale*0.9f);
    if(Recipe.Copies>0){
     const FString InputName=FString(ANSI_TO_TCHAR(Catalog[int(Recipe.Input)].Name));
     const FString InputLine=Quote.Ready()?FString::Printf(TEXT("%d -> %d %s"),Quote.IngredientOwned,Quote.ResultIngredients,*InputName):
         FString::Printf(TEXT("%d/%d %s"),Hero->GetLooseRuneCount(int(Recipe.Input)),Recipe.Copies*Hero->RuneForgeQuantity,*InputName);
     const bool bPrep=Hero->RunePrepBookmark.Active()||Quote.TrainingPlan.Ready()||(Quote.MaterialPlan.Valid&&ValidRune(Quote.MaterialPlan.NextPrerequisite));
     if(bPrep)DrawRect(FLinearColor(0.24f,0.20f,0.34f),L+PW-82.f,T+190.f,74.f,18.f);
     DrawText(InputLine.Left(bPrep?(PW<400.f?25:42):(PW<400.f?36:58)),Quote.Valid&&Quote.MissingIngredients>0?FLinearColor(0.98f,0.73f,0.42f):FLinearColor::White,L+12.f,T+191.f,nullptr,Scale*0.85f);
     if(bPrep)DrawText(Hero->RunePrepBookmark.Active()?TEXT("BACK / H"):Quote.TrainingPlan.Ready()?TEXT("TRAIN / H"):TEXT("PREP / H"),FLinearColor::White,L+PW-78.f,T+192.f,nullptr,Scale*0.8f);
    }
    else{
     DrawText(FString::Printf(TEXT("Available batch: %d / %d"),Quote.Available,MaxForgeBatch),FLinearColor::White,L+12.f,T+191.f,nullptr,Scale*0.85f);
     if(Hero->RunePrepBookmark.Active()||Quote.TrainingPlan.Ready()){
      DrawRect(FLinearColor(0.24f,0.20f,0.34f),L+PW-82.f,T+190.f,74.f,18.f);
      DrawText(Hero->RunePrepBookmark.Active()?TEXT("BACK / H"):TEXT("TRAIN / H"),FLinearColor::White,L+PW-78.f,T+192.f,nullptr,Scale*0.8f);
     }
    }
   }else if(ValidRune(R)){
    const auto Socket=static_cast<Color>(Hero->GetRunePanelSocketColor(Hero->RunePanelSocket));
    const bool Match=MatchesColor(Socket,RuneColor(R));
    DrawText(FString::Printf(TEXT("%d owned | %s"),Hero->GetLooseRuneCount(int(R)),Match?TEXT("COLOR MATCH"):TEXT("MISMATCH")),Match?FLinearColor(0.50f,0.92f,0.64f):FLinearColor(0.98f,0.73f,0.42f),L+12.f,T+176.f,nullptr,Scale);
    if(RuneColor(R)==Color::Meta){
     const auto Base=BaseRune(R);
     const TCHAR* Req=Base==Rune::FlamePerk?TEXT("Meta: 2 red + 1 yellow"):Base==Rune::FrostPerk?TEXT("Meta: 2 blue + 1 red"):Base==Rune::RestorationPerk?TEXT("Meta: 2 blue + 1 yellow"):TEXT("Meta: 2 blue + red + yellow");
     const bool Active=Hero->IsRuneMetaActiveOnBagItem(Index,int(R));
     DrawText(FString::Printf(TEXT("%s | %s"),Active?TEXT("ACTIVE"):TEXT("INACTIVE"),Req).Left(PW<400.f?42:70),Active?FLinearColor(0.50f,0.92f,0.64f):FLinearColor(0.95f,0.75f,0.45f),L+12.f,T+191.f,nullptr,Scale*0.8f);
    }else{
     RuneBonuses B{};AddRoundBonus(B,R);
     FString Detail;
     if(B.Strength)Detail+=FString::Printf(TEXT("+%d STR "),B.Strength);
     if(B.Intellect)Detail+=FString::Printf(TEXT("+%d INT "),B.Intellect);
     if(B.Stamina)Detail+=FString::Printf(TEXT("+%d STA "),B.Stamina);
     if(B.CritBps)Detail+=FString::Printf(TEXT("+%.2f%% crit "),B.CritBps/100.f);
     if(B.HasteBps)Detail+=FString::Printf(TEXT("+%.2f%% haste "),B.HasteBps/100.f);
     if(B.ProtectionBps)Detail+=FString::Printf(TEXT("+%.2f%% prot"),B.ProtectionBps/100.f);
     DrawText(Detail.Left(PW<400.f?40:62),FLinearColor::White,L+12.f,T+191.f,nullptr,Scale*0.8f);
    }
   }else DrawText(Hero->bRuneForgeMode?TEXT("Browse ALL RECIPES to plan upgrades"):TEXT("Returns the inserted rune to your inventory"),FLinearColor::White,L+12.f,T+176.f,nullptr,Scale*0.82f);
   const FString Blocker=Hero->GetRunePanelActionBlocker();
   const bool bReady=Blocker.IsEmpty();
   DrawRect(bReady?FLinearColor(0.19f,0.37f,0.30f):FLinearColor(0.25f,0.25f,0.29f),L+8.f,T+210.f,PW-16.f,34.f);
   const TCHAR* Action=Hero->bRuneForgeMode?TEXT("CRAFT"):ValidRune(R)?TEXT("SOCKET RUNE"):TEXT("REMOVE RUNE");
   const FString ActionLabel=Hero->bRuneForgeMode?FString::Printf(TEXT("CRAFT x%d"),Hero->RuneForgeQuantity):FString(Action);
   DrawText(bReady?ActionLabel:ActionLabel+TEXT(" - UNAVAILABLE"),FLinearColor::White,L+18.f,T+218.f,nullptr,Scale);
   const FString Help=!Hero->RunePanelFeedback.IsEmpty()?Hero->RunePanelFeedback:!bReady?Blocker:(Hero->bRuneFormulaMode?FString(TEXT("H/R3: browse mode | Enter/A: craft")):Hero->bRuneForgeMode?FString(TEXT("Left/Right: qty | Enter/A: craft")):FString(TEXT("Enter/A: confirm | Esc/B: back | LB/RB: mode")));
   // Combat integration deliberately suppresses ambiguous duplicate codes.
   if(!Hero->bRuneForgeMode&&Hero->InventoryItemCodes.IsValidIndex(Index)){
    const int32 Code=Hero->InventoryItemCodes[Index];int Copies=0;
    for(int32 Owned:Hero->InventoryItemCodes){if(Owned==Code&&++Copies>1)break;}
    if(Copies>1)DrawText(Hero->IsExactRuneItemWorn(Index)?TEXT("Exact equipped copy"):TEXT("Duplicate gear: equip this copy to activate"),FLinearColor(0.97f,0.72f,0.42f),L+12.f,T+128.f,nullptr,Scale*0.66f);
   }
   DrawText(Help.Left(PW<400.f?42:65),FLinearColor(0.80f,0.84f,0.94f),L+12.f,T+252.f,nullptr,Scale*0.8f);
   DrawLiveMenuHitCue();return;
  }
  if(Hero->CanOpenRunePanel()){
   const float S=MoonfallMenuScale::Viewport(Canvas->SizeX,Canvas->SizeY).Scale;
   DrawRect(FLinearColor(0.24f,0.19f,0.39f,0.98f),12.f*S,100.f*S,140.f*S,32.f*S);
   DrawHoverFrame(12.f*S,100.f*S,140.f*S,32.f*S);
   DrawText(TEXT("RUNES F11 / HOLD L3"),FLinearColor::White,20.f*S,107.f*S,nullptr,0.58f*S);
  }
  // Inventory and character pages share this transform. The open
  // grimoire surface retains its separate coordinate contract.
  const auto BagViewport=MoonfallMenuScale::Viewport(Canvas->SizeX,Canvas->SizeY,
      Hero->bCharacterStatsOpen||!Hero->bSpellBookOpen);
  const float BagScale=BagViewport.Scale;
  const auto BagRect=[this,BagScale](const FLinearColor& Ink,float X,float Y,float W,float H){
   this->DrawRect(Ink,X*BagScale,Y*BagScale,W*BagScale,H*BagScale);
  };
  const auto BagText=[this,BagScale](const FString& Label,const FLinearColor& Ink,float X,float Y,UFont* Font,float Scale){
   this->DrawText(Label,Ink,X*BagScale,Y*BagScale,Font,Scale*BagScale);
  };
  const auto BagHover=[&DrawHoverFrame,BagScale](float X,float Y,float W,float H){
   DrawHoverFrame(X*BagScale,Y*BagScale,W*BagScale,H*BagScale);
  };
  const auto BagChrome=[&DrawModalChrome,BagScale](float X,float Y,float W,float H,const FLinearColor& Ink){
   DrawModalChrome(X*BagScale,Y*BagScale,W*BagScale,H*BagScale,Ink);
  };
  const auto BagSigil=[&DrawMoonfallSigil,BagScale](float X,float Y,float R,const FLinearColor& Ink,int32 Kind){
   DrawMoonfallSigil(X*BagScale,Y*BagScale,R*BagScale,Ink,Kind);
  };
  const auto BagGearGlyph=[&DrawGearGlyph,BagScale](float X,float Y,float R,int32 Slot,const FLinearColor& Ink){
   DrawGearGlyph(X*BagScale,Y*BagScale,R*BagScale,Slot,Ink);
  };
  const auto BagRail=[&BagRect,&DrawSelectionRail,BagScale](float X,float Y,float H){
   if(BagScale==1.f)DrawSelectionRail(X,Y,H);
   else BagRect(FLinearColor(1.f,0.80f,0.37f,0.98f),X,Y,4.f,H);
  };
  // Canvas-only continuous inventory: no extra actors, widgets, or hidden controls.
  const float PanelWidth = FMath::Min(720.f, FMath::Max(280.f, FMath::Min(BagViewport.Width - 24.f, BagViewport.Width * 0.48f)));
  const float PanelHeight = FMath::Min(860.f, FMath::Max(280.f, BagViewport.Height - 24.f));
  // Dock the inventory and character pane at the right, keeping the world visible to the left.
  const float Left = BagViewport.Width - PanelWidth - 12.f;
  const float Top = (BagViewport.Height - PanelHeight) * 0.5f;
  BagRect(FLinearColor(0.04f, 0.035f, 0.10f, 0.96f), Left, Top, PanelWidth, PanelHeight);
  BagChrome(Left,Top,PanelWidth,PanelHeight,FLinearColor(0.43f,0.52f,0.66f,0.98f));
  if (PanelWidth>=360.f) BagSigil(Left+PanelWidth-23.f,Top+PanelHeight-23.f,
    10.f,FLinearColor(0.84f,0.72f,0.47f),2);
  // The character and full-screen grimoire each paint their own title.
  // Do not draw an underlying inventory label over the active page heading.
  if (!Hero->bCharacterStatsOpen && !Hero->bSpellBookOpen)
   BagText(PanelWidth < 550.f ? TEXT("INVENTORY") : TEXT("MOONFALL  |  INVENTORY"),
    FLinearColor::White, Left + 18.f, Top + 16.f, nullptr, PanelWidth < 550.f ? 0.93f : 1.3f);
  // Shared close button is visible on inventory and character views.
  const float CloseSortWidth = PanelWidth < 550.f ? 105.f : 172.f;
  const float CloseSortX = Left + PanelWidth - CloseSortWidth - 14.f;
  const float CloseButtonX = Hero->bCharacterStatsOpen ? Left + PanelWidth - 42.f : CloseSortX - 36.f;
  BagRect(FLinearColor(0.37f,0.16f,0.22f,0.96f), CloseButtonX, Top + 14.f, 28.f, 28.f);
  BagHover(CloseButtonX,Top+14.f,28.f,28.f);
  BagText(TEXT("X"), FLinearColor::White, CloseButtonX + 9.f, Top + 18.f, nullptr, 0.9f);
  if (Hero->bCharacterStatsOpen) {
   // The same logical geometry serves the character sheet and its pointer.
   const auto& PhysicalCrest=DrawFactionCrest;
   const auto& PhysicalSigil=DrawMoonfallSigil;
   const auto& PhysicalGear=DrawGearGlyph;
   const auto& DrawRect=BagRect;
   const auto& DrawText=BagText;
   const auto& DrawHoverFrame=BagHover;
   const auto& DrawModalChrome=BagChrome;
   const auto DrawFactionCrest=[&](float X,float Y,float R,int32 Faction,const FLinearColor& Ink){
    PhysicalCrest(X*BagScale,Y*BagScale,FMath::Min(21.f,R*BagScale),Faction,Ink);
   };
   const auto DrawMoonfallSigil=[&](float X,float Y,float R,const FLinearColor& Ink,int32 Kind){
    PhysicalSigil(X*BagScale,Y*BagScale,FMath::Min(35.f,R*BagScale),Ink,Kind);
   };
   const auto DrawGearGlyph=[&](float X,float Y,float R,int32 Slot,const FLinearColor& Ink){
    PhysicalGear(X*BagScale,Y*BagScale,FMath::Min(19.f,R*BagScale),Slot,Ink);
   };
   if(bPortraitSpace){
    const float PW=Profile.PortraitWidth,PH=Profile.PortraitHeight;
    const float PX=Profile.PortraitX,PY=Profile.Top;
    const FLinearColor Gold(0.79f,0.65f,0.40f);
    DrawRect(FLinearColor(0.035f,0.04f,0.065f,0.97f),PX,PY,PW,PH);
    DrawModalChrome(PX,PY,PW,PH,Gold);
    const FString ProfileName=Hero->GetSavedCharacterName(true);
    const FString ProfileTitle=ProfileName.IsEmpty()?FString(TEXT("HERO PROFILE")):ProfileName;
    float NameW=0.f,NameH=0.f;
    GetTextSize(ProfileTitle,NameW,NameH,nullptr,.91f*BagScale);
    const float NameScale=NameW>0.f?FMath::Min(.91f,.91f*(PW-28.f)*BagScale/NameW):.91f;
    DrawText(ProfileTitle,FLinearColor::White,PX+14.f,PY+14.f,nullptr,NameScale);
    const float ImageH=FMath::Min(PH-205.f,(PW-24.f)*1.5f),ImageW=ImageH/1.5f;
    const float ImageX=PX+(PW-ImageW)*0.5f,ImageY=PY+47.f;
    DrawRect(FLinearColor(0.09f,0.10f,0.14f),ImageX,ImageY,ImageW,ImageH);
    if(UpdateCharacterPreview(Hero))
     DrawTexture(CharacterTarget,ImageX*BagScale,ImageY*BagScale,ImageW*BagScale,ImageH*BagScale,0.f,0.f,1.f,1.f,FLinearColor::White,BLEND_Opaque);
    else{
     DrawMoonfallSigil(PX+PW*0.5f,ImageY+ImageH*0.44f,25.f,Gold,2);
     DrawText(TEXT("Authored model unavailable"),Gold,PX+14.f,ImageY+ImageH*0.64f,nullptr,0.65f);
    }
    const TCHAR* ViewLabels[]={TEXT("<"),TEXT(">"),TEXT("-"),TEXT("+"),TEXT("Reset")};
    for(int I=0;I<5;++I){
     const auto B=MoonfallCharacterPresentation::ViewButton(Profile,I);
     DrawRect(FLinearColor(0.16f,0.20f,0.26f),B.X,B.Y,B.W,B.H);
     DrawHoverFrame(B.X,B.Y,B.W,B.H);
     DrawText(ViewLabels[I],Gold,B.X+5.f,B.Y+3.f,nullptr,0.61f);
    }
    const float DetailY=PY+PH-122.f;
    DrawText(FString::Printf(TEXT("Level %d | %s"),Hero->Level,*Hero->GetRaceName()),FLinearColor::White,PX+14.f,DetailY,nullptr,0.84f);
    const bool bHealthValid=FMath::IsFinite(Hero->Health)&&FMath::IsFinite(Hero->MaxHealth)&&Hero->MaxHealth>0.f;
    const float HP=bHealthValid?FMath::Clamp(Hero->Health/Hero->MaxHealth,0.f,1.f):0.f;
    DrawText(!bHealthValid?TEXT("Condition unavailable"):HP<=0.f?TEXT("Defeated"):HP<0.30f?TEXT("Critical condition"):HP<0.75f?TEXT("Wounded"):TEXT("Ready"),
      HP<0.30f?FLinearColor(0.95f,0.43f,0.40f):FLinearColor(0.67f,0.85f,0.73f),PX+14.f,DetailY+22.f,nullptr,0.70f);
    DrawRect(FLinearColor(0.21f,0.23f,0.29f),PX+14.f,DetailY+42.f,PW-28.f,6.f);
    if(HP>0.f)DrawRect(FLinearColor(0.71f,0.19f,0.25f),PX+14.f,DetailY+42.f,(PW-28.f)*HP,6.f);
    DrawText(FString::Printf(TEXT("Equipment power %d"),Hero->GetEquipmentPower()),Gold,PX+14.f,DetailY+57.f,nullptr,0.78f);
    int32 Worn=0;
    for(const int32 Code:CachedValidatedEquipmentCodes)if(Code>0)++Worn;
    DrawText(FString::Printf(TEXT("Equipped %d/%d slots"),Worn,MoonfallEquipmentLayout::ActiveSlotCount),
      FLinearColor(0.74f,0.79f,0.86f),PX+14.f,DetailY+79.f,nullptr,0.68f);
    DrawText(TEXT("Original model | Preview"),Gold,PX+14.f,PY+PH-23.f,nullptr,0.58f);
   }
   // Read-only character profile: do not alter existing tab or inventory hit targets.
   // Defense remains reserved in the persisted enum; do not advertise removed controls.
   if(!Hero->bCharacterRacePageOpen&&!Hero->bCharacterRepPageOpen
      &&!Hero->bCharacterProfessionsPageOpen&&Hero->GetSkillMasteryXP(0)>=0){
    namespace M=MoonfallSkillMastery;
    if(Profile.MasteryWidth>0.f){
     const float MW=Profile.MasteryWidth,MX=Profile.MasteryX,MY=Profile.Top;
     const bool bDetailed=Profile.Detailed;
     const float RowH=bDetailed?83.f:64.f,MH=Profile.MasteryHeight;
     DrawRect(FLinearColor(0.04f,0.035f,0.10f,0.96f),MX,MY,MW,MH);
     DrawModalChrome(MX,MY,MW,MH,FLinearColor(0.46f,0.61f,0.58f,1.f));
     DrawText(TEXT("CHARACTER MASTERY"),FLinearColor::White,MX+14,MY+13,nullptr,0.92f);
     DrawText(TEXT("ISOLATED PREVIEW SAVE | bonuses active"),FLinearColor(1.f,0.79f,0.43f),MX+14,MY+35,nullptr,0.60f);
     struct FSkillRow {M::Skill Skill;const TCHAR* Name;const TCHAR* Symbol;const TCHAR* Effect;const TCHAR* Source;FLinearColor Tint;};
     const FSkillRow Rows[]={
      {M::Skill::Swordsmanship,TEXT("Swordsmanship"),TEXT("SW"),TEXT("melee damage"),TEXT("Sword victories"),FLinearColor(0.90f,0.56f,0.40f)},
      {M::Skill::Arcane,TEXT("Arcane"),TEXT("AR"),TEXT("spell damage"),TEXT("Spell victories"),FLinearColor(0.68f,0.55f,0.95f)},
      {M::Skill::Agility,TEXT("Agility"),TEXT("AG"),TEXT("jump velocity"),TEXT("Exploration orbs"),FLinearColor(0.42f,0.78f,0.91f)},
      {M::Skill::Strength,TEXT("Strength"),TEXT("ST"),TEXT("posture damage"),TEXT("Heavy sword victories"),FLinearColor(0.93f,0.74f,0.38f)},
      {M::Skill::Survival,TEXT("Survival"),TEXT("SU"),TEXT("stamina recovery"),TEXT("Completed crafting"),FLinearColor(0.42f,0.79f,0.59f)}
     };
     int32 TotalRanks=0;
     for(const auto& R:Rows)TotalRanks+=FMath::Max(0,Hero->GetSkillMasteryRank(static_cast<int32>(R.Skill)));
     DrawText(FString::Printf(TEXT("TOTAL RANKS %d / %d"),TotalRanks,static_cast<int32>(UE_ARRAY_COUNT(Rows))*M::MaxRank),
        FLinearColor(0.77f,0.82f,0.90f),MX+14,MY+53,nullptr,0.68f);
     for(int32 K=0;K<UE_ARRAY_COUNT(Rows);++K){
      const auto& R=Rows[K];
      const auto P=M::ProfileFor(R.Skill,Hero->GetSkillMasteryXP(static_cast<int32>(R.Skill)));
      if(P.Rank<0)continue;
      const float Y=MY+73.f+K*RowH;
      DrawRect(FLinearColor(0.10f,0.13f,0.19f,0.90f),MX+10,Y,MW-20.f,RowH-3.f);
      DrawRect(R.Tint,MX+15,Y+7,25.f,23.f);
      DrawText(R.Symbol,FLinearColor(0.04f,0.05f,0.07f),MX+18,Y+11,nullptr,0.65f);
      DrawText(R.Name,FLinearColor::White,MX+47,Y+6,nullptr,0.78f);
      DrawText(FString::Printf(TEXT("%d / %d"),P.Rank,M::MaxRank),R.Tint,MX+MW-58.f,Y+6,nullptr,0.73f);
      const float BarX=MX+47.f,BarW=MW-63.f,Gap=3.f,SegW=(BarW-Gap*(M::MaxRank-1))/M::MaxRank;
      const float Partial=P.RequiredXP>0?FMath::Clamp(float(P.RankXP)/float(P.RequiredXP),0.f,1.f):1.f;
      for(int32 I=0;I<M::MaxRank;++I){
       const float X=BarX+I*(SegW+Gap),Fill=I<P.Rank?1.f:I==P.Rank?Partial:0.f;
       DrawRect(FLinearColor(0.21f,0.24f,0.30f),X,Y+27,SegW,7.f);
       if(Fill>0.f)DrawRect(R.Tint,X,Y+27,SegW*Fill,7.f);
      }
      const FString Bonus=P.Rank==M::MaxRank
       ?FString::Printf(TEXT("+%.1f%% %s | MAX"),P.CurrentBps/100.f,R.Effect)
       :FString::Printf(TEXT("+%.1f%% %s | next +%.1f%%"),P.CurrentBps/100.f,R.Effect,P.NextBps/100.f);
      DrawText(Bonus,FLinearColor(0.80f,0.88f,0.85f),MX+15,Y+38,nullptr,0.63f);
      if(bDetailed){
       const FString Detail=P.Rank==M::MaxRank
        ?FString::Printf(TEXT("%d total XP | %s"),P.XP,R.Source)
        :FString::Printf(TEXT("%d XP to next | %s"),P.RequiredXP-P.RankXP,R.Source);
       DrawText(Detail,FLinearColor(0.70f,0.77f,0.85f),MX+15,Y+57,nullptr,0.65f);
      }else{
       DrawText(P.Rank==M::MaxRank?FString(TEXT("MAX RANK")):FString::Printf(TEXT("%d XP to next"),P.RequiredXP-P.RankXP),
        FLinearColor(0.70f,0.77f,0.85f),MX+15,Y+49,nullptr,0.54f);
      }
     }
     int32 Orbs=0,Trails=0,Provinces=0;
     for(int32 Region=0;Region<M::RouteRegions;++Region){
      const int32 Count=Hero->GetRegionMasteryOrbCount(Region);
      Orbs+=FMath::Max(0,Count);
      Trails+=FMath::Max(0,Hero->GetCompletedMasteryTrails(Region));
      if(Count==M::RouteOrbsPerRegion)++Provinces;
     }
     const float FooterY=MY+76.f+5.f*RowH;
     DrawText(FString::Printf(TEXT("Orbs %d/%d | Trails %d/%d"),Orbs,M::WorldRouteCount,Trails,M::RouteRegions*M::TrailsPerRegion),
       FLinearColor(0.95f,0.80f,0.49f),MX+14,FooterY,nullptr,0.70f);
     DrawText(FString::Printf(TEXT("Route regions complete %d/%d"),Provinces,M::RouteRegions),
       FLinearColor(0.76f,0.83f,0.90f),MX+14,FooterY+20.f,nullptr,0.66f);
    }
   }
   // Character sheet is a read-only page. Inventory operations remain locked
   // while it is open; controller and keyboard switch pages with the same input.
   const bool bProfessions=Hero->HasWaterProfessionsPage() && Hero->bCharacterProfessionsPageOpen;
   const TCHAR* CharacterTitle = bProfessions?TEXT("PROFESSIONS"):Hero->bCharacterRepPageOpen
     ? (PanelWidth < 550.f ? TEXT("REPUTATION") : TEXT("MOONFALL  |  REPUTATION"))
     : Hero->bCharacterRacePageOpen
       ? (PanelWidth < 550.f ? TEXT("ANCESTRY") : TEXT("MOONFALL  |  ANCESTRY"))
       : (PanelWidth < 550.f ? TEXT("CHARACTER") : TEXT("MOONFALL  |  CHARACTER"));
   const FString SavedName=Hero->GetSavedCharacterName(true);
   const FString NamedTitle=SavedName.IsEmpty()?FString(CharacterTitle):SavedName;
   float TitleW=0.f,TitleH=0.f;
   const float BaseTitleScale=PanelWidth<550.f?.80f:1.05f;
   GetTextSize(NamedTitle,TitleW,TitleH,nullptr,BaseTitleScale*BagScale);
   const float TitleScale=TitleW>0.f?FMath::Min(BaseTitleScale,BaseTitleScale*(PanelWidth-90.f)*BagScale/TitleW):BaseTitleScale;
   if(SavedName.IsEmpty())DrawText(CharacterTitle, FLinearColor::White,
       Left+18.f, Top + 17.f, nullptr, PanelWidth < 550.f ? 0.80f : 1.05f);
   else DrawText(NamedTitle,FLinearColor::White,Left+18.f,Top+17.f,nullptr,TitleScale);
   if(!bProfessions&&Hero->bCharacterRepPageOpen){
    // Moral alignment is distinct from faction standing. Read-only summary
    // uses the existing reputation header; all tab and row hitboxes stay put.
    using MoonfallWorldPolicy::MoralityRank;
    const int32 Alignment=MoonfallWorldPolicy::ClampAlignment(Hero->GetMoralityAlignment());
    const auto Rank=MoonfallWorldPolicy::RankForAlignment(Alignment);
    const TCHAR* TierLabel=MoralityRankLabel(Rank);
    const FLinearColor AlignmentColor=Alignment<0?FLinearColor(0.95f,0.43f,0.49f):
        Alignment>0?FLinearColor(0.95f,0.83f,0.46f):FLinearColor(0.79f,0.83f,0.90f);
    const float BarX=Left+18.f,BarWidth=PanelWidth-36.f,Mid=BarX+BarWidth*0.5f;
    const float Span=BarWidth*0.5f*FMath::Abs(Alignment)/1000.f;
    DrawRect(FLinearColor(0.16f,0.19f,0.25f,1.f),BarX,Top+45.f,BarWidth,5.f);
    if(Span>0.f)DrawRect(AlignmentColor,Alignment<0?Mid-Span:Mid,Top+45.f,Span,5.f);
    DrawRect(FLinearColor(0.85f,0.87f,0.91f),Mid-1.f,Top+43.f,2.f,9.f);
    // Mark the wing and crown unlocks on both ends of the existing meter.
    for(const int32 Milestone:{-900,-750,750,900}){
     const float Marker=Mid+BarWidth*0.5f*Milestone/1000.f;
     DrawRect(FLinearColor(0.85f,0.87f,0.91f,0.65f),Marker-0.5f,Top+44.f,1.f,7.f);
    }
    FString Summary=FString::Printf(TEXT("Morality: %s | %+d / 1000"),TierLabel,Alignment);
    if(PanelWidth>=550.f){
     const int32 Next=MoonfallWorldPolicy::NextAlignmentMilestone(Alignment);
     Summary+=Next==Alignment?TEXT(" | MAX"):FString::Printf(TEXT(" | Next %+d"),Next);
    }
    const auto Ascension=MoonfallWorldPolicy::AscensionFor(Alignment,Hero->Level);
    using MoonfallWorldPolicy::AscensionPath;
    if(Ascension.Path!=AscensionPath::Locked&&PanelWidth>=650.f){
     const TCHAR* Name=Ascension.Path==AscensionPath::Celestial?TEXT("Celestial"):Ascension.Path==AscensionPath::Abyssal?TEXT("Abyssal"):TEXT("Twilight");
     const float Wait=Hero->GetAscensionCooldownRemaining();
     const bool bLunarKnown=MoonfallLunarCombat::AscensionLearned(Hero->GetJourneyProgress(),
        static_cast<uint32>(Hero->DefeatedDungeonBossMask),Ascension.School,Hero->GetElementMasteryRank(Ascension.School));
     const FString FormName=bLunarKnown?FString::Printf(TEXT("Lunar %s"),Name):FString(Name);
     Summary=FString::Printf(TEXT("Morality: %s | %+d | Y / pad Y hold: %s %s"),TierLabel,Alignment,*FormName,
       Wait>0.f?*FString::Printf(TEXT("%.0fs"),FMath::CeilToFloat(Wait)):Hero->Mana>=MoonfallWorldPolicy::AscensionManaCost?TEXT("READY"):TEXT("LOW MANA"));
    }
    DrawText(Summary,AlignmentColor,Left+18.f,Top+57.f,nullptr,PanelWidth<440.f?0.65f:0.85f);
   } else {
    DrawText(FString::Printf(TEXT("Level %d  |  XP %d / %d  |  Salvage %d"),
       Hero->Level, Hero->Experience, Hero->ExperienceToNextLevel, Hero->Salvage),
       FLinearColor(0.78f,0.83f,1.f), Left + 18.f, Top + 57.f, nullptr, 0.95f);
   }
   // Three clickable tabs: combined Stats & Gear, Ancestry, Reputation.
   const int32 PageCount=Hero->HasWaterProfessionsPage()?4:3;
   const float PageTabWidth = PageCount==3?(PanelWidth - 60.f) / 3.f:(PanelWidth-68.f)/4.f;
   const float PageTabLeft = Left + 18.f;
   const float PageTabTop = Top + 77.f;
   const int32 ActivePage = bProfessions?3:Hero->bCharacterRepPageOpen ? 2
      : (Hero->bCharacterRacePageOpen ? 1 : 0);
   using AppearanceState=EMoonfallEquipmentAppearanceState;
   TArray<AppearanceState> AppearanceStates;
   if (ActivePage==0) Hero->GetEquipmentAppearanceSnapshot(AppearanceStates);
   const auto AppearanceForSlot=[&AppearanceStates](int32 Slot) {
    return AppearanceStates.IsValidIndex(Slot)?AppearanceStates[Slot]:AppearanceState::Unavailable;
   };
   // Optional appearance-only controls, not equipment mutations.
   if (ActivePage==0) {
    for (const int32 Slot : {3, 10}) {
     FBox2D Bounds(ForceInit);
     if (!AMoonfallHeroPawn::GetAppearanceHeaderButton(Left,Top,PanelWidth,Slot,Bounds)) continue;
     using State=EMoonfallEquipmentAppearanceState;
     const auto Appearance=AppearanceForSlot(Slot);
     if (Appearance==State::Unavailable) continue;
     const bool bHide=Appearance==State::Enabled;
     const float ButtonWidth=Bounds.Max.X-Bounds.Min.X;
     DrawRect(FLinearColor(0.12f,0.25f,0.29f,0.98f),Bounds.Min.X,Bounds.Min.Y,ButtonWidth,28.f);
     DrawHoverFrame(Bounds.Min.X,Bounds.Min.Y,ButtonWidth,28.f);
     DrawText(FString::Printf(TEXT("%s: %s"),Slot==3?TEXT("HEAD"):TEXT("BACK"),bHide?TEXT("HIDE"):TEXT("SHOW")),
       FLinearColor::White,Bounds.Min.X+7.f,Bounds.Min.Y+7.f,nullptr,PanelWidth<600.f?0.58f:0.72f);
    }
   }
   const TCHAR* TabLabels[] = {TEXT("STATS & GEAR"), TEXT("ANCESTRY & PASSIVES"), TEXT("REPUTATION"), TEXT("PROFESSIONS")};
   const TCHAR* CompactTabLabels[] = {TEXT("STATS+GEAR"), TEXT("RACE"), TEXT("REP"), TEXT("JOBS")};
   for (int32 Tab = 0; Tab < PageCount; ++Tab) {
    const float TabX = PageTabLeft + Tab * (PageTabWidth + 8.f);
    const bool bSelected = Tab == ActivePage;
    DrawRect(bSelected
      ? FLinearColor(0.21f,0.38f,0.39f,0.98f)
      : FLinearColor(0.12f,0.17f,0.24f,0.95f),
      TabX,PageTabTop,PageTabWidth,32.f);
    DrawRect(bSelected ? FLinearColor(0.89f,0.70f,0.36f,1.f)
      : FLinearColor(0.27f,0.32f,0.40f,0.9f),
      TabX,PageTabTop+29.f,PageTabWidth,3.f);
    DrawHoverFrame(TabX,PageTabTop,PageTabWidth,32.f);
    DrawText(PanelWidth < 480.f || PageCount==4 ? CompactTabLabels[Tab] : TabLabels[Tab],
      bSelected ? FLinearColor(1.f,0.89f,0.64f) : FLinearColor(0.85f,0.89f,0.95f),
      TabX+6.f,PageTabTop+7.f,nullptr,
      PanelWidth<480.f ? 0.61f : (Tab==1 ? 0.51f : 0.70f));
   }
   const float StartY = Top + 123.f;
   if (bProfessions) {
    const auto* Preview=GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>();
    if(IsValid(Preview)) {
     const int32 Caught=Preview->GetEffectiveProfessionActions(0), Harvests=Preview->GetEffectiveProfessionActions(6);
     const TCHAR* ProfessionNames[]={TEXT("FISHING"),TEXT("HERBALISM"),TEXT("MINING"),
      TEXT("COOKING"),TEXT("ALCHEMY"),TEXT("SMITHING"),TEXT("GATHERING")};
     static_assert(UE_ARRAY_COUNT(ProfessionNames)==MoonfallProfessionProgress::TrackCount,"Profession tracks agree");
     MoonfallProfessionProgress::FProgress Progress[MoonfallProfessionProgress::TrackCount];
     FString RankLines[MoonfallProfessionProgress::TrackCount];
     for(int32 Id=0;Id<MoonfallProfessionProgress::TrackCount;++Id) {
      Progress[Id]=Preview->GetProfessionProgress(Id);
      const auto& P=Progress[Id];
      const auto Plan=Preview->GetProfessionRankPlan(Id,FMath::Min(10,P.Rank+1));
      RankLines[Id]=P.Maxed()?FString::Printf(TEXT("%s %d/10 | MAX"),ProfessionNames[Id],P.Rank):
       P.RecipeRequired?FString::Printf(TEXT("%s %d/10 | FOLIO -> R%d"),ProfessionNames[Id],P.Rank,Plan.RankAfterNextFolio):
       Plan.MissingFolios>0?FString::Printf(TEXT("%s %d/10 | %d actions + folio"),ProfessionNames[Id],P.Rank,Plan.MissingActions):
       FString::Printf(TEXT("%s %d/10 | %d/%d"),ProfessionNames[Id],P.Rank,P.WithinRank,P.Required);
      if(Id==0) RankLines[Id]+=FString::Printf(TEXT(" | +%d%% trophy"),Preview->GetFishingTrophyMasteryBonus());
      if(Id==1||Id==2) RankLines[Id]+=FString::Printf(TEXT(" | kit -%ds"),15+int(MoonfallOceanGathering::SpecialistKitBonus(Preview->GetEffectiveProfessionActions(Id),true)));
      if(Id==6) RankLines[Id]+=FString::Printf(TEXT(" | region -%ds"),Preview->GetRegionalHarvestBonus());
      if(Id==3) RankLines[Id]+=FString::Printf(TEXT(" | +%d%% HP"),Preview->GetProvisionHealPercent());
      if(Id==4) RankLines[Id]+=FString::Printf(TEXT(" | %ds tonic"),Preview->GetTonicDurationSeconds());
      if(Id==5) RankLines[Id]+=FString::Printf(TEXT(" | %d%% bait saved"),Preview->GetBaitPreservationPercent());
     }
     const int32 Pieces=Preview->GetGrottoSetPieces();
     const TCHAR* GearRarities[]={TEXT("Common"),TEXT("Uncommon"),TEXT("Rare"),TEXT("Epic"),TEXT("Emerald"),TEXT("Legendary")};
     const auto GearLabel=[&](int32 Piece) {
      const int32 Rarity=Preview->GetGrottoGearRarity(Piece);
      return Rarity>=1&&Rarity<=5?GearRarities[Rarity]:TEXT("Not recovered");
     };
     float BreathMultiplier=1.f,SwimMultiplier=1.f;
     Hero->GetWaterTraversalBonuses(BreathMultiplier,SwimMultiplier);
     const TCHAR* HuntRanks[]={TEXT("Novice"),TEXT("Hunter"),TEXT("Deepwater veteran"),TEXT("Abyssal champion")};
     const auto HuntStatus=[Preview](int32 Species){
      return Preview->HasDefeatedAquaticSpecies(Species)?TEXT("DEFEATED"):Preview->HasAquaticSighting(Species)?TEXT("SIGHTED"):TEXT("UNKNOWN");
     };
     // Read-only forecasts never disclose undiscovered recipe identities.
     const auto RoadmapLabel=[](const TCHAR* Name,const TCHAR* Unit,const MoonfallProfessionProgress::FMasteryRoadmap& M){
      if(!M.Valid)return FString::Printf(TEXT("%s | unavailable"),Name);
      if(M.TargetRank==0)return FString::Printf(TEXT("%s R10 | MAX"),Name);
      FString Line=FString::Printf(TEXT("%s R%d>%d | %dA %d%s"),Name,M.CurrentRank,M.TargetRank,M.ActionsLeft,M.FoliosLeft,Unit);
      if(M.BankedRanks>0)Line+=FString::Printf(TEXT(" | +%d banked"),M.BankedRanks);
      return Line;
     };
     FString MasteryLines[MoonfallProfessionProgress::TrackCount];
     const int32 RankLimit=MoonfallProfessionProgress::RecipeRankLimit(Preview->GetDiscoveredProfessionRecipes());
     for(int32 Id=0;Id<MoonfallProfessionProgress::TrackCount;++Id)
      MasteryLines[Id]=RoadmapLabel(ProfessionNames[Id],TEXT("F"),MoonfallProfessionProgress::MasteryRoadmap(Preview->GetProfessionActions(Id),Id==0?3:4,RankLimit));
     const auto RuneProgress=Hero->GetRunecraftingProgress();
     const FString RuneMastery=RoadmapLabel(TEXT("RUNES"),TEXT("T"),RuneProgress.Valid()?MoonfallProfessionProgress::MasteryRoadmap(RuneProgress.Crafts,5,RuneProgress.RecipeRankLimit):MoonfallProfessionProgress::FMasteryRoadmap{});
     const FString Lines[]={
      RankLines[0],RankLines[1],RankLines[2],RankLines[3],RankLines[4],RankLines[5],RankLines[6],
      TEXT("MASTERY | A actions F folios T treasure"),
      MasteryLines[0],MasteryLines[1],MasteryLines[2],MasteryLines[3],MasteryLines[4],MasteryLines[5],MasteryLines[6],RuneMastery,
      FString::Printf(TEXT("Folios %d/9 | Wreck %d/2 Cave %d/2 Grotto %d/6"),FMath::Min(9,Preview->GetDiscoveredProfessionRecipes()),Preview->GetWreckDiscoveryCount(),Preview->GetCaveDiscoveryCount(),Preview->GetGrottoClaimCount()),
      FString::Printf(TEXT("Species %d/3 | Trophies %d"),Preview->GetDiscoveredFishSpecies(),Preview->GetTrophyCatchCount()),
      TEXT("FISH: stock / caught / trophies"),
      FString::Printf(TEXT("Silverfin: %d / %d / %d"),Preview->GetOceanFishCount(0),Preview->GetLifetimeSpeciesCount(0),Preview->GetTrophySpeciesCount(0)),
      FString::Printf(TEXT("Eel: %d / %d / %d"),Preview->GetOceanFishCount(1),Preview->GetLifetimeSpeciesCount(1),Preview->GetTrophySpeciesCount(1)),
      FString::Printf(TEXT("Moonperch: %d / %d / %d"),Preview->GetOceanFishCount(2),Preview->GetLifetimeSpeciesCount(2),Preview->GetTrophySpeciesCount(2)),
      FString::Printf(TEXT("Moonkelp %d | Pearls %d"),Preview->GetOceanMaterialStock(0),Preview->GetOceanMaterialStock(1)),
      FString::Printf(TEXT("Coral %d | Sea salt %d"),Preview->GetOceanMaterialStock(2),Preview->GetOceanMaterialStock(3)),
      FString::Printf(TEXT("Rod T%d | reach %.1fm"),MoonfallFishing::RodTier(Caught),double(MoonfallFishing::CastReach(Caught)/100.f)),
      FString::Printf(TEXT("Gathering T%d | Herb %.0fs / Mine %.0fs"),MoonfallOceanGathering::ToolTier(Harvests),double(Preview->GetOceanHarvestRenewal(0,false)),double(Preview->GetOceanHarvestRenewal(1,false))),
      FString::Printf(TEXT("Field supplies | Herbs %d / Mine %d / All %d"),Preview->GetFieldKitStock(0),Preview->GetFieldKitStock(1),Preview->GetFieldKitStock(2)),
      FString::Printf(TEXT("Specialist H/M %.0f/%.0fs | Mastered %.0f/%.0fs"),double(Preview->GetOceanHarvestRenewal(0,true,false,true)),double(Preview->GetOceanHarvestRenewal(1,true,false,true)),double(Preview->GetOceanHarvestRenewal(0,true,true,true)),double(Preview->GetOceanHarvestRenewal(1,true,true,true))),
      FString::Printf(TEXT("LEGENDARY %d/3 | %d%% / %d%% bait"),Preview->GetLegendaryFishCount(),MoonfallFishing::LegendaryChance(Caught,false),MoonfallFishing::LegendaryChance(Caught,true)),
      Preview->GetLegendaryFishingGuidance(0,Hero->HasRegionalWaypoint()?Hero->RegionalWaypoint:-2),
      Preview->GetLegendaryFishingGuidance(1,Hero->HasRegionalWaypoint()?Hero->RegionalWaypoint:-2),
      Preview->GetLegendaryFishingGuidance(2,Hero->HasRegionalWaypoint()?Hero->RegionalWaypoint:-2),
      FString::Printf(TEXT("Bait %d/20 | Save %d%% | School %ds"),Preview->GetFishingBaitCount(),Preview->GetBaitPreservationPercent(),Preview->GetFishingSchoolRecovery()),
      FString::Printf(TEXT("Regions %d/9 | Mastered %d/9 | -%ds renewal"),Preview->GetRegionalVisited(),Preview->GetRegionalCompleted(),Preview->GetRegionalHarvestBonus()),
      FString::Printf(TEXT("Fish %d/9 | Gather %d/9 | Deliver %d/9"),Preview->GetRegionalFished(),Preview->GetRegionalGathered(),Preview->GetRegionalContractCount()),
      FString::Printf(TEXT("HUNT: %s | %d/6"),HuntRanks[FMath::Clamp(Preview->GetAquaticHuntRank(),0,3)],Preview->GetGrottoGuardianCount()),
      FString::Printf(TEXT("BESTIARY %d/6 | Defeated %d/6"),Preview->GetAquaticSightingCount(),Preview->GetDefeatedAquaticSpeciesCount()),
      FString::Printf(TEXT("Saltveil Hunter: %s"),HuntStatus(0)),
      FString::Printf(TEXT("Pearlback: %s"),HuntStatus(1)),
      FString::Printf(TEXT("Lantern Eel: %s"),HuntStatus(2)),
      FString::Printf(TEXT("Kelp Stalker: %s"),HuntStatus(3)),
      FString::Printf(TEXT("Glassfin Rare: %s"),HuntStatus(4)),
      FString::Printf(TEXT("Brineheart Leviathan: %s"),HuntStatus(5)),
      FString::Printf(TEXT("TIDEBOUND LOAN SET %d/3 | Grottos %d/6"),Pieces,Preview->GetGrottoClaimCount()),
      FString::Printf(TEXT("Accessory: %s"),GearLabel(0)),
      FString::Printf(TEXT("Footwear: %s"),GearLabel(1)),
      FString::Printf(TEXT("Leg armor: %s"),GearLabel(2)),
      FString::Printf(TEXT("2 pieces | +10%% breath | %s"),Pieces>=2?TEXT("ACTIVE"):TEXT("LOCKED")),
      FString::Printf(TEXT("3 pieces | +10%% base swim speed | %s"),Pieces>=3?TEXT("ACTIVE"):TEXT("LOCKED")),
      FString::Printf(TEXT("Full breath: %.0fs | %.0f%% of base"),100.0/MoonfallWaterRules::EffectiveDrain(BreathMultiplier),double(BreathMultiplier)*100.0),
      FString::Printf(TEXT("Swim speed: %.0f%% of base"),double(SwimMultiplier)*100.0),
      !Preview->IsProfessionSaveEnabled()?TEXT("Session only (editor)"):Preview->IsProfessionSaveBlocked()?TEXT("Preview save blocked; progress not saved"):Preview->IsProfessionSaveDirty()?TEXT("Preview progress pending save"):TEXT("Separate preview save; no campaign changes")
     };
     static_assert(UE_ARRAY_COUNT(Lines)==MoonfallProfessionUI::LineCount,"Profession list and scroll bounds must agree");
     const int32 Rows=MoonfallProfessionUI::Rows(PanelHeight);
     const int32 First=MoonfallProfessionUI::Start(Hero->ProfessionScroll,Rows);
     constexpr float RowH=MoonfallProfessionUI::RowHeight;
     for(int32 Row=0;Row<Rows&&First+Row<UE_ARRAY_COUNT(Lines);++Row) {
      const int32 I=First+Row;
      const float Y=StartY+Row*RowH;
      DrawRect(FLinearColor(0.08f,0.13f,0.17f,0.92f),Left+15.f,Y,PanelWidth-30.f,RowH-1.f);
      DrawText(Lines[I],I<MoonfallProfessionProgress::TrackCount?FLinearColor(0.95f,0.81f,0.48f):FLinearColor::White,
       Left+22.f,Y+2.f,nullptr,PanelWidth<420.f?0.63f:0.82f);
      if(I<MoonfallProfessionProgress::TrackCount) {
       const float BarW=PanelWidth-44.f;
       DrawRect(FLinearColor(.18f,.21f,.25f),Left+22.f,Y+18.f,BarW,2.f);
       DrawRect(FLinearColor(.76f,.62f,.32f),Left+22.f,Y+18.f,
        BarW*Progress[I].Fraction(),2.f);
      }
     }
     const float NavY=Top+MoonfallProfessionUI::NavTop(PanelHeight),NavW=(PanelWidth-30.f)*.5f;
     constexpr float NavH=MoonfallProfessionUI::NavHeight;
     const bool CanUp=First>0,CanDown=First+Rows<MoonfallProfessionUI::LineCount;
     const FLinearColor Enabled(.15f,.27f,.32f),Disabled(.10f,.13f,.17f),Muted(.55f,.59f,.65f);
     DrawRect(CanUp?Enabled:Disabled,Left+15,NavY,NavW-2,NavH);
     DrawRect(CanDown?Enabled:Disabled,Left+15+NavW,NavY,NavW,NavH);
     if(CanUp)DrawHoverFrame(Left+15,NavY,NavW,NavH);
     if(CanDown)DrawHoverFrame(Left+15+NavW,NavY,NavW,NavH);
     DrawText(FString::Printf(TEXT("< UP | %d-%d/%d"),First+1,FMath::Min(First+Rows,MoonfallProfessionUI::LineCount),MoonfallProfessionUI::LineCount),CanUp?FLinearColor::White:Muted,Left+20,NavY+6,nullptr,PanelWidth<420.f?.58f:.72f);
     DrawText(TEXT("DOWN >"),CanDown?FLinearColor::White:Muted,Left+20+NavW,NavY+6,nullptr,.72f);
    }
   } else if (Hero->bCharacterRacePageOpen) {
    // This is the saved 12-race gameplay ancestry, not the 30-entry
    // world-race browsing catalog. Never imply an unchosen race has bonuses.
    const bool Chosen = Hero->bRaceChosen;
    const float ReadyIn = Chosen ? Hero->GetRacePowerCooldownRemaining() : 0.f;
    const float ActiveFor = Chosen ? Hero->GetRacePowerDurationRemaining() : 0.f;
    const FString RacePowerStatus = !Chosen ? TEXT("LOCKED")
      : ActiveFor>0.f ? FString::Printf(TEXT("ACTIVE  %.1fs"),ActiveFor)
      : ReadyIn>0.f ? FString::Printf(TEXT("COOLDOWN  %.1fs"),ReadyIn)
      : TEXT("READY");
    const FString RaceLines[] = {
      TEXT("SAVED HERO ANCESTRY"),
      FString::Printf(TEXT("%s  |  %s"), *Hero->GetRaceName(),
        Chosen ? TEXT("CHOSEN - PERMANENT") : TEXT("NOT YET CHOSEN")),
      TEXT("PASSIVE ATTRIBUTE BONUSES"),
      FString::Printf(TEXT("Might +%d  |  Insight +%d  |  Resolve +%d"),
        Hero->GetRaceMightBonus(),Hero->GetRaceInsightBonus(),
        Hero->GetRaceResolveBonus()),
      FString::Printf(TEXT("Stamina regen +%.0f%%  |  Mana regen +%.0f%%"),
        static_cast<double>(Hero->GetRaceStaminaRegenBonus())*100.0,
        static_cast<double>(Hero->GetRaceManaRegenBonus())*100.0),
      TEXT("PASSIVE PROFILE"),
      Hero->GetRacePassiveSummary(),
      TEXT("RACIAL POWER"),
      FString::Printf(TEXT("%s  |  %s"),
        Chosen ? *Hero->GetRacePowerName() : TEXT("LOCKED"),
        *RacePowerStatus),
      Hero->GetRacePowerDescription(),
      TEXT("POWER RECHARGE"),
      Chosen ? TEXT("45-second cooldown after activation.")
        : TEXT("No racial power available until a race is chosen."),
      TEXT("CHARACTER CREATION"),
      TEXT("Ancestry choice is saved and cannot be changed here."),
      TEXT("Select STATS & GEAR to view your equipment and attributes")
    };
    const float RaceRowHeight = FMath::Clamp(
      (PanelHeight - 178.f) / UE_ARRAY_COUNT(RaceLines), 9.f, 32.f);
    for (int32 Row=0; Row<UE_ARRAY_COUNT(RaceLines); ++Row) {
      const bool bSection = Row==0 || Row==2 || Row==5 || Row==7 || Row==10 || Row==12;
      const float RowY = StartY+Row*RaceRowHeight;
      // Small windows must not paint over the footer or escape the panel.
      if (RowY+RaceRowHeight > Top+PanelHeight-65.f) break;
      DrawRect(bSection ? FLinearColor(0.19f,0.15f,0.10f,0.96f)
        : FLinearColor(0.08f,0.11f,0.15f,0.76f),
        Left+15.f,RowY-2.f,PanelWidth-30.f,FMath::Max(7.f,RaceRowHeight-1.f));
      if (bSection)
       DrawRect(FLinearColor(0.70f,0.51f,0.22f,0.95f),
         Left+15.f,RowY-2.f,3.f,FMath::Max(7.f,RaceRowHeight-1.f));
      DrawText(RaceLines[Row],
        bSection ? FLinearColor(1.f,0.79f,0.42f) : FLinearColor(0.92f,0.94f,0.97f),
        Left+23.f,RowY,nullptr,
        PanelHeight<360.f ? 0.52f : (PanelWidth<420.f?0.63f:0.81f));
    }
   } else if (Hero->bCharacterRepPageOpen) {
    // Five canonical factions, from existing V4+ save data. This view never
    // modifies reputation or world state, and does no actor/world scanning.
    const FName FactionIds[] = {
      FName(TEXT("Wanderers")),FName(TEXT("VerdantCircle")),
      FName(TEXT("StoneHearth")),FName(TEXT("MoonCoven")),
      FName(TEXT("AshenClans"))
    };
    const TCHAR* FactionNames[] = {
      TEXT("Wanderers"),TEXT("Verdant Circle"),TEXT("Stone Hearth"),
      TEXT("Moon Coven"),TEXT("Ashen Clans")
    };
    const float DetailsReserve = PanelHeight>=620.f ? 158.f : 0.f;
    const float RowsBottom = Top+PanelHeight-65.f-DetailsReserve;
    const float ReputationRowHeight = FMath::Clamp(
      (RowsBottom-StartY)/5.f,18.f,74.f);
    const int32 SelectedFaction = FMath::Clamp(Hero->CharacterRepSelection,0,4);
    int32 FriendlyCount=0,HostileCount=0,TrustedCount=0;
    for (int32 FactionIndex=0;FactionIndex<5;++FactionIndex) {
      const int32 Score=Hero->GetFactionReputation(FactionIds[FactionIndex]);
      if (Score<=-50) ++HostileCount;
      if (Score>=15) ++FriendlyCount;
      if (Score>=50) ++TrustedCount;
      const float Y=StartY+FactionIndex*ReputationRowHeight;
      if (Y+ReputationRowHeight>RowsBottom) break;
      // Exact NPC dialogue and resident quest-gating thresholds.
      const TCHAR* Standing=Score<=-50 ? TEXT("HOSTILE")
        : Score<=-15 ? TEXT("WARY")
        : Score>=50 ? TEXT("TRUSTED")
        : Score>=15 ? TEXT("FRIENDLY") : TEXT("NEUTRAL");
      const FLinearColor StandingColor=Score<=-50
        ? FLinearColor(0.99f,0.40f,0.39f)
        : Score<=-15 ? FLinearColor(0.98f,0.70f,0.38f)
        : Score>=50 ? FLinearColor(0.99f,0.85f,0.42f)
        : Score>=15 ? FLinearColor(0.45f,0.92f,0.59f)
        : FLinearColor(0.76f,0.82f,0.90f);
      const bool bSelected=FactionIndex==SelectedFaction;
      DrawRect(bSelected ? FLinearColor(0.17f,0.23f,0.34f,0.98f)
        : (FactionIndex%2==0 ? FLinearColor(0.08f,0.11f,0.16f,0.95f)
        : FLinearColor(0.11f,0.13f,0.19f,0.95f)),
        Left+15.f,Y,PanelWidth-30.f,ReputationRowHeight-3.f);
      DrawRect(bSelected ? FLinearColor(0.96f,0.82f,0.46f) : StandingColor,
        Left+15.f,Y,bSelected?5.f:3.f,ReputationRowHeight-3.f);
      if (ReputationRowHeight>=29.f && PanelWidth>=410.f)
       DrawFactionCrest(Left+PanelWidth-30.f,Y+13.f,9.f,FactionIndex,StandingColor);
      DrawHoverFrame(Left+15.f,Y,PanelWidth-30.f,ReputationRowHeight-3.f);
      DrawText(FString::Printf(TEXT("%s  |  %s  |  %+d"),
        FactionNames[FactionIndex],Standing,Score),StandingColor,
        Left+25.f,Y+4.f,nullptr,PanelWidth<440.f?0.58f:0.82f);
      // Next standing thresholds are inclusive and match NPC behavior.
      if (ReputationRowHeight>=36.f) {
        const int32 Next=Score < -49 ? -49
          : Score < -14 ? -14 : Score < 15 ? 15
          : Score < 50 ? 50 : 100;
        const TCHAR* NextRank=Score < -49 ? TEXT("WARY")
          : Score < -14 ? TEXT("NEUTRAL") : Score < 15 ? TEXT("FRIENDLY")
          : Score < 50 ? TEXT("TRUSTED") : TEXT("MAX");
        DrawText(Score>=100 ? TEXT("MAXIMUM STANDING")
          : FString::Printf(TEXT("%d TO %s"),Next-Score,NextRank),
          FLinearColor(0.76f,0.81f,0.88f),
          Left+25.f,Y+22.f,nullptr,PanelWidth<440.f?0.51f:0.68f);
        // -100..+100 with zero clearly marked; Neutral is not an empty bar.
        const float Fraction=FMath::Clamp((Score+100.f)/200.f,0.f,1.f);
        const float BarX=Left+25.f, BarWidth=PanelWidth-50.f;
        const float BarY=Y+ReputationRowHeight-12.f;
        DrawRect(FLinearColor(0.16f,0.19f,0.25f,1.f),
          BarX,BarY,BarWidth,6.f);
        DrawRect(StandingColor,BarX,BarY,BarWidth*Fraction,6.f);
        DrawRect(FLinearColor(0.80f,0.82f,0.85f,0.86f),
          BarX+BarWidth*0.5f,BarY-2.f,2.f,10.f);
      }
    }
    // Context panel only when sufficiently tall, never hiding the footer.
    if (PanelHeight>=620.f) {
      const int32 Score=Hero->GetFactionReputation(FactionIds[SelectedFaction]);
      const int32 RankMin=Score<=-50 ? -100 : Score<=-15 ? -49
        : Score<15 ? -14 : Score<50 ? 15 : 50;
      const int32 RankMax=Score<=-50 ? -50 : Score<=-15 ? -15
        : Score<15 ? 14 : Score<50 ? 49 : 100;
      const float RankProgress=FMath::Clamp(
        float(Score-RankMin)/float(FMath::Max(1,RankMax-RankMin)),0.f,1.f);
      const bool bQuestBlocked=Score<=-50;
      const bool bNoSavedChange=!Hero->FactionReputation.Contains(FactionIds[SelectedFaction]);
      const float DetailY=StartY+5.f*ReputationRowHeight+11.f;
      const float DetailHeight=FMath::Max(0.f,Top+PanelHeight-66.f-DetailY);
      DrawRect(FLinearColor(0.07f,0.10f,0.15f,0.97f),
        Left+15.f,DetailY,PanelWidth-30.f,DetailHeight);
      DrawRect(FLinearColor(0.83f,0.66f,0.32f,0.96f),
        Left+15.f,DetailY,PanelWidth-30.f,3.f);
      DrawText(FString::Printf(TEXT("%s  |  FACTION DETAILS"),
        FactionNames[SelectedFaction]),FLinearColor(1.f,0.85f,0.54f),
        Left+25.f,DetailY+9.f,nullptr,PanelWidth<440.f?0.61f:0.88f);
      DrawText(bQuestBlocked ? TEXT("RESIDENT QUESTS: BLOCKED (HOSTILE)")
        : TEXT("RESIDENT QUESTS: ALLOWED IF AVAILABLE"),
        bQuestBlocked ? FLinearColor(0.98f,0.52f,0.45f)
          : FLinearColor(0.51f,0.93f,0.65f),
        Left+25.f,DetailY+35.f,nullptr,PanelWidth<440.f?0.54f:0.72f);
      DrawText(FString::Printf(TEXT("CURRENT RANK: %d TO %d  |  SCORE %+d"),
        RankMin,RankMax,Score),FLinearColor(0.82f,0.86f,0.94f),
        Left+25.f,DetailY+58.f,nullptr,PanelWidth<440.f?0.51f:0.71f);
      DrawRect(FLinearColor(0.17f,0.20f,0.26f,0.98f),
        Left+25.f,DetailY+78.f,PanelWidth-50.f,8.f);
      DrawRect(FLinearColor(0.79f,0.62f,0.35f,0.98f),
        Left+25.f,DetailY+78.f,(PanelWidth-50.f)*RankProgress,8.f);
      if (DetailHeight>=126.f)
        DrawText(bNoSavedChange ? TEXT("No saved change yet: Neutral baseline.")
          : TEXT("Standing persists with your world save."),
          FLinearColor(0.76f,0.82f,0.89f),
          Left+25.f,DetailY+98.f,nullptr,PanelWidth<440.f?0.52f:0.68f);
      if (DetailHeight>=155.f)
        DrawText(FString::Printf(TEXT("RELATIONS: %d FRIENDLY+  |  %d TRUSTED  |  %d HOSTILE"),
          FriendlyCount,TrustedCount,HostileCount),FLinearColor(0.82f,0.86f,0.94f),
          Left+25.f,DetailY+122.f,nullptr,PanelWidth<440.f?0.49f:0.70f);
    }
   } else {
   const auto Primary=Hero->GetPrimaryAttributes();
   const int32 BuildForce=Hero->GetSetPieceCount(1),BuildWard=Hero->GetSetPieceCount(2),BuildFocus=Hero->GetSetPieceCount(3);
   const auto Build=MoonfallAttributes::SetBuildProfile(BuildForce,BuildWard,BuildFocus);
   const TCHAR* Families[]={TEXT(""),TEXT("FORCE"),TEXT("WARD"),TEXT("FOCUS")};
   const TCHAR* BuildStyle=Build.ActiveFamilies>=2?TEXT("MIXED"):Build.CompleteFamilies?TEXT("SPECIALIZED"):Build.ActiveFamilies?TEXT("DEVELOPING"):TEXT("OPEN");
   const FString BuildNext=Build.NextTrait?FString::Printf(TEXT("%s +1 PIECE"),Families[Build.NextTrait])
     :Build.PiecesNeeded?FString(TEXT("MULTIPLE PATHS")):Build.CompleteFamilies?FString(TEXT("4PC ACTIVE")):FString(TEXT("START A 2PC SET"));
   const float SheetCrit=Hero->GetCriticalChance(),SheetHaste=Hero->GetHasteBonus();
   const float SheetMastery=Hero->GetMasteryBonus(),SheetVers=Hero->GetVersatilityBonus();
   const auto DRMark=[](float Value,float Base,float Reference)->const TCHAR* {
    return MoonfallAttributes::SecondaryInDiminishingReturns(Value,Base,Reference)?TEXT("*"):TEXT("");
   };
   const auto PrimaryDRMark=[](int32 Value)->const TCHAR* {return Value>200?TEXT("*"):TEXT("");};
   const auto TertiaryDRMark=[](float Value,float Threshold)->const TCHAR* {return Value>Threshold+0.00001f?TEXT("*"):TEXT("");};
   const float SheetSpeed=Hero->GetSpeedBonus(),SheetLeech=Hero->GetLeechBonus(),SheetLuck=Hero->GetRingLuckBonus();
   const auto ShieldStyle=Hero->GetEquippedShieldStyle();
   const float ShieldProtection=Hero->GetEquippedShieldProtection();
   const float SheetArmor=Hero->GetEquipmentArmorMitigation();
   const float EffectiveShield=FMath::Max(0.f,SheetArmor-Hero->GetEquipmentArmorMitigation(false));
   const FString ShieldStatus=ShieldProtection>0.f
       ? (EffectiveShield>0.00001f
          ? FString::Printf(TEXT(" | Shield +%.1f%%"),EffectiveShield*100.f)
          : FString(TEXT(" | Shield: armor cap")))
       : ShieldStyle!=EMoonfallShieldStyle::None
         ? FString(TEXT(" | Shield inactive (weapon)")) : FString();
   const auto ResourceCapacityLabel=[](float Value)->FString {
    return FMath::IsFinite(Value)&&Value>0.f
        ? FString::Printf(TEXT("%.0f"),Value) : FString(TEXT("--"));
   };
   const FString CharacterLines[] = {
     FString::Printf(TEXT("Equipment power: %d  |  W %d / A %d / T %d"),
       Hero->GetEquipmentPower(), Hero->GetItemPower(Hero->GetEquipmentSlotCode(0)),
       Hero->GetItemPower(Hero->GetEquipmentSlotCode(1)),
       Hero->GetItemPower(Hero->GetEquipmentSlotCode(2))),
     FString::Printf(TEXT("Max health %s | Mana %s | Stamina %s"),
       *ResourceCapacityLabel(Hero->MaxHealth),
       *ResourceCapacityLabel(Hero->MaxMana),
       *ResourceCapacityLabel(Hero->MaxStamina)),
     TEXT("PRIMARY ATTRIBUTES | * DIMINISHING RETURNS"),
     FString::Printf(TEXT("Strength %d%s | Agility %d%s"),
       Primary.Strength,PrimaryDRMark(Primary.Strength),Primary.Agility,PrimaryDRMark(Primary.Agility)),
     FString::Printf(TEXT("Intellect %d%s | Stamina %d"),
       Primary.Intellect,PrimaryDRMark(Primary.Intellect),Primary.Stamina),
     FString::Printf(TEXT("Armor %.1f%% / %.0f%% cap%s"),SheetArmor*100.f,
       MoonfallAttributes::EquipmentArmorCeiling*100.f,*ShieldStatus),
     TEXT("SECONDARY STATS | * DIMINISHING RETURNS"),
     FString::Printf(TEXT("Critical Strike %.1f%%%s | Haste %.1f%%%s"),
       SheetCrit*100.f,DRMark(SheetCrit,0.05f,0.25f),SheetHaste*100.f,DRMark(SheetHaste,0.f,0.20f)),
     FString::Printf(TEXT("Mastery %.1f%%%s | Versatility %.1f%%%s"),
       SheetMastery*100.f,DRMark(SheetMastery,0.f,0.16f),SheetVers*100.f,DRMark(SheetVers,0.f,0.12f)),
     TEXT("TERTIARY STATS | * DIMINISHING RETURNS"),
     FString::Printf(TEXT("Speed: +%.1f%%%s | Leech: %.1f%%%s | Luck: %.1f%%%s"),
       SheetSpeed*100.f,TertiaryDRMark(SheetSpeed,0.10f),SheetLeech*100.f,TertiaryDRMark(SheetLeech,0.05f),
       SheetLuck*100.f,TertiaryDRMark(SheetLuck,0.05f)),
     FString::Printf(TEXT("COMBAT EFFECTS | LEVEL: MELEE +%.1f%% / SPELL POWER +%.1f%%"),
       MoonfallAttributes::MeleeLevelBonusBps(Hero->Level)*0.01f,
       (MoonfallAttributes::LevelSpellPowerMultiplier(Hero->Level)-1.f)*100.f),
     FString::Printf(TEXT("Attributes: melee +%.1f%% | hostile spell +%.1f%%"),
       MoonfallAttributes::MeleeBonusBps(Primary)*0.01f,
       MoonfallAttributes::SpellBonusBps(Primary.Intellect)*0.01f),
     FString::Printf(TEXT("Stamina health bonus +%d | Critical damage x%.2f"),
       MoonfallAttributes::HealthBonus(Primary.Stamina),
       MoonfallAttributes::CriticalMultiplier(true,Hero->HasLegendaryPerk(0))),
     TEXT("MOONFALL TRAITS"),
     FString::Printf(TEXT("Might: %d    |    +%.1f%% hostile spell power"),
       Hero->GetMight(), MoonfallAttributes::MightSpellBonus(Hero->GetMight())*100.f),
     FString::Printf(TEXT("Insight: %d    |    +%.1f%% mana regeneration"),
       Hero->GetInsight(), MoonfallAttributes::InsightManaBonus(Hero->GetInsight())*100.f),
     FString::Printf(TEXT("Resolve: %d    |    +%.1f%% stamina regeneration"),
       Hero->GetResolve(), MoonfallAttributes::ResolveStaminaBonus(Hero->GetResolve())*100.f),
     TEXT("LEGENDARY EQUIPMENT PERKS | EXTRA ARMOR TRAIT DR AFTER 3 PIECES"),
     FString::Printf(TEXT("Weapon: %s  |  critical damage x%.2f"),
       Hero->HasLegendaryPerk(0) ? TEXT("ACTIVE") : TEXT("LOCKED"),
       MoonfallAttributes::CriticalMultiplier(true,true)),
     FString::Printf(TEXT("Armor: %s  |  +%.1f%% perk (%.0f%% cap)"),
       Hero->HasLegendaryPerk(1) ? TEXT("ACTIVE") : TEXT("LOCKED"),
       MoonfallAttributes::LegendaryArmorBonus(true)*100.f,
       MoonfallAttributes::EquipmentArmorCeiling*100.f),
     FString::Printf(TEXT("Accessory: %s  |  +%.1f%% raw haste"),
       Hero->HasLegendaryPerk(2) ? TEXT("ACTIVE") : TEXT("LOCKED"),
       MoonfallAttributes::LegendaryHasteBonus(true)*100.f),
     FString::Printf(TEXT("EQUIPMENT SET BONUSES | %s | %s"),BuildStyle,*BuildNext),
     FString::Printf(TEXT("Force %dpc | 2/3/4pc %s%s%s | raw crit +%.1f%%, mastery +%.1f%%"),
       BuildForce,BuildForce>=2?TEXT("+"):TEXT("-"),BuildForce>=3?TEXT("+"):TEXT("-"),BuildForce>=4?TEXT("+"):TEXT("-"),
       MoonfallAttributes::TwoPieceSetBonus(1,BuildForce)*100.f,MoonfallAttributes::ThreePieceSetBonus(1,BuildForce)*100.f+MoonfallAttributes::FourPieceSetBps(1,BuildForce)*0.01f),
     FString::Printf(TEXT("Ward %dpc | 2/3/4pc %s%s%s | raw vers +%.1f%%, armor +%.1f%% pre-cap"),
       BuildWard,BuildWard>=2?TEXT("+"):TEXT("-"),BuildWard>=3?TEXT("+"):TEXT("-"),BuildWard>=4?TEXT("+"):TEXT("-"),
       MoonfallAttributes::TwoPieceSetBonus(2,BuildWard)*100.f+MoonfallAttributes::FourPieceSetBps(2,BuildWard)*0.01f,MoonfallAttributes::ThreePieceSetBonus(2,BuildWard)*100.f),
     FString::Printf(TEXT("Focus %dpc | 2/3/4pc %s%s%s | raw haste +%.1f%%, mana regen +%.1f%%"),
       BuildFocus,BuildFocus>=2?TEXT("+"):TEXT("-"),BuildFocus>=3?TEXT("+"):TEXT("-"),BuildFocus>=4?TEXT("+"):TEXT("-"),
       MoonfallAttributes::TwoPieceSetBonus(3,BuildFocus)*100.f+MoonfallAttributes::FourPieceSetBps(3,BuildFocus)*0.01f,MoonfallAttributes::ThreePieceSetBonus(3,BuildFocus)*100.f),
     TEXT("DUNGEON CAMPAIGN"),
     FString::Printf(TEXT("Bosses %d / 30  |  Zones cleared %d / 6  |  Entries %d / 30"),
       Hero->GetTotalDefeatedDungeonBosses(),
       Hero->GetClearedDungeonZoneCount(), Hero->GetTotalDiscoveredDungeons())
   };
   // Stats and owned equipped gear share a single WoW-style character page.
   // Reserve room for every active gear row before allocating stat rows.
   const int32 GearColumns=MoonfallEquipmentLayout::ActiveSlotCount>MoonfallEquipmentLayout::SlotCount?4:3;
   const int32 GearRows=(MoonfallEquipmentLayout::ActiveSlotCount+GearColumns-1)/GearColumns;
   const float GearReserve=90.f+GearRows*13.f+(PanelHeight>=760.f?60.f:0.f);
   const bool bCompactStats = PanelHeight < 570.f || MoonfallEquipmentLayout::ActiveSlotCount>MoonfallEquipmentLayout::SlotCount;
   const float StatsBottom = Top + PanelHeight - FMath::Max(bCompactStats ? 130.f : 144.f,GearReserve);
   // Compact mode has no separate family detail rows. Keep the actual
   // equipped counts and next milestone advice together in its existing row.
   const FString CompactSetSummary=bCompactStats
       ? FString::Printf(TEXT("SETS | Force %d | Ward %d | Focus %d | %s"),
           BuildForce,BuildWard,BuildFocus,*BuildNext)
       : FString();
   // Keep both the combat and campaign headings with their detail rows.
   // The compact set summary is self-contained; full layouts retain its details.
   const auto ShowStatRow=[bCompactStats](int32 Row){
    return !bCompactStats || Row<=13 || Row==22 || Row==26 || Row==27;
   };
   int32 VisibleStatRowCount=0;
   for(int32 Row=0;Row<UE_ARRAY_COUNT(CharacterLines);++Row)
    if(ShowStatRow(Row)) ++VisibleStatRowCount;
   // Read-only custom avatar physique. Keep the existing gear reservation intact.
   const float MinStatsHeight=float(VisibleStatRowCount)*9.f;
   const bool bShowPhysique=Hero->HasCustomPlayerPhysique()&&PanelWidth>=320.f
       &&StatsBottom-StartY>=MinStatsHeight+46.f;
   const float StatsStartY=StartY+(bShowPhysique?46.f:0.f);
   if(bShowPhysique){
    const float X=Left+15.f,W=PanelWidth-30.f;
    DrawRect(FLinearColor(0.10f,0.13f,0.18f,0.96f),X,StartY,W,42.f);
    const FString Heading=FString::Printf(TEXT("PHYSIQUE | %s%s"),
        MoonfallPhysique::StageName(Hero->GetPlayerMuscle()),
        Hero->HasPlayerPhysiqueVisuals()?TEXT(""):TEXT(" | MESH PENDING"));
    DrawText(Heading,FLinearColor(1.f,0.79f,0.42f),X+6.f,StartY+2.f,nullptr,PanelWidth<440.f?0.52f:0.66f);
    const float Values[]={Hero->GetPlayerUpperBody(),Hero->GetPlayerCore(),Hero->GetPlayerLegs(),Hero->GetPlayerConditioning()};
    const TCHAR* Labels[]={TEXT("UPPER"),TEXT("CORE"),TEXT("LEGS"),TEXT("COND")};
    const float Cell=(W-12.f)/4.f;
    for(int32 I=0;I<4;++I){
     const float VX=X+6.f+I*Cell;
     const float Value=MoonfallPhysique::Sanitize(Values[I]);
     DrawText(FString::Printf(TEXT("%s %d%%"),Labels[I],MoonfallPhysique::Percent(Value)),
         FLinearColor(0.91f,0.94f,0.98f),VX,StartY+17.f,nullptr,PanelWidth<440.f?0.47f:0.60f);
     DrawRect(FLinearColor(0.22f,0.25f,0.31f),VX,StartY+33.f,Cell-5.f,4.f);
     DrawRect(FLinearColor(0.43f,0.78f,0.72f),VX,StartY+33.f,(Cell-5.f)*Value,4.f);
    }
   }
   const float StatsRowHeight = FMath::Clamp(
     (StatsBottom-StatsStartY)/float(FMath::Max(1,VisibleStatRowCount)),9.f,24.f);
   int32 ShownStatsRows = 0;
   const float StatPanelLeft = Left + 15.f;
   const float StatPanelWidth = PanelWidth - 30.f;
   for (int32 Row = 0; Row < UE_ARRAY_COUNT(CharacterLines); ++Row) {
    const bool bSection = Row == 2 || Row == 6 || Row == 9 || Row == 11 || Row == 14 || Row == 18 || Row == 22 || Row == 26;
    // Compact layouts prioritize actual live combat attributes, not perk details.
    if (!ShowStatRow(Row)) continue;
    const float RowY = StatsStartY + ShownStatsRows * StatsRowHeight;
    if (RowY+StatsRowHeight > StatsBottom) break;
    // Never leave a section heading without its first detail row.
    // In compact mode the set summary itself contains the relevant information.
    if (bSection && !(bCompactStats && Row==22) &&
        RowY+2.f*StatsRowHeight > StatsBottom) break;
    ++ShownStatsRows;
    DrawRect(bSection
       ? FLinearColor(0.19f,0.15f,0.10f,0.96f)
       : (Row % 2 == 0
         ? FLinearColor(0.09f,0.11f,0.16f,0.82f)
         : FLinearColor(0.07f,0.09f,0.13f,0.72f)),
       StatPanelLeft,RowY-2.f,StatPanelWidth,FMath::Max(7.f,StatsRowHeight-1.f));
    if (bSection)
     DrawRect(FLinearColor(0.70f,0.51f,0.22f,0.95f),
        StatPanelLeft,RowY-2.f,3.f,FMath::Max(7.f,StatsRowHeight-1.f));
    if (bSection && PanelWidth>=470.f && StatsRowHeight>=18.f)
     DrawMoonfallSigil(Left+PanelWidth-28.f,RowY+6.f,6.f,
       FLinearColor(0.89f,0.71f,0.43f),Row/4);
    // The same measured font is drawn. Fit both width and row height,
    // including long shield-cap notices and the full stat labels.
    const FString& StatLine=bCompactStats&&Row==22?CompactSetSummary:CharacterLines[Row];
    UFont* StatFont=GEngine?GEngine->GetSmallFont():nullptr;
    const float PreferredScale=PanelHeight<360.f?0.55f:(BagViewport.Width<900.f?0.75f:0.90f);
    float StatScale=PreferredScale;
    if(IsValid(StatFont)){
     float TextW=0.f,TextH=0.f;
     GetTextSize(StatLine,TextW,TextH,StatFont,1.f);
     const float RightReserve=bSection&&PanelWidth>=470.f&&StatsRowHeight>=18.f?27.f:8.f;
     if(FMath::IsFinite(TextW)&&FMath::IsFinite(TextH)&&TextW>0.f&&TextH>0.f){
      StatScale=FMath::Min(PreferredScale,FMath::Min(
          FMath::Max(0.f,StatPanelWidth-8.f-RightReserve)/TextW,
          FMath::Max(0.f,StatsRowHeight-2.f)/TextH));
     }
    }
    if(StatScale>0.f)DrawText(StatLine,
      bSection ? FLinearColor(1.f,0.79f,0.42f) : FLinearColor(0.92f,0.94f,0.97f),
      Left + 23.f, RowY, StatFont,StatScale);
   }
   // Actual Weapon, Armor and Accessory records, validated by combat getters.
   // Read-only: all equipping and item comparison remains in Inventory.
   const float GearTop=StatsStartY+ShownStatsRows*StatsRowHeight+6.f;
   const float GearBottom=Top+PanelHeight-65.f;
   if (GearBottom-GearTop >= 17.f) {
    DrawText(FString::Printf(TEXT("EQUIPPED GEAR | %d SLOTS"),MoonfallEquipmentLayout::ActiveSlotCount),FLinearColor(1.f,0.79f,0.42f),
      Left+23.f,GearTop,nullptr,PanelWidth<440.f?0.57f:0.78f);
    const float CardsTop=GearTop+16.f;
    const float CardsAvailable=GearBottom-CardsTop;
    const TArray<int32>& Codes=CachedValidatedEquipmentCodes;
    const TCHAR* SlotNames[] = {
      TEXT("WEAPON"),TEXT("ARMOR"),TEXT("ACCESSORY"),TEXT("HEAD"),
      TEXT("SHOULDERS"),TEXT("HANDS"),TEXT("LEGS"),TEXT("FEET"),
      TEXT("RING 1"),TEXT("NECK"),TEXT("BACK"),TEXT("WRISTS"),
      TEXT("WAIST"),TEXT("RING 2"),TEXT("TRINKET 2"),TEXT("OFF-HAND"),
      TEXT("RING 3"),TEXT("RING 4"),TEXT("RING 5"),TEXT("RING 6"),
      TEXT("RING 7"),TEXT("RING 8"),TEXT("RING 9"),TEXT("RING 10")};
    // Codes is a dynamic validated snapshot; per-slot IsValidIndex checks guard access.
    static_assert(UE_ARRAY_COUNT(SlotNames)==MoonfallEquipmentLayout::FullSlotCount,"Gear label count");
    const TCHAR* RarityNames[] = {TEXT("COMMON"),TEXT("UNCOMMON"),TEXT("RARE"),
      TEXT("EPIC"),TEXT("EMERALD"),TEXT("LEGENDARY")};
    const TCHAR* TraitNames[] = {TEXT("NONE"),TEXT("FORCE"),TEXT("WARD"),TEXT("FOCUS")};
    const FLinearColor RarityColors[] = {
      FLinearColor(0.85f,0.85f,0.85f),FLinearColor(0.36f,0.72f,1.f),
      FLinearColor(1.f,0.83f,0.33f),FLinearColor(0.76f,0.45f,0.98f),
      FLinearColor(0.31f,0.91f,0.49f),FLinearColor(1.f,0.58f,0.23f)
    };
    if (CardsAvailable >= 34.f) {
     const float ResourceReserve=PanelHeight>=760.f ? 60.f : 0.f;
     const bool bExpandedGear = MoonfallEquipmentLayout::ActiveSlotCount>MoonfallEquipmentLayout::LegacySlotCount;
     const int32 GridColumns=bExpandedGear
       ? (MoonfallEquipmentLayout::ActiveSlotCount>MoonfallEquipmentLayout::SlotCount?4:3) : 1;
     const int32 GridRows=(MoonfallEquipmentLayout::ActiveSlotCount+GridColumns-1)/GridColumns;
     const float GridGaps=FMath::Max(0,GridRows-1)*3.f;
     const float CardHeight=FMath::Clamp(
       (CardsAvailable-ResourceReserve-GridGaps)/FMath::Max(1,GridRows),10.f,46.f);
     const float GridWidth=(PanelWidth-30.f-3.f*(GridColumns-1))/GridColumns;
     for (int32 Slot=0;Slot<MoonfallEquipmentLayout::ActiveSlotCount;++Slot) {
      if(!Codes.IsValidIndex(Slot))continue;
      const auto Decoded=MoonfallEquipmentLayout::DecodeFullItem(Codes[Slot]);
      const int32 Tier=Decoded.Tier;
      const bool bEquipped=Decoded.IsValid();
      const int32 Rarity=bEquipped ? Decoded.Rarity : 0;
      const int32 Trait=bEquipped ? Decoded.Trait : 0;
      const bool bValid=bEquipped && Decoded.IsValid() && Rarity>=0 && Rarity<6
        && Trait>=0 && Trait<4 && MoonfallEquipmentLayout::CanWearFullItem(
          Codes[Slot],Slot,MoonfallEquipmentLayout::ActiveSlotCount);
      const float Y=CardsTop+(bExpandedGear?Slot/GridColumns:Slot)*(CardHeight+3.f);
      if (Y+CardHeight>GearBottom-ResourceReserve+1.f) break;
      if (bExpandedGear) {
       const float X=Left+15.f+(Slot%GridColumns)*(GridWidth+3.f);
       const FLinearColor Ink=bValid?RarityColors[Rarity]:FLinearColor(0.75f,0.78f,0.83f);
       DrawRect(FLinearColor(0.08f,0.11f,0.16f,0.95f),X,Y,GridWidth,CardHeight);
       DrawRect(Ink,X,Y,3.f,CardHeight);
       const FString CompactLabel=bValid
         ? FString::Printf(TEXT("%s T%d"),SlotNames[Slot],Tier)
         : FString::Printf(TEXT("%s EMPTY"),SlotNames[Slot]);
       DrawText(CompactLabel,Ink,X+6.f,Y+1.f,nullptr,GridWidth<125.f?0.43f:0.60f);
       if (CardHeight>=27.f) {
        FString Detail=bValid?FString::Printf(TEXT("%s P%d"),RarityNames[Rarity],Hero->GetItemPower(Codes[Slot])):FString(TEXT("Empty slot"));
        if (bValid && GridWidth>=155.f) {
         const auto Appearance=AppearanceForSlot(Slot);
         using State=EMoonfallEquipmentAppearanceState;
         if (Appearance==State::Enabled) Detail+=TEXT(" | ON");
         else if (Appearance==State::Disabled) Detail+=TEXT(" | OFF");
         else if (Appearance==State::Mixed) Detail+=TEXT(" | MIXED");
        }
        DrawText(Detail,Ink,X+6.f,Y+14.f,nullptr,GridWidth<125.f?0.42f:0.53f);
       }
       continue;
      }
      DrawRect(FLinearColor(0.08f,0.11f,0.16f,0.95f),
        Left+15.f,Y,PanelWidth-30.f,CardHeight);
      DrawRect(bValid ? RarityColors[Rarity] : FLinearColor(0.36f,0.39f,0.45f),
        Left+15.f,Y,4.f,CardHeight);
      const FString Label=bValid
        ? FString::Printf(TEXT("%s  T%d %s  %s  |  POWER %d"),
          SlotNames[Slot],Tier,RarityNames[Rarity],TraitNames[Trait],
          Hero->GetItemPower(Codes[Slot]))
        : FString::Printf(TEXT("%s  |  EMPTY"),SlotNames[Slot]);
      if (CardHeight>=25.f && PanelWidth>=390.f)
       DrawGearGlyph(Left+PanelWidth-29.f,Y+CardHeight*0.5f,
         10.f,Slot,bValid ? RarityColors[Rarity] : FLinearColor(0.38f,0.41f,0.49f));
      DrawText(Label,bValid ? RarityColors[Rarity]
        : FLinearColor(0.75f,0.78f,0.83f),
        Left+24.f,Y+1.f,nullptr,PanelWidth<440.f?0.48f:0.69f);
      if (CardHeight>=32.f) {
       FString Detail=bValid && Hero->HasLegendaryPerk(Slot)
         ? TEXT("LEGENDARY PERK ACTIVE") : TEXT("Equip upgrades in Inventory");
       if (bValid && PanelWidth>=550.f) {
        const auto Appearance=AppearanceForSlot(Slot);
        using State=EMoonfallEquipmentAppearanceState;
        if (Appearance==State::Enabled) Detail+=TEXT(" | Appearance ON");
        else if (Appearance==State::Disabled) Detail+=TEXT(" | Appearance OFF");
        else if (Appearance==State::Mixed) Detail+=TEXT(" | Appearance MIXED");
       }
       DrawText(Detail,FLinearColor(0.78f,0.86f,0.92f),Left+24.f,Y+22.f,
         nullptr,PanelWidth<440.f?0.47f:0.60f);
      }
     }
     if (PanelHeight>=760.f) {
      // Retain the live HP/mana/stamina view from the former gear page.
      const float ResourceTop=CardsTop+GridRows*(CardHeight+3.f)+2.f;
      const float Current[] = {Hero->Health,Hero->Mana,Hero->Stamina};
      const float Max[] = {Hero->MaxHealth,Hero->MaxMana,Hero->MaxStamina};
      const TCHAR* Names[] = {TEXT("HP"),TEXT("MP"),TEXT("STAMINA")};
      const FLinearColor Colors[] = {
        FLinearColor(0.78f,0.22f,0.26f),FLinearColor(0.27f,0.53f,0.88f),
        FLinearColor(0.68f,0.52f,0.21f)
      };
      for (int32 R=0;R<3;++R) {
       const float SafeMax=FMath::IsFinite(Max[R])?FMath::Max(0.f,Max[R]):0.f;
       const float Safe=FMath::IsFinite(Current[R])
         ? FMath::Clamp(Current[R],0.f,SafeMax):0.f;
       const float Fraction=SafeMax>0.f?Safe/SafeMax:0.f;
       const float Y=ResourceTop+R*18.f;
       if (Y+14.f>GearBottom) break;
       DrawText(FString::Printf(TEXT("%s %.0f/%.0f"),Names[R],Safe,SafeMax),
         FLinearColor(0.86f,0.90f,0.95f),Left+24.f,Y,nullptr,0.55f);
       DrawRect(FLinearColor(0.13f,0.17f,0.22f,0.98f),
         Left+160.f,Y+3.f,PanelWidth-190.f,7.f);
       DrawRect(Colors[R],Left+160.f,Y+3.f,
         (PanelWidth-190.f)*Fraction,7.f);
      }
     }
    } else {
     DrawText(FString::Printf(TEXT("W %d  |  A %d  |  T %d"),
       Hero->GetValidatedEquippedTier(0),Hero->GetValidatedEquippedTier(1),
       Hero->GetValidatedEquippedTier(2)),FLinearColor(0.83f,0.90f,0.97f),
       Left+23.f,GearTop+12.f,nullptr,0.62f);
    }
   }

   }
   const bool bAppearanceShortcut=ActivePage==0 &&
     (AppearanceForSlot(3)!=EMoonfallEquipmentAppearanceState::Unavailable
      || AppearanceForSlot(10)!=EMoonfallEquipmentAppearanceState::Unavailable);
   FBox2D WardrobeBounds(ForceInit);
   EMoonfallBodyCoverage Coverage;
   const bool bWardrobe=ActivePage==0&&Hero->CanUseWardrobeFooter()
      &&Hero->GetCustomPlayerBodyCoverage(Coverage)
      &&AMoonfallHeroPawn::GetWardrobeFooterButton(Left,Top,PanelWidth,PanelHeight,WardrobeBounds);
   if(bWardrobe){
    const TCHAR* Label=Coverage==EMoonfallBodyCoverage::Clothed?TEXT("CLOTHED | Remove outer clothing"):
       Coverage==EMoonfallBodyCoverage::Unclothed?TEXT("UNCLOTHED | Restore clothing"):
       Hero->IsWardrobeRevealArmed()?TEXT("18+ | Confirm unclothed within 5s"):TEXT("UNDERWEAR | Request unclothed (18+)");
    const float W=WardrobeBounds.Max.X-WardrobeBounds.Min.X;
    DrawRect(FLinearColor(0.12f,0.25f,0.29f,0.98f),WardrobeBounds.Min.X,WardrobeBounds.Min.Y,W,25.f);
    DrawHoverFrame(WardrobeBounds.Min.X,WardrobeBounds.Min.Y,W,25.f);
    DrawText(FString::Printf(TEXT("%s | Click / X / DEL"),Label),FLinearColor::White,
       WardrobeBounds.Min.X+6.f,WardrobeBounds.Min.Y+5.f,nullptr,PanelWidth<460.f?0.52f:0.65f);
   }else DrawText(bAppearanceShortcut?TEXT("LB: head  RB: back  |  C / D-pad L/R: pages"):
      PageCount==4?TEXT("C / D-pad Left/Right: switch page"):TEXT("C / D-pad Left/Right: stats & gear / ancestry / rep"),FLinearColor(0.69f,0.89f,0.75f),
      Left+18.f,Top+PanelHeight-53.f,nullptr,PanelWidth<460.f?0.62f:0.8f);
   DrawText(TEXT("A/K: talents   J/R3: atlas   Esc/Pad B: back   Select: close"),
     FLinearColor(0.81f,0.83f,0.97f), Left + 18.f, Top + PanelHeight - 29.f,
     nullptr, 0.8f);
   DrawLiveMenuHitCue();
   return;
  }
  // The closed book's tab lives in the bag. The open book expands into a
  // centered, readable grimoire. Geometry is shared with mouse hit testing.
  const auto Book = MoonfallSpellBook::Layout(Canvas->SizeX, Canvas->SizeY, Hero->bSpellBookOpen);

  const float BookScale=Book.Scale;
  const auto BookRect=[this,BookScale](const FLinearColor& Ink,float X,float Y,float W,float H){
   DrawRect(Ink,X*BookScale,Y*BookScale,W*BookScale,H*BookScale);
  };
  const auto BookText=[this,BookScale](const FString& Label,const FLinearColor& Ink,float X,float Y,UFont* Font,float Scale){
   DrawText(Label,Ink,X*BookScale,Y*BookScale,Font,Scale*BookScale);
  };
  const auto BookFitText=[this,&BookText](const FString& Label,const FLinearColor& Ink,float X,float Y,float Preferred,float W,float H){
   float TW=0.f,TH=0.f;
   GetTextSize(Label,TW,TH,nullptr,Preferred);
   const float Fit=MoonfallSpellBook::FitLabelScale(Preferred,TW,TH,W,H);
   if(Fit>0.f)BookText(Label,Ink,X,Y,nullptr,Fit);
  };
  // Hover and drawing share the physical rectangle; Hit converts physical pointer
  // coordinates back to the same logical layout. Text measurements remain logical.
  const auto BookHover=[&DrawHoverFrame,BookScale](float X,float Y,float W,float H){
   DrawHoverFrame(X*BookScale,Y*BookScale,W*BookScale,H*BookScale);
  };
  const auto BookRail=[&BookRect](float X,float Y,float H){
   BookRect(FLinearColor(1.f,0.80f,0.37f,0.98f),X,Y,4.f,H);
  };
  const auto BookChrome=[&DrawModalChrome,&BookRect,BookScale](float L,float T,float W,float H,const FLinearColor& Accent){
   if(BookScale==1.f){DrawModalChrome(L,T,W,H,Accent);return;}
   const FLinearColor Edge(0.61f,0.53f,0.40f,0.90f);
   BookRect(Accent,L,T,W,4.f);
   BookRect(Edge,L,T,2.f,H);BookRect(Edge,L+W-2.f,T,2.f,H);
   BookRect(Edge,L,T+H-2.f,W,2.f);
   BookRect(FLinearColor(0.59f,0.51f,0.36f,0.65f),L+12.f,T+44.f,FMath::Max(0.f,W-24.f),1.f);
  };
  const auto BookSigil=[&DrawMoonfallSigil,BookScale](float X,float Y,float R,const FLinearColor& Ink,int32 Type){
   DrawMoonfallSigil(X*BookScale,Y*BookScale,R*BookScale,Ink,Type);
  };
  const auto BookGlyph=[&DrawSpellGlyph,BookScale](float X,float Y,float R,int32 School){
   DrawSpellGlyph(X*BookScale,Y*BookScale,R*BookScale,School);
  };
  if (Hero->bSpellBookOpen) {
   // Mask the underlying bag; clicks cannot leak through the book modal.
   DrawRect(FLinearColor(0.009f,0.010f,0.025f,0.94f),
       0.f,0.f,Canvas->SizeX,Canvas->SizeY);
   BookRect(FLinearColor(0.035f,0.031f,0.078f,0.99f),
       Book.Left,Book.Top,Book.Width,Book.Height);
   BookRect(FLinearColor(0.43f,0.28f,0.52f,0.92f),
       Book.Left,Book.Top,Book.Width,5.f);
   BookChrome(Book.Left,Book.Top,Book.Width,Book.Height,
     FLinearColor(0.58f,0.40f,0.68f,0.98f));
   if (Book.Width>=450.f) BookSigil(Book.Left+Book.Width-26.f,
     Book.Top+65.f,11.f,FLinearColor(0.78f,0.60f,0.99f),3);
   BookRect(FLinearColor(0.37f,0.16f,0.22f,0.96f),Book.CloseX,Book.CloseY,Book.CloseSize,Book.CloseSize);
   BookHover(Book.CloseX,Book.CloseY,Book.CloseSize,Book.CloseSize);
   BookText(TEXT("X"),FLinearColor::White,Book.CloseX+9.f,Book.CloseY+4.f,nullptr,0.9f);
   BookText(Book.Width<500.f ? TEXT("THE GRIMOIRE") : TEXT("MOONFALL  |  THE GRIMOIRE"),
       FLinearColor(0.96f,0.88f,0.76f),Book.Left+18.f,Book.Top+13.f,
       nullptr,Book.Width<500.f ? 0.88f : 1.36f);
   BookText(FString::Printf(TEXT("SIX KNOWN SPELLS   |   MANA %.0f / %.0f"),
       FMath::IsFinite(Hero->Mana) ? Hero->Mana : 0.f,
       FMath::IsFinite(Hero->MaxMana) ? Hero->MaxMana : 0.f),
       FLinearColor(0.72f,0.82f,0.97f), Book.Left+18.f,Book.Top+47.f,
       nullptr,Book.Width<500.f ? 0.62f : 0.85f);
  }
  BookRect(Hero->bSpellBookOpen ? FLinearColor(0.29f,0.39f,0.33f,0.96f)
      : FLinearColor(0.24f,0.20f,0.37f,0.95f),
      Book.TabX, Book.TabY, Book.TabWidth, Book.TabHeight);
  BookHover(Book.TabX,Book.TabY,Book.TabWidth,Book.TabHeight);
  BookText(Hero->bSpellBookOpen ? TEXT("BACK TO BAG") : TEXT("SPELL BOOK"),
      FLinearColor::White,Book.TabX+9.f,Book.TabY+5.f,
      nullptr,Book.Width<500.f ? 0.67f : 0.79f);
  if (Hero->bSpellBookOpen) {
   namespace SB=MoonfallSpellBook;
   const unsigned LearnedMask=Hero->GetLearnedSageMask();
   const int VisibleSelection=SB::NormalizeLearnedEntry(Hero->SpellBookSelection,LearnedMask);
   const bool bSagePage=SB::IsSageEntry(VisibleSelection);
   if(LearnedMask&&SB::SageTabWidth(Book)>=70.f){
    const float TX=SB::SageTabX(Book),TW=SB::SageTabWidth(Book);
    BookRect(FLinearColor(0.30f,0.23f,0.44f,0.98f),TX,Book.TabY,TW,Book.TabHeight);
    BookHover(TX,Book.TabY,TW,Book.TabHeight);
    BookText(bSagePage?TEXT("SPELLS"):*FString::Printf(TEXT("SAGE %d"),SB::LearnedSageCount(LearnedMask)),FLinearColor::White,TX+8.f,Book.TabY+5.f,nullptr,0.66f);
   }
   if(bSagePage){
    const int SelectedId=SB::SageTechniqueId(VisibleSelection);
    for(int RowIndex=0;RowIndex<6;++RowIndex){
     const int Id=SB::LearnedSageAt(RowIndex,LearnedMask);
     if(Id==0)break;
     const float Y=Book.RowY+RowIndex*Book.RowGap;
     const bool Chosen=SelectedId==Id;
     BookRect(Chosen?FLinearColor(0.31f,0.30f,0.48f,0.99f):FLinearColor(0.10f,0.12f,0.21f,0.96f),Book.RowX,Y,Book.RowWidth,Book.RowHeight);
     if(Chosen)BookRail(Book.RowX,Y,Book.RowHeight);
     BookHover(Book.RowX,Y,Book.RowWidth,Book.RowHeight);
     const bool Left=Hero->GetEquippedSageTechnique(true)==Id;
     const bool Right=Hero->GetEquippedSageTechnique(false)==Id&&Hero->bRightHandSpellReadied;
     const FString Row=FString::Printf(TEXT("%s  %s%s"),ANSI_TO_TCHAR(SB::TechniqueName(Id)),Left?TEXT(" L"):TEXT(""),Right?TEXT(" R"):TEXT(""));
     BookFitText(Row,FLinearColor::White,Book.RowX+12.f,Y+2.f,Book.Width<500.f?0.63f:0.94f,Book.RowWidth-24.f,Book.RowHeight-4.f);
    }
    if(SB::HasCompactReadiness(Book)){
     const int School=SB::TechniqueSchool(SelectedId);
     const FString Name=FString::Printf(TEXT("%s | LEARNED"),ANSI_TO_TCHAR(SB::TechniqueName(SelectedId)));
     BookText(Name,FLinearColor(0.80f,0.72f,0.98f),Book.RowX,Book.DetailsY,nullptr,0.68f);
     if(SB::HasFullDetails(Book)){
      const FString Effect=FString::Printf(TEXT("%s | %s reaction"),ANSI_TO_TCHAR(SB::TechniqueDescription(SelectedId)),ANSI_TO_TCHAR(SB::ReactionName(static_cast<SB::ReactionId>(SelectedId))));
      BookText(Effect,FLinearColor(0.82f,0.85f,0.94f),Book.RowX,Book.DetailsY+23.f,nullptr,0.60f);
      if(SB::IsValid(School))BookText(FString::Printf(TEXT("Uses %s | %.0f mana"),ANSI_TO_TCHAR(SB::Spells[School].Name),SB::Spells[School].ManaCost),FLinearColor(0.72f,0.88f,0.92f),Book.RowX,Book.DetailsY+49.f,nullptr,0.60f);
     }
    }
   }else{
   const int32 SelectedSpell = FMath::Clamp(VisibleSelection,
       0,MoonfallSpellBook::SpellCount-1);
   for (int32 School=0; School<MoonfallSpellBook::SpellCount; ++School) {
    const auto& Entry = MoonfallSpellBook::Spells[School];
    const float Y = Book.RowY + School*Book.RowGap;
    const bool bSelected = SelectedSpell == School;
    const bool bLeft = Hero->LeftSpell == School;
    const bool bRight = Hero->bRightHandSpellReadied && Hero->RightSpell == School;
    BookRect(bSelected ? FLinearColor(0.31f,0.30f,0.48f,0.99f)
        : FLinearColor(0.10f,0.12f,0.21f,0.96f),
        Book.RowX,Y,Book.RowWidth,Book.RowHeight);
    BookRect(bSelected ? FLinearColor(0.78f,0.62f,0.37f,0.97f)
        : FLinearColor(0.27f,0.25f,0.43f,0.92f),
        Book.RowX,Y,4.f,Book.RowHeight);
    if (bSelected) BookRail(Book.RowX,Y,Book.RowHeight);
    BookHover(Book.RowX,Y,Book.RowWidth,Book.RowHeight);
    // Genuine original art for each of the six canonical schools.
    // Compact rows keep their original text geometry and readable labels.
    const bool bDrawSchoolIcon=Book.RowHeight>=25.f && Book.RowWidth>=350.f;
    if (bDrawSchoolIcon) BookGlyph(Book.RowX+19.f,
      Y+FMath::Min(13.f,Book.RowHeight*0.5f),9.f,School);
    const FString Name(ANSI_TO_TCHAR(Entry.Name));
    const float NameInset=bDrawSchoolIcon?37.f:12.f;
    const float NameLimit=Book.Width>=700.f?Book.RowWidth*0.42f-8.f:
       Book.Width>=440.f?Book.RowWidth-118.f:Book.RowWidth-38.f;
    BookFitText(FString::Printf(TEXT("%d  %s"),School+1,*Name),
        bSelected ? FLinearColor::White : FLinearColor(0.86f,0.88f,0.96f),
        Book.RowX+NameInset,Y+2.f,Book.Width<500.f?0.63f:0.94f,
        NameLimit-NameInset,Book.RowHeight-4.f);
    // Use rows as full selectable surfaces, never as cast buttons.
    if (Book.Width >= 700.f) {
     BookFitText(FString(ANSI_TO_TCHAR(Entry.School)),
       FLinearColor(0.78f,0.77f,0.95f),
       Book.RowX+Book.RowWidth*0.42f,Y+3.f,0.78f,Book.RowWidth*0.58f-249.f,Book.RowHeight-5.f);
     BookText(FString::Printf(TEXT("%.0f MANA  |  %.2fs  %s%s"),
       Entry.ManaCost,Entry.Cooldown,
       bLeft ? TEXT("[L]") : TEXT(""),
       bRight ? TEXT("[R]") : TEXT("")),
       FLinearColor(0.69f,0.87f,0.92f),
       Book.RowX+Book.RowWidth-241.f,Y+3.f,nullptr,0.72f);
     if (Book.RowHeight >= 35.f) {
      const int Rank=Hero->GetElementMasteryRank(School);
      const FString Role=Rank>=0?FString::Printf(TEXT("RANK %d/10 | %d XP | +%.1f%% %s"),Rank,
           Hero->GetElementMasteryXP(School),Rank*0.5f,Entry.bHealing?TEXT("HEAL"):TEXT("DMG"))
           :Entry.bHealing?TEXT("RESTORE"):TEXT("DAMAGE");
      BookText(Role,FLinearColor(0.67f,0.85f,0.65f),
         Book.RowX+14.f,Y+26.f,nullptr,0.67f);
     }
    } else if (Book.Width >= 440.f) {
     BookText(FString::Printf(TEXT("%.0f MP %s%s"),Entry.ManaCost,
       bLeft ? TEXT("L") : TEXT(""),bRight ? TEXT("R") : TEXT("")),
       FLinearColor(0.69f,0.87f,0.92f),
       Book.RowX+Book.RowWidth-110.f,Y+3.f,nullptr,0.62f);
    } else if (bLeft || bRight) {
     BookText(bLeft && bRight ? TEXT("L/R") : bLeft ? TEXT("L") : TEXT("R"),
       FLinearColor(0.68f,0.95f,0.73f),
       Book.RowX+Book.RowWidth-30.f,Y+2.f,nullptr,0.59f);
    }
   }
   // Read-only state uses the same mana and per-hand haste/cooldown formula
   // as TryCast. Hostile spells still require target acquisition at cast time.
   const auto& Selected = MoonfallSpellBook::Spells[SelectedSpell];
   const auto LeftStatus = Hero->GetSpellBookCastState(SelectedSpell,true);
   const auto RightStatus = Hero->GetSpellBookCastState(SelectedSpell,false);
   const auto StatusText = [](const MoonfallSpellBook::FCastState& State, bool bHealing)->FString {
    switch (State.State) {
     case MoonfallSpellBook::EReadiness::Ready: return bHealing ? TEXT("READY TO HEAL") : TEXT("READY TO AIM");
     case MoonfallSpellBook::EReadiness::Cooldown:
      return FString::Printf(TEXT("COOLDOWN %.1fs"),FMath::Max(0.1f,State.CooldownRemaining));
     case MoonfallSpellBook::EReadiness::LowMana:
      return FString::Printf(TEXT("NEED %.0f MANA"),FMath::CeilToFloat(State.ManaShortfall));
     case MoonfallSpellBook::EReadiness::FullHealth: return TEXT("FULL HEALTH");
     default: return TEXT("UNAVAILABLE");
    }
   };
   const auto StatusColor = [](MoonfallSpellBook::EReadiness State)->FLinearColor {
    return State==MoonfallSpellBook::EReadiness::Ready
      ? FLinearColor(0.52f,0.94f,0.66f)
      : FLinearColor(0.95f,0.70f,0.42f);
   };
   if (MoonfallSpellBook::HasFullDetails(Book)) {
    BookText(FString::Printf(TEXT("%s  |  %.0f MANA  |  %.2fs BASE COOLDOWN"),
      ANSI_TO_TCHAR(Selected.School),Selected.ManaCost,Selected.Cooldown),
      FLinearColor(0.94f,0.82f,0.54f),Book.RowX,Book.DetailsY,nullptr,
      Book.Width<500.f ? 0.57f : 0.88f);
    FString Detail(ANSI_TO_TCHAR(Selected.Description));
    if(MoonfallLunarCombat::LearnedSchool(Hero->GetJourneyProgress(),
       static_cast<uint32>(Hero->DefeatedDungeonBossMask),SelectedSpell,Hero->GetElementMasteryRank(SelectedSpell)))
     Detail+=TEXT(" | Lunar Arcana: +3% in favored regions.");
    const FVector RelicLocation=Hero->GetActorLocation();
    const int RelicRegion=RelicLocation.ContainsNaN()||RelicLocation.Y>-1800.f||Hero->IsNearStartingSanctuary()
        ?-1:MoonfallLivingSimulation::RegionFromWorldX(RelicLocation.X);
    if(SelectedSpell!=3&&MoonfallChampionLegacy::RelicAwakened(Hero->GetLunarChampionWonMask(),Hero->GetLunarChampionPaidMask(),RelicRegion)){
     const bool bFavored=MoonfallChampionLegacy::RelicSchool(RelicRegion)==SelectedSpell;
     Detail+=FString::Printf(TEXT(" | %s: %s+6%% vs lunar foes"),
        UTF8_TO_TCHAR(MoonfallChampionLegacy::RelicName(RelicRegion)),bFavored?TEXT("+4% local; "):TEXT(""));
    }
    BookFitText(Detail,FLinearColor(0.86f,0.87f,0.94f),
       Book.RowX,Book.DetailsY+23.f,Book.Width<500.f?0.60f:0.80f,Book.RowWidth,23.f);
   }
   if (MoonfallSpellBook::HasCompactReadiness(Book)) {
    const float StatusY = MoonfallSpellBook::ReadinessY(Book);
    const float StatusGap = MoonfallSpellBook::ReadinessLineGap(Book);
    const float StatusScale = Book.Width<500.f || !MoonfallSpellBook::HasFullDetails(Book) ? 0.59f : 0.78f;
    BookText(FString::Printf(TEXT("LEFT: %s%s"),*StatusText(LeftStatus,Selected.bHealing),
      Hero->LeftSpell==SelectedSpell ? TEXT("  [EQUIPPED]") : TEXT("")),
      StatusColor(LeftStatus.State),Book.RowX,StatusY,nullptr,StatusScale);
    BookText(FString::Printf(TEXT("RIGHT: %s%s"),*StatusText(RightStatus,Selected.bHealing),
      Hero->bRightHandSpellReadied && Hero->RightSpell==SelectedSpell
       ? TEXT("  [EQUIPPED]") : TEXT("")),
      StatusColor(RightStatus.State),Book.RowX,StatusY+StatusGap,nullptr,StatusScale);
   }
   if(MoonfallSpellBook::HasMasteryDetails(Book)){
    namespace S=MoonfallSpellBook;
    namespace M=MoonfallSkillMastery;
    const int Rank=Hero->GetElementMasteryRank(SelectedSpell);
    if(Rank>=0&&Rank<=M::MaxRank){
     FString Effect;
     switch(SelectedSpell){
      case 0:Effect=FString::Printf(TEXT("BURN POWER +%.0f%% (tick cap 8 HP)"),(S::PeriodicMasteryScale(0,Rank)-1.f)*100.f);break;
      case 1:Effect=FString::Printf(TEXT("CHILL %.1f%% | FREEZE 0.85s | FROSTBITE"),S::FrostMasterySlow(Rank)*100.f);break;
      case 2:Effect=FString::Printf(TEXT("RESISTANCE PENETRATION %.2f%% | WARD DISPEL"),-S::ArcaneMasteryResistance(2,500,Rank)*0.01f+5.f);break;
      case 3:Effect=FString::Printf(TEXT("ADDITIONAL HEALING +%.0f%%"),(S::RestorationMasteryScale(Rank)-1.f)*100.f);break;
      case 4:Effect=FString::Printf(TEXT("SPLASH DAMAGE +%.0f%%"),(S::StormMasterySplash(4,Rank)-1.f)*100.f);break;
      case 5:Effect=FString::Printf(TEXT("POISON POWER +%.0f%% (tick cap 6 HP)"),(S::PeriodicMasteryScale(5,Rank)-1.f)*100.f);break;
     }
     if((SelectedSpell==2||SelectedSpell==5)&&S::BloodBendingUnlocked(Hero->GetElementMasteryRank(2),Hero->GetElementMasteryRank(5),Hero->GetTotalDefeatedDungeonBosses()))
      Effect+=TEXT(" | BLOOD BENDING");
     const int Next=S::NextSpecializationRank(Rank);
     const int XP=Hero->GetElementMasteryXP(SelectedSpell);
     const FString Progress=Next>0?FString::Printf(TEXT("NEXT SPECIALIZATION RANK %d | %d / %d XP"),Next,XP,M::RankThresholds[Next])
          :FString(TEXT("ALL SPECIALIZATIONS UNLOCKED"));
     BookText(Effect,FLinearColor(0.91f,0.80f,0.56f),Book.RowX,Book.DetailsY+96.f,nullptr,0.76f);
     const int Partner=M::SynthesisPartner(SelectedSpell);
     const auto Fusion=M::Synthesis(SelectedSpell,Rank,Hero->GetElementMasteryRank(Partner),Hero->GetTotalDefeatedDungeonBosses());
     const TCHAR* FusionName=SelectedSpell==0||SelectedSpell==5?TEXT("WILDFIRE"):SelectedSpell==1||SelectedSpell==2?TEXT("RIMEWEAVE"):TEXT("STORMLIGHT");
     const FString FusionLine=FString::Printf(TEXT("%s | %d/3 | +%d%%"),FusionName,Fusion.Tier,Fusion.BonusBps/100);
     const auto Echo=M::BossEcho(SelectedSpell,Hero->GetDefeatedDungeonBossCount(M::EchoRegion(SelectedSpell)));
     const TCHAR* EchoNames[]={TEXT("ASHEN"),TEXT("GLACIAL"),TEXT("ECLIPSE"),TEXT("FORGE"),TEXT("STORM"),TEXT("VERDANT")};
     const FString EchoLine=FString::Printf(TEXT("%s ECHO %d/3 +%.1f%%"),EchoNames[SelectedSpell],Echo.Tier,Echo.BonusBps*0.01f);
     const bool bEvolved=Rank>=5&&Echo.Tier==3;
     const TCHAR* SignatureLabels[]={TEXT("BURN +10%"),TEXT("CHILL +5pp"),TEXT("PENETRATION +2pp"),TEXT("HEAL +5%"),TEXT("SPLASH +10%"),TEXT("POISON +10%")};
     const auto Evo=M::AnalyzeEvolution(SelectedSpell,Rank,Hero->GetElementMasteryRank(Partner),
       Hero->GetDefeatedDungeonBossCount(M::EchoRegion(SelectedSpell)),Hero->GetDefeatedDungeonBossCount(M::EchoRegion(Partner)),Hero->GetTotalDefeatedDungeonBosses());
     const TCHAR* HiddenNames[]={TEXT("CINDER HEART"),TEXT("WINTER SOUL"),TEXT("VOID KEY"),TEXT("LIVING LIGHT"),TEXT("TEMPEST HEART"),TEXT("THORN SOUL")};
     const TCHAR* UltimateNames[]={TEXT("ETERNAL PYRE"),TEXT("ABSOLUTE WINTER"),TEXT("ECLIPSE SOVEREIGN"),TEXT("DAWN ETERNAL"),TEXT("SKY SOVEREIGN"),TEXT("VERDANT ETERNITY")};
     const FString EvolutionName=Evo.Ultimate?UltimateNames[SelectedSpell]:Evo.Hidden?HiddenNames[SelectedSpell]:TEXT("");
     const FString Combined=Progress+TEXT(" | ")+FusionLine+TEXT(" | ")+EchoLine+(bEvolved?FString(TEXT(" | "))+SignatureLabels[SelectedSpell]:FString())+(EvolutionName.IsEmpty()?FString():TEXT(" | ")+EvolutionName);
     float TextW=0.f,TextH=0.f;
     GetTextSize(*Combined,TextW,TextH,nullptr,0.62f);
     if(TextW<=Book.RowWidth)BookText(Combined,FLinearColor(0.74f,0.89f,0.96f),Book.RowX,Book.DetailsY+117.f,nullptr,0.62f);
     else {
      const FString Compact=FString::Printf(TEXT("FUSION %d/3 | ECHO %d/3 | +%.1f%%"),Fusion.Tier,Echo.Tier,(Fusion.BonusBps+Echo.BonusBps)*0.01f);
      const FString WithSignature=Compact+(EvolutionName.IsEmpty()?(bEvolved?FString(TEXT(" | "))+SignatureLabels[SelectedSpell]:FString()):FString(TEXT(" | "))+EvolutionName);
      GetTextSize(*WithSignature,TextW,TextH,nullptr,0.62f);
      if(TextW<=Book.RowWidth)BookText(WithSignature,FLinearColor(0.74f,0.89f,0.96f),Book.RowX,Book.DetailsY+117.f,nullptr,0.62f);
      else {
       const FString Short=EvolutionName.IsEmpty()?FString::Printf(TEXT("FUSION %d/3 | ECHO %d/3"),Fusion.Tier,Echo.Tier):EvolutionName;
       GetTextSize(*Short,TextW,TextH,nullptr,0.55f);
       if(TextW<=Book.RowWidth)BookText(Short,FLinearColor(0.74f,0.89f,0.96f),Book.RowX,Book.DetailsY+117.f,nullptr,0.55f);
      }
     }
     const float Fraction=Next>0?FMath::Clamp(float(XP)/float(M::RankThresholds[Next]),0.f,1.f):1.f;
     BookRect(FLinearColor(0.17f,0.20f,0.28f),Book.RowX,Book.DetailsY+137.f,Book.RowWidth,5.f);
     BookRect(FLinearColor(0.63f,0.78f,0.94f),Book.RowX,Book.DetailsY+137.f,Book.RowWidth*Fraction,5.f);
     // Read-only Moon Sage archive: no live enemy information or advice.
     namespace T=MoonfallFirstlightTutorial;
     if(S::HasSageDetails(Book)&&T::CanPresentSage(Hero->IsRecentlyInCombatForAmbientAI(),FMath::IsFinite(Hero->Health)&&Hero->Health>0.f)){
      int Ranks[6]{},Victories[6]{};
      int Sum=0,Mastered=0,Hidden=0,Ultimate=0;
      const int Total=Hero->GetTotalDefeatedDungeonBosses();
      for(int I=0;I<6;++I){
       Ranks[I]=Hero->GetElementMasteryRank(I);
       Victories[I]=Hero->GetDefeatedDungeonBossCount(M::EchoRegion(I));
       Sum+=Ranks[I];if(Ranks[I]==M::MaxRank)++Mastered;
      }
      bool bValid=true;
      for(int I=0;I<6;++I){
       const int P=M::SynthesisPartner(I);
       const auto E=M::AnalyzeEvolution(I,Ranks[I],Ranks[P],Victories[I],Victories[P],Total);
       bValid=bValid&&E.Valid;
       Hidden+=E.Hidden?1:0;Ultimate+=E.Ultimate?1:0;
      }
      const auto Research=bValid?T::SageResearch(Sum,Mastered,Total,Hidden,Ultimate):T::FSageResearch{};
      if(Research.Valid){
       const FString Archive=FString::Printf(TEXT("%s | ARCHIVE %d/10 | KNOWLEDGE %d | MASTERED %d/6"),
         ANSI_TO_TCHAR(T::SageStageName(Research.Stage)),Research.ArchiveRank,Research.Knowledge,Research.Mastered);
       float AW=0.f,AH=0.f;GetTextSize(*Archive,AW,AH,nullptr,0.58f);
       if(AW<=Book.RowWidth)BookText(Archive,FLinearColor(0.60f,0.91f,0.92f),Book.RowX,Book.DetailsY+150.f,nullptr,0.58f);
       if(S::HasSageDiscoveryDetails(Book)){
        const unsigned Bits=Hero->GetSageDiscoveryBits();
        if(T::SageDiscoveryValid(Bits)){
         const FString Memory=FString::Printf(TEXT("OBSERVED SCHOOLS %d/6 | RECORDED REACTIONS %d/6"),
          T::SageDiscoveryCount(Bits,false),T::SageDiscoveryCount(Bits,true));
         GetTextSize(*Memory,AW,AH,nullptr,0.58f);
         if(AW<=Book.RowWidth)BookText(Memory,FLinearColor(0.72f,0.90f,0.97f),Book.RowX,Book.DetailsY+184.f,nullptr,0.58f);
        }
       }
       if(S::HasSageEncounterDetails(Book)){
        const auto Encounters=Hero->GetSageEncounterBits();
        if(T::SageEncounterValid(Encounters)){
         const FString History=FString::Printf(TEXT("STUDIED: ORDINARY %d/12 | ELITE %d/12 | BOSS %d/12"),
          T::SageEncounterCount(Encounters,0),T::SageEncounterCount(Encounters,1),T::SageEncounterCount(Encounters,2));
         GetTextSize(*History,AW,AH,nullptr,0.58f);
         if(AW<=Book.RowWidth)BookText(History,FLinearColor(0.72f,0.90f,0.97f),Book.RowX,Book.DetailsY+202.f,nullptr,0.58f);
        }
       }
       const FString Voice=ANSI_TO_TCHAR(T::SageReflection(Research.Stage));
       GetTextSize(*Voice,AW,AH,nullptr,0.58f);
       if(AW<=Book.RowWidth)BookText(Voice,FLinearColor(0.86f,0.80f,0.98f),Book.RowX,Book.DetailsY+166.f,nullptr,0.58f);
      }
     }
    }
   }
   }
   const bool bCanEquip=VisibleSelection==Hero->SpellBookSelection&&(!bSagePage||SB::LearnedSage(SB::SageTechniqueId(VisibleSelection),LearnedMask));
   BookRect(bCanEquip?FLinearColor(0.22f,0.32f,0.46f,0.98f):FLinearColor(0.20f,0.20f,0.25f,0.98f),
      Book.EquipLeftX,Book.EquipY,Book.EquipWidth,Book.EquipHeight);
   if(bCanEquip)BookHover(Book.EquipLeftX,Book.EquipY,Book.EquipWidth,Book.EquipHeight);
   BookRect(bCanEquip?FLinearColor(0.24f,0.43f,0.34f,0.98f):FLinearColor(0.20f,0.20f,0.25f,0.98f),
      Book.EquipRightX,Book.EquipY,Book.EquipWidth,Book.EquipHeight);
   if(bCanEquip)BookHover(Book.EquipRightX,Book.EquipY,Book.EquipWidth,Book.EquipHeight);
   BookText(bCanEquip?TEXT("EQUIP LEFT"):TEXT("LOCKED"),FLinearColor::White,
      Book.EquipLeftX+7.f,Book.EquipY+5.f,nullptr,
      Book.Width<500.f ? 0.62f : 0.85f);
   BookText(bCanEquip?TEXT("EQUIP RIGHT"):TEXT("LOCKED"),FLinearColor::White,
      Book.EquipRightX+7.f,Book.EquipY+5.f,nullptr,
      Book.Width<500.f ? 0.62f : 0.85f);
   if (Book.Width >= 440.f)
    BookText(TEXT("P: CLOSE | Y: BAG | J/R3: ATLAS | UP/DOWN: SELECT | LEFT/RIGHT: EQUIP"),
       FLinearColor(0.64f,0.76f,0.88f),Book.Left+18.f,
       Book.Top+Book.Height-14.f,nullptr,Book.Width<650.f ? 0.49f : 0.66f);
   DrawLiveMenuHitCue();
   return;
  }
  // Identical button rectangle to HitTestInventorySortButton in HeroPawn.
  const float SortWidth = PanelWidth < 550.f ? 105.f : 172.f;
  const float SortX = Left + PanelWidth - SortWidth - 14.f;
  const float SortY = Top + 14.f;
  BagRect(FLinearColor(0.18f,0.28f,0.42f,0.96f), SortX, SortY, SortWidth, 28.f);
  BagHover(SortX,SortY,SortWidth,28.f);
  BagText(PanelWidth < 550.f
       ? (Hero->InventorySortMode == 0 ? TEXT("SORT: NEW") :
          Hero->InventorySortMode == 1 ? TEXT("SORT: QLTY") : TEXT("SORT: SLOT"))
       : (Hero->InventorySortMode == 0 ? TEXT("SORT: ORIGINAL") :
          Hero->InventorySortMode == 1 ? TEXT("SORT: QUALITY") : TEXT("SORT: SLOT")),
     FLinearColor::White, SortX + 7.f, SortY + 3.f, nullptr, PanelWidth < 550.f ? 0.68f : 0.78f);
   BagText(TEXT("RMB: FILTER"),FLinearColor(0.75f,0.82f,0.94f),SortX+7.f,SortY+18.f,nullptr,0.44f);
  // Match HitTestInventoryEquipButton exactly: wide panels only.
  // Row clicks remain selection-only; this is a separate explicit action.
  if (PanelWidth >= 550.f && Hero->IsInventorySelectionVisible()) {
   const float EquipX = Left + PanelWidth - 186.f;
   const float EquipY = Top + 87.f;
   BagRect(FLinearColor(0.18f,0.34f,0.28f,0.96f), EquipX, EquipY, 172.f, 30.f);
   BagHover(EquipX,EquipY,172.f,30.f);
   BagText(TEXT("EQUIP SELECTED"), FLinearColor::White,
     EquipX + 9.f, EquipY + 6.f, nullptr, 0.78f);
  }
  // Skyrim-style equipped-hand favorites inside the regular inventory.
  // Same 7 rectangles as HitTestRightHandFavorite; no gameplay toggle key.
  const float StripX = Left + 18.f;
  const float StripY = Top + 119.f;
  const float SlotWidth = (PanelWidth - 36.f) / 7.f;
  const int32 ActiveFavorite = Hero->bRightHandSpellReadied
      ? FMath::Clamp(Hero->RightSpell + 1, 1, 6) : 0;
  for (int32 Slot = 0; Slot < 7; ++Slot) {
   const bool bEquipped = ActiveFavorite == Slot;
   const float X = StripX + Slot * SlotWidth;
   BagRect(bEquipped ? FLinearColor(0.28f, 0.55f, 0.46f, 0.96f)
                     : FLinearColor(0.18f, 0.20f, 0.30f, 0.93f),
       X, StripY, SlotWidth - 3.f, 22.f);
   if (bEquipped) BagRail(X,StripY,22.f);
   BagHover(X,StripY,SlotWidth-3.f,22.f);
   // A weapon name, not "W": W is reserved exclusively for walking forward.
   const FString Label = Slot == 0 ? TEXT("SWORD")
       : FString::Printf(TEXT("S%d"), Slot);
   BagText(Label, bEquipped ? FLinearColor::White : FLinearColor(0.77f, 0.83f, 0.98f),
       X + (Slot == 0 ? 3.f : 7.f), StripY + 3.f, nullptr,
       Slot == 0 ? 0.55f : 0.68f);
  }
  const TArray<int32> DisplayOrder = Hero->GetInventoryDisplayOrder();
  const int32 Count = DisplayOrder.Num();
  const TArray<int32>& WornCodes=CachedValidatedEquipmentCodes;
  // Identical rings are fungible codes, not individually tracked bag instances.
  // Report aggregate copies instead of marking every duplicate as equipped.
  TMap<int32,int32>& WornRingCopies=CachedWornRingCopies;
  TMap<int32,int32>& OwnedRingCopies=CachedOwnedRingCopies;
  if(CachedRingCopiesHero.Get()!=Hero||CachedRingCopiesSource!=Hero->InventoryItemCodes
     ||CachedRingCopiesLoadout!=WornCodes){
   WornRingCopies.Reset();
   OwnedRingCopies.Reset();
   CachedRingCopiesHero=Hero;
   CachedRingCopiesSource=Hero->InventoryItemCodes;
   CachedRingCopiesLoadout=WornCodes;
  if(MoonfallEquipmentLayout::ActiveSlotCount>MoonfallEquipmentLayout::SlotCount){
   for(int32 Ring:MoonfallEquipmentLayout::RingSlots){
    if(WornCodes.IsValidIndex(Ring)&&WornCodes[Ring]>0)
     ++WornRingCopies.FindOrAdd(WornCodes[Ring]);
   }
   for(const auto& Entry:WornRingCopies)OwnedRingCopies.Add(Entry.Key,0);
   if(!OwnedRingCopies.IsEmpty())
    for(int32 Item:Hero->InventoryItemCodes)
     if(int32* Copies=OwnedRingCopies.Find(Item))++*Copies;
  }
  }
  // Reserve height for a real equipment-stat line and three controls rows.
  const int32 PerPage = Hero->GetInventoryVisibleRows();
  const int32 Selected = Hero->IsInventorySelectionVisible()?Hero->InventorySelection:INDEX_NONE;
  const int32 HoveredIndex = Hero->HitTestInventoryRow();
  // Wheel moves only the visible window; keyboard/controller selection remains independent.
  const int32 PageStart = FMath::Clamp(Hero->InventoryViewStart, 0, FMath::Max(0, Count - PerPage));
  const int32 PageEnd = FMath::Min(Count, PageStart + PerPage);
  BagText(FString::Printf(TEXT("%s | %d-%d/%d"),
    *Hero->GetInventoryFilterLabel(), Count == 0 ? 0 : PageStart + 1,
    PageEnd, Count), FLinearColor(0.75f,0.72f,0.91f),
    Left + 18.f, Top + 46.f, nullptr, PanelWidth < 440.f ? 0.48f : 0.68f);
  const float SearchX=Left+PanelWidth-112.f,SearchY=Top+44.f;
  BagRect(FLinearColor(0.18f,0.28f,0.42f,0.96f),SearchX,SearchY,98.f,15.f);
  BagHover(SearchX,SearchY,98.f,15.f);
  BagText(Hero->InventorySearchText.IsEmpty()?FString(TEXT("F9/L3: SEARCH")):FString::Printf(TEXT("F9: %s"),*Hero->InventorySearchText.Left(10)),
    FLinearColor::White,SearchX+4.f,SearchY+2.f,nullptr,0.55f);
  BagText(GetBagCurrencyLabel(),GetBagTint(),Left+18.f,Top+60.f,nullptr,0.75f);
  if (Count == 0)
   BagText(Hero->InventoryRarityFilter==-1&&Hero->InventorySearchText.IsEmpty()?TEXT("No equipment yet."):TEXT("No matches. F9 search / RMB filter."), FLinearColor::White,
     Left + 18.f, Top + 100.f, nullptr, 0.92f);
  const float RowSpacing = FMath::Max(21.f, (PanelHeight - (PanelHeight >= 500.f ? 430.f : 390.f)) / PerPage);
  for (int32 DisplayPosition = PageStart; DisplayPosition < PageEnd; ++DisplayPosition) {
   const int32 Index = DisplayOrder[DisplayPosition];
   const int32 Code = Hero->InventoryItemCodes[Index];
   const auto Decoded=MoonfallEquipmentLayout::DecodeFullItem(Code);
   const int32 Affix=Decoded.Trait;
   const int32 Slot=Decoded.Slot;
   const int32 Rarity=Decoded.Rarity;
   const int32 Tier=Decoded.Tier;
   const bool bValid = Decoded.IsValid()
     && MoonfallEquipmentLayout::CanOperateFull(Code,MoonfallEquipmentLayout::ActiveSlotCount,
        MoonfallEquipmentLayout::EInventoryOperation::Equip);
   const bool bFlexibleRing=bValid&&MoonfallEquipmentLayout::IsRingSlot(Slot)
      &&MoonfallEquipmentLayout::ActiveSlotCount>MoonfallEquipmentLayout::SlotCount;
   const int32 WornCopies=bFlexibleRing?WornRingCopies.FindRef(Code):0;
   const int32 OwnedCopies=bFlexibleRing?OwnedRingCopies.FindRef(Code):0;
   const bool bEquipped=bValid&&!bFlexibleRing&&WornCodes.IsValidIndex(Slot)&&Code==WornCodes[Slot];
   const FString WornLabel=WornCopies>0
     ? FString::Printf(TEXT("  [%d/%d WORN]"),WornCopies,OwnedCopies)
     : (bEquipped?FString(TEXT("  [EQUIPPED]")):FString());
   const float Y = Top + 145.f + (DisplayPosition - PageStart) * RowSpacing;
   if (Index == Selected) BagRect(FLinearColor(0.25f,0.18f,0.43f,0.90f),
     Left + 12.f, Y - 3.f, PanelWidth - 24.f, RowSpacing - 3.f);
   else if (Index == HoveredIndex) BagRect(FLinearColor(0.17f,0.32f,0.43f,0.80f),
     Left + 12.f, Y - 3.f, PanelWidth - 24.f, RowSpacing - 3.f);
   if (Index == Selected)
    BagRail(Left+12.f,Y-3.f,FMath::Max(3.f,RowSpacing-3.f));
   BagHover(Left+12.f,Y-3.f,PanelWidth-24.f,RowSpacing-3.f);
   const FString WeaponLabel=bValid&&Slot==0?Hero->GetWeaponItemLabel(Code):FString();
   const FString Row = bValid ? FString::Printf(TEXT("%02d  %s  T%d  %s  %s%s"),
      DisplayPosition + 1, Slot==0?*WeaponLabel:bFlexibleRing?TEXT("Ring"):InventorySlotNames[Slot], Tier, InventoryRarityNames[Rarity], InventoryTraitNames[Affix], *WornLabel)
    : FString::Printf(TEXT("%02d  Invalid item"), DisplayPosition + 1);
   // Item names retain a clear text label plus a distinct quality color.
   if (bValid && PanelWidth>=440.f && RowSpacing>=23.f)
    BagGearGlyph(Left+PanelWidth-29.f,Y+FMath::Min(11.f,RowSpacing*0.40f),
      9.f,Slot,InventoryRarityColors[Rarity]);
   BagText(Row, Index == Selected ? FLinearColor::Yellow
     : (bValid ? InventoryRarityColors[Rarity] : FLinearColor::White),
     Left + 20.f, Y, nullptr, BagViewport.Width < 900.f ? 0.75f : 0.9f);
  }
  // Proportional scroll indicator. Clicking its track jumps the visible
  // bag window without selecting, equipping or modifying saved gear.
  if (Count > PerPage) {
   const float TrackY = Top + 145.f;
   const float TrackHeight = RowSpacing * PerPage;
   const float TrackX = Left + PanelWidth - 11.f;
   const float ThumbHeight = FMath::Max(14.f, TrackHeight * PerPage / Count);
   const int32 MaxStart = FMath::Max(1, Count - PerPage);
   const float ThumbY = TrackY + (TrackHeight - ThumbHeight) * PageStart / MaxStart;
   BagRect(FLinearColor(0.17f,0.16f,0.25f,0.95f), TrackX, TrackY, 4.f, TrackHeight);
   BagRect(FLinearColor(0.57f,0.81f,0.93f,1.f), TrackX, ThumbY, 6.f, ThumbHeight);
  }
  // Match the combat decoder: a code only contributes while owned, correctly
  // slotted and canonically encoded. HUD previews must never imply phantom stats.
  const auto ReadOwnedGear = [&WornCodes](int32 ExpectedSlot,
                                   int32& Trait, int32& Rarity, int32& Tier) {
   Trait = 0; Rarity = 0; Tier = 0;
   if (!WornCodes.IsValidIndex(ExpectedSlot)) return;
   const int32 Code = WornCodes[ExpectedSlot];
   const auto Decoded = MoonfallEquipmentLayout::DecodeFullItem(Code);
   if (!Decoded.IsValid() || !MoonfallEquipmentLayout::CanWearFullItem(
       Code, ExpectedSlot, MoonfallEquipmentLayout::ActiveSlotCount)) return;
   Trait = Decoded.Trait; Rarity = Decoded.Rarity; Tier = Decoded.Tier;
  };
  int32 WeaponTrait = 0, WeaponRarity = 0, WeaponTier = 0;
  int32 AccessoryTrait = 0, AccessoryRarity = 0, AccessoryTier = 0;
  ReadOwnedGear(0, WeaponTrait, WeaponRarity, WeaponTier);
  ReadOwnedGear(2, AccessoryTrait, AccessoryRarity, AccessoryTier);
  const float WeaponBonusPct = 100.f * (MoonfallAttributes::WeaponTierSpellBonus(WeaponTier)
    + MoonfallAttributes::WeaponForceSpellBonus(WeaponTrait == 1 && WeaponRarity > 0) + MoonfallAttributes::WeaponRaritySpellBonus(WeaponRarity));
  const float ArmorMitigationPct = 100.f * Hero->GetEquipmentArmorMitigation();
  const float ManaRegenBonusPct = 100.f * (MoonfallAttributes::AccessoryTierManaBonus(AccessoryTier)
    + MoonfallAttributes::AccessoryFocusManaBonus(AccessoryTrait == 3 && AccessoryRarity > 0) + MoonfallAttributes::AccessoryRarityManaBonus(AccessoryRarity)
    + MoonfallAttributes::ThreePieceSetBonus(3,Hero->GetSetPieceCount(3)));
  BagText(FString::Printf(TEXT("Equipped: +%.1f%% spell damage  |  %.1f%% protection  |  +%.1f%% mana regen"),
    WeaponBonusPct, ArmorMitigationPct, ManaRegenBonusPct),
    FLinearColor(0.76f,0.90f,0.99f), Left + 18.f, Top + 75.f,
    nullptr, BagViewport.Width < 900.f ? 0.62f : 0.74f);
  // Secondary stats and equipped-set thresholds always reflect active gear.
  BagText(FString::Printf(TEXT("Crit %.1f%%   Haste %.1f%%   Mastery %.1f%%   Versatility %.1f%%"),
    Hero->GetCriticalChance() * 100.f, Hero->GetHasteBonus() * 100.f,
    Hero->GetMasteryBonus() * 100.f, Hero->GetVersatilityBonus() * 100.f),
    FLinearColor(0.81f,0.89f,1.f), Left + 18.f, Top + 94.f,
    nullptr, BagViewport.Width < 900.f ? 0.63f : 0.76f);
  const int32 ForcePieces = Hero->GetSetPieceCount(1);
  const int32 WardPieces = Hero->GetSetPieceCount(2);
  const int32 FocusPieces = Hero->GetSetPieceCount(3);
  BagText(FString::Printf(TEXT("Sets: Force %d  Ward %d  Focus %d    2/3/4pc bonuses"),
    ForcePieces, WardPieces, FocusPieces), FLinearColor(0.59f,0.95f,0.77f),
    Left + 18.f, Top + 113.f, nullptr, BagViewport.Width < 900.f ? 0.61f : 0.72f);
  // Give mouse help its own rows rather than painting over advisor/crafting text.
  // On short panels use the space left by the hidden item detail and forecast.
  if (PanelHeight >= 420.f) {
   const float HelpOffset = PanelHeight >= 500.f ? 270.f : 230.f;
   if(MoonfallEquipmentLayout::ActiveSlotCount>MoonfallEquipmentLayout::SlotCount){
    const int32 FocusedRing=Hero->GetFocusedRingIndex();
    const int32 SwapSource=Hero->GetRingNavigationSwapSource();
    BagText(Hero->IsRingNavigationSwapInterrupted()?TEXT("SWAP CANCELED | A/ENTER or UP dismiss"):
       SwapSource!=INDEX_NONE?TEXT("SWAP: LEFT/RIGHT | A/ENTER confirm | UP cancel"):
       FocusedRing!=INDEX_NONE?TEXT("RINGS: A/ENTER equip | UP pick up | X/DEL remove"):
       TEXT("RINGS: drag to equip / swap | drag to bag to remove"),
       FLinearColor::White,Left+18.f,Top+PanelHeight-HelpOffset,nullptr,PanelWidth<550.f?0.48f:0.68f);
    const float RingX=Left+18.f,RingY=Top+PanelHeight-HelpOffset+20.f;
    const float RingWidth=(PanelWidth-36.f)/MoonfallEquipmentLayout::RingSlotCount;
    const bool bRingLocked=Hero->Health<=0.f||!FMath::IsFinite(Hero->Health)||Hero->IsRecentlyInCombatForAmbientAI();
    const int32 DragCode=Hero->GetRingPointerDragCode();
    const int32 DragSource=DragCode>0?Hero->GetRingPointerDragFinger():INDEX_NONE;
    const int32 DragHover=DragCode>0?Hero->HitTestInventoryRingStrip():INDEX_NONE;
    // Only evaluate the hovered target, not all ten fingers every frame.
    const bool bDropAllowed=DragHover!=INDEX_NONE&&Hero->CanDropDraggedRingOnFinger(DragHover);
    const FLinearColor RingQualityColors[]={FLinearColor(0.90f,0.90f,0.90f),
      FLinearColor(0.25f,0.69f,1.f),FLinearColor(0.96f,0.79f,0.25f),
      FLinearColor(0.72f,0.35f,0.96f),FLinearColor(0.23f,0.84f,0.42f),
      FLinearColor(1.f,0.52f,0.12f)};
    const FLinearColor SlotGold(0.94f,0.76f,0.32f,1.f);
    for(int32 Index=0;Index<MoonfallEquipmentLayout::RingSlotCount;++Index){
     const int32 Finger=MoonfallEquipmentLayout::RingSlot(Index);
     if(Finger>=MoonfallEquipmentLayout::ActiveSlotCount)break;
     const bool bWorn=WornCodes.IsValidIndex(Finger)&&WornCodes[Finger]>0;
     const auto WornItem=MoonfallEquipmentLayout::DecodeFullItem(bWorn?WornCodes[Finger]:0);
     const float X=RingX+Index*RingWidth;
     const bool bBlockedHover=Index==DragHover&&!bDropAllowed;
     const bool bDim=bRingLocked||bBlockedHover;
     const FLinearColor QualityInk=bWorn&&WornItem.IsValid()?RingQualityColors[WornItem.Rarity]:
       FLinearColor(0.43f,0.40f,0.34f,1.f);
     const FLinearColor FrameInk=bDim?FLinearColor(0.35f,0.34f,0.32f,1.f):
       Index==DragHover&&bDropAllowed?SlotGold:QualityInk;
     const float FrameThickness=Index==DragHover&&bDropAllowed?2.f:1.f;
     // WoW-inspired dark item cells, rarity edges, and a gold destination rim.
     // Invalid targets dim instead of painting a red error symbol over an item.
     BagRect(FrameInk,X,RingY,RingWidth-2.f,18.f);
     BagRect(bDim?FLinearColor(0.09f,0.09f,0.11f,0.98f):
       FLinearColor(0.13f,0.12f,0.16f,0.98f),
       X+FrameThickness,RingY+FrameThickness,RingWidth-2.f-2.f*FrameThickness,18.f-2.f*FrameThickness);
     if(DragCode<=0)BagHover(X,RingY,RingWidth-2.f,18.f);
     if(Index==FocusedRing)BagRail(X,RingY,18.f);
     if(Index==DragSource||Index==SwapSource)BagRect(SlotGold,X,RingY,RingWidth-2.f,2.f);
     if(bWorn&&RingWidth>=40.f)BagGearGlyph(X+RingWidth-10.f,RingY+9.f,6.f,Finger,bDim?FrameInk:QualityInk);
     else if(bWorn)BagRect(bDim?FrameInk:QualityInk,X+RingWidth-6.f,RingY+5.f,2.f,8.f);
     BagText(FString::FromInt(Index+1),bDim?FLinearColor(0.55f,0.55f,0.55f):FLinearColor::White,
       X+3.f,RingY+2.f,nullptr,PanelWidth<550.f?0.54f:0.68f);
    }
    if(DragCode>0){
     const auto DragItem=MoonfallEquipmentLayout::DecodeFullItem(DragCode);
     const APlayerController* PC=Cast<APlayerController>(Hero->GetController());
     float MX=0.f,MY=0.f;
     if(PC&&PC->GetMousePosition(MX,MY)&&FMath::IsFinite(MX)&&FMath::IsFinite(MY)){
      MX=BagViewport.ToLogical(MX);MY=BagViewport.ToLogical(MY);
      const float GhostX=FMath::Clamp(MX+12.f,0.f,FMath::Max(0.f,float(BagViewport.Width)-108.f));
      const float GhostY=FMath::Clamp(MY+12.f,0.f,FMath::Max(0.f,float(BagViewport.Height)-25.f));
      const FLinearColor GhostInk=DragItem.IsValid()?RingQualityColors[DragItem.Rarity]:FLinearColor::White;
      BagRect(GhostInk,GhostX,GhostY,108.f,25.f);
      BagRect(FLinearColor(0.10f,0.12f,0.20f,0.98f),GhostX+1.f,GhostY+1.f,106.f,23.f);
      BagGearGlyph(GhostX+12.f,GhostY+12.f,7.f,DragItem.Slot,GhostInk);
      BagText(FString::Printf(TEXT("RING T%d"),DragItem.Tier),GhostInk,GhostX+24.f,GhostY+4.f,nullptr,0.68f);
     }
    }
   }else{
    BagText(TEXT("Mouse wheel: scroll   Left click: select   Right click: equip"),
       FLinearColor::White, Left + 18.f, Top + PanelHeight - HelpOffset, nullptr,
       PanelWidth < 550.f ? 0.55f : 0.75f);
    BagText(TEXT("Drag scrollbar: browse   Delete / X: salvage"),
       FLinearColor(0.80f,0.85f,0.97f), Left + 18.f, Top + PanelHeight - HelpOffset + 20.f,
       nullptr, PanelWidth < 420.f ? 0.60f : 0.72f);
   }
  }
  // Display cost for the actual selected item, rather than a formula
  // players must calculate while navigating the inventory.
  if (Hero->InventoryItemCodes.IsValidIndex(Selected)) {
   const int32 SelectedCode = Hero->InventoryItemCodes[Selected];
   const auto SelectedDecoded=MoonfallEquipmentLayout::DecodeFullItem(SelectedCode);
   const int32 SelectedTier=SelectedDecoded.Tier;
   const int32 SelectedRarity=SelectedDecoded.Rarity;
   const int32 SelectedSlot=SelectedDecoded.Slot;
   const int32 SelectedAffix=SelectedDecoded.Trait;
   const bool bCraftCombatLocked=Hero->IsRecentlyInCombatForAmbientAI();
   const bool bCraftHealthLocked=!FMath::IsFinite(Hero->Health)||Hero->Health<=0.f
      ||!FMath::IsFinite(Hero->MaxHealth)||Hero->MaxHealth<1.f;
   const bool bForgeable=MoonfallEquipmentLayout::CanOperateFull(SelectedCode,
       MoonfallEquipmentLayout::ActiveSlotCount,MoonfallEquipmentLayout::EInventoryOperation::Upgrade);
   const bool bAscendable=MoonfallEquipmentLayout::CanOperateFull(SelectedCode,
       MoonfallEquipmentLayout::ActiveSlotCount,MoonfallEquipmentLayout::EInventoryOperation::Ascend);
   const bool bReforgeable=MoonfallEquipmentLayout::CanOperateFull(SelectedCode,
       MoonfallEquipmentLayout::ActiveSlotCount,MoonfallEquipmentLayout::EInventoryOperation::Reforge);
   // A dedicated, read-only selected-item summary above crafting and comparison.
   // Keep this area hidden on very short viewports to avoid covering bag rows.
   if (PanelHeight >= 500.f) {
    const bool bValidDetail=MoonfallEquipmentLayout::CanOperateFull(SelectedCode,
      MoonfallEquipmentLayout::ActiveSlotCount,MoonfallEquipmentLayout::EInventoryOperation::Equip);
    FString ItemName = bValidDetail
      ? FString::Printf(TEXT("SELECTED  |  %s  |  %s  |  Tier %d  |  %s"),
          MoonfallEquipmentLayout::ActiveSlotCount>MoonfallEquipmentLayout::SlotCount
              &&MoonfallEquipmentLayout::IsRingSlot(SelectedSlot)?TEXT("Ring"):SelectedSlot==0?*Hero->GetWeaponItemLabel(SelectedCode):InventorySlotNames[SelectedSlot],
          InventoryRarityNames[SelectedRarity], SelectedTier,
          InventoryTraitNames[SelectedAffix])
      : TEXT("SELECTED  |  Invalid equipment data");
    if(bValidDetail&&SelectedRarity==5&&SelectedSlot==0&&SelectedAffix>=1&&SelectedAffix<=3
        &&PanelWidth>=700.f){
     const TCHAR* Rune=SelectedAffix==1?TEXT(" | FLAME/STORM +3%"):
        SelectedAffix==2?TEXT(" | HEALING +4%"):TEXT(" | SCHOOL EFFECT +2%");
     ItemName+=Rune;
    }
    if(bValidDetail&&SelectedRarity==5&&SelectedAffix>=1&&SelectedAffix<=3
        &&SelectedSlot>=MoonfallEquipmentLayout::LegacySlotCount&&!MoonfallEquipmentLayout::IsRingSlot(SelectedSlot))
     ItemName+=TEXT(" | LEGENDARY TRAIT");
    BagText(ItemName,
      bValidDetail ? InventoryRarityColors[SelectedRarity] : FLinearColor(1.f,0.48f,0.46f),
      Left + 18.f, Top + PanelHeight - 230.f, nullptr, PanelWidth < 550.f ? 0.61f : 0.78f);
    // Preview both gained and lost set thresholds; use the existing equip-target policy.
    const uint64 SetLoadout=Hero->GetEquipmentLoadoutFingerprint();
    const uint32 SetRevision=Hero->GetEquipmentInventoryRevision();
    const double SetNow=FPlatformTime::Seconds();
    const bool bRefreshSet=!FMath::IsFinite(SetNow)||CachedSetPreviewHero.Get()!=Hero
      ||CachedSetPreviewLoadout!=SetLoadout||CachedSetPreviewRevision!=SetRevision
      ||CachedSetPreviewCode!=SelectedCode||CachedSetPreviewLine.IsEmpty()
      ||SetNow<SetPreviewUpdatedAt||SetNow-SetPreviewUpdatedAt>=0.25;
    if(bRefreshSet){
    FString SetChanges;
    const bool bSetLoadoutValid=MoonfallEquipmentLayout::ActiveSlotCount<=MoonfallEquipmentLayout::SlotCount
      ||!MoonfallEquipmentLayout::IsRingSlot(SelectedSlot)
      ||Hero->MatchesValidatedEquipmentSnapshot(WornCodes);
    if(bValidDetail&&bSetLoadoutValid){
     const TCHAR* BonusNames[3][3]={{TEXT("Crit"),TEXT("Mastery"),TEXT("4pc Mastery")},
        {TEXT("Versatility"),TEXT("Protection"),TEXT("4pc Versatility")},{TEXT("Haste"),TEXT("Mana regen"),TEXT("4pc Haste")}};
     for(int32 Trait=1;Trait<=3;++Trait){
      const int32 Current=Hero->GetSetPieceCount(Trait);
      const int32 Projected=Hero->GetProjectedSetPieceCount(Trait,SelectedCode);
      for(int32 Threshold=2;Threshold<=4;++Threshold){
       if((Current>=Threshold)==(Projected>=Threshold))continue;
       if(!SetChanges.IsEmpty())SetChanges+=TEXT(" | ");
       const int32 DeltaBps=MoonfallAttributes::SetMilestoneDeltaBps(Trait,Threshold,Current,Projected);
       if(DeltaBps!=0)SetChanges+=FString::Printf(TEXT("%s %+.1f%%"),
          BonusNames[Trait-1][Threshold-2],DeltaBps*0.01f);
      }
     }
    }
    const FString SetLine=!bValidDetail?TEXT("SET PREVIEW: invalid gear")
      :!bSetLoadoutValid?TEXT("SET PREVIEW: invalid loadout")
      :SetChanges.IsEmpty()?TEXT("SET PREVIEW: bonuses unchanged")
      :FString(TEXT("SET PREVIEW: "))+SetChanges+TEXT(" raw");
    CachedSetPreviewLine=SetLine;
    CachedSetPreviewHero=Hero;
    CachedSetPreviewLoadout=SetLoadout;
    CachedSetPreviewRevision=SetRevision;
    CachedSetPreviewCode=SelectedCode;
    SetPreviewUpdatedAt=SetNow;
    }
    BagText(CachedSetPreviewLine, FLinearColor(0.59f,0.95f,0.77f),
      Left + 18.f, Top + PanelHeight - 207.f, nullptr, PanelWidth < 550.f ? 0.56f : 0.68f);
   }
   // Read-only five-tier projection from the same forge cost schedule.
   // Display in the existing tall-panel detail gap; never spend salvage here.
   if (PanelHeight >= 500.f) {
    const MoonfallForgeForecast::FPlan Plan = bCraftHealthLocked || bCraftCombatLocked
      ? MoonfallForgeForecast::FPlan{}
      : MoonfallForgeForecast::Preview(SelectedCode, Hero->Salvage, 5);
    const FString Forecast = bCraftHealthLocked ? TEXT("FORGE 5: UNAVAILABLE")
      : bCraftCombatLocked ? TEXT("FORGE 5: UNAVAILABLE IN COMBAT")
      : !Plan.Valid ? TEXT("FORGE 5: INVALID GEAR")
      : Plan.NextTierCost == 0 ? TEXT("FORGE 5: MAX TIER")
      : Plan.Upgrades == 0
        ? FString::Printf(TEXT("FORGE 5: NEED %d SALVAGE FOR NEXT TIER"), Plan.NextTierCost)
        : FString::Printf(TEXT("FORGE 5: +%d TIERS TO T%d  |  %d SALVAGE"),
            Plan.Upgrades, Plan.FinalTier, Plan.TotalCost);
    BagText(Forecast,
      !bCraftHealthLocked && !bCraftCombatLocked && Plan.Valid && Plan.Upgrades > 0
        ? FLinearColor(0.58f,0.91f,0.83f) : FLinearColor(0.93f,0.72f,0.50f),
      Left + 18.f, Top + PanelHeight - 182.f, nullptr,
      PanelWidth < 550.f ? 0.57f : 0.72f);
   }
   // Keep minimum-height inventory rows clear of optional crafting previews.
   if (PanelHeight >= 360.f) {
    const int32 ReforgeCost = MoonfallSpellBook::ReforgeSalvageCost(SelectedTier,SelectedRarity);
    const int32 NextRune=SelectedSlot==0&&bReforgeable
        ?MoonfallSpellBook::NextWeaponRune(SelectedAffix):-1;
    FString ReforgeLabel=TEXT("Reforge trait");
    if(NextRune>=1&&NextRune<=3){
     const int32 ResultCode=MoonfallEquipmentLayout::FullReforgeCode(SelectedCode,NextRune,MoonfallEquipmentLayout::ActiveSlotCount);
     if(ResultCode>0){
      const FString NextWeapon=Hero->GetWeaponItemLabel(ResultCode);
      ReforgeLabel=PanelWidth>=700.f
          ?FString::Printf(TEXT("Reforge %s (%s)"),InventoryTraitNames[NextRune],*NextWeapon)
          :FString::Printf(TEXT("Reforge %s"),InventoryTraitNames[NextRune]);
     }
    }
    BagText(bCraftHealthLocked ? TEXT("Reforge: unavailable")
      : bCraftCombatLocked ? TEXT("Reforge: unavailable in combat") : bReforgeable
      ? FString::Printf(TEXT("%s: %d salvage  [%s]"),
          *ReforgeLabel, ReforgeCost, Hero->Salvage >= ReforgeCost ? TEXT("READY") : TEXT("NEED MORE"))
      : TEXT("Reforge trait: requires Rare or better"),
      !bCraftHealthLocked && !bCraftCombatLocked && bReforgeable && Hero->Salvage >= ReforgeCost
        ? FLinearColor(0.55f,0.92f,0.75f) : FLinearColor(0.96f,0.66f,0.46f),
      Left + 18.f, Top + PanelHeight - 156.f, nullptr, PanelWidth<550.f?0.60f:0.70f);
    const int32 AscendCost = 20 + SelectedTier * 3 + SelectedRarity * 15;
    BagText(bCraftHealthLocked ? TEXT("Ascend: unavailable")
      : bCraftCombatLocked ? TEXT("Ascend: unavailable in combat") : bAscendable
      ? FString::Printf(TEXT("Ascend rarity: %d salvage  [%s]"),
          AscendCost, Hero->Salvage >= AscendCost ? TEXT("READY") : TEXT("NEED MORE"))
      : TEXT("Ascend rarity: LEGENDARY / invalid"),
      !bCraftHealthLocked && !bCraftCombatLocked && bAscendable && Hero->Salvage >= AscendCost
        ? FLinearColor(0.55f,0.92f,0.75f) : FLinearColor(0.96f,0.66f,0.46f),
      Left + 18.f, Top + PanelHeight - 135.f, nullptr, 0.74f);
   }
   if (PanelHeight >= 320.f) {
    // Compare the highlighted item against the currently equipped item in
    // the same slot. This is informational only and never changes gear.
    const bool bValidSelection=MoonfallEquipmentLayout::CanOperateFull(SelectedCode,
      MoonfallEquipmentLayout::ActiveSlotCount,MoonfallEquipmentLayout::EInventoryOperation::Equip);
    const bool bFlexibleRingCandidate=bValidSelection
      &&MoonfallEquipmentLayout::ActiveSlotCount>MoonfallEquipmentLayout::SlotCount
      &&MoonfallEquipmentLayout::IsRingSlot(SelectedSlot);
    const int32 EquippedCode=bFlexibleRingCandidate?0
      :(WornCodes.IsValidIndex(SelectedSlot)?WornCodes[SelectedSlot]:0);
    const int32 EquippedTier=EquippedCode>0?MoonfallEquipmentLayout::DecodeFullItem(EquippedCode).Tier:0;
    const int32 EquippedRarity=EquippedCode>0?MoonfallEquipmentLayout::DecodeFullItem(EquippedCode).Rarity:0;
    const int32 EquippedAffix=EquippedCode>0?MoonfallEquipmentLayout::DecodeFullItem(EquippedCode).Trait:0;
    bool bAlreadyEquipped=bValidSelection&&SelectedCode==EquippedCode;
    const int32 SelectedWornCopies=bFlexibleRingCandidate?WornRingCopies.FindRef(SelectedCode):0;
    const int32 SelectedOwnedCopies=bFlexibleRingCandidate?OwnedRingCopies.FindRef(SelectedCode):0;
    const bool bSpareRing=bFlexibleRingCandidate&&SelectedWornCopies>0
      &&SelectedOwnedCopies>SelectedWornCopies;
    if(bFlexibleRingCandidate)
     bAlreadyEquipped=SelectedWornCopies>0&&!bSpareRing;
    const bool bRingLoadoutValid=!bFlexibleRingCandidate||Hero->MatchesValidatedEquipmentSnapshot(WornCodes);
    MoonfallEquipmentLayout::FRingPreview RingPreview{};
    if(bFlexibleRingCandidate&&!bAlreadyEquipped&&bRingLoadoutValid){
     MoonfallEquipmentLayout::FFullLoadout PreviewWorn{};
     for(int32 Slot=0;Slot<MoonfallEquipmentLayout::ActiveSlotCount;++Slot)
      PreviewWorn[Slot]=WornCodes.IsValidIndex(Slot)?WornCodes[Slot]:0;
     // The selected bag row supplies one owned copy even if this code is not worn.
     RingPreview=MoonfallEquipmentLayout::PreviewRingBonuses(PreviewWorn,
       MoonfallEquipmentLayout::ActiveSlotCount,SelectedCode,FMath::Max(1,SelectedOwnedCopies));
    }
    const bool bHasDestination=!bFlexibleRingCandidate||RingPreview.Target!=INDEX_NONE;
    // SelectedCode is from a checked bag index; WornCodes is the validated
    // snapshot. Reuse the exact preview target rather than searching the bag
    // again every frame through GetItemPowerDelta.
    const int32 CompareCode=bFlexibleRingCandidate
      ?(WornCodes.IsValidIndex(RingPreview.Target)?WornCodes[RingPreview.Target]:0)
      :EquippedCode;
    const int32 PowerDelta=bValidSelection&&bHasDestination
      ?Hero->GetItemPower(SelectedCode)-Hero->GetItemPower(CompareCode):0;
    const bool bIsUpgrade=bValidSelection&&!bAlreadyEquipped&&PowerDelta>0&&bHasDestination;
    const bool bIsLower=bValidSelection&&!bAlreadyEquipped&&bHasDestination&&PowerDelta<0
      &&(bFlexibleRingCandidate||EquippedCode>0);
    const TCHAR* CompareWord=!bValidSelection?TEXT("INVALID GEAR")
       :bFlexibleRingCandidate?(!bRingLoadoutValid?TEXT("INVALID LOADOUT"):bAlreadyEquipped?TEXT("EQUIPPED")
        :!bHasDestination?TEXT("NO FREE DESTINATION")
        :bSpareRing?(bIsUpgrade?TEXT("SPARE UPGRADE"):bIsLower?TEXT("SPARE DOWNGRADE"):TEXT("SPARE RING"))
        :(bIsUpgrade?TEXT("RING UPGRADE"):bIsLower?TEXT("RING DOWNGRADE"):TEXT("RING COMPARISON")))
      :bAlreadyEquipped?TEXT("EQUIPPED"):EquippedCode<=0?TEXT("EMPTY SLOT")
      :bIsUpgrade?TEXT("UPGRADE"):bIsLower?TEXT("LOWER"):TEXT("SIDEGRADE");
    const FString CompareLine = !bValidSelection ? FString(TEXT("Compare: INVALID GEAR"))
      : EquippedCode <= 0
      ? FString::Printf(TEXT("Compare: %s  |  equipped slot is empty"), CompareWord)
      : FString::Printf(TEXT("Compare: %s  |  T%d / %s / %s  vs  T%d / %s / %s"),
        CompareWord, SelectedTier, InventoryRarityNames[FMath::Clamp(SelectedRarity, 0, 5)],
        InventoryTraitNames[FMath::Clamp(SelectedAffix, 0, 3)],
        EquippedTier, InventoryRarityNames[FMath::Clamp(EquippedRarity, 0, 5)],
        InventoryTraitNames[FMath::Clamp(EquippedAffix, 0, 3)]);
    // Display the actual destination chosen by the shared quick-equip policy.
    // Finger numbers follow the visible ring grid, not encoded equipment slots.
    const int32 PreviewFinger=MoonfallEquipmentLayout::RingIndex(RingPreview.Target)+1;
    const TCHAR* RingAction=CompareCode>0?TEXT("replace"):TEXT("empty");
    const FString PowerCompareLine = !bValidSelection ? CompareLine
      : bFlexibleRingCandidate
        ? (!bHasDestination?FString(CompareWord):FString::Printf(TEXT("Compare: %s | best eligible finger %d (%s) | %+d power"),CompareWord,PreviewFinger,RingAction,PowerDelta))
        : EquippedCode>0
          ? FString::Printf(TEXT("%s | Tier %+d | Quality %+d | Power %+d | %s -> %s"),
              CompareWord,SelectedTier-EquippedTier,SelectedRarity-EquippedRarity,PowerDelta,
              InventoryTraitNames[EquippedAffix],InventoryTraitNames[SelectedAffix])
          : CompareLine+FString::Printf(TEXT("  |  %+d gear power"),PowerDelta);
    const FString CompactPowerCompareLine = !bValidSelection ? FString(TEXT("INVALID GEAR"))
      : bFlexibleRingCandidate
        ? (!bHasDestination?FString(CompareWord):FString::Printf(TEXT("%s | R%d %s | %+d power"),CompareWord,PreviewFinger,RingAction,PowerDelta))
        : EquippedCode>0
          ? FString::Printf(TEXT("%s | T%+d Q%+d P%+d"),CompareWord,
              SelectedTier-EquippedTier,SelectedRarity-EquippedRarity,PowerDelta)
          : FString::Printf(TEXT("%s | %+d power"),CompareWord,PowerDelta);
    FString DirectStatDelta;
    if(bFlexibleRingCandidate&&bHasDestination&&!bAlreadyEquipped&&PanelWidth>=550.f){
     // Ring contribution only; shared combat DR and set effects are separate.
     const auto AddRingDelta=[&](const TCHAR* Name,int32 Bps){
      if(Bps)DirectStatDelta+=FString::Printf(TEXT(" %s%+.2f%%"),Name,Bps*0.01f);
     };
     AddRingDelta(TEXT("Cr"),RingPreview.CritBps);
     AddRingDelta(TEXT("Ha"),RingPreview.HasteBps);
     AddRingDelta(TEXT("Ve"),RingPreview.VersatilityBps);
     AddRingDelta(TEXT("Ma"),RingPreview.MasteryBps);
     AddRingDelta(TEXT("Lu"),RingPreview.LuckBps);
     if(!DirectStatDelta.IsEmpty())DirectStatDelta=FString(TEXT(" Ring"))+DirectStatDelta;
    }
    if(bValidSelection&&!bFlexibleRingCandidate&&!bAlreadyEquipped){
     auto Delta=MoonfallAttributes::GearDelta(SelectedSlot,EquippedTier,SelectedTier);
     if(SelectedSlot==7)Delta.SpeedBps=MoonfallAttributes::GearSpeedBps(SelectedTier,SelectedRarity)
        -MoonfallAttributes::GearSpeedBps(EquippedTier,EquippedRarity);
     if(SelectedSlot==5||SelectedSlot==11){
      const int32 OtherSlot=SelectedSlot==5?11:5;
      const auto Other=MoonfallEquipmentLayout::DecodeFullItem(WornCodes.IsValidIndex(OtherSlot)?WornCodes[OtherSlot]:0);
      const auto LeechFor=[&](int32 Tier,int32 Rarity){
       return SelectedSlot==5?MoonfallAttributes::GearLeechBps(Other.Tier,Other.Rarity,Tier,Rarity)
         :MoonfallAttributes::GearLeechBps(Tier,Rarity,Other.Tier,Other.Rarity);
      };
      Delta.LeechBps=LeechFor(SelectedTier,SelectedRarity)-LeechFor(EquippedTier,EquippedRarity);
     }
     if(Delta.Strength||Delta.Agility||Delta.Intellect||Delta.Stamina||Delta.SpeedBps||Delta.LeechBps){
      if(Delta.Strength)DirectStatDelta+=FString::Printf(TEXT(" Str%+d"),Delta.Strength);
      if(Delta.Agility)DirectStatDelta+=FString::Printf(TEXT(" Agi%+d"),Delta.Agility);
      if(Delta.Intellect)DirectStatDelta+=FString::Printf(TEXT(" Int%+d"),Delta.Intellect);
      if(Delta.Stamina)DirectStatDelta+=FString::Printf(TEXT(" Sta%+d"),Delta.Stamina);
      if(Delta.SpeedBps)DirectStatDelta+=FString::Printf(TEXT(" Speed%+.2f%%"),Delta.SpeedBps*0.01f);
      if(Delta.LeechBps)DirectStatDelta+=FString::Printf(TEXT(" Leech%+.2f%%"),Delta.LeechBps*0.01f);
     }
    }
    const FString StatCompareLine=DirectStatDelta.IsEmpty()
      ?(PanelWidth<550.f?CompactPowerCompareLine:PowerCompareLine)
      :CompactPowerCompareLine+TEXT(" |")+DirectStatDelta;
    BagText(StatCompareLine,
      bIsUpgrade ? FLinearColor(0.42f,0.96f,0.62f)
        : bIsLower ? FLinearColor(0.96f,0.62f,0.42f)
        : FLinearColor(0.78f,0.86f,1.f),
      Left + 18.f, Top + PanelHeight - 110.f, nullptr, PanelWidth < 550.f ? 0.57f : 0.68f);
    const int32 NextCost = 4 + SelectedTier * 2 + SelectedRarity * 3;
    const FString ForgeStatus = bCraftHealthLocked ? TEXT("Crafting: unavailable")
      : bCraftCombatLocked ? TEXT("Crafting: unavailable in combat")
      : !bForgeable ? TEXT("Crafting: MAX TIER or invalid")
      : FString::Printf(TEXT("Next tier: %d salvage  [%s]"),
        NextCost, Hero->Salvage >= NextCost ? TEXT("READY") : TEXT("NEED MORE"));
    BagText(ForgeStatus, !bCraftHealthLocked && !bCraftCombatLocked && bForgeable && Hero->Salvage >= NextCost
      ? FLinearColor(0.50f,0.95f,0.62f) : FLinearColor(0.98f,0.67f,0.45f),
      Left + 18.f, Top + PanelHeight - 89.f, nullptr, 0.82f);
   }
  }
  // Cache the read-only selected-row score. Ownership validation searches the
  // bag, so avoid repeating it at HUD frame rate on 9,999-item inventories.
  // Changing selection, equipped gear, count or selected item invalidates it.
  // Hash all active slots so ring swaps refresh immediately without a bag scan.
  const uint64 AdvisorLoadoutHash=Hero->GetEquipmentLoadoutFingerprint();
  const uint32 AdvisorInventoryRevision=Hero->GetEquipmentInventoryRevision();
  const double AdvisorNow = FPlatformTime::Seconds();
  const bool bAdvisorClockValid = FMath::IsFinite(AdvisorNow) && AdvisorNow >= 0.0;
  const bool bAdvisorHasSelection = Hero->InventoryItemCodes.IsValidIndex(Selected);
  const int32 AdvisorCode = bAdvisorHasSelection ? Hero->InventoryItemCodes[Selected] : 0;
  const bool bRefreshAdvisor = !bAdvisorClockValid || !bAdvisorScoreCached || CachedAdvisorHero.Get() != Hero
    || CachedAdvisorCount != Count || CachedAdvisorSelected != Selected
    || CachedAdvisorSelectedCode != AdvisorCode
    || CachedAdvisorWeapon != Hero->EquippedWeaponCode
    || CachedAdvisorArmor != Hero->EquippedArmorCode
    || CachedAdvisorAccessory != Hero->EquippedAccessoryCode
    || CachedAdvisorLoadoutHash != AdvisorLoadoutHash
    || CachedAdvisorInventoryRevision != AdvisorInventoryRevision
    || AdvisorNow < AdvisorScoreUpdatedAt
    || AdvisorNow - AdvisorScoreUpdatedAt >= 0.25;
  if (bRefreshAdvisor) {
   CachedAdvisorScore = bAdvisorHasSelection ? Hero->GetEquipmentUpgradeScore(Selected) : 0;
   CachedAdvisorHero = Hero;
   CachedAdvisorCount = Count;
   CachedAdvisorSelected = Selected;
   CachedAdvisorSelectedCode = AdvisorCode;
   CachedAdvisorWeapon = Hero->EquippedWeaponCode;
   CachedAdvisorArmor = Hero->EquippedArmorCode;
   CachedAdvisorAccessory = Hero->EquippedAccessoryCode;
   CachedAdvisorLoadoutHash = AdvisorLoadoutHash;
   CachedAdvisorInventoryRevision = AdvisorInventoryRevision;
   AdvisorScoreUpdatedAt = AdvisorNow;
   bAdvisorScoreCached = bAdvisorClockValid;
  }
  const int32 SelectedUpgradeScore = CachedAdvisorScore;
  const bool bCompactAdvisor = PanelWidth < 550.f;
  const bool bSalvageCapped=bAdvisorHasSelection&&Hero->IsInventorySalvagePayoutCapped(Selected);
  const FString AdvisorLine = Hero->Health == 0.f
    ? TEXT("DEFEATED: equip gear, close bag to respawn")
    : Hero->IsRecentlyInCombatForAmbientAI()
    ? TEXT("IN COMBAT: weapon swaps only")
    : bSalvageCapped
    ? (bCompactAdvisor ? TEXT("SALVAGE CAP: ITEM KEPT") : TEXT("SALVAGE CAP: spend salvage first; item kept"))
    : Hero->InventoryItemCodes.IsEmpty()
    ? (bCompactAdvisor ? TEXT("GEAR: EMPTY BAG") : TEXT("GEAR ADVISOR: find equipment to compare"))
    : Count == 0
    ? TEXT("GEAR ADVISOR: no matching gear")
    : !bAdvisorHasSelection
    ? TEXT("GEAR ADVISOR: select gear to compare")
    : SelectedUpgradeScore > 0
      ? (bCompactAdvisor ? FString::Printf(TEXT("GEAR: UPGRADE (+%d)"), SelectedUpgradeScore)
         : FString::Printf(TEXT("GEAR ADVISOR: selected gear is an upgrade (+%d)"), SelectedUpgradeScore))
      : (bCompactAdvisor ? TEXT("GEAR: NO UPGRADE") : TEXT("GEAR ADVISOR: selected gear is not an upgrade"));
  BagText(AdvisorLine,
    bSalvageCapped ? FLinearColor(0.98f,0.67f,0.45f) :
    SelectedUpgradeScore > 0 ? FLinearColor(0.50f,0.95f,0.62f)
      : FLinearColor(0.74f,0.82f,0.94f),
    Left + 18.f, Top + PanelHeight - 50.f, nullptr,
    PanelWidth < 550.f ? 0.56f : 0.74f);
  if (Hero->Health == 0.f)
   BagText(TEXT("LT: equip best  |  Crafting and salvage unavailable"), FLinearColor(0.78f,0.90f,0.95f), Left + 18.f, Top + PanelHeight - 70.f, nullptr, 0.74f);
  else if(Hero->IsRecentlyInCombatForAmbientAI())
   BagText(TEXT("IN COMBAT: crafting unavailable"), FLinearColor(0.98f,0.67f,0.45f), Left + 18.f, Top + PanelHeight - 70.f, nullptr, 0.74f);
  else BagText(TEXT("LT: equip best   U / RT: +1 tier   H / RB: forge 5   R / B: ascend   G / LB: reforge"),
     FLinearColor(0.78f,0.90f,0.95f), Left + 18.f, Top + PanelHeight - 70.f, nullptr, 0.74f);
  BagText(TEXT("C/A: stats   P: spell book / Y   J/R3: atlas   B/I/Select/Esc: close"), FLinearColor::White,
     Left + 18.f, Top + PanelHeight - 34.f, nullptr, 0.65f);
  // Backpack-style footer: exact coins and pinned salvage, right aligned.
  BagRect(FLinearColor(0.46f,0.39f,0.28f,0.8f),Left+18.f,Top+PanelHeight-19.f,PanelWidth-36.f,1.f);
  DrawCurrencyStrip(Left+18.f,Top+PanelHeight-17.f,PanelWidth-36.f,15.f,0.78f,FString(),true,BagScale);
  DrawLiveMenuHitCue();
  return;
 }
 // Fixed screen-space HUD uses logical coordinates. Projected world markers
 // and damage text retain physical screen coordinates and their own sizing.
 const auto HudViewport=MoonfallMenuScale::Viewport(Canvas->SizeX,Canvas->SizeY);
 const float HudScale=HudViewport.Scale;
 const auto HudRect=[this,HudScale](const FLinearColor& Ink,float X,float Y,float W,float H){
  this->DrawRect(Ink,X*HudScale,Y*HudScale,W*HudScale,H*HudScale);
 };
 const auto HudText=[this,HudScale](const FString& Label,const FLinearColor& Ink,float X,float Y,UFont* Font,float Size){
  this->DrawText(Label,Ink,X*HudScale,Y*HudScale,Font,Size*HudScale);
 };
 const auto HudLine=[this,HudScale](float X1,float Y1,float X2,float Y2,const FLinearColor& Ink,float Thickness){
  this->DrawLine(X1*HudScale,Y1*HudScale,X2*HudScale,Y2*HudScale,Ink,Thickness*HudScale);
 };
 const auto HudSigil=[&DrawMoonfallSigil,HudScale](float X,float Y,float R,const FLinearColor& Ink,int32 Kind){
  DrawMoonfallSigil(X*HudScale,Y*HudScale,R*HudScale,Ink,Kind);
 };
 const auto HudRegionEmblem=[&DrawRegionEmblem,HudScale](float X,float Y,float R,int32 Region,const FLinearColor& Ink){
  DrawRegionEmblem(X*HudScale,Y*HudScale,R*HudScale,Region,Ink);
 };
 // Camera-local underwater overlay: fixed work, no emitters, no world scans.
 // Draw beneath the combat HUD and skip motion entirely when requested.
 if (FMath::IsFinite(Hero->WaterCameraDepth) && Hero->WaterCameraDepth>0.f
     && HudViewport.Width>=360 && HudViewport.Height>=240) {
  const float Depth=FMath::Clamp(Hero->WaterCameraDepth/500.f,0.f,1.f);
  const float W=HudViewport.Width, H=HudViewport.Height;
  HudRect(FLinearColor(0.02f,0.30f,0.38f,0.045f+0.065f*Depth),0.f,0.f,W,H);
  if (!Hero->bReduceMotion && GetWorld()) {
   const float Now=GetWorld()->GetTimeSeconds();
   if (FMath::IsFinite(Now)) {
    for (int32 I=0;I<6;++I) {
     const float X=(I%2==0?0.07f:0.91f)*W + float(I/2)*4.f;
     const float Y=H*(1.f-FMath::Fmod(Now*0.10f+float(I)*0.173f,1.f));
     const float S=2.f+float(I%3);
     HudRect(FLinearColor(0.50f,0.86f,0.91f,0.22f),X,Y,S,S);
    }
   }
  }
 }
 // Three bounded preview contracts; no additional quest scan or persistent slots.
 if (GetWorld() && HudViewport.Width>=620 && HudViewport.Height>=360) {
  const auto* Preview=GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>();
  if (IsValid(Preview)) {
   int32 Active=0;
   for (int32 I=0; I<3; ++I) if (Preview->GetIslandQuestState(I)==1) ++Active;
   if (Active>0) {
    const float X=HudViewport.Width-270.f,Y=110.f;
    HudRect(FLinearColor(0.025f,0.045f,0.07f,0.92f),X,Y,258.f,28.f+22.f*Active);
    HudText(TEXT("MOONWATCH CONTRACTS"),FLinearColor(0.95f,0.79f,0.42f),X+8.f,Y+5.f,nullptr,0.8f);
    int32 Row=0;
    const TCHAR* Names[]={TEXT("Wreck survey"),TEXT("Cavern survey"),TEXT("Grotto recovery")};
    for (int32 I=0; I<3; ++I) if (Preview->GetIslandQuestState(I)==1) {
     const int32 Progress=Preview->GetIslandQuestProgress(I),Required=MoonfallIslandQuest::Required(I);
     HudText(FString::Printf(TEXT("%s: %d/%d%s"),Names[I],Progress,Required,Progress>=Required?TEXT(" - return"):TEXT("")),
       FLinearColor::White,X+8.f,Y+26.f+22.f*Row++,nullptr,0.74f);
    }
   }
  }
 }
 // Local direction and straight-line distance only; no fabricated navigation route.
 if(Hero->HasRegionalWaypoint()&&HudViewport.Width>=360&&HudViewport.Height>=240) {
  const FVector Delta=Hero->RegionalWaypointLocation-Hero->GetActorLocation();
  if(!Delta.ContainsNaN()&&FMath::IsFinite(Delta.Size2D())) {
   const float Meters=float(Delta.Size2D()/100.0);
   const float X=HudViewport.Width*.5f,Y=82.f;
   const FVector Direction=Delta.GetSafeNormal2D();
   const auto Rotation=Hero->GetActorRotation();
   const FVector Local=Rotation.UnrotateVector(Direction);
   HudRect(FLinearColor(.04f,.07f,.11f,.90f),X-130,Y-8,260,43);
   HudText(FString::Printf(TEXT("%s | %.0fm"),UTF8_TO_TCHAR(MoonfallNorth::Zones[Hero->RegionalWaypoint].Name),Meters),
    FLinearColor(.94f,.82f,.48f),X-121,Y,nullptr,.74f);
   if(Meters>3.f) {
    const FVector2D Tip(X+Local.Y*15,Y+24-Local.X*9);
    Canvas->K2_DrawLine(FVector2D(X,Y+24)*HudScale,Tip*HudScale,2.f*HudScale,FLinearColor(.94f,.82f,.48f));
   } else HudText(TEXT("Near water bank"),FLinearColor::White,X-45,Y+19,nullptr,.65f);
  }
 }
 // Fishing feedback and projected bobber use the existing HUD, no actor per cast.
 if (GetWorld() && HudViewport.Width>=360 && HudViewport.Height>=240) {
  const auto* Preview=GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>();
  if (IsValid(Preview) && UGameplayStatics::GetCurrentLevelName(this,true)==TEXT("DeepWatersPreview")
      && !Hero->bWaterSwimming) {
   const float X=(HudViewport.Width-252.f)*0.5f;
   const float Y=FMath::Clamp(HudViewport.Height*0.62f,8.f,HudViewport.Height-98.f);
   const auto Cycle=MoonfallOceanCycle::At(GetWorld()->GetTimeSeconds());
   const TCHAR* ActivityNames[]={TEXT("CALM"),TEXT("MIGRATION"),TEXT("HUNTING")};
   const TCHAR* SpeciesNames[]={TEXT("Silverfin"),TEXT("Eel"),TEXT("Moonperch")};
   const auto Stage=Hero->Fishing.Stage;
   const bool bBite=Stage==MoonfallFishing::EStage::Bite;
   const bool bActive=Stage!=MoonfallFishing::EStage::Idle;
   const FLinearColor Ink=bBite?FLinearColor(1.f,0.8f,0.25f):FLinearColor(0.44f,0.88f,0.91f);
   HudRect(FLinearColor(0.025f,0.045f,0.07f,0.92f),X,Y,252.f,78.f);
   HudText(FString::Printf(TEXT("CAUGHT %d | RANK %d/10"),Preview->GetOceanCatchCount(),
     Preview->GetProfessionRank(0)),FLinearColor::White,X+8.f,Y+5.f,nullptr,0.8f);
   const TCHAR* Prompt=Stage==MoonfallFishing::EStage::Waiting?(Hero->FishingSchoolId>=0?TEXT("School cast: waiting..."):TEXT("Waiting for a bite...")):
      bBite?TEXT("BITE! RMB / N / X: Reel"):
      Stage==MoonfallFishing::EStage::Reeling?TEXT("Reeling | auto-loot..."):
      GetWorld()->GetTimeSeconds()<Hero->FishingNoticeUntil?
      (Hero->bFishingCaught?TEXT("Fish auto-looted!"):
       Hero->FishingEndNotice==MoonfallFishing::EEndNotice::Escaped?TEXT("Fish escaped | cast again"):
       Hero->FishingEndNotice==MoonfallFishing::EEndNotice::Interrupted?TEXT("Fishing interrupted"):
       TEXT("Catch unavailable")):
      TEXT("N / X: Cast | auto-loot");
   FString FishingPrompt=bBite?FString::Printf(TEXT("BITE! RMB / N / X: Reel %.1fs"),FMath::Max(0.0,Hero->Fishing.Deadline-double(GetWorld()->GetTimeSeconds()))):FString(Prompt);
   const bool bCatchNotice=!bActive && Hero->bFishingCaught && GetWorld()->GetTimeSeconds()<Hero->FishingNoticeUntil;
   if(bCatchNotice) {
    const TCHAR* Names[]={TEXT("Silverfin"),TEXT("Eel"),TEXT("Moonperch")};
    const int32 Species=Preview->GetLastFishSpecies();
    const TCHAR* LegendaryNames[]={TEXT("Dawncrest"),TEXT("Stormcoil"),TEXT("Abyssal Crown")};
    if(Species>=0&&Species<3) FishingPrompt=Preview->WasLastFishLegendary()?FString::Printf(TEXT("+1 %s (LEGENDARY)"),LegendaryNames[Species]):FString::Printf(TEXT("+1 %s%s (auto-loot)"),Preview->WasLastFishTrophy()?TEXT("TROPHY "):TEXT(""),Names[Species]);
   }
   HudText(FishingPrompt,bCatchNotice&&Preview->WasLastFishTrophy()?FLinearColor(1.f,0.8f,0.25f):Ink,X+8.f,Y+23.f,nullptr,0.82f);
   HudText(FString::Printf(TEXT("Silverfin %d | Eel %d | Moonperch %d"),Preview->GetOceanFishCount(0),
     Preview->GetOceanFishCount(1),Preview->GetOceanFishCount(2)),FLinearColor::White,X+8.f,Y+40.f,nullptr,0.7f);
   if(Cycle.Valid) {
    HudText(FString::Printf(TEXT("%s %ds | Bait %d"),ActivityNames[Cycle.Activity],
        Cycle.SecondsLeft,Preview->GetFishingBaitCount()),FLinearColor(.65f,.85f,.94f),X+8.f,Y+58.f,nullptr,.70f);
   }
   if(!bActive && Hero->CanContinueFishing() && GetOwningPlayerController()) {
    for(const auto& School:Hero->NearbyFishingSchools) {
     FVector2D Screen;
     if(School.Species>=0&&School.Species<3&&GetOwningPlayerController()->ProjectWorldLocationToScreen(School.Position,Screen)
        && FMath::IsFinite(Screen.X)&&FMath::IsFinite(Screen.Y)
        && Screen.X>=50.f&&Screen.X<=Canvas->SizeX-50.f&&Screen.Y>=22.f&&Screen.Y<=Canvas->SizeY-12.f) {
      const bool bActiveSpecies=Cycle.Valid&&Cycle.Activity==School.Species;
      const FLinearColor SchoolInk=bActiveSpecies?FLinearColor(.96f,.79f,.38f):FLinearColor(.44f,.88f,.91f);
      DrawRect(SchoolInk,Screen.X-9.f,Screen.Y-2.f,18.f,4.f);
      DrawText(FString::Printf(TEXT("%s %d/%d"),SpeciesNames[School.Species],School.Remaining,MoonfallFishing::SchoolCapacity),SchoolInk,Screen.X-42.f,Screen.Y-18.f,nullptr,0.65f);
     }
    }
   }
   if(bActive && GetOwningPlayerController()) {
    FVector2D Screen;
    const double Age=GetWorld()->GetTimeSeconds()-Hero->Fishing.StageStarted;
    const bool bReeling=Stage==MoonfallFishing::EStage::Reeling;
    const double Reel=bReeling&&!Hero->bReduceMotion?MoonfallFishing::ReelProgress(GetWorld()->GetTimeSeconds(),Hero->Fishing.StageStarted,Hero->Fishing.Deadline):0.0;
    const FVector Bobber=FMath::Lerp(Hero->FishingBobber,Hero->GetActorLocation(),Reel);
    if(GetOwningPlayerController()->ProjectWorldLocationToScreen(Bobber,Screen)
       && FMath::IsFinite(Screen.X)&&FMath::IsFinite(Screen.Y)
       && Screen.X>=8.f&&Screen.X<=Canvas->SizeX-8.f&&Screen.Y>=8.f&&Screen.Y<=Canvas->SizeY-8.f) {
     DrawRect(Ink,Screen.X-4.f,Screen.Y-4.f,8.f,8.f);
     const float R=float(MoonfallFishing::RippleRadius(Age,bBite,Hero->bReduceMotion));
     if(Screen.X>=R+2 && Screen.X<=Canvas->SizeX-R-2 && Screen.Y>=R+2 && Screen.Y<=Canvas->SizeY-R-2) {
      const FLinearColor Ripple(Ink.R,Ink.G,Ink.B,0.65f);
      for(int32 I=0;I<16;++I) {
       const float A=2.f*PI*I/16.f,B=2.f*PI*(I+1)/16.f;
       Canvas->K2_DrawLine(Screen+FVector2D(FMath::Cos(A)*R,FMath::Sin(A)*R*0.45f),
        Screen+FVector2D(FMath::Cos(B)*R,FMath::Sin(B)*R*0.45f),1.3f,Ripple);
      }
     }
     if(bBite) DrawText(TEXT("!"),Ink,Screen.X-3.f,Screen.Y-23.f,nullptr,1.1f);
    }
   }
  }
 }
 // Compact breathing panel, independent of the three permanent orbs.
 if (Hero->bWaterSwimming && (Hero->bWaterSubmerged || Hero->Oxygen < 100.f || Hero->WaterTonicRemaining > 0.f) && HudViewport.Width >= 360 && HudViewport.Height >= 240) {
  const float Air = FMath::IsFinite(Hero->Oxygen) ? FMath::Clamp(Hero->Oxygen,0.f,100.f) : 0.f;
  const float Tonic=FMath::IsFinite(Hero->WaterTonicRemaining)
      ? FMath::Clamp(Hero->WaterTonicRemaining,0.f,MoonfallWaterRules::MaxMasteryTonicDuration):0.f;
  const bool bProtected=Tonic>0.f;
  const bool bRefilling=Hero->bInsideAirPocket || !Hero->bWaterSubmerged || bProtected;
  const bool bCritical=!bRefilling && Air<=20.f;
  const FLinearColor AirColor=bRefilling?FLinearColor(0.40f,0.95f,0.60f):
      bCritical?FLinearColor(1.f,0.35f,0.25f):FLinearColor(0.35f,0.83f,0.95f);
  FVector GuideDirection; float GuideDistance=0.f;
  const bool bGuide=Hero->GetAirPocketGuide(GuideDirection,GuideDistance);
  const float W=300.f,H=bGuide?126.f:110.f;
  const float X=(HudViewport.Width-W)*0.5f;
  const float Y=FMath::Clamp(HudViewport.Height*0.60f,8.f,HudViewport.Height-H-20.f);
  HudRect(FLinearColor(0.025f,0.045f,0.07f,0.96f),X,Y,W,H);
  HudRect(AirColor,X,Y,3.f,H);
  const int32 BreathSeconds=FMath::CeilToInt(Air/MoonfallWaterRules::EffectiveDrain(Hero->WaterBreathScale,Hero->WaterBreathExertion));
  const int32 RefillSeconds=FMath::CeilToInt((100.f-Air)/MoonfallWaterRules::RefillPerSecond);
  FString Status;
  if (bProtected) Status=FString::Printf(TEXT("TONIC ACTIVE %ds"),FMath::CeilToInt(Tonic));
  else if (bRefilling) Status=RefillSeconds>0
      ? FString::Printf(TEXT("%s | FULL IN %ds"),Hero->bInsideAirPocket?TEXT("AIR POCKET"):TEXT("SURFACE"),RefillSeconds)
      : FString(TEXT("FULL BREATH"));
  else if (Air<=0.f) Status=TEXT("DROWNING - RISE NOW");
  else Status=FString::Printf(TEXT("%s %d:%02d"),bCritical?TEXT("LOW AIR"):TEXT("BREATH"),BreathSeconds/60,BreathSeconds%60);
  HudText(Status,AirColor,X+9.f,Y+5.f,nullptr,0.85f);
  HudRect(FLinearColor(0.12f,0.18f,0.24f),X+9.f,Y+24.f,W-18.f,10.f);
  HudRect(AirColor,X+9.f,Y+24.f,(W-18.f)*Air/100.f,10.f);
  HudText(FString::Printf(TEXT("OXYGEN %.0f%%"),Air),FLinearColor::White,X+9.f,Y+38.f,nullptr,0.8f);
  if (GetWorld()) {
   const auto* Preview=GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>();
   if (IsValid(Preview))
    HudText(FString::Printf(TEXT("TONICS %d"),Preview->GetBreathingTonicCharges()),FLinearColor(0.65f,0.85f,0.9f),X+190.f,Y+38.f,nullptr,0.8f);
  }
  const float Depth=FMath::IsFinite(Hero->WaterBreathingDepth)?FMath::Clamp(Hero->WaterBreathingDepth/100.f,0.f,9999.f):0.f;
  const TCHAR* SwimState=Hero->WaterVerticalIntent>0?TEXT("RISING"):
      Hero->WaterVerticalIntent<0?TEXT("DIVING"):Hero->bWaterSubmerged?TEXT("SWIMMING"):TEXT("SURFACE");
  HudText(FString::Printf(TEXT("DEPTH %.1fm | %s"),Depth,SwimState),FLinearColor::White,X+9.f,Y+54.f,nullptr,0.78f);
  HudText(TEXT("Space / A: rise | Q / B: dive"),FLinearColor::White,X+9.f,Y+70.f,nullptr,0.76f);
  const TCHAR* WaterTip=Hero->bInsideAirPocket?TEXT("Air pocket: breathe here"):
      bProtected?TEXT("Breathing protection active"):
      bCritical?TEXT("LOW AIR: rise or find an air pocket"):TEXT("Follow open passages; avoid cave walls");
  if (!bCritical && !bRefilling && Hero->WaterBreathExertion>1.15f)
   WaterTip=TEXT("Exertion: faster oxygen consumption");
  if (!bCritical && !bRefilling && Hero->WaterCurrentStrength > 0.02f)
   WaterTip=TEXT("Current: steer across the flow or rise");
  HudText(WaterTip,bCritical?AirColor:FLinearColor(0.65f,0.85f,0.9f),X+9.f,Y+88.f,nullptr,0.73f);
  if (bGuide) {
   const FRotator Yaw(0.f,Hero->GetControlRotation().Yaw,0.f);
   if (!Yaw.ContainsNaN()) {
    const FVector Forward=FRotationMatrix(Yaw).GetUnitAxis(EAxis::X);
    const FVector Right=FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y);
    const double F=FVector::DotProduct(GuideDirection,Forward), R=FVector::DotProduct(GuideDirection,Right);
    const TCHAR* Direction=FMath::Abs(GuideDirection.Z)>FMath::Max(FMath::Abs(F),FMath::Abs(R))
        ? (GuideDirection.Z>0?TEXT("ABOVE"):TEXT("BELOW"))
        : FMath::Abs(F)>=FMath::Abs(R)?(F>=0?TEXT("AHEAD"):TEXT("BEHIND")):(R>=0?TEXT("RIGHT"):TEXT("LEFT"));
    const auto* Movement=Hero->GetCharacterMovement();
    const bool bShortBudget=!bProtected && IsValid(Movement)
        && MoonfallWaterRules::GuideBreathWarning(GuideDistance,Movement->MaxSwimSpeed,
            Air/MoonfallWaterRules::EffectiveDrain(Hero->WaterBreathScale,Hero->WaterBreathExertion));
    HudText(FString::Printf(TEXT("AIR %s | %.1fm%s"),Direction,GuideDistance,bShortBudget?TEXT(" | LOW AIR"):TEXT("")),
        bShortBudget?FLinearColor(1.f,0.48f,0.25f):FLinearColor(0.45f,0.95f,0.75f),X+9.f,Y+104.f,nullptr,0.75f);
   }
  }
 }
 // Reuse a single world scan for boss/posture HUD and nearby combat text.
 // This avoids iterating the entire enemy population twice every rendered frame.
 const AMoonfallEnemy* Boss = nullptr;
 const AMoonfallEnemy* PostureTarget = nullptr;
 const AMoonfallEnemy* StatusTarget=nullptr;
 MoonfallSpellBook::FStatusSnapshot ActiveStatus{};
 double StatusDistanceSq=FMath::Square(1200.f);
 const AMoonfallEnemy* ReactionTarget=nullptr;
 MoonfallSpellBook::ReactionId RecentReaction=MoonfallSpellBook::ReactionId::None;
 double ReactionDistanceSq=FMath::Square(1200.f);
 const AMoonfallEnemy* AquaticTarget = nullptr;
 MoonfallAquaticAlert::FCandidate AquaticAlert{};
 const auto* AquaticMovement=Hero->GetCharacterMovement();
 const bool bAquaticAlerts=Hero->bWaterSwimming && !Hero->bInsideAirPocket
     && IsValid(AquaticMovement) && AquaticMovement->IsSwimming();
 int32 NearbySwordTell = -1;
 float SwordTellDistanceSq = FMath::Square(650.f);
 float BossDistanceSq = FMath::Square(3000.f);
 float PostureDistanceSq = FMath::Square(1200.f);
 TArray<const AMoonfallEnemy*, TInlineAllocator<64>> NearbyDamageEnemies;
 const FVector HeroLocation = Hero->GetActorLocation();
 const bool bHeroLocationValid = !HeroLocation.ContainsNaN();
 const float WorldTime = GetWorld()->GetTimeSeconds();
 for (TActorIterator<AMoonfallEnemy> It(GetWorld()); bHeroLocationValid && It; ++It) {
  const AMoonfallEnemy* E = *It;
  if (!IsValid(E) || E->IsActorBeingDestroyed()) continue;
  const FVector EnemyLocation = E->GetActorLocation();
  if (EnemyLocation.ContainsNaN()) continue;
  const float DistSq = FVector::DistSquared(EnemyLocation, HeroLocation);
  if (!FMath::IsFinite(DistSq) || DistSq > FMath::Square(6000.f)) continue;
  // Keep defeated enemies eligible for final-hit feedback, but only retain
  // actors that have a recent visible damage entry. Most idle world enemies
  // never enter the per-frame damage-label projection pass.
  bool bHasRecentDamage = false;
  for (int32 Slot = 0; Slot < AMoonfallEnemy::DamageHistorySize; ++Slot) {
   const AMoonfallEnemy::FRecentDamageHit& Hit = E->DamageHistory[Slot];
   const float Age = WorldTime - Hit.Time;
   if (Age >= 0.f && Age <= 0.8f && FMath::IsFinite(Hit.Amount) && Hit.Amount > 0.f) {
    bHasRecentDamage = true;
    break;
   }
  }
  if (bHasRecentDamage) NearbyDamageEnemies.Add(E);
  // No live combat HUD elements are visible beyond the boss alert radius.
  if (DistSq >= FMath::Square(3000.f) || !FMath::IsFinite(E->Health) || E->Health <= 0.f) continue;
  // Reuse the existing scan, select only the nearest affected living enemy.
  if(DistSq<ReactionDistanceSq){
   const auto R=E->GetRecentElementReaction(WorldTime);
   if(R!=MoonfallSpellBook::ReactionId::None){
    RecentReaction=R;ReactionTarget=E;ReactionDistanceSq=DistSq;
   }
  }
  if(DistSq<StatusDistanceSq){
   const auto Effects=E->GetElementalStatus(WorldTime);
   if(Effects.Count>0){StatusTarget=E;ActiveStatus=Effects;StatusDistanceSq=DistSq;}
  }
  if (bAquaticAlerts && E->ActorHasTag(FName(TEXT("MoonfallAquaticPreview")))) {
   const float Remaining=E->GetAquaticWarningRemaining(WorldTime);
   if (Remaining>0.f) {
    const auto Move=MoonfallAquatic::Move(E->AquaticProfileId,E->GetAquaticCommittedMove());
    const MoonfallAquaticAlert::FCandidate Candidate{Remaining,DistSq,Move.Reach,E->GetUniqueID(),
        E->IsWithinAquaticWarningEnvelope(WorldTime,HeroLocation)};
    if (MoonfallAquaticAlert::Prefer(Candidate,AquaticAlert)) {
     AquaticTarget=E;
     AquaticAlert=Candidate;
    }
   }
  }
  if (DistSq < SwordTellDistanceSq) {
   const int32 Tell = E->GetDirectionalWindup(WorldTime, HeroLocation);
   if (MoonfallOmniattack::ValidAngle(Tell)) {
    NearbySwordTell = Tell;
    SwordTellDistanceSq = DistSq;
   }
  }
  if (E->bBoss) {
   if (DistSq < BossDistanceSq) { Boss = E; BossDistanceSq = DistSq; }
  } else if (DistSq < PostureDistanceSq && (E->Posture > 0.f
      || E->PostureBrokenUntil > WorldTime)) {
   PostureTarget = E;
   PostureDistanceSq = DistSq;
  }
 }
 if (IsValid(AquaticTarget) && HudViewport.Width>=360 && HudViewport.Height>=240) {
  const auto P = MoonfallAquatic::Profile(AquaticTarget->AquaticProfileId);
  const float W = FMath::Min(300.f, HudViewport.Width-20.f);
  const float X = (HudViewport.Width-W)*0.5f;
  // Reserve the maximum breathing-panel height, even before the guide is shown.
  const float Y=MoonfallAquaticAlert::PanelTop(HudViewport.Height);
  const float Remaining=AquaticAlert.Remaining;
  const auto Move = MoonfallAquatic::Move(AquaticTarget->AquaticProfileId,AquaticTarget->GetAquaticCommittedMove());
  // Defense color stays stable through impact; shape provides a non-color cue.
  const auto Defense=static_cast<MoonfallAttackTellVisual::EDefenseCue>(AquaticTarget->GetActiveDefenseCue(WorldTime));
  const bool bAquaticRed=Defense==MoonfallAttackTellVisual::EDefenseCue::Red;
  const bool bAquaticBlue=Defense==MoonfallAttackTellVisual::EDefenseCue::Blue;
  const FLinearColor Ink=bAquaticRed?FLinearColor(1.f,0.35f,0.30f):bAquaticBlue?FLinearColor(0.35f,0.75f,1.f):FLinearColor::White;
  HudRect(FLinearColor(0.035f,0.055f,0.09f,0.96f),X,Y,W,MoonfallAquaticAlert::PanelHeight);
  HudRect(Ink,X,Y,3.f,MoonfallAquaticAlert::PanelHeight);
  const FString Heading=AquaticTarget->AquaticProfileId==5
      ? FString::Printf(TEXT("%s | PHASE %d"),P.Name,AquaticTarget->GetAquaticPhase())
      : FString(P.Name);
  HudText(Heading,FLinearColor::White,X+8.f,Y+4.f,nullptr,0.85f);
  HudText(FString::Printf(TEXT("%s  %.1fs"),Move.Name,MoonfallAquaticAlert::DisplaySeconds(Remaining)),Ink,X+8.f,Y+23.f,nullptr,0.82f);
  const TCHAR* Geometry=Move.bRadial?TEXT("AREA"):TEXT("DIRECTIONAL");
  HudText(Geometry,FLinearColor::White,X+8.f,Y+41.f,nullptr,0.76f);
  // Red paired bars versus blue single bar: readable without color alone.
  if(bAquaticRed||bAquaticBlue) HudRect(Ink,X+W-32.f,Y+43.f,24.f,4.f);
  if(bAquaticRed) HudRect(Ink,X+W-32.f,Y+50.f,24.f,4.f);
  HudText(AquaticAlert.InEnvelope?TEXT("IN RANGE / ARC"):TEXT("OUTSIDE RANGE / ARC"),Ink,X+8.f,Y+58.f,nullptr,0.70f);
 }
 // Fixed high-contrast text, no flashing or extra world scan. Boss alerts take priority.
 if (MoonfallOmniattack::ValidAngle(NearbySwordTell)
     && !(Boss && BossDistanceSq < FMath::Square(3000.f))) {
  const float TellWidth = FMath::Min(240.f, HudViewport.Width * 0.5f);
  const float TellX = (HudViewport.Width - TellWidth) * 0.5f;
  const float TellY = HudViewport.Height * 0.23f;
  HudRect(FLinearColor(0.055f,0.035f,0.065f,0.92f), TellX,TellY,TellWidth,40.f);
  // Forged alert rails distinguish the sword tell without changing its size.
  const FLinearColor TellFoil(0.78f,0.58f,0.33f,0.93f);
  HudRect(TellFoil,TellX,TellY,TellWidth,1.f);
  HudRect(TellFoil,TellX,TellY+39.f,TellWidth,1.f);
  HudRect(TellFoil,TellX,TellY+5.f,3.f,30.f);
  HudRect(TellFoil,TellX+TellWidth-3.f,TellY+5.f,3.f,30.f);
  HudRect(FLinearColor(0.35f,0.75f,1.f),TellX+4.f,TellY+5.f,3.f,30.f);
  HudText(FString::Printf(TEXT("%s STRIKE"), UTF8_TO_TCHAR(MoonfallOmniattack::GuardName(NearbySwordTell))),
     FLinearColor(0.95f,0.86f,0.68f),TellX+9.f,TellY+10.f,nullptr,0.84f);
 }
 if (Boss && BossDistanceSq < FMath::Square(3000.f)) {
  const float Width = FMath::Min(480.f, HudViewport.Width * 0.68f);
  const float X = (HudViewport.Width - Width) * 0.5f;
  const float Y = 72.f;
  const float MaxHP = FMath::Max(Boss->Health, Boss->BossMaxHealth);
  const float Percent = FMath::Clamp(Boss->Health / FMath::Max(1.f, MaxHP), 0.f, 1.f);
  const bool bRegionalBoss = Boss->bBoss && Boss->DungeonBossRank >= 1
    && Boss->DungeonBossRank <= 5 && !Boss->DungeonBossFamily.IsNone();
  const bool bZ = Boss->DivineBossId == FName(TEXT("z_void_reaper"));
  const bool bNyra = Boss->DivineBossId == FName(TEXT("nyra_eclipse_queen"));
  const bool bMorvella = Boss->DivineBossId == FName(TEXT("death_goddess_crimson_reaper"));
  const auto TransformationGod=MoonfallDivineAbilities::EncounterIdentity(TCHAR_TO_UTF8(*Boss->DivineBossId.ToString()),Boss->ActorHasTag(FName(TEXT("MoonfallDomEncounter"))));
  const bool bDom=TransformationGod==MoonfallDivineAbilities::God::Dom;
  const bool bDivine = bZ || bNyra || bMorvella || bDom;
  const int32 PhaseCount=MoonfallDivineAbilities::FormCount(TransformationGod);
  const bool bLunarChampion=Boss->ActorHasTag(FName(TEXT("MoonfallLunarChampion")));
  const FString BossTitle = bLunarChampion
    ? FString(UTF8_TO_TCHAR(MoonfallLivingSimulation::LunarChampionName(Boss->LunarChampionRegion)))
    : bDivine
    ? (!Boss->DivineBossTitle.IsEmpty() ? Boss->DivineBossTitle.ToString()
      : FString(bZ ? TEXT("Z, Void Reaper") : bNyra ? TEXT("Nyra, Eclipse Queen")  : bDom ? TEXT("Dom the Hell King") : TEXT("Morvella")))
    : bRegionalBoss && !Boss->DungeonBossTitle.IsEmpty()
      ? Boss->DungeonBossTitle.ToString() : FString(TEXT("BOSS"));
  const FLinearColor DivineInk = bZ ? FLinearColor(0.76f,0.51f,1.f)
    : bNyra ? FLinearColor(0.40f,0.86f,0.97f) : bDom ? FLinearColor(0.98f,0.55f,0.24f) : FLinearColor(0.98f,0.40f,0.49f);
  const float AlertScale = FMath::Clamp(Hero->BossWarningScale, 1.f, 2.f);
  HudRect(FLinearColor(0.07f,0.04f,0.10f,0.94f),
    X-6.f,Y-40.f,Width+12.f,120.f);
  // Gothic boss-bar frame stays outside the actual health fill and labels.
  const FLinearColor BossFoil = bLunarChampion?FLinearColor(0.68f,0.48f,0.96f):bDivine ? DivineInk : FLinearColor(0.75f,0.45f,0.35f,0.90f);
  // Use a fixed side rail only if it fits; never cover the health/warning text.
  // A missing approved portrait falls back to a symbolic sigil, not another god.
  if(bDivine && X>=114.f && HudViewport.Height>=420.f){
   constexpr float PanelW=84.f,PanelH=108.f;
   const float PX=X-PanelW-14.f,PY=Y-40.f;
   HudRect(FLinearColor(0.04f,0.025f,0.065f,0.94f),PX,PY,PanelW,PanelH);
   HudRect(DivineInk,PX,PY,PanelW,1.f);
   HudRect(DivineInk,PX,PY+PanelH-1.f,PanelW,1.f);
   HudRect(DivineInk,PX,PY,1.f,PanelH);
   HudRect(DivineInk,PX+PanelW-1.f,PY,1.f,PanelH);
   UTexture2D* Portrait=ResolveDivineBossPortrait(Boss);
   if(IsValid(Portrait)&&Portrait->GetSizeX()>0&&Portrait->GetSizeY()>0){
    const float TW=float(Portrait->GetSizeX()),TH=float(Portrait->GetSizeY());
    const float Fit=FMath::Min((PanelW-8.f)/TW,(PanelH-8.f)/TH);
    const float W=TW*Fit,H=TH*Fit;
    DrawTexture(Portrait,(PX+(PanelW-W)*0.5f)*HudScale,(PY+(PanelH-H)*0.5f)*HudScale,
      W*HudScale,H*HudScale,0.f,0.f,1.f,1.f,FLinearColor::White,BLEND_Translucent);
   }else{
    HudSigil(PX+PanelW*0.5f,PY+PanelH*0.5f,24.f,DivineInk,bZ?0:bNyra?1:2);
   }
  }
  HudRect(BossFoil,X-2.f,Y-2.f,Width+4.f,1.f);
  HudRect(BossFoil,X-2.f,Y+17.f,Width+4.f,1.f);
  HudRect(BossFoil,X-2.f,Y-2.f,1.f,20.f);
  HudRect(BossFoil,X+Width+1.f,Y-2.f,1.f,20.f);
  HudRect(FLinearColor(0.19f,0.10f,0.16f),X,Y,Width,16.f);
  HudRect(Boss->BossPhase >= 3 ? FLinearColor(0.86f,0.18f,0.67f) : FLinearColor(0.84f,0.15f,0.22f),X,Y,Width*Percent,16.f);
  HudText(FString::Printf(TEXT("%s  |  PHASE %d / %d  |  %.0f / %.0f HP"),
    *BossTitle,Boss->BossPhase,PhaseCount,FMath::Max(0.f,Boss->Health),MaxHP),
    FLinearColor::White,X,Y-29.f,nullptr,HudViewport.Width < 850.f ? 0.73f : 0.95f);
  if (bDivine) {
   const bool bTransition=Boss->IsDivinePhaseTransition(WorldTime);
   const FString Form=UTF8_TO_TCHAR(MoonfallDivineAbilities::FormName(TransformationGod,Boss->BossPhase));
   const FString FormStatus=bTransition?FString(TEXT("ASCENDING | "))+Form:Form;
   HudText(FormStatus,DivineInk,X,Y-48.f,nullptr,0.76f);
  } else if (bRegionalBoss) {
   HudText(FString::Printf(TEXT("REGIONAL BOSS  |  RANK %d / 5"),Boss->DungeonBossRank),
     FLinearColor(0.83f,0.87f,1.f),X,Y-48.f,nullptr,0.76f);
  }
  const bool bBossPostureBroken = Boss->PostureBrokenUntil > GetWorld()->GetTimeSeconds();
  const float BossPostureRatio = FMath::Clamp(Boss->Posture / FMath::Max(1.f, Boss->MaxPosture), 0.f, 1.f);
  HudRect(FLinearColor(0.15f,0.14f,0.24f),X,Y+24.f,Width,7.f);
  HudRect(bBossPostureBroken ? FLinearColor(1.f,0.77f,0.30f) : FLinearColor(0.84f,0.59f,1.f),
    X,Y+24.f,Width*(bBossPostureBroken?1.f:BossPostureRatio),7.f);
  if (Width>=320.f) HudSigil(X+Width-13.f,Y+40.f,
    9.f,FLinearColor(0.95f,0.44f,0.59f),0);
  // Phase medallions are non-animated and redundant with the numeric phase.
  if (Width>=360.f) {
   for (int32 Phase=1;Phase<=PhaseCount;++Phase) {
    const float PX=X+Width-45.f-float(PhaseCount-Phase)*15.f;
    const FLinearColor Ink=Phase<=Boss->BossPhase
      ? FLinearColor(0.96f,0.66f,0.34f):FLinearColor(0.35f,0.29f,0.35f);
    HudLine(PX,Y+35.f,PX+4.f,Y+40.f,Ink,1.2f);
    HudLine(PX+4.f,Y+40.f,PX,Y+45.f,Ink,1.2f);
    HudLine(PX,Y+45.f,PX-4.f,Y+40.f,Ink,1.2f);
    HudLine(PX-4.f,Y+40.f,PX,Y+35.f,Ink,1.2f);
   }
  }
  HudText(bBossPostureBroken ? TEXT("POSTURE SHATTERED") : TEXT("POSTURE"),
    bBossPostureBroken ? FLinearColor(1.f,0.84f,0.48f) : FLinearColor(0.85f,0.79f,1.f),
    X,Y+35.f,nullptr,0.78f);
  const float WarningRemaining = Boss->BossWarningEndTime - GetWorld()->GetTimeSeconds();
  if (FMath::IsFinite(WarningRemaining) && WarningRemaining > 0.f && Boss->HasCurrentCombatTarget()) {
   // Draw a concrete countdown, not just a vague warning. It uses the
   // authoritative attack clock and remains readable in reduced-motion mode.
   const float Seconds = FMath::Clamp(WarningRemaining, 0.f, 10.f);
   const FName DivineMove=Boss->GetActiveDivineMove(WorldTime);
   const auto DivineProfile=MoonfallDivineAbilities::Find(TCHAR_TO_UTF8(*DivineMove.ToString()));
   const char* DivineLabel=DivineProfile.Label;
   const FString DivineName=DivineLabel?FString(UTF8_TO_TCHAR(DivineLabel)):FString();
   const FString MoveName = !DivineName.IsEmpty() ? DivineName
     : (bRegionalBoss||bLunarChampion) && !Boss->DungeonBossAttackLabel.IsEmpty()
       ? Boss->DungeonBossAttackLabel.ToString() : FString(TEXT("INCOMING ATTACK"));
   // Phantom Blade-inspired readable parry/dodge vocabulary, paired with
   // Wukong-style anticipation. Bar count is redundant with defense color.
   // Red is truly dodge-only in the damage path. Blue stays parryable.
   const auto Defense=static_cast<MoonfallAttackTellVisual::EDefenseCue>(Boss->GetActiveDefenseCue(WorldTime));
   const bool bRedDodge = Defense==MoonfallAttackTellVisual::EDefenseCue::Red;
   const bool bBlueParry = Defense==MoonfallAttackTellVisual::EDefenseCue::Blue;
   const FLinearColor CueColor = bRedDodge ? FLinearColor(1.f,0.35f,0.30f)
     : bBlueParry ? FLinearColor(0.35f,0.75f,1.f)
     : FLinearColor::White;
   const char* DivineCue=MoonfallDivineAbilities::Evasion(DivineProfile);
   const FString DivineAction=DivineCue?FString(UTF8_TO_TCHAR(DivineCue)):FString();
   // Use the same single/double-bar vocabulary as aquatic warnings.
   // Retain bespoke divine instructions and neutral attacks; never infer
   // dodge-only mechanics from an unclassified attack name.
   if(bRedDodge || bBlueParry) HudRect(CueColor,X-6.f,Y+51.f,5.f,22.f);
   if(bRedDodge) HudRect(CueColor,X-13.f,Y+51.f,5.f,22.f);
   const FString WarningText = !DivineAction.IsEmpty()
      ? FString::Printf(TEXT("%s  |  %.1fs  |  %s"),*MoveName,Seconds,*DivineAction)
      : (bRedDodge || bBlueParry)
        ? FString::Printf(TEXT("%s  |  %.1fs"),*MoveName,Seconds)
        : FString::Printf(TEXT("%s  |  %.1fs  |  GUARD / PARRY / DODGE"),*MoveName,Seconds);
   HudText(WarningText,CueColor,
      X+6.f,Y+55.f,nullptr,FMath::Min(1.35f,0.72f * AlertScale));
   if ((bRegionalBoss||bLunarChampion) && FMath::IsFinite(Boss->DungeonBossAttackWarningDuration)
       && Boss->DungeonBossAttackWarningDuration > 0.f) {
    const float WarningProgress = FMath::Clamp(
      Seconds / Boss->DungeonBossAttackWarningDuration, 0.f, 1.f);
    HudRect(FLinearColor(0.25f,0.13f,0.09f),X,Y+73.f,Width,4.f);
    HudRect(CueColor,
      X,Y+73.f,Width*WarningProgress,4.f);
   }
  }
  // Recognition is a short dialogue line during an existing transformation
  // window. Never displace an active attack warning or add another HUD panel.
  if(bDivine&&HudViewport.Width>=760.f&&FMath::IsFinite(WarningRemaining)
      &&WarningRemaining<=0.f&&Boss->IsDivinePhaseTransition(WorldTime)){
   const FText Recognition=Boss->GetDivinePhaseLoreForHero(Hero);
   if(!Recognition.IsEmpty())
    HudText(Recognition.ToString(),FLinearColor(0.95f,0.91f,0.84f),
        X+6.f,Y+55.f,nullptr,0.84f);
  }
  if (bRegionalBoss && HudViewport.Height > 600.f)
   HudText(FString::Printf(TEXT("DUNGEONS CLEARED  %d / 30  |  ZONES  %d / 6"),
     Hero->GetTotalDefeatedDungeonBosses(),Hero->GetClearedDungeonZoneCount()),
     FLinearColor(0.75f,0.92f,0.83f),X,Y+112.f,nullptr,0.76f);
 }
 // Named reaction feedback remains fixed, non-flashing and independent of
 // color. Reuse the existing scan and avoid the boss warning region.
 if(IsValid(ReactionTarget)&&RecentReaction!=MoonfallSpellBook::ReactionId::None
     &&HudViewport.Width>=760.f&&HudViewport.Height>=520.f&&!Hero->bWaterSwimming){
  const float W=320.f,X=(HudViewport.Width-W)*0.5f,Y=HudViewport.Height*0.35f+45.f;
  HudRect(FLinearColor(0.045f,0.035f,0.065f,0.96f),X,Y,W,25.f);
  HudText(FString::Printf(TEXT("REACTION: %s"),UTF8_TO_TCHAR(MoonfallSpellBook::ReactionName(RecentReaction))),
      FLinearColor(0.95f,0.85f,0.58f),X+8.f,Y+4.f,nullptr,0.8f);
 }
 // Fixed screen-space status strip, not floating labels above characters.
 // Label and countdown are redundant with color; no animation or new scan.
 if(IsValid(StatusTarget)&&ActiveStatus.Count>0&&HudViewport.Width>=760.f&&HudViewport.Height>=520.f
     &&!Hero->bWaterSwimming){
  const float TileW=86.f, Gap=4.f, W=ActiveStatus.Count*(TileW+Gap)-Gap;
  const float X=(HudViewport.Width-W)*0.5f,Y=HudViewport.Height*0.35f;
  HudText(TEXT("NEAREST AFFECTED ENEMY"),FLinearColor::White,X,Y-16.f,nullptr,0.74f);
  using MoonfallSpellBook::StatusId;
  for(int I=0;I<ActiveStatus.Count;++I){
   const auto& E=ActiveStatus.Entries[I];
   const TCHAR* Name=TEXT("WARD");
   FLinearColor Ink(0.85f,0.70f,1.f);
   switch(E.Id){
    case StatusId::Freeze:Name=TEXT("FROZEN");Ink=FLinearColor(0.50f,0.90f,1.f);break;
    case StatusId::Chill:Name=TEXT("CHILL");Ink=FLinearColor(0.40f,0.75f,1.f);break;
    case StatusId::Burn:Name=TEXT("BURN");Ink=FLinearColor(1.f,0.55f,0.24f);break;
    case StatusId::Poison:Name=TEXT("POISON");Ink=FLinearColor(0.55f,0.95f,0.40f);break;
    case StatusId::Frostbite:Name=TEXT("FROSTBITE");Ink=FLinearColor(0.65f,0.88f,1.f);break;
    case StatusId::Weakness:Name=TEXT("WEAKNESS");Ink=FLinearColor(0.95f,0.82f,0.42f);break;
    case StatusId::BloodBind:Name=TEXT("BLOOD BOUND");Ink=FLinearColor(0.90f,0.16f,0.27f);break;
    case StatusId::Ward:break;
   }
   const float PX=X+I*(TileW+Gap);
   HudRect(FLinearColor(0.045f,0.035f,0.065f,0.96f),PX,Y,TileW,38.f);
   HudText(Name,Ink,PX+4.f,Y+3.f,nullptr,0.74f);
   HudText(FString::Printf(TEXT("%.1fs"),E.Seconds),FLinearColor::White,PX+4.f,Y+17.f,nullptr,0.74f);
   HudRect(Ink,PX,Y+34.f,TileW*FMath::Clamp(E.Seconds/E.Duration,0.f,1.f),4.f);
  }
 }
 // Show only the nearest engaged non-boss posture target to avoid clutter.
 if (PostureTarget && GetOwningPlayerController()) {
  FVector2D Screen;
  if (GetOwningPlayerController()->ProjectWorldLocationToScreen(
      PostureTarget->GetActorLocation() + FVector(0.f,0.f,175.f),Screen)
      && Screen.X >= 0.f && Screen.X + 80.f < Canvas->SizeX
      && Screen.Y >= 0.f && Screen.Y + 18.f < Canvas->SizeY) {
   if(PostureTarget->ActorHasTag(FName(TEXT("MoonfallLunarCorrupted")))
       &&Screen.Y>=18.f&&Screen.X+120.f<Canvas->SizeX)
    DrawText(PostureTarget->ActorHasTag(FName(TEXT("MoonfallLunarIncursion")))?TEXT("RIFT GUARDIAN"):TEXT("LUNAR HUNTER"),FLinearColor(0.78f,0.65f,1.f),
      Screen.X,Screen.Y-16.f,nullptr,0.65f);
   const bool bShattered = PostureTarget->PostureBrokenUntil > WorldTime;
   int32 ActiveSwordGuard=-1;
   if(!bShattered && PostureTarget->bElite && !Hero->bWaterSwimming
      && PostureTarget->HasLiveEncounterParent()){
    const FVector ToHero=(HeroLocation-PostureTarget->GetActorLocation()).GetSafeNormal2D();
    const FVector Forward=PostureTarget->GetActorForwardVector().GetSafeNormal2D();
    if(!ToHero.ContainsNaN()&&!Forward.ContainsNaN()&&!ToHero.IsNearlyZero()&&!Forward.IsNearlyZero())
     ActiveSwordGuard=MoonfallOmniattack::ActiveGuard(PostureTarget->SwordGuardAngle,WorldTime,
         PostureTarget->SwordGuardUntil,PostureTarget->PostureBrokenUntil,FVector::DotProduct(Forward,ToHero));
   }
   const float Ratio = FMath::Clamp(PostureTarget->Posture /
       FMath::Max(1.f, PostureTarget->MaxPosture),0.f,1.f);
   DrawRect(FLinearColor(0.12f,0.11f,0.19f),Screen.X,Screen.Y,80.f,5.f);
   DrawRect(bShattered ? FLinearColor(1.f,0.76f,0.24f) : FLinearColor(0.78f,0.47f,0.98f),
     Screen.X,Screen.Y,80.f*(bShattered?1.f:Ratio),5.f);
   if (bShattered) DrawText(TEXT("SHATTERED"),FLinearColor(1.f,0.83f,0.48f),
     Screen.X,Screen.Y+7.f,nullptr,0.75f);
   else if(MoonfallOmniattack::ValidAngle(ActiveSwordGuard))
    DrawText(FString::Printf(TEXT("GUARD %s"),UTF8_TO_TCHAR(MoonfallOmniattack::GuardName(ActiveSwordGuard))),
      FLinearColor(0.76f,0.87f,1.f),Screen.X,Screen.Y+7.f,nullptr,0.65f);
  }
 }
 // World-wide quest tracker, driven only by existing persistent progression.
 // No per-frame actor scans, no new saved fields, and no forced tutorial screens.
 const bool bSanctuaryObjective = Hero->IsNearStartingSanctuary();
 const bool bFirstlightLessons = bSanctuaryObjective && Hero->bStartingSanctuaryPlaced
   && !Hero->FirstlightTutorial.Finished();
 const bool bCanShowQuestTracker = HudViewport.Width >= 760.f && HudViewport.Height >= 520.f;
 if (bCanShowQuestTracker) {
  const int32 Discovered = FMath::Clamp(Hero->GetTotalDiscoveredDungeons(), 0, 30);
  const int32 Cleared = FMath::Clamp(Hero->GetTotalDefeatedDungeonBosses(), 0, 30);
  const int32 RegionsCleared = FMath::Clamp(Hero->GetClearedDungeonZoneCount(), 0, 6);
  // Progress already lives in two persistent 30-bit masks. Find one
  // discovered, unbeaten dungeon without searching world actors or paths.
  static const TCHAR* RegionNames[6] = {TEXT("Ashen Wilds"), TEXT("Moonveil Forest"), TEXT("Hollow Depths"), TEXT("Iron Foundry"), TEXT("Frostbound Reach"), TEXT("Eclipse Wastes")};
  int32 NextBossZone = INDEX_NONE;
  int32 NextBossDungeon = INDEX_NONE;
  for (int32 Zone = 0; Zone < 6 && NextBossZone == INDEX_NONE; ++Zone) {
   for (int32 Dungeon = 0; Dungeon < 5; ++Dungeon) {
    if (Hero->HasDiscoveredDungeon(Zone, Dungeon)
        && !Hero->HasDefeatedDungeonBoss(Zone, Dungeon)) {
     NextBossZone = Zone;
     NextBossDungeon = Dungeon;
     break;
    }
   }
  }
  FString Objective;
  FString Context;
  if (bSanctuaryObjective) {
   Objective = TEXT("Find the Firstlight Shrine");
   Context = TEXT("Explore the sanctuary and its northern practice area");
   if (Hero->HasDiscoveredShrine(FName(TEXT("sanctuary_firstlight")))) {
    const int32 GuideQuest = Hero->GetResidentQuestState(FName(TEXT("CrossroadsGuide")));
    if (GuideQuest == 0) {
     Objective = TEXT("Talk to the Wandering Guide (right-click / D-pad Up)");
     Context = TEXT("Accept the Guide's salvage contract");
    } else if (GuideQuest == 1) {
     // Practice sentries award XP, not salvage. Obtain world gear and dismantle
     // it in the inventory to complete this existing quest.
     constexpr int32 GuideSalvageCost = 10;
     Objective = Hero->Salvage >= GuideSalvageCost
       ? TEXT("Return to the Guide with 10 salvage (right-click / D-pad Up)")
       : FString::Printf(TEXT("Find gear; salvage it in B (%d / 10)"),
           FMath::Clamp(Hero->Salvage, 0, GuideSalvageCost));
     Context = Hero->Salvage >= GuideSalvageCost
       ? TEXT("Quest ready for turn-in")
       : TEXT("Practice gives XP; dungeon equipment can be salvaged");
    } else {
     Objective = TEXT("Practice north, then take the south gate to six regions");
     Context = TEXT("Discover dungeon entrances and defeat their bosses");
    }
   }
  } else if (Cleared >= 30) {
   Objective = TEXT("All 30 dungeon bosses defeated");
   Context = TEXT("Explore remaining secrets and settlements");
  } else if (Discovered < 30) {
   const int32 NextZone = Hero->GetNextUnchartedDungeonZone();
   Objective = NextZone >= 0 && NextZone < 6
     ? FString::Printf(TEXT("Explore %s: discover dungeon entrances"), RegionNames[NextZone])
     : TEXT("Discover more dungeon entrances");
   Context = NextBossZone != INDEX_NONE
     ? FString::Printf(TEXT("Next boss: %s, Dungeon %d  |  J: atlas"),
         RegionNames[NextBossZone], NextBossZone * 5 + NextBossDungeon + 1)
     : TEXT("J: atlas  |  Follow the connected dungeon road");
  } else {
   Objective = NextBossZone != INDEX_NONE
     ? FString::Printf(TEXT("Defeat boss: %s, Dungeon %d"),
         RegionNames[NextBossZone], NextBossZone * 5 + NextBossDungeon + 1)
     : TEXT("Defeat remaining dungeon bosses");
   Context = TEXT("J: atlas  |  Return to discovered, unbeaten dungeons");
  }
  if (!bSanctuaryObjective && GetWorld()) {
   // Show one nearby event in the normal tracker, without replacing the
   // primary quest objective or scanning actors every HUD frame.
   if (const AMoonfallUnrealGameMode* Mode =
       GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>()) {
    const FString EventHint=Mode->GetNearbyAmbientEventHint(Hero->GetActorLocation());
    if (!EventHint.IsEmpty()) Context=EventHint;
    else if(Hero->IsCompanionPartyRestoreReady()&&!Hero->GetActorLocation().ContainsNaN()&&Hero->GetActorLocation().Y<=-1800.f){
     const int Region=MoonfallLivingSimulation::RegionFromWorldX(Hero->GetActorLocation().X);
     const int Bit=MoonfallChampionLegacy::Bit(Region);
     using ERestorationHint=MoonfallSanctuarySeal::ERestorationHint;
     const auto Hint=MoonfallSanctuarySeal::RestorationHint(Region,Hero->GetLunarChampionWonMask(),
        Hero->GetLunarChampionPaidMask(),Hero->GetLunarSanctuarySealMask());
     if(Hint==ERestorationHint::RewardPending)
      Context=Hero->HasBagRoom()?TEXT("Lunar reward pending | Delivered when safe"):TEXT("Lunar reward pending | Free bag space");
     else if(Hint==ERestorationHint::ShrineRiddle)
      Context=TEXT("Lunar relic awakened | Solve the waystation riddle");
     else if(Hint==ERestorationHint::BeaconOnline){
      const float WarningTime=GetWorld()->GetTimeSeconds();
      const int WarningPhase=MoonfallLivingSimulation::Phase(WarningTime,360.f);
      const int Remaining=MoonfallSanctuarySeal::SurgeWarningSeconds(Region,WarningTime);
      if(Remaining>0)
       Context=FString::Printf(TEXT("Lunar beacon: surge in %d:%02d"),Remaining/60,Remaining%60);
      else if(MoonfallLivingSimulation::LunarSurgeActive(Region,WarningPhase))
       Context=TEXT("Lunar beacon: regional protection active");
     }
     else if(Bit&&MoonfallChampionLegacy::HuntReady(Hero->Level,Hero->GetDefeatedDungeonBossCount(Region),Hero->GetLunarChampionWonMask(),Region)){
      const int Phase=MoonfallLivingSimulation::Phase(GetWorld()->GetTimeSeconds(),360.f);
      Context=MoonfallChampionLegacy::HuntOpportunity(Hero->Level,Hero->GetDefeatedDungeonBossCount(Region),Hero->GetLunarChampionWonMask(),Region,Phase,MoonfallLivingSimulation::WeatherFor(Region,Phase))
        ?TEXT("Lunar hunt: search the regional road"):TEXT("Lunar hunt: after the next surge, in clear weather");
     }
    }
   }
  }
  if (bFirstlightLessons) {
   // Optional five-step learning, earned by real player actions in any order.
   using EAction = MoonfallFirstlightTutorial::EAction;
   switch (Hero->FirstlightTutorial.Next()) {
    case EAction::DiscoverShrine:
     Objective = TEXT("Approach the Firstlight Shrine"); break;
    case EAction::SpeakToGuide:
     Objective = TEXT("Speak to the Guide (right-click / D-pad Up, then Talk)"); break;
    case EAction::SwingSword:
     Objective = TEXT("Try your sword (left-click / RT)"); break;
    case EAction::PerformDodge:
     Objective = TEXT("Dodge (Q / Pad B) near northern practice sentries"); break;
    case EAction::OpenSpellbook:
     Objective = TEXT("Open Spell Book (P / Select then Y)"); break;
    default: break;
   }
   Context = TEXT("OPTIONAL: Exit via the south gate whenever ready");
  }
  // Keep the primary objective and existing tracker bounds unchanged.
  // A known crime takes priority over ambient context until evidence expires.
  if(const auto* CrimeMode=GetWorld()?GetWorld()->GetAuthGameMode<AMoonfallUnrealGameMode>():nullptr){
   const int32 WantedSeconds=CrimeMode->GetWantedSeconds(Hero);
   if(WantedSeconds>0)Context=FString::Printf(TEXT("WANTED | Guard alert %d:%02d"),WantedSeconds/60,WantedSeconds%60);
   const int32 GuardWarning=CrimeMode->GetGuardStrikeWarningSeconds(Hero);
   if(GuardWarning>0)Context=FString::Printf(TEXT("GUARD STRIKE | %ds"),GuardWarning);
  }
  const float Width = FMath::Min(560.f, HudViewport.Width - 40.f);
  const float Left = 20.f;
  // The quest tracker must not cover the centered boss health/attack HUD.
  // Move it down only when the two actual painted bounds intersect.
  const float BossHudWidth = FMath::Min(480.f,HudViewport.Width*0.68f);
  const float BossHudLeft = (HudViewport.Width-BossHudWidth)*0.5f;
  const bool bBossHudVisible = Boss && BossDistanceSq < FMath::Square(3000.f);
  const bool bQuestOverlapsBoss = bBossHudVisible
     && BossHudLeft < Left+Width && BossHudLeft+BossHudWidth > Left;
  const float Top = bQuestOverlapsBoss ? 232.f : 78.f;
  HudRect(FLinearColor(0.035f, 0.055f, 0.11f, 0.88f),
    Left, Top, Width, 124.f);
  HudRect(FLinearColor(0.30f, 0.72f, 0.92f, 0.95f),
    Left, Top, 4.f, 124.f);
  // Static border aligns the in-world objective with the native menu frame.
  HudRect(FLinearColor(0.48f,0.65f,0.76f,0.80f),Left,Top,Width,2.f);
  HudRect(FLinearColor(0.48f,0.65f,0.76f,0.80f),Left,Top+122.f,Width,2.f);
  // Quest parchment corner inlays remain in the existing margin.
  const FLinearColor QuestFoil(0.63f,0.48f,0.28f,0.88f);
  HudRect(QuestFoil,Left+6.f,Top+4.f,6.f,1.f);
  HudRect(QuestFoil,Left+6.f,Top+4.f,1.f,7.f);
  HudRect(QuestFoil,Left+Width-10.f,Top+4.f,6.f,1.f);
  HudRect(QuestFoil,Left+Width-5.f,Top+4.f,1.f,7.f);
  HudRect(QuestFoil,Left+6.f,Top+119.f,6.f,1.f);
  HudRect(QuestFoil,Left+Width-10.f,Top+119.f,6.f,1.f);
  // The tracker uses the real current-region seal below, not a generic icon.
  HudText(bSanctuaryObjective
      ? TEXT("SHATTERED SANCTUARY  |  FIRST STEPS")
      : TEXT("WORLD QUEST TRACKER  |  EXPLORATION"),
    FLinearColor(0.72f, 0.92f, 1.f), Left + 14.f, Top + 7.f, nullptr, 0.86f);
  // Region climate is a pure policy sample. Do not scan weather actors
  // or nearby residents from the frequently drawn HUD.
  const int ClimateRegion=MoonfallLivingSimulation::RegionFromWorldX(Hero->GetActorLocation().X);
  if (!bSanctuaryObjective)
   HudRegionEmblem(Left+Width-16.f,Top+109.f,8.f,ClimateRegion,
     FLinearColor(0.53f,0.77f,0.92f));
  const int32 ClimatePhase=MoonfallLivingSimulation::Phase(GetWorld()->GetTimeSeconds(),360.f);
  const auto Climate=MoonfallLivingSimulation::WeatherFor(ClimateRegion,ClimatePhase);
  const bool bLunarSurge=MoonfallLivingSimulation::LunarSurgeActive(ClimateRegion,ClimatePhase);
  const int32 ClockMinute=MoonfallLivingSimulation::CelestialMinute(Hero->GetCelestialClockSeconds());
  HudText(FString::Printf(TEXT("%02d:%02d | %s"),
      ClockMinute/60,ClockMinute%60,
      bLunarSurge?TEXT("LUNAR SURGE"):UTF8_TO_TCHAR(MoonfallLivingSimulation::WeatherName(Climate))),
    FLinearColor(0.7f,0.85f,0.96f),Left+Width-160.f,Top+7.f,nullptr,0.64f);
  HudText(Objective, FLinearColor::White,
    Left + 14.f, Top + 33.f, nullptr, HudViewport.Width < 1050.f ? 0.68f : 0.82f);
  HudText(Context, FLinearColor(0.76f, 0.84f, 0.92f),
    Left + 14.f, Top + 57.f, nullptr, HudViewport.Width < 1050.f ? 0.65f : 0.75f);
  // Two stable progress bars: discovering all 30 entrances, then clearing
  // all 30 bosses. Never conflate visited regions with defeated bosses.
  const float TrackWidth = FMath::Max(20.f, Width - 28.f);
  HudRect(FLinearColor(0.12f, 0.15f, 0.23f),
    Left + 14.f, Top + 81.f, TrackWidth, 5.f);
  HudRect(FLinearColor(0.27f, 0.74f, 0.90f),
    Left + 14.f, Top + 81.f, TrackWidth * (static_cast<float>(Discovered) / 30.f), 5.f);
  HudRect(FLinearColor(0.12f, 0.15f, 0.23f),
    Left + 14.f, Top + 92.f, TrackWidth, 5.f);
  HudRect(FLinearColor(0.84f, 0.56f, 0.98f),
    Left + 14.f, Top + 92.f, TrackWidth * (static_cast<float>(Cleared) / 30.f), 5.f);
  if (bFirstlightLessons)
   HudText(FString::Printf(TEXT("FIRST STEPS %u/5  |  OPTIONAL"), Hero->FirstlightTutorial.Count()),
     FLinearColor(0.82f, 0.91f, 0.96f), Left + 14.f, Top + 102.f, nullptr,
     HudViewport.Width < 1050.f ? 0.65f : 0.74f);
  else
   HudText(FString::Printf(TEXT("FOUND %d/30  |  BOSSES %d/30  |  REGIONS %d/6"),
       Discovered, Cleared, RegionsCleared),
     FLinearColor(0.82f, 0.91f, 0.96f), Left + 14.f, Top + 102.f, nullptr,
     HudViewport.Width < 1050.f ? 0.65f : 0.74f);
  // Preserve the sanctuary tutorial and primary objective. Additional regional
  // quests are read-only, derived from the same persistent dungeon ledger.
  if (!bSanctuaryObjective) {
   int Seen[MoonfallWorldQuest::ZoneCount]{}, Defeated[MoonfallWorldQuest::ZoneCount]{};
   for (int Zone=0; Zone<MoonfallWorldQuest::ZoneCount; ++Zone)
    for (int Dungeon=0; Dungeon<5; ++Dungeon) {
     Seen[Zone] += Hero->HasDiscoveredDungeon(Zone,Dungeon) ? 1 : 0;
     Defeated[Zone] += Hero->HasDefeatedDungeonBoss(Zone,Dungeon) ? 1 : 0;
    }
   // Fixed catalog and saved states only; no resident actor lookup or world scan.
   static const auto ResidentKeys=[] {
    TArray<FName> Keys;
    Keys.Reserve(MoonfallQuestJournal::ResidentCount);
    for (const auto& Entry : MoonfallQuestJournal::Residents)
     Keys.Add(FName(UTF8_TO_TCHAR(Entry.Id)));
    return Keys;
   }();
   int States[MoonfallQuestJournal::ResidentCount]{};
   for (int I=0; I<MoonfallQuestJournal::ResidentCount; ++I)
    States[I]=Hero->GetResidentQuestState(ResidentKeys[I]);
   auto Contracts=MoonfallQuestJournal::Summarize(States,
      MoonfallQuestJournal::ResidentCount,Hero->Salvage);
   namespace J=MoonfallQuestJournal;
   const int Path=J::PathForAlignment(Hero->GetMoralityAlignment());
   const int PathProgress=Hero->GetMoralityPathQuestProgress(Path);
   const bool bPathActive=J::PathActive(Path,Hero->GetMoralityAlignment(),PathProgress);
   const FVector QuestLocation=Hero->GetActorLocation();
   const int QuestRegion=QuestLocation.ContainsNaN()?-1:MoonfallLivingSimulation::RegionFromWorldX(QuestLocation.X);
   const bool bLocalGoal=J::HasLocalGoal(Seen,Defeated,QuestRegion);
   Contracts.TrackedCount=J::ResidentTrackingSlots(Contracts,bLocalGoal);
   const int LocalReserve=bLocalGoal&&Contracts.TrackedCount<J::MaxTracked?1:0;
   bool bTrackPath=bPathActive&&Contracts.TrackedCount+LocalReserve<J::MaxTracked;
   auto Goals=MoonfallWorldQuest::Select(Seen,Defeated,
      MoonfallWorldQuest::MaxVisible-Contracts.TrackedCount-(bTrackPath?1:0),QuestRegion);
   const int Diplomatic=Hero->GetActiveDiplomaticQuest();
   bool bTrackDiplomatic=false;
   if(Hero->bManualQuestTracking||Diplomatic>=0) {
    const auto Mask=Hero->GetTrackedQuestMask();
    bTrackDiplomatic=Diplomatic>=0&&Mask.Has(J::DiplomacyStart+Diplomatic);
    Contracts.TrackedCount=0; Goals.Count=0;
    bTrackPath=bPathActive&&Mask.Has(J::PathStart+Path);
    for(int Id=0;Id<J::PathStart;++Id) if(Mask.Has(Id)) {
     if(Id<J::ResidentCount) Contracts.TrackedIndices[Contracts.TrackedCount++]=Id;
     else Goals.Indices[Goals.Count++]=Id-J::ResidentCount;
    }
   }
   const int TotalRows=Contracts.TrackedCount+Goals.Count+(bTrackPath?1:0)+(bTrackDiplomatic?1:0);
   static_assert(MoonfallQuestJournal::MaxTracked==MoonfallWorldQuest::MaxVisible);
   const float ExtraTop=Top+132.f;
   const float OrbRadius=FMath::Clamp(FMath::Min(HudViewport.Width,HudViewport.Height)*0.092f,50.f,80.f);
   // Reserve the resource medallion above the orb, not just the orb itself.
   const float Available=HudViewport.Height-2.28f*OrbRadius-40.f-ExtraTop;
   const int Rows=MoonfallWorldQuest::VisibleRows(Available,TotalRows);
   if (Rows>0) {
    const float Height=MoonfallWorldQuest::HeaderHeight+Rows*MoonfallWorldQuest::RowHeight;
    HudRect(FLinearColor(0.035f,0.055f,0.11f,0.88f),Left,ExtraTop,Width,Height);
    // A matching etched top rail ties the quest ledger to the main tracker.
    HudRect(FLinearColor(0.48f,0.65f,0.76f,0.80f),Left,ExtraTop,Width,1.f);
    HudRect(FLinearColor(0.30f,0.72f,0.92f,0.95f),Left,ExtraTop,3.f,Height);
    HudText(FString::Printf(TEXT("QUESTS | %d ACTIVE | %d TRACKED | %d SHOWN"),Contracts.Active+MoonfallWorldQuest::ActiveCount(Seen,Defeated)+(bPathActive?1:0)+(Diplomatic>=0?1:0),TotalRows,Rows),
      FLinearColor(0.72f,0.92f,1.f),Left+14.f,ExtraTop+4.f,nullptr,0.76f);
    for (int Row=0; Row<Rows; ++Row) {
     const float Y=ExtraTop+MoonfallWorldQuest::HeaderHeight+Row*MoonfallWorldQuest::RowHeight;
     if (Row<Contracts.TrackedCount) {
      const int Index=Contracts.TrackedIndices[Row];
      const auto& Entry=MoonfallQuestJournal::Residents[Index];
      const int Cost=MoonfallQuestJournal::Cost(Index);
      const int Salvage=FMath::Clamp(Hero->Salvage,0,Cost);
      const bool bReady=Salvage>=Cost;
      const FLinearColor Tint=bReady?FLinearColor(0.48f,0.93f,0.65f)
         :FLinearColor(0.95f,0.78f,0.45f);
      HudText(FString::Printf(TEXT("%s | %s | %s"),UTF8_TO_TCHAR(MoonfallResidentNames::FullNameOr(Entry.Id,Entry.Name)),
          UTF8_TO_TCHAR(Entry.Location),bReady?TEXT("SALVAGE READY"):TEXT("GATHER SALVAGE")),
         Tint,Left+14.f,Y+1.f,nullptr,0.68f);
      const auto Reward=MoonfallQuestXP::Preview(Cost,Hero->Level,
          Hero->Experience,Hero->ExperienceToNextLevel);
      const FString RewardLabel=Hero->Level>=100 ? TEXT("MAX LEVEL")
        : FString::Printf(TEXT("+%d XP%s"),Reward.RewardXP,
            Reward.LevelsGained>0?TEXT(" | LEVEL UP"):TEXT(""));
      const FString CoinLabel=FString::Printf(TEXT(" | +%lldc"),static_cast<long long>(MoonfallMoney::ContractCredit(Cost,Hero->Level,Hero->WalletCopper)));
      HudText(FString::Printf(TEXT("Salvage %d/%d | %s"),Salvage,Cost,*RewardLabel)+CoinLabel,
         FLinearColor(0.85f,0.92f,0.98f),Left+14.f,Y+12.f,nullptr,0.64f);
      continue;
     }
     if(bTrackPath&&Row==Contracts.TrackedCount){
      HudText(FString::Printf(TEXT("%s | %d/%d"),UTF8_TO_TCHAR(J::PathTitles[Path]),PathProgress,J::PathTarget(Path)),
         FLinearColor(0.95f,0.80f,0.51f),Left+14.f,Y+1.f,nullptr,0.70f);
      HudText(UTF8_TO_TCHAR(J::PathObjectives[Path]),FLinearColor(0.85f,0.92f,0.98f),Left+14.f,Y+12.f,nullptr,0.64f);
      continue;
     }
     if(bTrackDiplomatic&&Row==Contracts.TrackedCount+(bTrackPath?1:0)){
      HudText(FString::Printf(TEXT("%s | %d/2"),UTF8_TO_TCHAR(J::DiplomacyTitles[Diplomatic]),
        J::DiplomacyProgress(Hero->RegionalTreatyMask,Diplomatic)),FLinearColor(0.95f,0.80f,0.51f),Left+14.f,Y+1.f,nullptr,0.70f);
      HudText(TEXT("Obtain both delegate signatures"),FLinearColor(0.85f,0.92f,0.98f),Left+14.f,Y+12.f,nullptr,0.64f);
      continue;
     }
     const int Goal=Goals.Indices[Row-Contracts.TrackedCount-(bTrackPath?1:0)-(bTrackDiplomatic?1:0)];
     const int Progress=MoonfallWorldQuest::Progress(Goal,Seen,Defeated);
     HudText(FString::Printf(TEXT("%s  |  %d/5 %s"),UTF8_TO_TCHAR(MoonfallWorldQuest::GoalTitles[Goal]),
        Progress,UTF8_TO_TCHAR(MoonfallWorldQuest::Type(Goal))),
        FLinearColor(0.85f,0.92f,0.98f),Left+14.f,Y+2.f,nullptr,0.70f);
     HudRect(FLinearColor(0.13f,0.18f,0.26f),Left+14.f,Y+20.f,TrackWidth,3.f);
     HudRect(FLinearColor(0.32f,0.74f,0.91f),Left+14.f,Y+20.f,TrackWidth*(Progress/5.f),3.f);
    }
   }
  }
 }
 // Compact circular resource HUD at bottom left, with actual gameplay values.
 const float Radius = FMath::Clamp(FMath::Min(HudViewport.Width, HudViewport.Height) * 0.092f, 50.f, 80.f);
 const float CX = Radius + 25.f;
 const float CY = HudViewport.Height - Radius - 25.f;
 const float LabelScale = FMath::Clamp(Radius / 65.f, 0.78f, 1.16f);
 const bool bCompactScreen = HudViewport.Width < 760.f || HudViewport.Height < 480.f;
 const float ActualHealth = FMath::Clamp(Hero->Health / FMath::Max(1.f, Hero->MaxHealth), 0.f, 1.f);
 const float ActualMana = FMath::Clamp(Hero->Mana / FMath::Max(1.f, Hero->MaxMana), 0.f, 1.f);
 const float ActualStamina = FMath::Clamp(Hero->Stamina / FMath::Max(1.f, Hero->MaxStamina), 0.f, 1.f);
 const float ActualXP = FMath::Clamp(static_cast<float>(Hero->Experience) / FMath::Max(1, Hero->ExperienceToNextLevel), 0.f, 1.f);
 const float Delta = GetWorld() ? FMath::Clamp(GetWorld()->GetDeltaSeconds(), 0.f, 0.1f) : 0.f;
 if (DisplayHealth < 0.f) { DisplayHealth = ActualHealth; DisplayMana = ActualMana; DisplayXP = ActualXP; DisplayStamina = ActualStamina; }
 if (LastShownLevel < 0) LastShownLevel = Hero->Level;
 if (Hero->Level != LastShownLevel) {
  LastShownLevel = Hero->Level;
  DisplayXP = 0.f;
  LevelGlowUntil = GetWorld() ? GetWorld()->GetTimeSeconds() + 1.25f : 0.f;
 }
 // Reduced Motion also disables orbital resource tweening and low-HP pulsing.
 // The numeric gameplay values do not change, only their drawn animation.
 DisplayHealth = Hero->bReduceMotion ? ActualHealth : FMath::FInterpTo(DisplayHealth, ActualHealth, Delta, 9.f);
 DisplayMana = Hero->bReduceMotion ? ActualMana : FMath::FInterpTo(DisplayMana, ActualMana, Delta, 9.f);
 DisplayStamina = Hero->bReduceMotion ? ActualStamina : FMath::FInterpTo(DisplayStamina, ActualStamina, Delta, 11.f);
 DisplayXP = Hero->bReduceMotion ? ActualXP : FMath::FInterpTo(DisplayXP, ActualXP, Delta, 7.f);
 const float HealthFraction = DisplayHealth;
 const float ManaFraction = DisplayMana;
 const float XpFraction = DisplayXP;
 // Keep critical health unmistakable without flashing the entire screen.
 const bool bCriticalHealth = Hero->Health > 0.f && ActualHealth <= 0.25f;
 const float LowHealthPulse = bCriticalHealth && !Hero->bReduceMotion && GetWorld()
     ? 0.5f + 0.5f * FMath::Sin(GetWorld()->GetTimeSeconds() * 4.f) : 0.f;
 // Readable static medallion mark sits beyond the original three-resource orb.
 HudSigil(CX,CY-Radius*1.28f,7.f,
   FLinearColor(0.88f,0.70f,0.44f),0);
 // Static gold bezel ticks outside the resource arcs. No new resource layers.
 if (Radius>=24.f) {
  for (int32 I=0;I<12;++I) {
   const float A=2.f*PI*float(I)/12.f;
   const float DX=FMath::Cos(A), DY=FMath::Sin(A);
   HudLine(CX+DX*Radius*1.02f,CY+DY*Radius*1.02f,
            CX+DX*Radius*1.08f,CY+DY*Radius*1.08f,
            FLinearColor(0.74f,0.54f,0.30f,0.85f),1.2f);
  }
 }
 const float InnerRadius = Radius * 0.69f;
 // Fill by horizontal rows to give the orb a true circular silhouette, not a rectangle.
 for (int32 I = -static_cast<int32>(InnerRadius); I <= static_cast<int32>(InnerRadius); I += 2) {
  const float HalfWidth = FMath::Sqrt(FMath::Max(0.f, InnerRadius * InnerRadius - I * I));
  const bool bFilled = static_cast<float>(I) >= InnerRadius * (1.f - 2.f * HealthFraction);
  HudRect(bFilled ? FLinearColor(0.91f, 0.09f, 0.17f, 0.96f) : FLinearColor(0.16f, 0.04f, 0.09f, 0.88f),
           CX - HalfWidth, CY + I, HalfWidth * 2.f, 2.5f);
 }
 auto DrawArc = [this, CX, CY, HudScale](float ArcRadius, float Fraction, const FLinearColor& Track, const FLinearColor& Fill, float Thickness) {
  const int32 Segments = FMath::Clamp(FMath::RoundToInt(ArcRadius * 0.9f), 48, 96);
  const float Progress = FMath::Clamp(Fraction, 0.f, 1.f);
  for (int32 I = 0; I < Segments; ++I) {
   const float StartFraction = static_cast<float>(I) / Segments;
   const float EndFraction = static_cast<float>(I + 1) / Segments;
   const float A0 = -PI * 0.5f + 2.f * PI * StartFraction;
   const float A1 = -PI * 0.5f + 2.f * PI * EndFraction;
   const FVector2D Start(CX + FMath::Cos(A0) * ArcRadius, CY + FMath::Sin(A0) * ArcRadius);
   const FVector2D End(CX + FMath::Cos(A1) * ArcRadius, CY + FMath::Sin(A1) * ArcRadius);
   Canvas->K2_DrawLine(Start*HudScale, End*HudScale, Thickness*HudScale, Track);
   if (Progress <= StartFraction) continue;
   const float FilledEnd = FMath::Min(Progress, EndFraction);
   const float AFilled = -PI * 0.5f + 2.f * PI * FilledEnd;
   Canvas->K2_DrawLine(Start*HudScale,
       FVector2D(CX + FMath::Cos(AFilled) * ArcRadius, CY + FMath::Sin(AFilled) * ArcRadius)*HudScale,
       Thickness*HudScale, Fill);
  }
 };
 DrawArc(Radius * 0.78f, 1.f, FLinearColor(0.42f, 0.27f, 0.32f), FLinearColor(0.42f, 0.27f, 0.32f), 2.5f);
 if (bCriticalHealth) {
  DrawArc(Radius * 1.055f, 1.f, FLinearColor(0.4f, 0.05f, 0.09f, 0.35f),
          FLinearColor(1.f, 0.10f, 0.16f, 0.35f + LowHealthPulse * 0.45f), 2.5f);
 }
 DrawArc(Radius * 0.85f, ManaFraction, FLinearColor(0.06f, 0.11f, 0.23f), FLinearColor(0.19f, 0.59f, 1.f), 5.f);
 DrawArc(Radius * 0.97f, XpFraction, FLinearColor(0.19f, 0.10f, 0.28f), FLinearColor(0.73f, 0.32f, 1.f), 4.f);
 // Thin green stamina arc stays outside the original red HP / blue mana / purple XP orb.
 const bool bStaminaLow = Hero->Stamina < Hero->DodgeStaminaCost;
 const bool bSprintRecovery = Hero->Stamina < FMath::Clamp(Hero->SprintRestartStamina, 0.f, Hero->MaxStamina);
 DrawArc(Radius * 1.13f, DisplayStamina, FLinearColor(0.06f, 0.17f, 0.10f),
   bStaminaLow ? FLinearColor(1.f, 0.68f, 0.22f) : FLinearColor(0.22f, 0.86f, 0.43f), 3.f);
 if ((bStaminaLow || bSprintRecovery) && !bCompactScreen) {
  HudText(bStaminaLow ? TEXT("LOW STAMINA") : TEXT("SPRINT RECOVERING"),
    FLinearColor(1.f,0.80f,0.40f),
    CX + Radius + 14.f, CY + 15.f, nullptr, 0.82f * LabelScale);
 }
 // Subtle, nonflashing right-hand readout. No extra HUD panels or asset changes.
 if (!bCompactScreen) {
  // Show the actual readied spell, not an ambiguous generic "SPELL".
  // The fourth native spell restores health; no new invented spell schools.
  const int32 WeaponStyleIndex=static_cast<int32>(Hero->GetEquippedWeaponMoveset());
  const FString RightMode = Hero->bRightHandSpellReadied
      ? (Hero->RightSpell == 3 ? FString(TEXT("SPELL 4: HEAL"))
          : FString::Printf(TEXT("SPELL %d"), FMath::Clamp(Hero->RightSpell + 1, 1, 6)))
      : (Hero->GetValidatedEquippedTier(0) > 0
          ? (WeaponStyleIndex==0?FString(TEXT("SWORD")):FString(UTF8_TO_TCHAR(MoonfallOmniattack::WeaponStyle(WeaponStyleIndex).Name)))
          : FString(TEXT("UNARMED")));
  HudText(FString::Printf(TEXT("RIGHT HAND: %s  |  B: choose"), *RightMode),
    FLinearColor(0.79f, 0.88f, 0.98f),
    CX + Radius + 14.f, CY + 42.f, nullptr, 0.73f * LabelScale);
  if (!Hero->bRightHandSpellReadied && Hero->IsSwordFlowForEquippedWeapon() && Hero->CurrentSwordAngle >= 0
      && Hero->CurrentSwordAngle < 4 && Hero->SwordFlowStep >= 1 && Hero->SwordFlowStep <= 4) {
   const auto& Swing=MoonfallOmniattack::Profile(Hero->CurrentSwordAngle);
   HudText(FString::Printf(TEXT("%s | FLOW %d/4"),UTF8_TO_TCHAR(Swing.Name),Hero->SwordFlowStep),
      FLinearColor(0.91f,0.78f,0.49f),CX+Radius+14.f,CY+60.f,nullptr,0.70f*LabelScale);
  }
 }
 const float GlowLeft = GetWorld() ? FMath::Max(0.f, LevelGlowUntil - GetWorld()->GetTimeSeconds()) : 0.f;
 if (GlowLeft > 0.f) {
  const float Intensity = FMath::Clamp(GlowLeft / 1.25f, 0.f, 1.f);
  DrawArc(Radius * 1.055f, 1.f, FLinearColor(0.f,0.f,0.f,0.f),
          FLinearColor(0.85f, 0.48f, 1.f, Intensity), 2.f);
 }
 HudText(FString::Printf(TEXT("%.0f / %.0f HP"), FMath::Max(0.f, Hero->Health), Hero->MaxHealth),
          bCriticalHealth ? FLinearColor(1.f, 0.95f, 0.95f) : FLinearColor::White,
          CX - Radius * 0.39f, CY - Radius * 0.19f, nullptr, 0.88f * LabelScale);
 HudText(FString::Printf(TEXT("LV %d"), Hero->Level), FLinearColor(0.91f,0.80f,1.f),
          CX - Radius * 0.26f, CY + Radius * 0.28f, nullptr, 0.73f * LabelScale);
 if (GlowLeft > 0.f) {
  const float Alpha = FMath::Clamp(GlowLeft / 1.25f, 0.f, 1.f);
  HudText(TEXT("LEVEL UP"), FLinearColor(0.91f, 0.73f, 1.f, Alpha),
           CX + Radius + 14.f, CY - 13.f, nullptr, 0.96f * LabelScale);
 }
 if (!bCompactScreen) {
  const TCHAR* RarityNames[] = { TEXT("COMMON"), TEXT("UNCOMMON"), TEXT("RARE"),
    TEXT("EPIC"), TEXT("EMERALD"), TEXT("LEGENDARY") };
  const TCHAR* LootTraits[] = {TEXT(""),TEXT("Force "),TEXT("Ward "),TEXT("Focus ")};
  // A starter inventory is not evidence that a drop has been generated.
  // Validate the recorded identity rather than clamping invalid metadata.
  const int32 LatestGearCode=MoonfallEquipmentLayout::EncodeFullItem(
      Hero->LastLootSlot,Hero->LastLootAffix,Hero->LastLootRarity,Hero->LastLootTier);
  const auto LatestGear=MoonfallEquipmentLayout::DecodeFullItem(LatestGearCode);
  HudText(FString::Printf(TEXT("Gear W:%d A:%d C:%d"),
   Hero->GetValidatedEquippedTier(0), Hero->GetValidatedEquippedTier(1),
    Hero->GetValidatedEquippedTier(2)),
   FLinearColor(0.85f,0.84f,0.95f), 24.f, HudViewport.Height - 75.f, nullptr, 0.8f);
  const auto* RecipePreview=GetWorld()?GetWorld()->GetAuthGameMode<AMoonfallNorthPreviewGameMode>():nullptr;
  const float RecipeAge=IsValid(RecipePreview)?WorldTime-RecipePreview->LastRecipeDiscoveryAt:-1.f;
  const bool bRecipeNotice=IsValid(RecipePreview)&&FMath::IsFinite(RecipeAge)&&RecipeAge>=0.f&&RecipeAge<=6.f;
  const float GatheringAge=IsValid(RecipePreview)?WorldTime-RecipePreview->LastGatheringAdvancementAt:-1.f;
  const bool bGatheringNotice=!bRecipeNotice&&IsValid(RecipePreview)&&FMath::IsFinite(GatheringAge)&&GatheringAge>=0.f&&GatheringAge<=6.f&&!RecipePreview->LastGatheringAdvancement.IsEmpty();
  if(bGatheringNotice)HudText(RecipePreview->LastGatheringAdvancement,FLinearColor(0.95f,0.84f,0.47f),24.f,HudViewport.Height-55.f,nullptr,0.8f);
  if(bRecipeNotice){
   FString Notice=TEXT("Profession folio recovered");
   if(RecipePreview->LastRecipeDiscoveryRank>0)Notice+=FString::Printf(TEXT(" | Rank %d recipes learned"),RecipePreview->LastRecipeDiscoveryRank);
   if(RecipePreview->LastOrdinaryRecipeGain>0)Notice+=FString::Printf(TEXT(" | +%d formulas"),RecipePreview->LastOrdinaryRecipeGain);
   if(RecipePreview->LastRecipeDiscoveryCount>0)Notice+=FString::Printf(TEXT(" | +%d treasure recipes"),RecipePreview->LastRecipeDiscoveryCount);
   if(RecipePreview->LastDiscoveryProfessionRankGains>0)Notice+=FString::Printf(TEXT(" | +%d ranks (%d professions)"),RecipePreview->LastDiscoveryProfessionRankGains,RecipePreview->LastDiscoveryAdvancedTracks);
   if(RecipePreview->LastDiscoveryMasteries>0)Notice+=FString::Printf(TEXT(" | Masteries +%d"),RecipePreview->LastDiscoveryMasteries);
   HudText(Notice,FLinearColor(0.95f,0.84f,0.47f),24.f,HudViewport.Height-55.f,nullptr,0.8f);
  }
  const auto Collected=MoonfallEquipmentLayout::DecodeFullItem(Hero->LastCollectedEquipmentCode);
  const float PickupAge=WorldTime-Hero->LastCollectedEquipmentAt;
  if(!bRecipeNotice&&!bGatheringNotice&&Collected.IsValid()&&Collected.Slot<MoonfallEquipmentLayout::ActiveSlotCount
      &&FMath::IsFinite(PickupAge)&&PickupAge>=0.f&&PickupAge<=6.f){
   const TCHAR* SlotLabel=MoonfallEquipmentLayout::IsRingSlot(Collected.Slot)?TEXT("Ring"):InventorySlotNames[Collected.Slot];
   // This is the advisor result at pickup, not a change to equipped stats.
   const TCHAR* Gain=Hero->LastCollectedEquipmentGain>0?TEXT(" | Potential upgrade"):TEXT("");
   FString Pickup=FString::Printf(TEXT("Collected: %s %s%s T%d%s"),
       RarityNames[Collected.Rarity],LootTraits[Collected.Trait],SlotLabel,Collected.Tier,Gain);
   if(Hero->LastCollectedRuneFormula>=0)
    Pickup+=FString::Printf(TEXT(" | Recipe #%d"),Hero->LastCollectedRuneFormula+1);
   HudText(Pickup,
       FLinearColor(0.95f,0.84f,0.47f),24.f,HudViewport.Height-55.f,nullptr,0.8f);
  }else if (!bRecipeNotice&&!bGatheringNotice&&LatestGear.IsValid()
      &&LatestGear.Slot<MoonfallEquipmentLayout::ActiveSlotCount) {
   const TCHAR* SlotLabel=MoonfallEquipmentLayout::IsRingSlot(LatestGear.Slot)?TEXT("Ring"):InventorySlotNames[LatestGear.Slot];
   // Latest gear can come from crafting as well as drops. The comparison is
   // a historical tier delta, not live equipment power or an equip action.
   HudText(FString::Printf(TEXT("Latest gear: %s %s%s T%d"),
    RarityNames[LatestGear.Rarity],LootTraits[LatestGear.Trait],SlotLabel,LatestGear.Tier),
    FLinearColor(0.95f,0.84f,0.47f), 24.f, HudViewport.Height - 55.f, nullptr, 0.8f);
  }
 }
 if (!bCompactScreen) HudText(TEXT("ESC  OPTIONS"), FLinearColor(0.73f, 0.70f, 0.83f, 0.85f),
          FMath::Max(16.f, HudViewport.Width - 142.f), HudViewport.Height - 37.f, nullptr, 0.82f);
 // Backpack button shares exact geometry with native mouse routing.
 const auto BagButton=MoonfallCurrencyLayout::ResolveBagButton(Canvas->SizeX,Canvas->SizeY);
 if(BagButton.Valid){
  UFont* BagFont=GEngine?GEngine->GetSmallFont():nullptr;
  if(IsValid(BagFont)){
   const FString BagLabel=FString(TEXT("B: "))+GetBagCurrencyLabel()+TEXT(" | F10");
   float LabelWidth=0.f,LabelHeight=0.f;
   GetTextSize(BagLabel,LabelWidth,LabelHeight,BagFont,1.f);
   if(FMath::IsFinite(LabelWidth)&&FMath::IsFinite(LabelHeight)&&LabelWidth>0.f&&LabelHeight>0.f){
    const float Scale=FMath::Min(0.78f*HudScale,FMath::Min((BagButton.W-12.f*HudScale)/LabelWidth,(BagButton.H-4.f*HudScale)/LabelHeight));
    const FLinearColor Tint=GetBagTint();
    DrawRect(FLinearColor(0.045f,0.055f,0.075f,0.94f),BagButton.X,BagButton.Y,BagButton.W,BagButton.H);
    DrawRect(Tint,BagButton.X,BagButton.Y,BagButton.W,HudScale);
    DrawHoverFrame(BagButton.X,BagButton.Y,BagButton.W,BagButton.H);
    DrawText(BagLabel,Tint,BagButton.X+6.f*HudScale,BagButton.Y+2.f*HudScale,BagFont,Scale);
   }
  }
 }
 // Reuse one controller lookup for every projected damage label this frame.
 const APlayerController* DamageProjectionPC = GetOwningPlayerController();
 int32 VisibleDamageNumbers = 0;
 for (const AMoonfallEnemy* Enemy : NearbyDamageEnemies) {
  if (VisibleDamageNumbers >= 32) break;
  if (!IsValid(Enemy)) continue;
  // Capture position once per target; a rapid combo can draw several labels.
  const FVector EnemyDamageLocation = Enemy->GetActorLocation();
  for (int32 Slot = 0; Slot < AMoonfallEnemy::DamageHistorySize && VisibleDamageNumbers < 32; ++Slot) {
   const AMoonfallEnemy::FRecentDamageHit& Hit = Enemy->DamageHistory[Slot];
   const float Age = WorldTime - Hit.Time;
   if (Age < 0.f || Age > 0.8f || !FMath::IsFinite(Hit.Amount) || Hit.Amount <= 0.f) continue;
   FVector2D Screen;
   // Offset entries so consecutive attacks on the same target remain readable.
   const float HorizontalOffset = static_cast<float>(Slot - 1) * 24.f;
   const FVector WorldTextPosition = EnemyDamageLocation + FVector(0.f, 0.f, 175.f + Age * 65.f);
   if (DamageProjectionPC && DamageProjectionPC->ProjectWorldLocationToScreen(WorldTextPosition, Screen)
       && Screen.X + HorizontalOffset >= 0.f && Screen.X + HorizontalOffset < Canvas->SizeX
       && Screen.Y >= 0.f && Screen.Y < Canvas->SizeY) {
    ++VisibleDamageNumbers;
    const bool bShatter = Hit.bShatter;
    // Lethal hits retain ordinary damage numbers. No KO text overlays the
    // finisher choreography; the combo is communicated through animation.
    const FLinearColor DamageColor = bShatter
      ? FLinearColor(1.f, 0.56f, 0.22f, 1.f - Age / 0.8f)
      : FLinearColor(1.f, 0.84f, 0.2f, 1.f - Age / 0.8f);
    const FString DamageLabel = bShatter
      ? FString::Printf(TEXT("SHATTER -%.0f"), Hit.Amount)
      : FString::Printf(TEXT("-%.0f"), Hit.Amount);
    DrawText(DamageLabel, DamageColor, Screen.X + HorizontalOffset, Screen.Y, nullptr,
      (bShatter ? 1.55f : 1.3f) * Hero->CombatTextScale);
   }
  }
 }
}
