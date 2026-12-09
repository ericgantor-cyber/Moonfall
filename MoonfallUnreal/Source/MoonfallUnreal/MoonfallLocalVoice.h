#pragma once
#include "CoreMinimal.h"

// Game-thread-owned, opt-in Windows speech session. No saved audio. Configured Google STT sends bounded utterances through
// an authenticated loopback bridge; SAPI is the unconfigured fallback.
class FMoonfallLocalVoice
{
public:
 FMoonfallLocalVoice();
 ~FMoonfallLocalVoice();
 FMoonfallLocalVoice(const FMoonfallLocalVoice&)=delete;
 FMoonfallLocalVoice& operator=(const FMoonfallLocalVoice&)=delete;
 bool Start(unsigned Identity=0,int Rate=0);
 void Stop();
 bool IsSpeaking() const;
 bool IsTranscribing() const;
 // Returns false on backend error. At most one recognized phrase per poll.
 bool Poll(FString& Phrase);
 bool PauseForReply();
 bool Speak(const FString& Reply);
private:
 struct FImpl;
 TUniquePtr<FImpl> Impl;
};
