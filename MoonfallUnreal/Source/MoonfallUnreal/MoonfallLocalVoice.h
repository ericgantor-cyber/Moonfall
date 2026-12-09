#pragma once
#include "CoreMinimal.h"

// Game-thread-owned, opt-in Windows speech session. No saved audio. An explicitly activated cloud session may retain one
// bounded recognized utterance in RAM for Gemini; no Google STT. The native menu remains usable.
class FMoonfallLocalVoice
{
public:
 FMoonfallLocalVoice();
 ~FMoonfallLocalVoice();
 FMoonfallLocalVoice(const FMoonfallLocalVoice&)=delete;
 FMoonfallLocalVoice& operator=(const FMoonfallLocalVoice&)=delete;
 bool Start(unsigned Identity=0,int Rate=0,bool bCloudAudio=false);
 void StartTyped(){Stop();bTyped=true;}
 bool IsTyped() const{return bTyped;}
 TArray<uint8> TakeRecognizedAudio();
 void Stop();
 bool IsSpeaking() const;
 // Returns false on backend error. At most one recognized phrase per poll.
 bool Poll(FString& Phrase);
 bool PauseForReply();
 bool Speak(const FString& Reply);
 bool SpeakGenerated(const FString& Reply,TArray<uint8>&& Pcm);
private:
 struct FImpl;
 TUniquePtr<FImpl> Impl;
 bool bTyped=false;
};
