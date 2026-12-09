#pragma once
#include "CoreMinimal.h"
#include "Interfaces/IHttpRequest.h"

struct FMoonfallLocalDialogueTurn {
 FString Question;
 FString Reply;
};

// Optional local model, one request per voice session. No tools, save writes,
// remote URL configuration, credentials or audio transport.
class FMoonfallLocalDialogueAI
{
public:
 ~FMoonfallLocalDialogueAI();
 static bool Enabled();
 static bool GeminiEnabled();
 bool Start(const FString& CharacterContext,const FString& Question,const TArray<FMoonfallLocalDialogueTurn>& History);
 // Returns true when completed, failed or timed out; empty reply = fallback.
 bool Poll(FString& Reply);
 void Cancel();
private:
 FHttpRequestPtr Request;
 double Started=-1.0;
};
