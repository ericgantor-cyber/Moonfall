#include "MoonfallGeminiClient.h"
#include "MoonfallGeminiMedia.h"
#include "Misc/Base64.h"
#include "Async/Async.h"
#include "HAL/PlatformTime.h"
#include "HAL/ThreadSafeCounter.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#include "Windows/AllowWindowsPlatformTypes.h"
#include <winhttp.h>
#include <wincred.h>
#endif

namespace {
 constexpr int32 MaxText=512,MaxHistory=MoonfallGeminiIntelligence::HistoryTurns,MaxResponse=65536,MaxJpeg=131072,MaxPayload=800000,MaxSpeechPcm=24*48000,MaxSpeechResponse=1600000;
 FThreadSafeCounter InFlight;
 // Accessed only on the game thread. No automatic billable retries.
 double NextRequestAt=0.0;
 double NextSpeechAt=0.0;
 double NextAdvancedAt=0.0;
 unsigned SpeechFailures=0;
 void RecordSpeechOutcome(bool bSuccess){
  SpeechFailures=bSuccess?0:MoonfallGeminiIntelligence::FailureCount(SpeechFailures);
  NextSpeechAt=FPlatformTime::Seconds()+MoonfallGeminiIntelligence::SpeechCooldown(SpeechFailures);
 }
 bool ValidText(const FString& S,int32 Max){return !S.TrimStartAndEnd().IsEmpty()&&S.Len()<=Max;}
 TSharedRef<FJsonObject> TextPart(const FString& Text){
  auto Part=MakeShared<FJsonObject>();Part->SetStringField(TEXT("text"),Text);
  return Part;
 }
 TSharedRef<FJsonObject> MediaPart(const FString& Mime,const TArray<uint8>& Bytes){
  auto Inline=MakeShared<FJsonObject>();
  Inline->SetStringField(TEXT("mimeType"),Mime);Inline->SetStringField(TEXT("data"),FBase64::Encode(Bytes));
  auto Part=MakeShared<FJsonObject>();Part->SetObjectField(TEXT("inlineData"),Inline);return Part;
 }
 bool ValidWav(const TArray<uint8>& Bytes){
  using namespace MoonfallGeminiMedia;
  if(Bytes.Num()<int32(WavHeaderBytes))return false;
  uint8 Expected[WavHeaderBytes]{};
  return Header(Expected,Bytes.Num()-WavHeaderBytes)&&FMemory::Memcmp(Expected,Bytes.GetData(),WavHeaderBytes)==0;
 }
 bool ValidJpeg(const TArray<uint8>& Bytes){
  return Bytes.Num()>=4&&Bytes.Num()<=MaxJpeg&&Bytes[0]==0xff&&Bytes[1]==0xd8
    &&Bytes[Bytes.Num()-2]==0xff&&Bytes.Last()==0xd9;
 }
 TSharedRef<FJsonObject> Content(const FString& Role,const FString& Text){
  auto Item=MakeShared<FJsonObject>();
  if(!Role.IsEmpty())Item->SetStringField(TEXT("role"),Role);
  TArray<TSharedPtr<FJsonValue>> Parts;Parts.Add(MakeShared<FJsonValueObject>(TextPart(Text)));
  Item->SetArrayField(TEXT("parts"),Parts);return Item;
 }
#if PLATFORM_WINDOWS
 FString ReadPersonalKey(){
  PCREDENTIALW Credential=nullptr;
  if(!CredReadW(L"Moonfall/Gemini",CRED_TYPE_GENERIC,0,&Credential)||!Credential)return {};
  FString Key;
  if(Credential->CredentialBlob&&Credential->CredentialBlobSize>0
      &&Credential->CredentialBlobSize<=512&&Credential->CredentialBlobSize%sizeof(WCHAR)==0){
   Key=FString(int32(Credential->CredentialBlobSize/sizeof(WCHAR)),reinterpret_cast<const TCHAR*>(Credential->CredentialBlob));
   while(Key.Len()>0&&Key[Key.Len()-1]==0)Key.LeftChopInline(1);
   Key=Key.TrimStartAndEnd();
  }
  if(Credential->CredentialBlob&&Credential->CredentialBlobSize<=512)
   SecureZeroMemory(Credential->CredentialBlob,Credential->CredentialBlobSize);
  CredFree(Credential);
  if(!FMoonfallGeminiClient::IsCredentialFormatValid(Key)){
   if(!Key.IsEmpty())SecureZeroMemory(Key.GetCharArray().GetData(),Key.Len()*sizeof(TCHAR));
   return {};
  }
  return Key;
 }
 struct FInternetHandle {
  HINTERNET Handle=nullptr;
  explicit FInternetHandle(HINTERNET Value):Handle(Value){}
  ~FInternetHandle(){if(Handle)WinHttpCloseHandle(Handle);}
  FInternetHandle(const FInternetHandle&)=delete;
  FInternetHandle& operator=(const FInternetHandle&)=delete;
 };

 // Fixed loopback transport: accepts a requested game scene; never sends raw microphone data or credentials.
 FMoonfallGeminiResult CallLocal(const FString& System,const FString& Question,
      const TArray<FMoonfallGeminiTurn>& History,const TArray<uint8>& SceneJpeg,const FThreadSafeBool& Cancelled){
  const double Begin=FPlatformTime::Seconds();
  const bool bVision=!SceneJpeg.IsEmpty();
  auto Expired=[&](){return bool(Cancelled)||MoonfallGeminiPolicy::RequestExpired(FPlatformTime::Seconds(),Begin,true,bVision);};
  FString Payload;
  if(!FMoonfallGeminiClient::BuildLocalPayload(System,Question,History,Payload,SceneJpeg)||Expired())return {};
  FInternetHandle Session(WinHttpOpen(L"MoonfallLocal/1.0",WINHTTP_ACCESS_TYPE_NO_PROXY,WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0));
  if(!Session.Handle||!WinHttpSetTimeouts(Session.Handle,1000,1000,2000,bVision?80000:50000))return {};
  DWORD Retries=0;
  if(!WinHttpSetOption(Session.Handle,WINHTTP_OPTION_CONNECT_RETRIES,&Retries,sizeof(Retries)))return {};
  FInternetHandle Connection(WinHttpConnect(Session.Handle,L"127.0.0.1",11434,0));
  if(!Connection.Handle||Expired())return {};
  FInternetHandle Request(WinHttpOpenRequest(Connection.Handle,L"POST",L"/api/chat",nullptr,WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,0));
  if(!Request.Handle)return {};
  DWORD Redirect=WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
  DWORD Disabled=WINHTTP_DISABLE_COOKIES|WINHTTP_DISABLE_AUTHENTICATION;
  if(!WinHttpSetOption(Request.Handle,WINHTTP_OPTION_REDIRECT_POLICY,&Redirect,sizeof(Redirect))||
     !WinHttpSetOption(Request.Handle,WINHTTP_OPTION_DISABLE_FEATURE,&Disabled,sizeof(Disabled)))return {};
  const FTCHARToUTF8 Utf8(*Payload);
  if(Expired()||!WinHttpSendRequest(Request.Handle,L"Content-Type: application/json\r\n",DWORD(-1),
       const_cast<ANSICHAR*>(Utf8.Get()),DWORD(Utf8.Length()),DWORD(Utf8.Length()),0)||
       Expired()||!WinHttpReceiveResponse(Request.Handle,nullptr))return {};
  DWORD Code=0,Size=sizeof(Code);
  if(!WinHttpQueryHeaders(Request.Handle,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,
      WINHTTP_HEADER_NAME_BY_INDEX,&Code,&Size,WINHTTP_NO_HEADER_INDEX)||Code!=200)return {};
  TArray<uint8> Bytes;
  while(!Expired()){
   uint8 Chunk[4096];DWORD Read=0;
   if(!WinHttpReadData(Request.Handle,Chunk,sizeof(Chunk),&Read))return {};
   if(Read==0){
    if(Bytes.IsEmpty()||Expired())return {};
    const FUTF8ToTCHAR Decoded(reinterpret_cast<const ANSICHAR*>(Bytes.GetData()),Bytes.Num());
    FString Reply;
    if(!FMoonfallGeminiClient::ParseLocalReply(FString(Decoded.Length(),Decoded.Get()),Reply))
     return {FString(),EMoonfallGeminiStatus::InvalidReply};
    return {MoveTemp(Reply),EMoonfallGeminiStatus::Answered};
   }
   if(Read>DWORD(MaxResponse-Bytes.Num()))return {};
   Bytes.Append(Chunk,int32(Read));
  }
  return {};
 }

 FMoonfallGeminiResult CallGoogle(const FString& Key,const FString& Payload,const FThreadSafeBool& Cancelled,bool bSpeech=false,bool bAdvanced=false){
  const double Begin=FPlatformTime::Seconds();
  auto Expired=[&](){return bool(Cancelled)||FPlatformTime::Seconds()-Begin>=24.0;};
  if(Expired())return {};
  FInternetHandle Session(WinHttpOpen(L"MoonfallGemini/1.0",WINHTTP_ACCESS_TYPE_NO_PROXY,WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0));
  if(!Session.Handle||!WinHttpSetTimeouts(Session.Handle,5000,5000,8000,8000))return {};
  DWORD ConnectRetries=1;
  if(!WinHttpSetOption(Session.Handle,WINHTTP_OPTION_CONNECT_RETRIES,&ConnectRetries,sizeof(ConnectRetries)))return {};
  FInternetHandle Connection(WinHttpConnect(Session.Handle,L"generativelanguage.googleapis.com",INTERNET_DEFAULT_HTTPS_PORT,0));
  if(!Connection.Handle||Expired())return {};
  FInternetHandle Request(WinHttpOpenRequest(Connection.Handle,L"POST",
      bSpeech?L"/v1beta/interactions":bAdvanced?L"/v1beta/models/gemini-3.8-flash:generateContent":L"/v1beta/models/gemini-3.5-flash-lite:generateContent",nullptr,WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,WINHTTP_FLAG_SECURE));
  if(!Request.Handle)return {};
  DWORD Redirect=WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
  DWORD Disabled=WINHTTP_DISABLE_COOKIES|WINHTTP_DISABLE_AUTHENTICATION;
  if(!WinHttpSetOption(Request.Handle,WINHTTP_OPTION_REDIRECT_POLICY,&Redirect,sizeof(Redirect))
      ||!WinHttpSetOption(Request.Handle,WINHTTP_OPTION_DISABLE_FEATURE,&Disabled,sizeof(Disabled)))return {};
  const FString Headers=TEXT("Content-Type: application/json\r\nx-goog-api-key: ")+Key+TEXT("\r\n");
  const FTCHARToUTF8 Utf8(*Payload);
  if(Expired()||!WinHttpSendRequest(Request.Handle,*Headers,DWORD(-1),
      const_cast<ANSICHAR*>(Utf8.Get()),DWORD(Utf8.Length()),DWORD(Utf8.Length()),0)
      ||Expired()||!WinHttpReceiveResponse(Request.Handle,nullptr))return {};
  DWORD Code=0,Size=sizeof(Code);
  if(!WinHttpQueryHeaders(Request.Handle,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,
      WINHTTP_HEADER_NAME_BY_INDEX,&Code,&Size,WINHTTP_NO_HEADER_INDEX))return {};
  if(Code!=200){FMoonfallGeminiResult Result;Result.Status=MoonfallGeminiPolicy::HttpStatus(Code);Result.HttpCode=Code;return Result;}
  const int32 Limit=bSpeech?MaxSpeechResponse:MaxResponse;
  TArray<uint8> Bytes;
  while(!Expired()){
   uint8 Chunk[4096];DWORD Read=0;
   if(!WinHttpReadData(Request.Handle,Chunk,sizeof(Chunk),&Read))return {};
   if(Read==0){
    if(Bytes.IsEmpty()||Expired())return {};
    const FUTF8ToTCHAR Decoded(reinterpret_cast<const ANSICHAR*>(Bytes.GetData()),Bytes.Num());
    const FString Json(Decoded.Length(),Decoded.Get());
    if(bSpeech){
     FMoonfallGeminiResult Result;
     Result.Status=FMoonfallGeminiClient::ParseSpeech(Json,Result.AudioPcm)?EMoonfallGeminiStatus::Answered:EMoonfallGeminiStatus::InvalidReply;
     if(Result.Status!=EMoonfallGeminiStatus::Answered)Result.AudioPcm.Reset();
     return Result;
    }
    FString Reply;
    if(!FMoonfallGeminiClient::ParseReply(Json,Reply))
     return {FString(),EMoonfallGeminiStatus::InvalidReply};
    return {MoveTemp(Reply),EMoonfallGeminiStatus::Answered};
   }
   if(Read>DWORD(Limit-Bytes.Num()))return {};
   Bytes.Append(Chunk,int32(Read));
  }
  return {};
 }
#else
 FString ReadPersonalKey(){return {};}
#endif
}
#if PLATFORM_WINDOWS
#include "Windows/HideWindowsPlatformTypes.h"
#endif

bool FMoonfallGeminiClient::BuildPayload(const FString& SystemInstruction,const FString& Question,const TArray<FMoonfallGeminiTurn>& History,FString& Payload,const TArray<uint8>& AudioWav,const TArray<uint8>& SceneJpeg,bool bDivine,bool bForceFast){
 Payload.Empty();
 if(!ValidText(SystemInstruction,2048)||!ValidText(Question,MaxText))return false;
 auto Root=MakeShared<FJsonObject>();
 Root->SetObjectField(TEXT("systemInstruction"),Content(FString(),SystemInstruction));
 TArray<TSharedPtr<FJsonValue>> Contents;
 for(int32 I=FMath::Max(0,History.Num()-MaxHistory);I<History.Num();++I){
  const auto& Turn=History[I];
  if(!ValidText(Turn.Question,MaxText)||!ValidText(Turn.Reply,MaxText))continue;
  Contents.Add(MakeShared<FJsonValueObject>(Content(TEXT("user"),Turn.Question)));
  Contents.Add(MakeShared<FJsonValueObject>(Content(TEXT("model"),Turn.Reply)));
 }
 if((!AudioWav.IsEmpty()&&!ValidWav(AudioWav))||(!SceneJpeg.IsEmpty()&&!ValidJpeg(SceneJpeg)))return false;
 auto Current=MakeShared<FJsonObject>();
 Current->SetStringField(TEXT("role"),TEXT("user"));
 TArray<TSharedPtr<FJsonValue>> Parts;
 Parts.Add(MakeShared<FJsonValueObject>(TextPart(Question)));
 if(!AudioWav.IsEmpty())Parts.Add(MakeShared<FJsonValueObject>(MediaPart(TEXT("audio/wav"),AudioWav)));
 if(!SceneJpeg.IsEmpty())Parts.Add(MakeShared<FJsonValueObject>(MediaPart(TEXT("image/jpeg"),SceneJpeg)));
 Current->SetArrayField(TEXT("parts"),Parts);
 Contents.Add(MakeShared<FJsonValueObject>(Current));
 Root->SetArrayField(TEXT("contents"),Contents);
 auto Config=MakeShared<FJsonObject>();
 const auto Model=MoonfallGeminiIntelligence::AvailableModel(MoonfallGeminiIntelligence::SelectModel(Question.Len(),History.Num(),!AudioWav.IsEmpty(),!SceneJpeg.IsEmpty(),bDivine),!bForceFast);
 Config->SetNumberField(TEXT("maxOutputTokens"),MoonfallGeminiIntelligence::OutputBudget(Model));
 auto Thinking=MakeShared<FJsonObject>();Thinking->SetStringField(TEXT("thinkingLevel"),Model==MoonfallGeminiIntelligence::EModel::Advanced?TEXT("low"):TEXT("minimal"));
 Config->SetObjectField(TEXT("thinkingConfig"),Thinking);
 Root->SetObjectField(TEXT("generationConfig"),Config);
 return FJsonSerializer::Serialize(Root,TJsonWriterFactory<>::Create(&Payload))&&Payload.Len()<=MaxPayload;
}
bool FMoonfallGeminiClient::ParseReply(const FString& Json,FString& Reply){
 Reply.Empty();
 if(Json.IsEmpty()||Json.Len()>MaxResponse)return false;
 TSharedPtr<FJsonObject> Root;
 const auto Reader=TJsonReaderFactory<>::Create(Json);
 if(!FJsonSerializer::Deserialize(Reader,Root)||!Root.IsValid())return false;
 const TArray<TSharedPtr<FJsonValue>>* Candidates=nullptr;
 if(!Root->TryGetArrayField(TEXT("candidates"),Candidates)||!Candidates||Candidates->IsEmpty())return false;
 const TSharedPtr<FJsonObject>* Candidate=nullptr;
 if(!(*Candidates)[0].IsValid()||!(*Candidates)[0]->TryGetObject(Candidate)||!Candidate||!Candidate->IsValid())return false;
 FString Finish;
 if(!(*Candidate)->TryGetStringField(TEXT("finishReason"),Finish)||Finish!=TEXT("STOP"))return false;
 const TSharedPtr<FJsonObject>* Body=nullptr;
 const TArray<TSharedPtr<FJsonValue>>* Parts=nullptr;
 if(!(*Candidate)->TryGetObjectField(TEXT("content"),Body)||!Body||!Body->IsValid()
     ||!(*Body)->TryGetArrayField(TEXT("parts"),Parts)||!Parts)return false;
 for(const auto& Part:*Parts){
  const TSharedPtr<FJsonObject>* Object=nullptr;
  if(!Part.IsValid()||!Part->TryGetObject(Object)||!Object||!Object->IsValid())continue;
  bool bThought=false;(*Object)->TryGetBoolField(TEXT("thought"),bThought);
  FString Text;
  if(!bThought&&(*Object)->TryGetStringField(TEXT("text"),Text)){
   if(!Reply.IsEmpty()&&Reply.Len()<MaxText)Reply+=TEXT(" ");
   Reply+=Text.Left(FMath::Max(0,MaxText-Reply.Len()));
   if(Reply.Len()>=MaxText)break;
  }
 }
 Reply.ReplaceInline(TEXT("\r"),TEXT(" "));Reply.ReplaceInline(TEXT("\n"),TEXT(" "));
 for(TCHAR& Ch:Reply)if(Ch<32||Ch==127)Ch=TEXT(' ');
 Reply=Reply.Left(MaxText).TrimStartAndEnd();
 return !Reply.IsEmpty();
}

bool FMoonfallGeminiClient::BuildLocalPayload(const FString& System,const FString& Question,const TArray<FMoonfallGeminiTurn>& History,FString& Payload,const TArray<uint8>& SceneJpeg){
  Payload.Empty();
  if(!ValidText(System,2048)||!ValidText(Question,MaxText)||(!SceneJpeg.IsEmpty()&&!ValidJpeg(SceneJpeg)))return false;
  auto Root=MakeShared<FJsonObject>();
  Root->SetStringField(TEXT("model"),TEXT("gemma3:4b"));
  Root->SetBoolField(TEXT("stream"),false);
  Root->SetStringField(TEXT("keep_alive"),TEXT("30s"));
  auto Options=MakeShared<FJsonObject>();
  Options->SetNumberField(TEXT("num_predict"),128);
  Options->SetNumberField(TEXT("num_ctx"),4096);
  Root->SetObjectField(TEXT("options"),Options);
  TArray<TSharedPtr<FJsonValue>> Messages;
  auto Add=[&](const TCHAR* Role,const FString& Value){
   auto M=MakeShared<FJsonObject>();
   M->SetStringField(TEXT("role"),Role);M->SetStringField(TEXT("content"),Value);
   Messages.Add(MakeShared<FJsonValueObject>(M));
  };
  Add(TEXT("system"),System);
  for(int32 I=FMath::Max(0,History.Num()-6);I<History.Num();++I){
   if(!ValidText(History[I].Question,MaxText)||!ValidText(History[I].Reply,MaxText))continue;
   Add(TEXT("user"),History[I].Question);Add(TEXT("assistant"),History[I].Reply);
  }
  Add(TEXT("user"),Question);
  if(!SceneJpeg.IsEmpty()){
   TArray<TSharedPtr<FJsonValue>> Images;
   Images.Add(MakeShared<FJsonValueString>(FBase64::Encode(SceneJpeg)));
   Messages.Last()->AsObject()->SetArrayField(TEXT("images"),Images);
  }
  Root->SetArrayField(TEXT("messages"),Messages);
  FString Encoded;
  if(!FJsonSerializer::Serialize(Root,TJsonWriterFactory<>::Create(&Encoded))||Encoded.Len()>(SceneJpeg.IsEmpty()?32768:240000))return false;
  Payload=MoveTemp(Encoded);return true;
}
bool FMoonfallGeminiClient::ParseLocalReply(const FString& Json,FString& Reply){
 Reply.Empty();
 if(Json.IsEmpty()||Json.Len()>MaxResponse)return false;
 TSharedPtr<FJsonObject> Root;
 if(!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json),Root)||!Root.IsValid())return false;
 bool Done=false;
 const TSharedPtr<FJsonObject>* Message=nullptr;
 FString Role,Text;
 if(!Root->TryGetBoolField(TEXT("done"),Done)||!Done||
    !Root->TryGetObjectField(TEXT("message"),Message)||!Message||!Message->IsValid()||
    !(*Message)->TryGetStringField(TEXT("role"),Role)||Role!=TEXT("assistant")||
    !(*Message)->TryGetStringField(TEXT("content"),Text))return false;
 Text=Text.Left(MaxText);
 for(TCHAR& Ch:Text)if(Ch<32||Ch==127)Ch=TEXT(' ');
 Reply=Text.TrimStartAndEnd();
 return !Reply.IsEmpty();
}

FMoonfallGeminiClient::~FMoonfallGeminiClient(){Cancel();}
bool FMoonfallGeminiClient::IsCredentialFormatValid(const FString& Key){
 if(Key.Len()<16||Key.Len()>256)return false;
 for(TCHAR C:Key)if(!((C>='a'&&C<='z')||(C>='A'&&C<='Z')||(C>='0'&&C<='9')||C=='-'||C=='_'||C=='.'))return false;
 return true;
}
bool FMoonfallGeminiClient::HasCredential(){
#if PLATFORM_WINDOWS
 FString Key=ReadPersonalKey();
 const bool bValid=!Key.IsEmpty();
 if(bValid)FMemory::Memzero(Key.GetCharArray().GetData(),Key.Len()*sizeof(TCHAR));
 return bValid;
#else
 return false;
#endif
}
bool FMoonfallGeminiClient::SavePersonalCredential(const FString& Key){
 check(IsInGameThread());
#if PLATFORM_WINDOWS
 if(!IsCredentialFormatValid(Key)||InFlight.GetValue()!=0)return false;
 CREDENTIALW Entry{};
 WCHAR Target[]=L"Moonfall/Gemini",User[]=L"Gemini";
 Entry.Type=CRED_TYPE_GENERIC;
 Entry.TargetName=Target;Entry.UserName=User;
 Entry.CredentialBlobSize=DWORD(Key.Len()*sizeof(TCHAR));
 Entry.CredentialBlob=reinterpret_cast<LPBYTE>(const_cast<TCHAR*>(*Key));
 Entry.Persist=CRED_PERSIST_LOCAL_MACHINE;
 if(!CredWriteW(&Entry,0))return false;
 // Preserve provider-wide backoff across credential changes.
 return true;
#else
 return false;
#endif
}
bool FMoonfallGeminiClient::RemovePersonalCredential(){
 check(IsInGameThread());
#if PLATFORM_WINDOWS
 if(InFlight.GetValue()!=0)return false;
 if(!CredDeleteW(L"Moonfall/Gemini",CRED_TYPE_GENERIC,0)&&GetLastError()!=ERROR_NOT_FOUND)return false;
 // Preserve provider-wide backoff across credential changes.
 return true;
#else
 return false;
#endif
}
bool FMoonfallGeminiClient::Start(const FString& SystemInstruction,const FString& Question,const TArray<FMoonfallGeminiTurn>& History,const TArray<uint8>& AudioWav,const TArray<uint8>& SceneJpeg,bool bDivine,bool bLocalOnly){
 check(IsInGameThread());
 if(Pending.IsValid()){Status=EMoonfallGeminiStatus::Busy;return false;}
 bSpeechEntitled=false;
#if PLATFORM_WINDOWS
 const FString Key=bLocalOnly?FString():ReadPersonalKey();
 bPendingLocal=false;bPendingVision=false;
 if(Key.IsEmpty()){
  if(!ValidText(SystemInstruction,2048)||!ValidText(Question,MaxText)||(!SceneJpeg.IsEmpty()&&!ValidJpeg(SceneJpeg))){
   Status=EMoonfallGeminiStatus::Rejected;return false;
  }
  if(!MoonfallGeminiPolicy::CanStart(FPlatformTime::Seconds(),NextRequestAt)){Status=EMoonfallGeminiStatus::CoolingDown;return false;}
  if(InFlight.Increment()!=1){InFlight.Decrement();Status=EMoonfallGeminiStatus::Busy;return false;}
  bPendingLocal=true;bPendingVision=!SceneJpeg.IsEmpty();bPendingAdvanced=false;
  Status=EMoonfallGeminiStatus::Thinking;NextRequestAt=FPlatformTime::Seconds()+2.0;
  Cancelled=MakeShared<FThreadSafeBool,ESPMode::ThreadSafe>(false);
  const auto Flag=Cancelled;
  Pending=Async(EAsyncExecution::ThreadPool,[SystemInstruction,Question,History,SceneJpeg,Flag](){
   struct FRelease {~FRelease(){InFlight.Decrement();}} Release;
   return CallLocal(SystemInstruction,Question,History,SceneJpeg,*Flag);
  });
  return true;
 }
 if(!ValidText(SystemInstruction,2048)||!ValidText(Question,MaxText)
     ||AudioWav.Num()>int32(MoonfallGeminiMedia::MaxPcmBytes+MoonfallGeminiMedia::WavHeaderBytes)
     ||SceneJpeg.Num()>MaxJpeg){Status=EMoonfallGeminiStatus::Rejected;return false;}
 if(!MoonfallGeminiPolicy::CanStart(FPlatformTime::Seconds(),NextRequestAt)){Status=EMoonfallGeminiStatus::CoolingDown;return false;}
 if(InFlight.Increment()!=1){InFlight.Decrement();Status=EMoonfallGeminiStatus::Busy;return false;}
 const bool bForceFast=FPlatformTime::Seconds()<NextAdvancedAt;
 const auto Selected=MoonfallGeminiIntelligence::AvailableModel(MoonfallGeminiIntelligence::SelectModel(Question.Len(),History.Num(),!AudioWav.IsEmpty(),!SceneJpeg.IsEmpty(),bDivine),!bForceFast);
 bPendingAdvanced=Selected==MoonfallGeminiIntelligence::EModel::Advanced;
 Status=EMoonfallGeminiStatus::Thinking;
 NextRequestAt=FPlatformTime::Seconds()+2.0;
 Cancelled=MakeShared<FThreadSafeBool,ESPMode::ThreadSafe>(false);
 const auto Flag=Cancelled;
 Pending=Async(EAsyncExecution::ThreadPool,[Key,SystemInstruction,Question,History,AudioWav,SceneJpeg,Flag,bDivine,bForceFast,Selected](){
  struct FRelease {~FRelease(){InFlight.Decrement();}} Release;
  if(bool(*Flag))return FMoonfallGeminiResult{};
  FString Payload;
  if(!BuildPayload(SystemInstruction,Question,History,Payload,AudioWav,SceneJpeg,bDivine,bForceFast))
   return FMoonfallGeminiResult{FString(),EMoonfallGeminiStatus::Rejected};
  return CallGoogle(Key,Payload,*Flag,false,Selected==MoonfallGeminiIntelligence::EModel::Advanced);
 });
 return true;
#else
 Status=EMoonfallGeminiStatus::MissingKey;return false;
#endif
}
bool FMoonfallGeminiClient::Poll(FString& Reply){
 check(IsInGameThread());Reply.Empty();
 if(!Pending.IsValid())return true;
 if(!Pending.IsReady())return false;
 auto Result=Pending.Get();Pending=TFuture<FMoonfallGeminiResult>();Cancelled.Reset();
 if(bPendingAdvanced){
  const double Delay=MoonfallGeminiIntelligence::ModelCooldown(Result.HttpCode);
  if(Delay>0.0)NextAdvancedAt=FMath::Max(NextAdvancedAt,FPlatformTime::Seconds()+Delay);
 }
 bPendingAdvanced=false;
 Status=Result.Status;Reply=MoveTemp(Result.Reply);
 bSpeechEntitled=!bPendingLocal&&Status==EMoonfallGeminiStatus::Answered&&!Reply.IsEmpty();
 bPendingLocal=false;bPendingVision=false;
 NextRequestAt=FMath::Max(NextRequestAt,FPlatformTime::Seconds()+MoonfallGeminiPolicy::Cooldown(Status));
 return true;
}
void FMoonfallGeminiClient::Cancel(){
 bPendingLocal=false;bPendingVision=false;
 bPendingAdvanced=false;
 bSpeechEntitled=false;
 if(Cancelled)*Cancelled=true;
 Pending=TFuture<FMoonfallGeminiResult>();Cancelled.Reset();
}
void FMoonfallGeminiClient::Timeout(){
 check(IsInGameThread());
 Cancel();Status=EMoonfallGeminiStatus::Timeout;
 NextRequestAt=FMath::Max(NextRequestAt,FPlatformTime::Seconds()+MoonfallGeminiPolicy::Cooldown(Status));
}

void FMoonfallGeminiClient::SpeechTimeout(){
 check(IsInGameThread());Cancel();RecordSpeechOutcome(false);
}

bool FMoonfallGeminiClient::BuildSpeechPayload(const FString& Reply,unsigned VoiceIdentity,int Mood,FString& Payload){
 Payload.Empty();
 if(!ValidText(Reply,MaxText))return false;
 static const TCHAR* Voices[]={TEXT("Puck"),TEXT("Charon"),TEXT("Kore"),TEXT("Aoede"),TEXT("Fenrir"),TEXT("Leda")};
 static const TCHAR* Styles[]={TEXT("calm and natural"),TEXT("uneasy but clear"),TEXT("afraid, softly"),TEXT("alert and measured"),TEXT("wary and restrained"),TEXT("stern and controlled"),TEXT("warm and friendly"),TEXT("sincere and confident")};
 auto Root=MakeShared<FJsonObject>();Root->SetStringField(TEXT("model"),TEXT("gemini-3.8-flash-lite-tts"));
 Root->SetBoolField(TEXT("store"),false);
 auto Style=MakeShared<FJsonObject>();Style->SetStringField(TEXT("type"),TEXT("speech_metadata"));
 Style->SetStringField(TEXT("style"),Styles[FMath::Clamp(Mood,0,7)]);
 auto Line=TextPart(Reply);Line->SetStringField(TEXT("type"),TEXT("text"));
 TArray<TSharedPtr<FJsonValue>> Annotations;Annotations.Add(MakeShared<FJsonValueObject>(Style));Line->SetArrayField(TEXT("annotations"),Annotations);
 auto Turn=MakeShared<FJsonObject>();Turn->SetStringField(TEXT("type"),TEXT("user_input"));
 TArray<TSharedPtr<FJsonValue>> Lines;Lines.Add(MakeShared<FJsonValueObject>(Line));Turn->SetArrayField(TEXT("content"),Lines);
 TArray<TSharedPtr<FJsonValue>> Input;Input.Add(MakeShared<FJsonValueObject>(Turn));Root->SetArrayField(TEXT("input"),Input);
 auto Format=MakeShared<FJsonObject>();Format->SetStringField(TEXT("type"),TEXT("audio"));
 Format->SetStringField(TEXT("mime_type"),TEXT("audio/l16"));Format->SetNumberField(TEXT("sample_rate"),24000);
 Root->SetObjectField(TEXT("response_format"),Format);
 auto Voice=MakeShared<FJsonObject>();Voice->SetStringField(TEXT("voice"),Voices[VoiceIdentity%UE_ARRAY_COUNT(Voices)]);
 TArray<TSharedPtr<FJsonValue>> VoicesJson;VoicesJson.Add(MakeShared<FJsonValueObject>(Voice));
 auto Config=MakeShared<FJsonObject>();Config->SetArrayField(TEXT("speech_config"),VoicesJson);Root->SetObjectField(TEXT("generation_config"),Config);
 return FJsonSerializer::Serialize(Root,TJsonWriterFactory<>::Create(&Payload))&&Payload.Len()<=8192;
}
bool FMoonfallGeminiClient::ParseSpeech(const FString& Json,TArray<uint8>& Pcm){
 Pcm.Reset();
 TArray<uint8> Accepted;
 if(Json.IsEmpty()||Json.Len()>MaxSpeechResponse)return false;
 TSharedPtr<FJsonObject> Root;
 if(!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json),Root)||!Root.IsValid())return false;
 FString State;
 if(!Root->TryGetStringField(TEXT("status"),State)||State!=TEXT("completed"))return false;
 const TArray<TSharedPtr<FJsonValue>>* Steps=nullptr;
 if(!Root->TryGetArrayField(TEXT("steps"),Steps)||!Steps)return false;
 for(const auto& Step:*Steps){
  const TSharedPtr<FJsonObject>* Obj=nullptr;
  FString Type;
  if(!Step.IsValid()||!Step->TryGetObject(Obj)||!Obj||!Obj->IsValid()||!(*Obj)->TryGetStringField(TEXT("type"),Type)||Type!=TEXT("model_output"))continue;
  const TArray<TSharedPtr<FJsonValue>>* Parts=nullptr;
  if(!(*Obj)->TryGetArrayField(TEXT("content"),Parts)||!Parts)continue;
  for(const auto& Part:*Parts){
   const TSharedPtr<FJsonObject>* Audio=nullptr;
   FString Mime,Data;
   if(!Part.IsValid()||!Part->TryGetObject(Audio)||!Audio||!Audio->IsValid()||!(*Audio)->TryGetStringField(TEXT("type"),Type)||Type!=TEXT("audio"))continue;
   if(!(*Audio)->TryGetStringField(TEXT("mime_type"),Mime)||!(Mime==TEXT("audio/l16")||Mime==TEXT("audio/l16;rate=24000"))||
      !(*Audio)->TryGetStringField(TEXT("data"),Data)||Data.Len()>MaxSpeechPcm*4/3+4)return false;
   TArray<uint8> Decoded;
   if(!FBase64::Decode(Data,Decoded)||Decoded.Num()<4800||Decoded.Num()%2||Decoded.Num()>MaxSpeechPcm)return false;
   if(!Accepted.IsEmpty())return false;
   Accepted=MoveTemp(Decoded);
  }
 }
 Pcm=MoveTemp(Accepted);return !Pcm.IsEmpty();
}
bool FMoonfallGeminiClient::StartSpeech(const FString& Reply,unsigned VoiceIdentity,int Mood){
 check(IsInGameThread());
 if(!bSpeechEntitled||Pending.IsValid())return false;
 bSpeechEntitled=false; // at most one synthesis request per successful dialogue.
 if(!MoonfallGeminiIntelligence::SpeechReady(FPlatformTime::Seconds(),NextSpeechAt))return false;
#if PLATFORM_WINDOWS
 const FString Key=ReadPersonalKey();
 FString Payload;
 if(Key.IsEmpty()||!BuildSpeechPayload(Reply,VoiceIdentity,Mood,Payload))return false;
 if(InFlight.Increment()!=1){InFlight.Decrement();return false;}
 Cancelled=MakeShared<FThreadSafeBool,ESPMode::ThreadSafe>(false);
 const auto Flag=Cancelled;
 Pending=Async(EAsyncExecution::ThreadPool,[Key,Payload,Flag](){
  struct FRelease {~FRelease(){InFlight.Decrement();}} Release;
  return CallGoogle(Key,Payload,*Flag,true);
 });
 return true;
#else
 return false;
#endif
}
bool FMoonfallGeminiClient::PollSpeech(TArray<uint8>& Pcm){
 check(IsInGameThread());Pcm.Reset();
 if(!Pending.IsValid())return true;
 if(!Pending.IsReady())return false;
 auto Result=Pending.Get();Pending=TFuture<FMoonfallGeminiResult>();Cancelled.Reset();
 RecordSpeechOutcome(Result.Status==EMoonfallGeminiStatus::Answered);
 if(Result.Status==EMoonfallGeminiStatus::Auth||Result.Status==EMoonfallGeminiStatus::Quota)
  NextRequestAt=FMath::Max(NextRequestAt,FPlatformTime::Seconds()+MoonfallGeminiPolicy::Cooldown(Result.Status));
 if(Result.Status==EMoonfallGeminiStatus::Answered)Pcm=MoveTemp(Result.AudioPcm);return true;
}
