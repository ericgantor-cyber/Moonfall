#pragma once
#include "CoreMinimal.h"
#include "MoonfallGeminiClient.h"

using FMoonfallLocalDialogueTurn=FMoonfallGeminiTurn;

// Gameplay-facing adapter. Gemini is the default; native topics and local
// speech remain independent of network access or credential availability.
class FMoonfallLocalDialogueAI
{
public:
 ~FMoonfallLocalDialogueAI();
 static bool Enabled();
 EMoonfallGeminiStatus GetStatus() const {return Client.GetStatus();}
 bool Start(const FString& CharacterContext,const FString& Question,const TArray<FMoonfallLocalDialogueTurn>& History,const TArray<uint8>& AudioWav,const TArray<uint8>& SceneJpeg);
 bool Poll(FString& Reply);
 void Cancel();
private:
 FMoonfallGeminiClient Client;
 double Started=-1.0;
};
