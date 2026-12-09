#pragma once
#include "CoreMinimal.h"

// Game-thread-owned, opt-in Windows speech session. Local recognition and speech only.
class FMoonfallLocalVoice
{
public:
 FMoonfallLocalVoice();
 ~FMoonfallLocalVoice();
 FMoonfallLocalVoice(const FMoonfallLocalVoice&)=delete;
 FMoonfallLocalVoice& operator=(const FMoonfallLocalVoice&)=delete;
 bool Start(unsigned Identity=0,int Rate=0);
 void StartTyped(){Stop();bTyped=true;}
 bool IsTyped() const{return bTyped;}
 void Stop();
 bool IsSpeaking() const;
 // Returns false on backend error. At most one recognized phrase per poll.
 bool Poll(FString& Phrase);
 bool PauseForReply();
 bool Speak(const FString& Reply);
private:
 struct FImpl;
 TUniquePtr<FImpl> Impl;
 bool bTyped=false;
};
