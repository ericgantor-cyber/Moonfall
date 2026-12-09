#include "MoonfallLocalVoice.h"
#include "MoonfallVoiceDialoguePolicy.h"
#include "MoonfallGeminiMedia.h"
#include "HAL/PlatformTime.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#include "Windows/AllowWindowsPlatformTypes.h"
THIRD_PARTY_INCLUDES_START
#include <sapi.h>
#include <mmsystem.h>
THIRD_PARTY_INCLUDES_END

namespace {
 template<typename T> void ReleaseSpeech(T*& Ptr){if(Ptr){Ptr->Release();Ptr=nullptr;}}
 template<typename T> bool CreateSpeech(REFCLSID Cls,T*& Out){
  return SUCCEEDED(CoCreateInstance(Cls,nullptr,CLSCTX_INPROC_SERVER,
      __uuidof(T),reinterpret_cast<void**>(&Out)));
 }
 // Only recognition-object events are subscribed to; still release any
 // unexpected allocated event data using the documented SAPI ownership rules.
 void ClearSpeechEvent(SPEVENT& E){
  if(E.lParam){
   if(E.elParamType==SPET_LPARAM_IS_OBJECT||E.elParamType==SPET_LPARAM_IS_TOKEN)
    reinterpret_cast<IUnknown*>(E.lParam)->Release();
   else if(E.elParamType==SPET_LPARAM_IS_POINTER||E.elParamType==SPET_LPARAM_IS_STRING)
    CoTaskMemFree(reinterpret_cast<void*>(E.lParam));
  }
  E={};
 }
}
struct FMoonfallLocalVoice::FImpl
{
 ISpRecognizer* Recognizer=nullptr;
 ISpRecoContext* Context=nullptr;
 ISpRecoGrammar* Grammar=nullptr;
 ISpVoice* Voice=nullptr;
 bool bComOwned=false,bSpeaking=false,bWaitingForReply=false,bRetainAudio=false;
 TArray<uint8> RecognizedWav;
 HWAVEOUT Output=nullptr;
 WAVEHDR OutputHeader{};
 TArray<uint8> OutputPcm;
 void CloseOutput(){
  if(Output){waveOutReset(Output);if(OutputHeader.dwFlags&WHDR_PREPARED)waveOutUnprepareHeader(Output,&OutputHeader,sizeof(OutputHeader));waveOutClose(Output);Output=nullptr;}
  OutputHeader={};OutputPcm.Reset();
 }
 bool PlayOutput(TArray<uint8>&& Pcm){
  if(Pcm.Num()<4800||Pcm.Num()>24*48000||Pcm.Num()%2)return false;
  CloseOutput();WAVEFORMATEX Format{};Format.wFormatTag=WAVE_FORMAT_PCM;Format.nChannels=1;Format.nSamplesPerSec=24000;Format.nAvgBytesPerSec=48000;Format.nBlockAlign=2;Format.wBitsPerSample=16;
  if(waveOutOpen(&Output,WAVE_MAPPER,&Format,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR){Output=nullptr;return false;}
  OutputPcm=MoveTemp(Pcm);OutputHeader.lpData=reinterpret_cast<LPSTR>(OutputPcm.GetData());OutputHeader.dwBufferLength=OutputPcm.Num();
  if(waveOutPrepareHeader(Output,&OutputHeader,sizeof(OutputHeader))!=MMSYSERR_NOERROR||waveOutWrite(Output,&OutputHeader,sizeof(OutputHeader))!=MMSYSERR_NOERROR){CloseOutput();return false;}
  return true;
 }
 void CaptureRecognizedAudio(ISpRecoResult* Reco){
  using namespace MoonfallGeminiMedia;
  RecognizedWav.Reset();
  if(!bRetainAudio)return;
  ISpStreamFormat* Stream=nullptr;
  if(FAILED(Reco->GetAudio(0,SP_GETWHOLEPHRASE,&Stream))||!Stream){ReleaseSpeech(Stream);return;}
  GUID FormatId{};WAVEFORMATEX* Format=nullptr;
  const bool bValid=SUCCEEDED(Stream->GetFormat(&FormatId,&Format))&&Format
      &&Format->wFormatTag==WAVE_FORMAT_PCM&&Format->nSamplesPerSec==16000
      &&Format->nChannels==1&&Format->wBitsPerSample==16&&Format->nBlockAlign==2;
  if(Format)CoTaskMemFree(Format);
  if(bValid){
   TArray<uint8> Pcm;Pcm.Reserve(MaxPcmBytes);
   bool bEnd=false;
   while(Pcm.Num()<=int32(MaxPcmBytes)){
    uint8 Buffer[4096];ULONG Read=0;
    const ULONG ToRead=FMath::Min<ULONG>(sizeof(Buffer),MaxPcmBytes+1-Pcm.Num());
    const HRESULT Hr=Stream->Read(Buffer,ToRead,&Read);
    if(FAILED(Hr)||Read>ToRead)break;
    if(Read)Pcm.Append(Buffer,int32(Read));
    if(Hr==S_FALSE||Read==0){bEnd=true;break;}
   }
   uint8 Head[WavHeaderBytes]{};
   if(bEnd&&Header(Head,Pcm.Num())){
    RecognizedWav.Append(Head,WavHeaderBytes);RecognizedWav.Append(Pcm);
   }
  }
  ReleaseSpeech(Stream);
 }
 double SpeakingAt=-1.0,PlaybackDoneAt=-1.0;
 void ConfigureVoice(unsigned Identity,int Rate){
  // Choose from installed desktop voices only. Failure retains the default.
  ISpObjectTokenCategory* Category=nullptr;
  IEnumSpObjectTokens* Tokens=nullptr;
  ISpObjectToken* Token=nullptr;
  ULONG Count=0;
  if(CreateSpeech(CLSID_SpObjectTokenCategory,Category)
      &&SUCCEEDED(Category->SetId(SPCAT_VOICES,FALSE))
      &&SUCCEEDED(Category->EnumTokens(nullptr,nullptr,&Tokens))&&Tokens
      &&SUCCEEDED(Tokens->GetCount(&Count))&&Count>0
      &&SUCCEEDED(Tokens->Item(MoonfallVoiceDialogue::VoiceSlot(Identity,Count),&Token))&&Token)
   Voice->SetVoice(Token);
  ReleaseSpeech(Token);ReleaseSpeech(Tokens);ReleaseSpeech(Category);
  Voice->SetRate(FMath::Clamp(Rate,-3,3));
 }
 bool Open(unsigned Identity,int Rate,bool bCloudAudio){
  const HRESULT Init=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
  if(FAILED(Init)&&Init!=RPC_E_CHANGED_MODE)return false;
  bComOwned=SUCCEEDED(Init);
  if(!CreateSpeech(CLSID_SpInprocRecognizer,Recognizer)||!CreateSpeech(CLSID_SpVoice,Voice))return false;
  // Explicitly inactive before connecting the input device or loading grammar.
  if(FAILED(Recognizer->SetRecoState(SPRST_INACTIVE_WITH_PURGE)))return false;
  ISpObjectTokenCategory* Category=nullptr;
  ISpObjectToken* Token=nullptr;
  LPWSTR TokenId=nullptr;
  const bool InputReady=CreateSpeech(CLSID_SpObjectTokenCategory,Category)
      &&SUCCEEDED(Category->SetId(SPCAT_AUDIOIN,FALSE))
      &&SUCCEEDED(Category->GetDefaultTokenId(&TokenId))&&TokenId
      &&CreateSpeech(CLSID_SpObjectToken,Token)
      &&SUCCEEDED(Token->SetId(nullptr,TokenId,FALSE))
      &&SUCCEEDED(Recognizer->SetInput(Token,TRUE));
  if(TokenId)CoTaskMemFree(TokenId);
  ReleaseSpeech(Token);ReleaseSpeech(Category);
  if(!InputReady||FAILED(Recognizer->CreateRecoContext(&Context))||!Context
      ||FAILED(Context->SetInterest(SPFEI(SPEI_RECOGNITION),SPFEI(SPEI_RECOGNITION)))
      ||FAILED(Context->CreateGrammar(1,&Grammar))||!Grammar
      ||FAILED(Grammar->LoadDictation(nullptr,SPLO_STATIC)))return false;
  // Request a fixed PCM retained result format; failure leaves text recognition intact.
  if(bCloudAudio){
   WAVEFORMATEX Format{};Format.wFormatTag=WAVE_FORMAT_PCM;Format.nChannels=1;
   Format.nSamplesPerSec=16000;Format.nAvgBytesPerSec=32000;Format.nBlockAlign=2;Format.wBitsPerSample=16;
   const GUID WaveFormat={0xC31ADBAE,0x527F,0x4ff5,{0xA2,0x30,0xF6,0x2B,0xB6,0x1F,0xF7,0x0C}};
   bRetainAudio=SUCCEEDED(Context->SetAudioOptions(SPAO_RETAIN_AUDIO,&WaveFormat,&Format));
  }
  ConfigureVoice(Identity,Rate);
  return Listen();
 }
 bool Listen(){
  return SUCCEEDED(Recognizer->SetRecoState(SPRST_ACTIVE))
      &&SUCCEEDED(Grammar->SetDictationState(SPRS_ACTIVE));
 }
 bool Mute(){
  const HRESULT Rule=Grammar->SetDictationState(SPRS_INACTIVE);
  const HRESULT Input=Recognizer->SetRecoState(SPRST_INACTIVE_WITH_PURGE);
  return SUCCEEDED(Rule)&&SUCCEEDED(Input);
 }
 bool Read(FString& Phrase,bool& QueueEmpty){
  RecognizedWav.Reset();
  QueueEmpty=false;
  // Bound per-frame work, discard queued phrases while speaking.
  for(int I=0;I<8;++I){
   SPEVENT E{};ULONG Fetched=0;
   const HRESULT Result=Context->GetEvents(1,&E,&Fetched);
   if(FAILED(Result))return false;
   if(Fetched==0){QueueEmpty=true;break;}
   if(!bSpeaking&&!bWaitingForReply&&Phrase.IsEmpty()&&E.eEventId==SPEI_RECOGNITION
       &&E.elParamType==SPET_LPARAM_IS_OBJECT&&E.lParam){
    auto* Reco=reinterpret_cast<ISpRecoResult*>(E.lParam);
    LPWSTR Text=nullptr;
    if(SUCCEEDED(Reco->GetText(SP_GETWHOLEPHRASE,SP_GETWHOLEPHRASE,TRUE,&Text,nullptr))&&Text)
     {const FString Candidate(Text);if(Candidate.Len()<=512)Phrase=Candidate.TrimStartAndEnd();}
    if(Text)CoTaskMemFree(Text);
    if(!Phrase.IsEmpty())CaptureRecognizedAudio(Reco);
   }
   ClearSpeechEvent(E);
  }
  return true;
 }
 ~FImpl(){
  CloseOutput();
  if(Grammar)Grammar->SetDictationState(SPRS_INACTIVE);
  if(Recognizer)Recognizer->SetRecoState(SPRST_INACTIVE_WITH_PURGE);
  if(Voice)Voice->Speak(nullptr,SPF_PURGEBEFORESPEAK|SPF_ASYNC,nullptr);
  ReleaseSpeech(Grammar);ReleaseSpeech(Context);ReleaseSpeech(Recognizer);ReleaseSpeech(Voice);
  if(bComOwned)CoUninitialize();
 }
};
#include "Windows/HideWindowsPlatformTypes.h"
#else
struct FMoonfallLocalVoice::FImpl {};
#endif

FMoonfallLocalVoice::FMoonfallLocalVoice()=default;
FMoonfallLocalVoice::~FMoonfallLocalVoice(){Stop();}
bool FMoonfallLocalVoice::Start(unsigned Identity,int Rate,bool bCloudAudio){
 check(IsInGameThread());
 Stop();
#if PLATFORM_WINDOWS
 Impl=MakeUnique<FImpl>();
 if(Impl->Open(Identity,Rate,bCloudAudio))return true;
 Stop();
#endif
 return false;
}
void FMoonfallLocalVoice::Stop(){
 check(IsInGameThread());
 Impl.Reset();bTyped=false;
}
bool FMoonfallLocalVoice::IsSpeaking() const {
#if PLATFORM_WINDOWS
 return Impl&&Impl->bSpeaking;
#else
 return false;
#endif
}
bool FMoonfallLocalVoice::Poll(FString& Phrase){
 check(IsInGameThread());Phrase.Empty();
 if(bTyped)return true;
#if PLATFORM_WINDOWS
 if(!Impl)return false;
 bool QueueEmpty=false;
 if(!Impl->Read(Phrase,QueueEmpty))return false;
 if(Impl->bSpeaking){
  const double Now=FPlatformTime::Seconds();
  if(MoonfallVoiceDialogue::PlaybackExpired(Now,Impl->SpeakingAt))return false;
  const HRESULT Done=Impl->Output?((Impl->OutputHeader.dwFlags&WHDR_DONE)?S_OK:S_FALSE):Impl->Voice->WaitUntilDone(0);
  if(FAILED(Done))return false;
  if(Done==S_OK){
   if(Impl->Output)Impl->CloseOutput();
   if(Impl->PlaybackDoneAt<0.0)Impl->PlaybackDoneAt=Now;
   // Drain old recognition events and wait for the output tail before
   // reopening the microphone. Never interpret the NPC's own reply.
   if(MoonfallVoiceDialogue::CanRearm(Now,Impl->PlaybackDoneAt,QueueEmpty)){
    if(!Impl->Listen())return false;
    Impl->bSpeaking=false;Impl->SpeakingAt=-1.0;Impl->PlaybackDoneAt=-1.0;
   }
  }else Impl->PlaybackDoneAt=-1.0;
 }
 return true;
#else
 return false;
#endif
}
TArray<uint8> FMoonfallLocalVoice::TakeRecognizedAudio(){
 check(IsInGameThread());
#if PLATFORM_WINDOWS
 if(Impl)return MoveTemp(Impl->RecognizedWav);
#endif
 return {};
}
bool FMoonfallLocalVoice::PauseForReply(){
 check(IsInGameThread());
 if(bTyped)return true;
#if PLATFORM_WINDOWS
 if(!Impl||Impl->bSpeaking||Impl->bWaitingForReply||!Impl->Mute())return false;
 Impl->bWaitingForReply=true;
 return true;
#else
 return false;
#endif
}
bool FMoonfallLocalVoice::Speak(const FString& Reply){
 check(IsInGameThread());
 if(bTyped)return !Reply.IsEmpty();
#if PLATFORM_WINDOWS
 if(!Impl||Impl->bSpeaking||Reply.IsEmpty()||(!Impl->bWaitingForReply&&!Impl->Mute()))return false;
 Impl->bWaitingForReply=false;
 Impl->bSpeaking=true;
 Impl->SpeakingAt=FPlatformTime::Seconds();Impl->PlaybackDoneAt=-1.0;
 // Plain text only, never interpret dialogue as SAPI XML.
 return SUCCEEDED(Impl->Voice->Speak(*Reply.Left(512),
     SPF_ASYNC|SPF_PURGEBEFORESPEAK|SPF_IS_NOT_XML,nullptr));
#else
 return false;
#endif
}

bool FMoonfallLocalVoice::SpeakGenerated(const FString& Reply,TArray<uint8>&& Pcm){
 check(IsInGameThread());
#if PLATFORM_WINDOWS
 if(!Pcm.IsEmpty()&&Impl&&!Impl->bSpeaking&&Impl->bWaitingForReply&&!Reply.IsEmpty()&&Impl->PlayOutput(MoveTemp(Pcm))){
  Impl->bWaitingForReply=false;Impl->bSpeaking=true;
  Impl->SpeakingAt=FPlatformTime::Seconds();Impl->PlaybackDoneAt=-1.0;return true;
 }
#endif
 return Speak(Reply);
}
