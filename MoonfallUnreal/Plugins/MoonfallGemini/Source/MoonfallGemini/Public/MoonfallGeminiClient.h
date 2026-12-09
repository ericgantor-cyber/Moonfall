#pragma once
#include "CoreMinimal.h"
#include "Async/Future.h"
#include "HAL/ThreadSafeBool.h"
#include "MoonfallGeminiStatus.h"
#include "MoonfallGeminiIntelligence.h"

struct MOONFALLGEMINI_API FMoonfallGeminiTurn {
 FString Question;
 FString Reply;
};

struct FMoonfallGeminiResult {
 FString Reply;
 EMoonfallGeminiStatus Status=EMoonfallGeminiStatus::Unavailable;
 TArray<uint8> AudioPcm;
 unsigned HttpCode=0;
};

// One native multimodal request per client. A process-wide gate prevents
// cancelled requests from stacking up. No Google STT or external bridge.
class MOONFALLGEMINI_API FMoonfallGeminiClient
{
public:
 ~FMoonfallGeminiClient();
 static bool HasCredential();
 static bool IsCredentialFormatValid(const FString& Key);
 static bool SavePersonalCredential(const FString& Key);
 static bool RemovePersonalCredential();
 EMoonfallGeminiStatus GetStatus() const {return Status;}
 bool IsLocalRequest() const {return bPendingLocal;}
 bool IsVisionRequest() const {return bPendingVision;}
 void Timeout();
 void SpeechTimeout();
 bool Start(const FString& SystemInstruction,const FString& Question,const TArray<FMoonfallGeminiTurn>& History,const TArray<uint8>& AudioWav={},const TArray<uint8>& SceneJpeg={},bool bDivine=false,bool bLocalOnly=false);
 bool Poll(FString& Reply);
 bool StartSpeech(const FString& Reply,unsigned VoiceIdentity,int Mood);
 bool PollSpeech(TArray<uint8>& Pcm);
 static bool BuildSpeechPayload(const FString& Reply,unsigned VoiceIdentity,int Mood,FString& Payload);
 static bool ParseSpeech(const FString& Json,TArray<uint8>& Pcm);
 void Cancel();
 // Pure JSON contracts used by runtime and automation tests.
 static bool BuildPayload(const FString& SystemInstruction,const FString& Question,const TArray<FMoonfallGeminiTurn>& History,FString& Payload,const TArray<uint8>& AudioWav={},const TArray<uint8>& SceneJpeg={},bool bDivine=false,bool bForceFast=false);
 static bool BuildLocalPayload(const FString& System,const FString& Question,const TArray<FMoonfallGeminiTurn>& History,FString& Payload,const TArray<uint8>& SceneJpeg={});
 static bool ParseLocalReply(const FString& Json,FString& Reply);
 static bool ParseReply(const FString& Json,FString& Reply);
private:
 TFuture<FMoonfallGeminiResult> Pending;
 bool bSpeechEntitled=false,bPendingAdvanced=false,bPendingLocal=false,bPendingVision=false;
 EMoonfallGeminiStatus Status=EMoonfallGeminiStatus::Ready;
 TSharedPtr<FThreadSafeBool,ESPMode::ThreadSafe> Cancelled;
};
