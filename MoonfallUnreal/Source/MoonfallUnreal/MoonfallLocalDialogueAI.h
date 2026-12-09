#pragma once
#include "CoreMinimal.h"
#include "MoonfallGeminiClient.h"

using FMoonfallLocalDialogueTurn=FMoonfallGeminiTurn;

// Gameplay-facing adapter. Keyless local inference is the default; native topics and local
// speech remain independent of network access or credential availability.
class FMoonfallLocalDialogueAI
{
public:
 ~FMoonfallLocalDialogueAI();
 static bool Enabled();
 EMoonfallGeminiStatus GetStatus() const {return Client.GetStatus();}
 bool Start(const FString& CharacterContext,const FString& Question,const TArray<FMoonfallLocalDialogueTurn>& History,const TArray<uint8>& AudioWav,const TArray<uint8>& SceneJpeg,unsigned VoiceIdentity,int Mood,bool bAllowSpeech=true,bool bDivine=false,bool bLocalOnly=false);
 bool Poll(FString& Reply);
 TArray<uint8> TakeSpeech(){return MoveTemp(SpeechPcm);}
 bool IsSynthesizing() const{return bSynthesizing;}
 bool IsLocalRequest() const{return Client.IsLocalRequest();}
 bool IsVisionRequest() const{return Client.IsVisionRequest();}
 const FString& GetPendingCaption() const{return PendingReply;}
 void Cancel();
private:
 FMoonfallGeminiClient Client;
 double Started=-1.0;
 bool bSynthesizing=false,bSpeak=true;
 unsigned Identity=0;
 int VoiceMood=0;
 FString PendingReply;
 TArray<uint8> SpeechPcm;
};
