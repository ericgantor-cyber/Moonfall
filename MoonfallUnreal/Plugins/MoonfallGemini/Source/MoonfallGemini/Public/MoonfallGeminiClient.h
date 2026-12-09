#pragma once
#include "CoreMinimal.h"
#include "Async/Future.h"
#include "HAL/ThreadSafeBool.h"
#include "MoonfallGeminiStatus.h"
#include "MoonfallLocalAIProfile.h"

struct MOONFALLGEMINI_API FMoonfallGeminiTurn {
 FString Question;
 FString Reply;
};

struct FMoonfallGeminiResult {
 FString Reply;
 EMoonfallGeminiStatus Status=EMoonfallGeminiStatus::Unavailable;
};

// One native multimodal request per client. A process-wide gate prevents
// cancelled requests from stacking up. Only the fixed local inference service.
class MOONFALLGEMINI_API FMoonfallGeminiClient
{
public:
 ~FMoonfallGeminiClient();
 EMoonfallGeminiStatus GetStatus() const {return Status;}
 bool IsLocalRequest() const {return Pending.IsValid();}
 bool IsVisionRequest() const {return bPendingVision;}
 void Timeout();
 bool Start(const FString& SystemInstruction,const FString& Question,const TArray<FMoonfallGeminiTurn>& History,const TArray<uint8>& SceneJpeg={});
 bool Poll(FString& Reply);
 void Cancel();
 // Pure JSON contracts used by runtime and automation tests.
 static bool BuildLocalPayload(const FString& System,const FString& Question,const TArray<FMoonfallGeminiTurn>& History,FString& Payload,const TArray<uint8>& SceneJpeg={},MoonfallLocalAIProfile::Mode Profile=MoonfallLocalAIProfile::Mode::Balanced);
 static bool ParseLocalReply(const FString& Json,FString& Reply);
private:
 TFuture<FMoonfallGeminiResult> Pending;
 bool bPendingVision=false;
 EMoonfallGeminiStatus Status=EMoonfallGeminiStatus::Ready;
 TSharedPtr<FThreadSafeBool,ESPMode::ThreadSafe> Cancelled;
};
