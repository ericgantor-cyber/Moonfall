#include "MoonfallNorthPreviewGameMode.h"
#include "MoonfallDragonPopulationSubsystem.h"
#include "Engine/World.h"
#include "MoonfallHeroPawn.h"
#include "MoonfallCombatHUD.h"
#include "MoonfallProfessionSave.h"
#include "MoonfallDragonHuntSave.h"
#include "MoonfallProfessionLedger.h"
#include "MoonfallGrottoTreasure.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "TimerManager.h"
#include "Misc/PackageName.h"

AMoonfallNorthPreviewGameMode::AMoonfallNorthPreviewGameMode() {
 DefaultPawnClass=AMoonfallHeroPawn::StaticClass();
 HUDClass=AMoonfallCombatHUD::StaticClass();
 // No spawning in BeginPlay: preview geography only.
}

int32 AMoonfallNorthPreviewGameMode::GetOceanActivity() const {
 const float Now=GetWorld()?GetWorld()->GetTimeSeconds():0.f;
 if (!FMath::IsFinite(Now) || Now<0.f) return 0;
 return MoonfallOceanEvents::Activity(FMath::FloorToInt(FMath::Fmod(Now,180.f)));
}

namespace {
FString ProfessionSlot(int32 Index) { return FString::Printf(TEXT("MoonfallDeepWatersProfessions_%d"),Index); }
}
void AMoonfallNorthPreviewGameMode::StartPlay() {
 bProfessionSaveEnabled=HasAuthority()&&GetWorld()&&GetWorld()->WorldType==EWorldType::Game&&
  UGameplayStatics::GetCurrentLevelName(this,true)==TEXT("DeepWatersPreview");
 if(bProfessionSaveEnabled) LoadProfessions();
 Super::StartPlay();
 if(!bProfessionSaveEnabled) return;
 TArray<AMoonfallGrottoTreasure*> Claimed;
 for(TActorIterator<AMoonfallGrottoTreasure> It(GetWorld());It;++It)
  if(IsValid(*It)&&It->ResourceIndex==-1&&HasGrottoClaim(It->GrottoIndex)) Claimed.Add(*It);
 for(auto* Chest:Claimed) if(IsValid(Chest)) Chest->Destroy();
 GetWorldTimerManager().SetTimer(ProfessionSaveTimer,this,&AMoonfallNorthPreviewGameMode::FlushProfessions,2.f,true);
}
void AMoonfallNorthPreviewGameMode::EndPlay(const EEndPlayReason::Type Reason) {
 if(GetWorld()) {
  GetWorldTimerManager().ClearTimer(ProfessionSaveTimer);
  GetWorldTimerManager().ClearTimer(DragonSaveTimer);
 }
 FlushDragonHunts();
 FlushProfessions();
 Super::EndPlay(Reason);
}
void AMoonfallNorthPreviewGameMode::LoadProfessions() {
 using namespace MoonfallProfessionLedger;
 FSnapshot Best;
 bool bAny=false,bValid=false;
 for(int32 I=0;I<2;++I) {
  const FString Slot=ProfessionSlot(I);
  if(!UGameplayStatics::DoesSaveGameExist(Slot,0)) continue;
  bAny=true;
  const auto* Save=Cast<UMoonfallProfessionSave>(UGameplayStatics::LoadGameFromSlot(Slot,0));
  if(IsValid(Save)&&Save->Version>5) { bProfessionSaveBlocked=true; return; }
  FSnapshot Candidate;
  if(!IsValid(Save)||(Save->Version!=1&&Save->Version!=2&&Save->Version!=3)||Save->Ledger.Num()!=(Save->Version==1?LegacyCount:Save->Version==2?RegionalCount:Count)||Save->Sequence<=0||Save->Sequence%2!=I||
    !Candidate.Decode(Save->Ledger.GetData(),Save->Ledger.Num())) continue;
  if(!bValid||Save->Sequence>ProfessionSequence) { Best=Candidate; ProfessionSequence=Save->Sequence; bValid=true; }
 }
 if(!bValid) { bProfessionSaveBlocked=bAny; return; }
 Gathering=Best.Gathering; Workshop=Best.Workshop; GrottoGear=Best.Gear; IslandJournal=Best.Journal;
 Regions=Best.Regions; Sightings=Best.Sightings; WreckClaims=uint8(Best.Wrecks); CaveClaims=uint8(Best.Caves);
 bProfessionDirty=false;
}
void AMoonfallNorthPreviewGameMode::FlushProfessions() {
 using namespace MoonfallProfessionLedger;
 if(!bProfessionSaveEnabled||bProfessionSaveBlocked||!bProfessionDirty||ProfessionSequence==MAX_int64) return;
 FSnapshot State;
 State.Gathering=Gathering; State.Workshop=Workshop; State.Gear=GrottoGear; State.Journal=IslandJournal;
 State.Regions=Regions; State.Sightings=Sightings; State.Wrecks=WreckClaims; State.Caves=CaveClaims;
 int Values[Count]={}; State.Encode(Values);
 FSnapshot Validation;
 if(!Validation.Decode(Values,Count)) { bProfessionSaveBlocked=true; return; }
 auto* Save=Cast<UMoonfallProfessionSave>(UGameplayStatics::CreateSaveGameObject(UMoonfallProfessionSave::StaticClass()));
 if(!IsValid(Save)) return;
 Save->Sequence=ProfessionSequence+1;
 Save->Ledger.Append(Values,Count);
 if(UGameplayStatics::SaveGameToSlot(Save,ProfessionSlot(int32(Save->Sequence%2)),0)) {
  ProfessionSequence=Save->Sequence; bProfessionDirty=false;
 }
}

namespace {
FString DragonSlot(const FString& Map,int32 Index) {
 return FString::Printf(TEXT("MoonfallDragonHunts_%s_%d"),*Map,Index);
}
}
void AMoonfallNorthPreviewGameMode::EnsureDragonHuntsLoaded() {
 if(bDragonLoadAttempted||!HasAuthority()||!GetWorld())return;
 bDragonLoadAttempted=true;
 // PIE and multiplayer never touch packaged single-player progression.
 if(GetWorld()->WorldType!=EWorldType::Game||GetNetMode()!=NM_Standalone)return;
 const FString CurrentMap=UGameplayStatics::GetCurrentLevelName(this,true);
 if(CurrentMap.IsEmpty()||CurrentMap.Len()>100)return;
 for(TCHAR C:CurrentMap)
  if(!FChar::IsAlnum(C)&&C!=TEXT('_')&&C!=TEXT('-'))return;
 const bool bShared=CurrentMap==TEXT("DragonHuntPreview")||CurrentMap==TEXT("HellforgePreview");
 DragonMapIdentity=bShared?FString(TEXT("DragonExpeditionV1")):CurrentMap;
 bDragonSaveEnabled=true;
 // Return 0 for absent slots, 1 for a valid newest snapshot, -1 for an
 // unreadable collection or a future schema. Never overwrite either case.
 auto Load=[&](const FString& Identity,MoonfallDragonHunts::FLedger& Best,int64& Sequence)->int32 {
  bool bAny=false,bValid=false;
  Sequence=0;
  for(int32 I=0;I<2;++I) {
   const FString Slot=DragonSlot(Identity,I);
   if(!UGameplayStatics::DoesSaveGameExist(Slot,0))continue;
   bAny=true;
   const auto* Save=Cast<UMoonfallDragonHuntSave>(UGameplayStatics::LoadGameFromSlot(Slot,0));
   if(IsValid(Save)&&Save->Version>10)return -1;
   if(!IsValid(Save)||Save->Version<1||Save->Version>10||Save->MapIdentity!=Identity
     ||Save->Sequence<=0||Save->Sequence%2!=I)continue;
   using MoonfallDragonHunts::FMask;
   MoonfallDragonHunts::FLedger Candidate;
   if(Save->Version>=9) {
    if(Save->Discovered64<0||Save->Defeated64<0||Save->Accepted64<0||Save->Reported64<0||Save->Investigated64<0||Save->Crafted64<0)continue;
    Candidate={FMask(Save->Discovered64),FMask(Save->Defeated64),FMask(Save->Accepted64),
     FMask(Save->Reported64),FMask(Save->Investigated64),FMask(Save->Crafted64),Save->Equipped};
   } else {
    if(Save->Discovered<0||Save->Defeated<0||Save->Accepted<0||Save->Reported<0||Save->Investigated<0||Save->Crafted<0)continue;
    Candidate={FMask(Save->Discovered),FMask(Save->Defeated),
     Save->Version>=2?FMask(Save->Accepted):0,Save->Version>=2?FMask(Save->Reported):0,
     Save->Version>=3?FMask(Save->Investigated):0,Save->Version>=4?FMask(Save->Crafted):0,
     Save->Version>=5?Save->Equipped:-1};
   }
   const FMask LegacyMask=Save->Version<6?255ull:Save->Version==6?65535ull:Save->Version==7?16777215ull:Save->Version==8?1073741823ull:Save->Version==9?274877906943ull:MoonfallDragonHunts::AllBits;
   if(!Candidate.Valid()||((Candidate.Discovered|Candidate.Defeated|Candidate.Accepted|Candidate.Reported|Candidate.Investigated|Candidate.Crafted)&~LegacyMask))continue;
   if(!bValid||Save->Sequence>Sequence){Best=Candidate;Sequence=Save->Sequence;bValid=true;}
  }
  return bValid?1:bAny?-1:0;
 };
 MoonfallDragonHunts::FLedger Best;
 const int32 Result=Load(DragonMapIdentity,Best,DragonSaveSequence);
 if(Result<0){bDragonSaveBlocked=true;return;}
 if(Result==0&&bShared) {
  // Only import the old slots before the shared collection exists. Keep
  // their originals untouched. Current territory wins equipment conflicts.
  MoonfallDragonHunts::FLedger Local,Remote;
  int64 OldSequence=0;
  const FString Other=CurrentMap==TEXT("HellforgePreview")?TEXT("DragonHuntPreview"):TEXT("HellforgePreview");
  const int32 A=Load(CurrentMap,Local,OldSequence),B=Load(Other,Remote,OldSequence);
  if(A<0||B<0||!MoonfallDragonHunts::MergeLegacy(Local,Remote)){bDragonSaveBlocked=true;return;}
  Best=Local;
  bDragonSaveDirty=A>0||B>0;
 }
 DragonHunts=Best;
 if(bDragonSaveDirty)FlushDragonHunts();
 GetWorldTimerManager().SetTimer(DragonSaveTimer,this,&AMoonfallNorthPreviewGameMode::FlushDragonHunts,2.f,true);
}
bool AMoonfallNorthPreviewGameMode::DiscoverDragon(int32 Id) {
 EnsureDragonHuntsLoaded();
 if(!HasAuthority()||bDragonSaveBlocked||!DragonHunts.Discover(Id))return false;
 bDragonSaveDirty=true;return true;
}
bool AMoonfallNorthPreviewGameMode::DefeatDragon(int32 Id) {
 EnsureDragonHuntsLoaded();
 if(!HasAuthority()||bDragonSaveBlocked||!DragonHunts.Defeat(Id))return false;
 bDragonSaveDirty=true;
 FlushDragonHunts(); // rare first victory: commit trophy and defeat together
 return true;
}
void AMoonfallNorthPreviewGameMode::FlushDragonHunts() {
 if(!bDragonSaveEnabled||bDragonSaveBlocked||!bDragonSaveDirty||DragonSaveSequence==MAX_int64)return;
 if(!DragonHunts.Valid()){bDragonSaveBlocked=true;return;}
 auto* Save=Cast<UMoonfallDragonHuntSave>(UGameplayStatics::CreateSaveGameObject(UMoonfallDragonHuntSave::StaticClass()));
 if(!IsValid(Save))return;
 Save->MapIdentity=DragonMapIdentity;
 Save->Sequence=DragonSaveSequence+1;
 Save->Discovered64=int64(DragonHunts.Discovered);
 Save->Defeated64=int64(DragonHunts.Defeated);
 Save->Accepted64=int64(DragonHunts.Accepted);
 Save->Reported64=int64(DragonHunts.Reported);
 Save->Investigated64=int64(DragonHunts.Investigated);
 Save->Crafted64=int64(DragonHunts.Crafted);
 Save->Equipped=DragonHunts.Equipped;
 if(UGameplayStatics::SaveGameToSlot(Save,DragonSlot(DragonMapIdentity,int32(Save->Sequence%2)),0)){
  DragonSaveSequence=Save->Sequence;bDragonSaveDirty=false;
 }
}

int32 AMoonfallNorthPreviewGameMode::TalkDragonQuest(int32 Id) {
 EnsureDragonHuntsLoaded();
 if(!HasAuthority()||bDragonSaveBlocked)return -1;
 const int32 Before=DragonHunts.QuestState(Id);
 if(Before==0?DragonHunts.Accept(Id):Before==2?DragonHunts.Report(Id):false) {
  bDragonSaveDirty=true;FlushDragonHunts();
  if(Before==0&&TrackedDragon<0) { FVector Location;FString Label;if(GetDragonObjective(Id,Location,Label))TrackedDragon=Id; }
 }
 if(DragonHunts.QuestState(Id)==3&&TrackedDragon==Id)TrackedDragon=-1;
 return DragonHunts.QuestState(Id);
}

bool AMoonfallNorthPreviewGameMode::InvestigateDragon(int32 Id) {
 EnsureDragonHuntsLoaded();
 if(!HasAuthority()||bDragonSaveBlocked||!DragonHunts.Investigate(Id))return false;
 bDragonSaveDirty=true;FlushDragonHunts();return true;
}

void AMoonfallNorthPreviewGameMode::RegisterDragonObjective(int32 Id,int32 Kind,AActor* Actor) {
 if(!HasAuthority()||!MoonfallDragons::Profile(Id)||Kind<0||Kind>2||!IsValid(Actor)||Actor->GetWorld()!=GetWorld())return;
 DragonObjectives[Id][Kind]=Actor;
}
bool AMoonfallNorthPreviewGameMode::ToggleDragonTracking(int32 Id) {
 if(!HasAuthority()||bDragonSaveBlocked||!MoonfallDragons::Profile(Id))return false;
 if(TrackedDragon==Id){TrackedDragon=-1;return true;}
 if(DragonHunts.QuestState(Id)!=1&&DragonHunts.QuestState(Id)!=2)return false;
 FVector Location;FString Label;
 if(!GetDragonObjective(Id,Location,Label))return false;
 TrackedDragon=Id;return true;
}
bool AMoonfallNorthPreviewGameMode::GetDragonObjective(int32 Id,FVector& Location,FString& Label) const {
 const auto* P=MoonfallDragons::Profile(Id);
 if(!P||bDragonSaveBlocked)return false;
 const int State=DragonHunts.QuestState(Id);
 if(State!=1&&State!=2)return false;
 const auto* Warden=DragonObjectives[Id][0].Get();
 const auto* Clue=DragonObjectives[Id][1].Get();
 const auto* Dragon=DragonObjectives[Id][2].Get();
 const auto Live=[this](const AActor* A){return IsValid(A)&&!A->IsActorBeingDestroyed()&&A->GetWorld()==GetWorld();};
 const int Kind=DragonHunts.Objective(Id,Live(Warden),Live(Clue),Live(Dragon));
 const bool bInvestigate=Kind==1;
 const AActor* Goal=Kind==0?Warden:Kind==1?Clue:Kind==2?Dragon:nullptr;
 if(!IsValid(Goal)||Goal->IsActorBeingDestroyed()||Goal->GetWorld()!=GetWorld())return false;
 Location=Goal->GetActorLocation();
 if(Location.ContainsNaN())return false;
 Label=State==2?FString(TEXT("Return to hunt warden")):bInvestigate?FString(TEXT("Investigate lair")):FString(UTF8_TO_TCHAR(P->Name));
 return true;
}

bool AMoonfallNorthPreviewGameMode::CraftDragonRelic(int32 Id) {
 EnsureDragonHuntsLoaded();
 if(!HasAuthority()||bDragonSaveBlocked||!DragonHunts.Craft(Id))return false;
 bDragonSaveDirty=true;FlushDragonHunts();return true;
}

bool AMoonfallNorthPreviewGameMode::ToggleDragonRelic(int32 Id) {
 EnsureDragonHuntsLoaded();
 if(!HasAuthority()||bDragonSaveBlocked||!DragonHunts.ToggleEquip(Id))return false;
 bDragonSaveDirty=true;FlushDragonHunts();return true;
}

FString AMoonfallNorthPreviewGameMode::GetDragonTravelDestination() const {
 if(!GetWorld()||GetWorld()->WorldType!=EWorldType::Game||GetNetMode()!=NM_Standalone)return FString();
 const FString Map=UGameplayStatics::GetCurrentLevelName(this,true);
 if(Map==TEXT("DragonHuntPreview"))return TEXT("HellforgePreview");
 if(Map==TEXT("HellforgePreview"))return TEXT("DragonHuntPreview");
 return FString();
}
bool AMoonfallNorthPreviewGameMode::TravelDragonTerritory() {
 if(!HasAuthority()||!GetWorld()||GetWorld()->IsPaused())return false;
 EnsureDragonHuntsLoaded();
 if(!bDragonSaveEnabled||bDragonSaveBlocked||DragonMapIdentity!=TEXT("DragonExpeditionV1"))return false;
 const FString Destination=GetDragonTravelDestination();
 if(Destination.IsEmpty())return false;
 const FString Package=FString(TEXT("/Game/NorthernExpanse/Maps/"))+Destination;
 // Missing/uncooked maps must not trigger a destructive level transition.
 if(!FPackageName::DoesPackageExist(Package))return false;
 FlushDragonHunts();
 if(bDragonSaveDirty||bDragonSaveBlocked)return false;
 if(auto* Population=UMoonfallDragonPopulationSubsystem::GetState(GetWorld()))if(!Population->Flush())return false;
 UGameplayStatics::OpenLevel(this,FName(*Package),true);
 return true;
}
