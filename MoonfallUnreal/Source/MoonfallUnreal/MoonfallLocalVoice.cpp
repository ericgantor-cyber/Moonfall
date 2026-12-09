#include "MoonfallLocalVoice.h"
#include "MoonfallVoiceDialoguePolicy.h"
#include "HAL/PlatformTime.h"
#include "MoonfallGoogleBridge.h"
#include "HttpModule.h"
#include "Interfaces/IHttpResponse.h"
#include "Interfaces/IHttpRequest.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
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
 bool bComOwned=false,bSpeaking=false,bWaitingForReply=false;
 double SpeakingAt=-1.0,PlaybackDoneAt=-1.0;
 bool bGoogle=false;
 FString BridgeToken;
 HWAVEIN Capture=nullptr;
 static constexpr int32 FrameSamples=1600,BufferCount=4,MaxSamples=192000;
 WAVEHDR Headers[BufferCount]{};
 int16 Samples[BufferCount][FrameSamples]{};
 int32 NextBuffer=0,QuietFrames=0,VoicedFrames=0;
 TArray<int16> Utterance,PreRoll;
 FHttpRequestPtr Transcription;
 double TranscriptionAt=-1.0;
 void CloseCapture(){
  if(Capture){
   waveInReset(Capture);
   for(auto& Header:Headers)if(Header.dwFlags&WHDR_PREPARED)waveInUnprepareHeader(Capture,&Header,sizeof(Header));
   waveInClose(Capture);Capture=nullptr;
  }
  FMemory::Memzero(Headers,sizeof(Headers));
  FMemory::Memzero(Samples,sizeof(Samples));
  NextBuffer=0;
 }
 void ClearAudio(){
  Utterance.Reset();PreRoll.Reset();QuietFrames=0;VoicedFrames=0;
 }
 void CancelTranscription(){
  if(Transcription){Transcription->CancelRequest();Transcription.Reset();}
  TranscriptionAt=-1.0;
 }
 bool OpenCapture(){
  if(Capture)return true;
  ClearAudio();
  WAVEFORMATEX Format{};
  Format.wFormatTag=WAVE_FORMAT_PCM;Format.nChannels=1;Format.nSamplesPerSec=16000;
  Format.wBitsPerSample=16;Format.nBlockAlign=2;Format.nAvgBytesPerSec=32000;
  if(waveInOpen(&Capture,WAVE_MAPPER,&Format,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR){Capture=nullptr;return false;}
  for(int32 I=0;I<BufferCount;++I){
   auto& Header=Headers[I];Header.lpData=reinterpret_cast<LPSTR>(Samples[I]);Header.dwBufferLength=sizeof(Samples[I]);
   if(waveInPrepareHeader(Capture,&Header,sizeof(Header))!=MMSYSERR_NOERROR||
      waveInAddBuffer(Capture,&Header,sizeof(Header))!=MMSYSERR_NOERROR){CloseCapture();return false;}
  }
  if(waveInStart(Capture)!=MMSYSERR_NOERROR){CloseCapture();return false;}
  return true;
 }
 bool SendAudio(){
  CloseCapture();
  if(VoicedFrames<2){ClearAudio();return OpenCapture();}
  TArray<uint8> Bytes;
  Bytes.Append(reinterpret_cast<const uint8*>(Utterance.GetData()),Utterance.Num()*sizeof(int16));
  ClearAudio();
  Transcription=FHttpModule::Get().CreateRequest();
  Transcription->SetURL(TEXT("http://127.0.0.1:11435/moonfall/transcribe"));
  Transcription->SetVerb(TEXT("POST"));
  Transcription->SetHeader(TEXT("Content-Type"),TEXT("application/octet-stream"));
  Transcription->SetHeader(TEXT("X-Moonfall-Bridge-Token"),BridgeToken);
  Transcription->SetContent(Bytes);
  TranscriptionAt=FPlatformTime::Seconds();
  if(Transcription->ProcessRequest())return true;
  CancelTranscription();return false;
 }
 bool ReadGoogle(FString& Phrase,bool& QueueEmpty){
  QueueEmpty=true;
  if(bSpeaking||bWaitingForReply)return true;
  if(Transcription){
   if(MoonfallVoiceDialogue::AIRequestExpired(FPlatformTime::Seconds(),TranscriptionAt)){CancelTranscription();return false;}
   const auto Status=Transcription->GetStatus();
   if(Status==EHttpRequestStatus::Processing||Status==EHttpRequestStatus::NotStarted)return true;
   const auto Response=Transcription->GetResponse();
   bool bValid=false;
   if(Status==EHttpRequestStatus::Succeeded&&Response.IsValid()&&Response->GetResponseCode()==200&&Response->GetContent().Num()<=8192){
    TSharedPtr<FJsonObject> Root;
    const auto Reader=TJsonReaderFactory<>::Create(Response->GetContentAsString());
    bValid=FJsonSerializer::Deserialize(Reader,Root)&&Root.IsValid()&&Root->TryGetStringField(TEXT("transcript"),Phrase)&&Phrase.Len()<=512;
   }
   Transcription.Reset();TranscriptionAt=-1.0;
   if(!bValid)return false;
   Phrase=Phrase.TrimStartAndEnd();
   // Keep the input device closed until the caller has handled the phrase.
   return !Phrase.IsEmpty()||OpenCapture();
  }
  if(!Capture)return true;
  for(int32 Count=0;Count<BufferCount;++Count){
   auto& Header=Headers[NextBuffer];
   if(!(Header.dwFlags&WHDR_DONE))break;
   const int32 N=FMath::Min<int32>(FrameSamples,Header.dwBytesRecorded/sizeof(int16));
   const int16* Frame=Samples[NextBuffer];
   int64 Energy=0;for(int32 I=0;I<N;++I)Energy+=int64(Frame[I])*Frame[I];
   const bool bVoice=N>0&&Energy>=int64(N)*350*350;
   if(Utterance.IsEmpty()&&!bVoice){
    PreRoll.Reset();if(N>0)PreRoll.Append(Frame,N);
   }else{
    if(Utterance.IsEmpty()){Utterance.Append(PreRoll);PreRoll.Reset();}
    if(N>0)Utterance.Append(Frame,FMath::Min(N,MaxSamples-Utterance.Num()));
    if(bVoice){++VoicedFrames;QuietFrames=0;}else ++QuietFrames;
    if(QuietFrames>=9||Utterance.Num()>=MaxSamples)return SendAudio();
   }
   Header.dwBytesRecorded=0;
   if(waveInAddBuffer(Capture,&Header,sizeof(Header))!=MMSYSERR_NOERROR)return false;
   NextBuffer=(NextBuffer+1)%BufferCount;
  }
  return true;
 }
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
 bool Open(unsigned Identity,int Rate){
  const HRESULT Init=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
  if(FAILED(Init)&&Init!=RPC_E_CHANGED_MODE)return false;
  bComOwned=SUCCEEDED(Init);
  BridgeToken=MoonfallGoogleBridgeToken();
  bGoogle=!BridgeToken.IsEmpty();
  if(!CreateSpeech(CLSID_SpVoice,Voice))return false;
  if(bGoogle){ConfigureVoice(Identity,Rate);return OpenCapture();}
  if(!CreateSpeech(CLSID_SpInprocRecognizer,Recognizer))return false;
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
  ConfigureVoice(Identity,Rate);
  return Listen();
 }
 bool Listen(){
  if(bGoogle)return OpenCapture();
  return SUCCEEDED(Recognizer->SetRecoState(SPRST_ACTIVE))
      &&SUCCEEDED(Grammar->SetDictationState(SPRS_ACTIVE));
 }
 bool Mute(){
  if(bGoogle){CloseCapture();ClearAudio();CancelTranscription();return true;}
  const HRESULT Rule=Grammar->SetDictationState(SPRS_INACTIVE);
  const HRESULT Input=Recognizer->SetRecoState(SPRST_INACTIVE_WITH_PURGE);
  return SUCCEEDED(Rule)&&SUCCEEDED(Input);
 }
 bool Read(FString& Phrase,bool& QueueEmpty){
  if(bGoogle)return ReadGoogle(Phrase,QueueEmpty);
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
   }
   ClearSpeechEvent(E);
  }
  return true;
 }
 ~FImpl(){
  CloseCapture();ClearAudio();CancelTranscription();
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
bool FMoonfallLocalVoice::Start(unsigned Identity,int Rate){
 check(IsInGameThread());
 Stop();
#if PLATFORM_WINDOWS
 Impl=MakeUnique<FImpl>();
 if(Impl->Open(Identity,Rate))return true;
 Stop();
#endif
 return false;
}
void FMoonfallLocalVoice::Stop(){
 check(IsInGameThread());
 Impl.Reset();
}
bool FMoonfallLocalVoice::IsSpeaking() const {
#if PLATFORM_WINDOWS
 return Impl&&Impl->bSpeaking;
#else
 return false;
#endif
}
bool FMoonfallLocalVoice::IsTranscribing() const {
#if PLATFORM_WINDOWS
 return Impl&&Impl->Transcription.IsValid();
#else
 return false;
#endif
}
bool FMoonfallLocalVoice::Poll(FString& Phrase){
 check(IsInGameThread());Phrase.Empty();
#if PLATFORM_WINDOWS
 if(!Impl)return false;
 bool QueueEmpty=false;
 if(!Impl->Read(Phrase,QueueEmpty))return false;
 if(Impl->bSpeaking){
  const double Now=FPlatformTime::Seconds();
  if(MoonfallVoiceDialogue::PlaybackExpired(Now,Impl->SpeakingAt))return false;
  const HRESULT Done=Impl->Voice->WaitUntilDone(0);
  if(FAILED(Done))return false;
  if(Done==S_OK){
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
bool FMoonfallLocalVoice::PauseForReply(){
 check(IsInGameThread());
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
