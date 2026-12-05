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
 inline void Emit(AActor* Dragon,FName Cue)
 {
#if MOONFALL_DRAGON_AUDIO_AVAILABLE
  if(!IsInGameThread()||!IsValid(Dragon)||Dragon->IsActorBeingDestroyed())return;
  if(UWorld* World=Dragon->GetWorld())
   if(auto* Audio=World->GetSubsystem<UMoonfallSfxSubsystem>())Audio->EmitDragonEvent(Dragon,Cue);
#else
  (void)Dragon;
  (void)Cue;
#endif
 }
}
#undef MOONFALL_DRAGON_AUDIO_AVAILABLE
