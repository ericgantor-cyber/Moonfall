#pragma once
#include "CoreMinimal.h"
#include "Async/Future.h"
#include "HAL/ThreadSafeBool.h"
#include "MoonfallGeminiStatus.h"

struct MOONFALLGEMINI_API FMoonfallGeminiTurn {
 FString Question;
 FString Reply;
};

struct FMoonfallGeminiResult {
 FString Reply;
 EMoonfallGeminiStatus Status=EMoonfallGeminiStatus::Unavailable;
};

// One native text-only request per client. A process-wide gate prevents
// cancelled requests from stacking up. No Google STT or external bridge.
class MOONFALLGEMINI_API FMoonfallGeminiClient
{
public:
 ~FMoonfallGeminiClient();
 static bool HasCredential();
 EMoonfallGeminiStatus GetStatus() const {return Status;}
 void Timeout();
 bool Start(const FString& SystemInstruction,const FString& Question,const TArray<FMoonfallGeminiTurn>& History,const TArray<uint8>& AudioWav={},const TArray<uint8>& SceneJpeg={});
 bool Poll(FString& Reply);
 void Cancel();
 // Pure JSON contracts used by runtime and automation tests.
 static bool BuildPayload(const FString& SystemInstruction,const FString& Question,const TArray<FMoonfallGeminiTurn>& History,FString& Payload,const TArray<uint8>& AudioWav={},const TArray<uint8>& SceneJpeg={});
 static bool ParseReply(const FString& Json,FString& Reply);
private:
 TFuture<FMoonfallGeminiResult> Pending;
 EMoonfallGeminiStatus Status=EMoonfallGeminiStatus::Ready;
 TSharedPtr<FThreadSafeBool,ESPMode::ThreadSafe> Cancelled;
};
