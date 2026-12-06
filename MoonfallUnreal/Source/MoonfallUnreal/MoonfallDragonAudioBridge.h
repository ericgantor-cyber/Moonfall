#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/World.h"

// Keep the dragon development stack independently buildable until the shared
// audio stack is integrated. Once that header exists, use its validated bank.
#if __has_include("MoonfallSfxSubsystem.h")
#include "MoonfallSfxSubsystem.h"
#define MOONFALL_DRAGON_AUDIO_AVAILABLE 1
#else
#define MOONFALL_DRAGON_AUDIO_AVAILABLE 0
#endif

namespace MoonfallDragonAudio
{
 // Stable IDs follow the authored EDragon order, not spawn order.
 inline int32 FamilyFor(int32 Profile)
 {
  static constexpr int32 Families[]={3,4,3,6,3,0,4,3,5,4,5,3,6,2,3,0,7,5,1,4,6,5,6,0,7,0,4,6,4,3,7,2,1,5,5,4,7,3,7,0,6,3,5,2,4,5};
  return Profile>=0&&Profile<UE_ARRAY_COUNT(Families)?Families[Profile]:-1;
 }
 inline void Emit(AActor* Dragon,FName Cue,int32 Profile=-1,int32 Population=-1)
 {
#if MOONFALL_DRAGON_AUDIO_AVAILABLE
  if(!IsInGameThread()||!IsValid(Dragon)||Dragon->IsActorBeingDestroyed())return;
  if(UWorld* World=Dragon->GetWorld())
   if(auto* Audio=World->GetSubsystem<UMoonfallSfxSubsystem>()){
#if defined(MOONFALL_DRAGON_AUDIO_VARIANTS)
    Audio->EmitDragonVariantEvent(Dragon,Cue,FamilyFor(Profile),Population>=0?Population:Profile);
#else
    Audio->EmitDragonEvent(Dragon,Cue);
#endif
   }
#else
  (void)Dragon;
  (void)Cue;
  (void)Profile;
  (void)Population;
#endif
 }
}
#undef MOONFALL_DRAGON_AUDIO_AVAILABLE
