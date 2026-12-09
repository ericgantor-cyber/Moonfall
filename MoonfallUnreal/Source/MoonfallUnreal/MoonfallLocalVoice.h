#pragma once
#include "CoreMinimal.h"

// Game-thread-owned, opt-in Windows speech session. No saved audio, external
// process, network transport, or credentials. The native menu remains usable.
class FMoonfallLocalVoice
{
public:
 FMoonfallLocalVoice();
 ~FMoonfallLocalVoice();
 FMoonfallLocalVoice(const FMoonfallLocalVoice&)=delete;
 FMoonfallLocalVoice& operator=(const FMoonfallLocalVoice&)=delete;
 bool Start();
 void Stop();
 bool IsSpeaking() const;
 // Returns false on backend error. At most one recognized phrase per poll.
 bool Poll(FString& Phrase);
 bool Speak(const FString& Reply);
private:
 struct FImpl;
 TUniquePtr<FImpl> Impl;
};
