#include "MoonfallDivineCouncil.h"
#include "MoonfallCouncilPolicy.h"
#include "MoonfallVoiceDialoguePolicy.h"
#include "MoonfallWorldNPC.h"
#include "MoonfallHeroPawn.h"
#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
using namespace MoonfallCouncil;
AMoonfallDivineCouncil::AMoonfallDivineCouncil(){
 PrimaryActorTick.bCanEverTick=false;
 SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
 CouncilText=CreateDefaultSubobject<UTextRenderComponent>(TEXT("CouncilText"));
 CouncilText->SetupAttachment(GetRootComponent());
 CouncilText->SetRelativeLocation(FVector(0,300,220));
 CouncilText->SetRelativeRotation(FRotator(0,-90,0));
 CouncilText->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);
 CouncilText->SetWorldSize(22.f);
 CouncilText->SetTextRenderColor(FColor(236,217,180));
 CouncilText->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 CouncilText->SetGenerateOverlapEvents(false);
 CouncilText->SetCanEverAffectNavigation(false);
 CouncilText->SetText(FText::FromString(TEXT("DIVINE COUNCIL")));
}
void AMoonfallDivineCouncil::BeginPlay(){
 Super::BeginPlay();
 if(!HasAuthority()||GetNetMode()!=NM_Standalone||!GetWorld())return;
 Participants.SetNum(4);
 const FVector Local[]={FVector(-430,-180,60),FVector(430,-180,60),FVector(-430,180,60),FVector(430,180,60)};
 for(int I=0;I<4;++I){
  const FVector Pos=GetActorTransform().TransformPosition(Local[I]);
  if(Pos.ContainsNaN()||Pos.SizeSquared()>=1.0e14)continue;
  const FTransform T(GetActorRotation(),Pos);
  auto* NPC=GetWorld()->SpawnActorDeferred<AMoonfallWorldNPC>(AMoonfallWorldNPC::StaticClass(),T,this,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
  if(!IsValid(NPC))continue;
  NPC->DisplayName=FText::FromString(FString::Printf(TEXT("%s | Divine Family"),UTF8_TO_TCHAR(Name(static_cast<God>(I+1)))));
  NPC->Greeting=FText::FromString(TEXT("The Council is listening."));
  NPC->SocialRole=FName(TEXT("DivineCouncil"));
  NPC->bEssentialQuestGiver=true;
  NPC->bAmbientVisitor=true;
  NPC->bUsePersonalityRoutines=false;
  NPC->bAllowLocalScoutGuidance=false;
  NPC->InteractRange=350.f;
  NPC->Tags.AddUnique(FName(TEXT("MoonfallDivineCouncil")));
  NPC->FinishSpawning(T);
  if(IsValid(NPC)&&!NPC->IsActorBeingDestroyed())Participants[I]=NPC;
 }
 if(GetWorld()&&!IsActorBeingDestroyed())GetWorldTimerManager().SetTimer(CouncilTimer,this,&AMoonfallDivineCouncil::AdvanceCouncil,12.f,true,2.f);
}
void AMoonfallDivineCouncil::EndPlay(const EEndPlayReason::Type Reason){
 if(GetWorld())GetWorldTimerManager().ClearTimer(CouncilTimer);
 for(const auto& Entry:Participants)if(auto* NPC=Entry.Get();IsValid(NPC)&&!NPC->IsActorBeingDestroyed())NPC->Destroy();
 Participants.Reset();
 Super::EndPlay(Reason);
}
int32 AMoonfallDivineCouncil::GetRelationship(int32 First,int32 Second) const{
 const int I=PairIndex(static_cast<God>(First),static_cast<God>(Second));
 const auto* Hero=Cast<AMoonfallHeroPawn>(UGameplayStatics::GetPlayerPawn(this,0));
 return I<0||!IsValid(Hero)||Hero->IsActorBeingDestroyed()||Hero->GetWorld()!=GetWorld()?0:UnpackFamily(Hero->GetDivineFamilyRecord(I)).Standing;
}
FText AMoonfallDivineCouncil::GetPersonalBond(int32 First,int32 Second) const{
 const int I=PairIndex(static_cast<God>(First),static_cast<God>(Second));
 if(I<0)return FText::GetEmpty();
 const auto* Hero=Cast<AMoonfallHeroPawn>(UGameplayStatics::GetPlayerPawn(this,0));
 if(!IsValid(Hero)||Hero->IsActorBeingDestroyed()||Hero->GetWorld()!=GetWorld()||!Hero->IsCompanionPartyRestoreReady())return FText::FromString(TEXT("Family"));
 const int History=Hero->GetDivineDefeatHistory();
 if(!ValidDefeatHistory(History))return FText::FromString(TEXT("Family"));
 return FText::FromString(UTF8_TO_TCHAR(FamilyName(BondFor(UnpackFamily(Hero->GetDivineFamilyRecord(I)),!Available(Pairs[I],History)))));
}
void AMoonfallDivineCouncil::AdvanceCouncil(){
 if(!HasAuthority()||GetNetMode()!=NM_Standalone||!GetWorld()||GetWorld()->IsPaused()||IsActorBeingDestroyed())return;
 auto* Hero=Cast<AMoonfallHeroPawn>(UGameplayStatics::GetPlayerPawn(this,0));
 if(!IsValid(Hero)||Hero->IsActorBeingDestroyed()||Hero->GetWorld()!=GetWorld()||!Hero->IsPlayerControlled()
    ||!FMath::IsFinite(Hero->Health)||Hero->Health<=0.f||!Hero->IsCompanionPartyRestoreReady())return;
 const int History=Hero->GetDivineDefeatHistory();
 if(!ValidDefeatHistory(History))return;
 for(int I=0;I<Participants.Num();++I)if(auto* NPC=Participants[I].Get();IsValid(NPC)){
  const bool bAlive=!HasDefeat(History,static_cast<God>(I+1));
  NPC->SetActorHiddenInGame(!bAlive);NPC->SetActorEnableCollision(bAlive);
 }
 // Kinship and trust survive death; unavailable relatives are mourned, never scheduled.
 const int CursorValue=Hero->GetDivineCouncilCursor();
 if(!ValidCouncilCursor(CursorValue))return;
 const auto Cursor=UnpackCursor(CursorValue);
 const bool bNewLoss=HasNewCouncilLoss(Cursor,History);
 int AvailableMask=0;
 for(int Candidate=0;Candidate<6;++Candidate){
  const auto P=Pairs[Candidate];
  if(Available(P,History)&&Participants.IsValidIndex(static_cast<int>(P.A)-1)&&Participants.IsValidIndex(static_cast<int>(P.B)-1)
     &&IsValid(Participants[static_cast<int>(P.A)-1].Get())&&IsValid(Participants[static_cast<int>(P.B)-1].Get())
     &&!Participants[static_cast<int>(P.A)-1]->IsActorBeingDestroyed()&&!Participants[static_cast<int>(P.B)-1]->IsActorBeingDestroyed())AvailableMask|=1<<Candidate;
 }
 const auto Turn=SelectCouncilTurn(Cursor,AvailableMask,History);
 const int Index=Turn.PairId;
 const int Round=Turn.Round;
 if(Index<0){CurrentExchange=FText::FromString(History?TEXT("The family mourns in silence."):TEXT("The Council is silent."));CurrentStanding=FText::GetEmpty();}
 else{
  const Pair P=Pairs[Index];const Topic T=bNewLoss&&History?Topic::Remembrance:Agenda(Round,Index,History,Hero->GetMoralityAlignment());
  const FamilyState BeforeState=UnpackFamily(Hero->GetDivineFamilyRecord(Index));
  const FamilyBond Before=BondFor(BeforeState,false);
  const auto BeforeMemory=UnpackMemory(Hero->GetDivineFamilyMemory(Index));
  const FamilyEvent Event=RememberedEvent(BeforeState,BeforeMemory,T,Round,Index,bNewLoss&&History!=0);
  PoliticalContext Pressure;
  for(God Third:{God::Z,God::Nyra,God::Morvella,God::Dom}){
   if(!KnowsGod(P.A,Third)||!KnowsGod(P.B,Third)||HasDefeat(History,Third))continue;
   const int A=PairIndex(P.A,Third),B=PairIndex(P.B,Third);
   const auto Candidate=AssessPoliticalPressure(P,Third,History,
    UnpackFamily(Hero->GetDivineFamilyRecord(A)),UnpackMemory(Hero->GetDivineFamilyMemory(A)),
    UnpackFamily(Hero->GetDivineFamilyRecord(B)),UnpackMemory(Hero->GetDivineFamilyMemory(B)),T,Event);
   Pressure=StrongerPressure(Pressure,Candidate);
  }
  const auto AfterMemory=ApplyPoliticalMemory(RememberEvent(BeforeMemory,Event),Pressure.Pressure);
  const FamilyState AfterState=ApplyPoliticalPressure(ResolveFamilyEvent(BeforeState,T,Event),Pressure.Pressure);
  if(!Hero->SetDivineFamilyRecord(this,Index,PackFamily(AfterState),PackMemory(AfterMemory),CursorValue,PackCursor(Turn.Next)))return;
  const FamilyBond After=BondFor(AfterState,false);
  // The actual event must be spoken instead of being hidden by a bond change.
  const char* EventLine=Event==FamilyEvent::Grief?Opening(P.A,Topic::Remembrance):EventOpening(P.A,Event);
  const char* EventResponse=Event==FamilyEvent::Grief?Reply(P.B,Topic::Remembrance):EventReply(P.B,Event);
  const char* PersonalOpening=EventLine[0]?EventLine:FamilyOpening(Before,After);
  const char* PersonalReply=EventResponse[0]?EventResponse:FamilyReply(Before,After);
  CurrentStanding=FText::FromString(FString::Printf(TEXT("%s / %s: %s"),UTF8_TO_TCHAR(Name(P.A)),UTF8_TO_TCHAR(Name(P.B)),UTF8_TO_TCHAR(Standing(AfterState.Standing))));
  CurrentExchange=FText::FromString(FString::Printf(TEXT("%s: %s\n%s: %s"),UTF8_TO_TCHAR(Name(P.A)),UTF8_TO_TCHAR(PersonalOpening[0]?PersonalOpening:Opening(P.A,T)),UTF8_TO_TCHAR(Name(P.B)),UTF8_TO_TCHAR(PersonalReply[0]?PersonalReply:Reply(P.B,T))));
  CurrentStanding=FText::FromString(CurrentStanding.ToString()+TEXT(" | ")+GetPersonalBond(static_cast<int>(P.A),static_cast<int>(P.B)).ToString());
  if(Pressure.Pressure!=PoliticalPressure::None){
   const God First=Pressure.Pressure==PoliticalPressure::SharedAlliance||Pressure.Reverse?P.A:P.B;
   const God Second=First==P.A?P.B:P.A;
   CurrentExchange=FText::FromString(FString::Printf(TEXT("%s: %s\n%s: %s\nRegarding %s"),UTF8_TO_TCHAR(Name(First)),
    UTF8_TO_TCHAR(PressureOpening(Pressure.Pressure)),UTF8_TO_TCHAR(Name(Second)),
    UTF8_TO_TCHAR(PressureReply(Pressure.Pressure)),UTF8_TO_TCHAR(Name(Pressure.Third))));
   CurrentStanding=FText::FromString(CurrentStanding.ToString()+TEXT(" | ")+UTF8_TO_TCHAR(PressureName(Pressure.Pressure)));
  }
  if(EventName(Event)[0])CurrentStanding=FText::FromString(CurrentStanding.ToString()+TEXT(" | ")+UTF8_TO_TCHAR(EventName(Event)));
  if(MemorySummary(AfterMemory)[0])CurrentStanding=FText::FromString(CurrentStanding.ToString()+TEXT(" | ")+UTF8_TO_TCHAR(MemorySummary(AfterMemory)));
  // The cursor was committed atomically with this exchange.
 }
 if(IsValid(CouncilText))CouncilText->SetText(FText::FromString(FString(TEXT("DIVINE COUNCIL\n"))+CurrentExchange.ToString()+TEXT("\n")+CurrentStanding.ToString()));
}
int32 AMoonfallDivineCouncil::GetVoiceGod(const AMoonfallWorldNPC* Participant,const AMoonfallHeroPawn* Hero) const{
 if(!IsValid(Participant)||!IsValid(Hero)||!GetWorld()||IsActorBeingDestroyed()
    ||Participant->IsActorBeingDestroyed()||Hero->IsActorBeingDestroyed()
    ||Participant->GetOwner()!=this||Participant->GetWorld()!=GetWorld()||Hero->GetWorld()!=GetWorld()
    ||!HasAuthority()||UGameplayStatics::GetPlayerPawn(this,0)!=Hero
    ||!Hero->IsCompanionPartyRestoreReady()||Participant->IsHidden())return 0;
 const int History=Hero->GetDivineDefeatHistory();
 if(!ValidDefeatHistory(History))return 0;
 for(int I=0;I<4&&I<Participants.Num();++I)
  if(Participants[I].Get()==Participant&&!HasDefeat(History,static_cast<God>(I+1)))return I+1;
 return 0;
}
FString AMoonfallDivineCouncil::GetVoiceLore(const AMoonfallWorldNPC* Participant,const AMoonfallHeroPawn* Hero) const{
 const int Id=GetVoiceGod(Participant,Hero);
 if(!Id)return FString();
 const auto Speaker=static_cast<God>(Id);
 const int History=Hero->GetDivineDefeatHistory();
 FString Lore=UTF8_TO_TCHAR(MoonfallVoiceDialogue::DivineStyle(Id));
 Lore+=TEXT(" The four gods are relatives. ");
 for(God Other:{God::Z,God::Nyra,God::Morvella,God::Dom})if(Other!=Speaker){
  const auto* Loss=DefeatReaction(Speaker,Other,History);
  Lore+=FString::Printf(TEXT("%s %s. "),UTF8_TO_TCHAR(Loss[0]?Loss:RecognitionLine(Speaker,Other)),
      *GetPersonalBond(Id,static_cast<int>(Other)).ToString());
 }
 // Do not include undiscovered testimony, encounter rewards, or hidden lore.
 return Lore.Left(650);
}
FString AMoonfallDivineCouncil::AnswerVoiceLore(const AMoonfallWorldNPC* Participant,const AMoonfallHeroPawn* Hero,MoonfallVoiceDialogue::FDivineQuestion Question,bool bDetail) const{
 const int Id=GetVoiceGod(Participant,Hero);
 if(!Id||!Participant->CanHeroInteract(Hero))return FString();
 using MoonfallVoiceDialogue::EDivineQuestion;
 const God Speaker=static_cast<God>(Id);
 const int History=Hero->GetDivineDefeatHistory();
 if(Question.Kind==EDivineQuestion::Identity||(Question.Kind==EDivineQuestion::Relative&&Question.Relative==Id)){
  switch(Speaker){
   case God::Z:return TEXT("I am Z, the Void Reaper. Speak your terms.");
   case God::Nyra:return TEXT("I am Nyra, the Eclipse Queen. Let us begin.");
   case God::Morvella:return TEXT("I am Morvella, the Crimson Reaper. Every deed has a consequence.");
   case God::Dom:return TEXT("I am Dom, the Hell King. A hearing is not surrender.");
   default:return FString();
  }
 }
 if(Question.Kind==EDivineQuestion::Relative){
  const God Other=static_cast<God>(Question.Relative);
  if(!KnowsGod(Speaker,Other))return FString();
  const auto* Loss=DefeatReaction(Speaker,Other,History);
  FString Line=UTF8_TO_TCHAR(Loss[0]?Loss:RecognitionLine(Speaker,Other));
  if(bDetail||!Loss[0]){
   Line+=FString::Printf(TEXT(" Our family bond is %s. Our standing is %s."),
       *GetPersonalBond(Id,Question.Relative).ToString(),UTF8_TO_TCHAR(Standing(GetRelationship(Id,Question.Relative))));
  }
  return Line.Left(512);
 }
 if(Question.Kind==EDivineQuestion::Loss){
  FString Line;
  for(God Other:{God::Z,God::Nyra,God::Morvella,God::Dom}){
   const auto* Loss=DefeatReaction(Speaker,Other,History);
   if(Loss[0]){if(!Line.IsEmpty())Line+=TEXT(" ");Line+=UTF8_TO_TCHAR(Loss);}
  }
  return Line.IsEmpty()?TEXT("None of my divine relatives have fallen."):Line.Left(512);
 }
 if(Question.Kind==EDivineQuestion::Family){
  FString Line=TEXT("We are a family, even when we disagree.");
  if(bDetail)for(God Other:{God::Z,God::Nyra,God::Morvella,God::Dom})if(Other!=Speaker){
   Line+=FString::Printf(TEXT(" %s: %s."),UTF8_TO_TCHAR(Name(Other)),*GetPersonalBond(Id,static_cast<int>(Other)).ToString());
  }
  return Line;
 }
 if(Question.Kind==EDivineQuestion::Council)
  return TEXT("This council is where my family meets to discuss our differences. Our words do not bind your choices.");
 return FString();
}
FText AMoonfallDivineCouncil::TalkToGod(const AMoonfallWorldNPC* Participant,AMoonfallHeroPawn* Hero) const{
 if(!IsValid(Participant)||Participant->IsActorBeingDestroyed()||!IsValid(Hero)||Hero->IsActorBeingDestroyed()||Participant->GetOwner()!=this||Hero->GetWorld()!=GetWorld()||IsActorBeingDestroyed())return FText::GetEmpty();
 int I=-1;for(int J=0;J<Participants.Num();++J)if(Participants[J].Get()==Participant){I=J;break;}
 if(I<0||I>=4||!GetWorld()||!HasAuthority()||!Participant->CanHeroInteract(Hero))return FText::GetEmpty();
 const God Speaker=static_cast<God>(I+1);const int History=Hero->GetDivineDefeatHistory();
 if(!Hero->IsCompanionPartyRestoreReady()||UGameplayStatics::GetPlayerPawn(this,0)!=Hero||!ValidDefeatHistory(History)||HasDefeat(History,Speaker))return FText::GetEmpty();
 FString Line;
 for(God Other:{God::Z,God::Nyra,God::Morvella,God::Dom}){
  const char* Reaction=DefeatReaction(Speaker,Other,History);
  if(Reaction[0]){Line=UTF8_TO_TCHAR(Reaction);break;}
 }
 if(Line.IsEmpty())Line=TEXT("We are a family, even when we disagree.");
 const int BeforeTestimony=Hero->GetDivineTestimonyMask();
 if(ValidTestimonyMask(BeforeTestimony)){
  const int NextTestimony=HearTestimony(BeforeTestimony,Speaker,History);
  if(NextTestimony!=BeforeTestimony)Hero->RecordDivineTestimony(this,static_cast<int32>(Speaker));
  const int Heard=Hero->GetDivineTestimonyMask();
  // Previously discovered testimony stays readable, without another write.
  if(Heard&GodBit(Speaker))Line+=FString(TEXT("\nTHE SEALED CHRONICLE\n"))+UTF8_TO_TCHAR(SealedTestimony(Speaker));
  if(TestimonySummary(Heard,History)[0])
   Line+=FString::Printf(TEXT("\nAccounts heard: %d / 4. %s"),TestimonyCount(Heard),UTF8_TO_TCHAR(TestimonySummary(Heard,History)));
 }
 for(God Other:{God::Z,God::Nyra,God::Morvella,God::Dom})if(Other!=Speaker){
  Line+=FString::Printf(TEXT("\n%s: %s | %s"),UTF8_TO_TCHAR(Name(Other)),UTF8_TO_TCHAR(Standing(GetRelationship(I+1,static_cast<int>(Other)))),*GetPersonalBond(I+1,static_cast<int>(Other)).ToString());
  const auto Memory=UnpackMemory(Hero->GetDivineFamilyMemory(PairIndex(Speaker,Other)));
  if(MemorySummary(Memory)[0])Line+=FString(TEXT(" | "))+UTF8_TO_TCHAR(MemorySummary(Memory));
 }
 return FText::FromString(Line);
}
