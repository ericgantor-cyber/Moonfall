#pragma once
#include "CoreMinimal.h"
#include "Interfaces/IHttpRequest.h"

// Optional local model, one request per voice session. No tools, save writes,
// remote URL configuration, credentials or audio transport.
class FMoonfallLocalDialogueAI
{
public:
 ~FMoonfallLocalDialogueAI();
 static bool Enabled();
 bool Start(const FString& CharacterContext,const FString& Question);
 // Returns true when completed, failed or timed out; empty reply = fallback.
 bool Poll(FString& Reply);
 void Cancel();
private:
 FHttpRequestPtr Request;
 double Started=-1.0;
};
