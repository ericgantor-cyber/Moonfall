#include "MoonfallGeminiClient.h"
#include "Misc/Base64.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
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
#endif

namespace {
 constexpr int32 MaxText=512,MaxResponse=65536,MaxJpeg=131072;
 FThreadSafeCounter InFlight;
 // Game-thread-owned local request cooldown.
 double NextRequestAt=0.0;
 MoonfallLocalAIProfile::Mode ConfiguredProfile(){
  FString Value;
  FParse::Value(FCommandLine::Get(),TEXT("MoonfallLocalAI="),Value);
  if(Value==TEXT("Light"))return MoonfallLocalAIProfile::Mode::Light;
  if(Value==TEXT("Rich"))return MoonfallLocalAIProfile::Mode::Rich;
  return MoonfallLocalAIProfile::Mode::Balanced;
 }
 bool ValidText(const FString& S,int32 Max){return !S.TrimStartAndEnd().IsEmpty()&&S.Len()<=Max;}
 bool ValidJpeg(const TArray<uint8>& Bytes){
  return Bytes.Num()>=4&&Bytes.Num()<=MaxJpeg&&Bytes[0]==0xff&&Bytes[1]==0xd8
    &&Bytes[Bytes.Num()-2]==0xff&&Bytes.Last()==0xd9;
 }
#if PLATFORM_WINDOWS
 struct FInternetHandle {
  HINTERNET Handle=nullptr;
  explicit FInternetHandle(HINTERNET Value):Handle(Value){}
  ~FInternetHandle(){if(Handle)WinHttpCloseHandle(Handle);}
  FInternetHandle(const FInternetHandle&)=delete;
  FInternetHandle& operator=(const FInternetHandle&)=delete;
 };

 EMoonfallGeminiStatus LocalTransportFailure(DWORD Error){
  if(Error==ERROR_WINHTTP_TIMEOUT)return EMoonfallGeminiStatus::Timeout;
  if(Error==ERROR_WINHTTP_CANNOT_CONNECT||Error==ERROR_WINHTTP_CONNECTION_ERROR)
   return EMoonfallGeminiStatus::RuntimeOffline;
  return EMoonfallGeminiStatus::Unavailable;
 }

 // Fixed loopback transport: accepts a requested game scene; never sends raw microphone data or credentials.
 FMoonfallGeminiResult CallLocal(const FString& System,const FString& Question,
      const TArray<FMoonfallGeminiTurn>& History,const TArray<uint8>& SceneJpeg,const FThreadSafeBool& Cancelled,MoonfallLocalAIProfile::Mode Profile){
  const double Begin=FPlatformTime::Seconds();
  const bool bVision=!SceneJpeg.IsEmpty();
  auto Expired=[&](){return bool(Cancelled)||MoonfallGeminiPolicy::RequestExpired(FPlatformTime::Seconds(),Begin,true,bVision);};
  FString Payload;
  if(!FMoonfallGeminiClient::BuildLocalPayload(System,Question,History,Payload,SceneJpeg,Profile)||Expired())return {};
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
  if(Expired())return {};
  if(!WinHttpSendRequest(Request.Handle,L"Content-Type: application/json\r\n",DWORD(-1),
       const_cast<ANSICHAR*>(Utf8.Get()),DWORD(Utf8.Length()),DWORD(Utf8.Length()),0))return {FString(),LocalTransportFailure(GetLastError())};
  if(Expired())return {};
  if(!WinHttpReceiveResponse(Request.Handle,nullptr))return {FString(),LocalTransportFailure(GetLastError())};
  DWORD Code=0,Size=sizeof(Code);
  if(!WinHttpQueryHeaders(Request.Handle,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,
      WINHTTP_HEADER_NAME_BY_INDEX,&Code,&Size,WINHTTP_NO_HEADER_INDEX))return {FString(),LocalTransportFailure(GetLastError())};
  if(Code!=200)return {FString(),MoonfallGeminiPolicy::LocalHttpStatus(Code)};
  TArray<uint8> Bytes;
  while(!Expired()){
   uint8 Chunk[4096];DWORD Read=0;
   if(!WinHttpReadData(Request.Handle,Chunk,sizeof(Chunk),&Read))return {FString(),LocalTransportFailure(GetLastError())};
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

#endif
}
#if PLATFORM_WINDOWS
#include "Windows/HideWindowsPlatformTypes.h"
#endif

bool FMoonfallGeminiClient::BuildLocalPayload(const FString& System,const FString& Question,const TArray<FMoonfallGeminiTurn>& History,FString& Payload,const TArray<uint8>& SceneJpeg,MoonfallLocalAIProfile::Mode Profile){
  Payload.Empty();
  if(!ValidText(System,2048)||!ValidText(Question,MaxText)||(!SceneJpeg.IsEmpty()&&!ValidJpeg(SceneJpeg)))return false;
  auto Root=MakeShared<FJsonObject>();
  Root->SetStringField(TEXT("model"),TEXT("gemma3:4b"));
  Root->SetBoolField(TEXT("stream"),false);
  const bool bVision=!SceneJpeg.IsEmpty();
  const auto Budget=MoonfallLocalAIProfile::For(Profile,bVision);
  Root->SetStringField(TEXT("keep_alive"),UTF8_TO_TCHAR(Budget.KeepAlive));
  auto Options=MakeShared<FJsonObject>();
  Options->SetNumberField(TEXT("num_predict"),Budget.Output);
  Options->SetNumberField(TEXT("num_ctx"),Budget.Context);
  Options->SetNumberField(TEXT("temperature"),SceneJpeg.IsEmpty()?0.65:0.25);
  Root->SetObjectField(TEXT("options"),Options);
  TArray<TSharedPtr<FJsonValue>> Messages;
  auto Add=[&](const TCHAR* Role,const FString& Value){
   auto M=MakeShared<FJsonObject>();
   M->SetStringField(TEXT("role"),Role);M->SetStringField(TEXT("content"),Value);
   Messages.Add(MakeShared<FJsonValueObject>(M));
  };
  Add(TEXT("system"),System);
  // Bound recent complete turns by UTF-8 bytes, not UTF-16 character count.
  // This is a conservative input-size heuristic, not exact model tokenization.
  const int32 MaxPairs=Budget.Pairs;
  int32 Remaining=FMath::Max(0,Budget.Bytes-FTCHARToUTF8(*System).Length()-FTCHARToUTF8(*Question).Length());
  TArray<int32> Selected;
  for(int32 I=History.Num()-1;I>=FMath::Max(0,History.Num()-6)&&Selected.Num()<MaxPairs;--I){
   const auto& Turn=History[I];
   if(!ValidText(Turn.Question,MaxText)||!ValidText(Turn.Reply,MaxText))continue;
   const int32 Cost=FTCHARToUTF8(*Turn.Question).Length()+FTCHARToUTF8(*Turn.Reply).Length()+64;
   if(Cost>Remaining)break;
   Remaining-=Cost;Selected.Add(I);
  }
  for(int32 I=Selected.Num()-1;I>=0;--I){
   const auto& Turn=History[Selected[I]];
   Add(TEXT("user"),Turn.Question);Add(TEXT("assistant"),Turn.Reply);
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
bool FMoonfallGeminiClient::Start(const FString& SystemInstruction,const FString& Question,const TArray<FMoonfallGeminiTurn>& History,const TArray<uint8>& SceneJpeg){
 check(IsInGameThread());
 if(Pending.IsValid()){Status=EMoonfallGeminiStatus::Busy;return false;}
#if PLATFORM_WINDOWS
  if(!ValidText(SystemInstruction,2048)||!ValidText(Question,MaxText)||(!SceneJpeg.IsEmpty()&&!ValidJpeg(SceneJpeg))){
   Status=EMoonfallGeminiStatus::Rejected;return false;
  }
  if(!MoonfallGeminiPolicy::CanStart(FPlatformTime::Seconds(),NextRequestAt)){Status=EMoonfallGeminiStatus::CoolingDown;return false;}
  if(InFlight.Increment()!=1){InFlight.Decrement();Status=EMoonfallGeminiStatus::Busy;return false;}
  bPendingVision=!SceneJpeg.IsEmpty();
  Status=EMoonfallGeminiStatus::Thinking;NextRequestAt=FPlatformTime::Seconds()+2.0;
  Cancelled=MakeShared<FThreadSafeBool,ESPMode::ThreadSafe>(false);
  const auto Flag=Cancelled;
  const auto Profile=ConfiguredProfile();
  Pending=Async(EAsyncExecution::ThreadPool,[SystemInstruction,Question,History,SceneJpeg,Flag,Profile](){
   struct FRelease {~FRelease(){InFlight.Decrement();}} Release;
   return CallLocal(SystemInstruction,Question,History,SceneJpeg,*Flag,Profile);
  });
  return true;
#else
 Status=EMoonfallGeminiStatus::Unavailable;return false;
#endif
}
bool FMoonfallGeminiClient::Poll(FString& Reply){
 check(IsInGameThread());Reply.Empty();
 if(!Pending.IsValid())return true;
 if(!Pending.IsReady())return false;
 auto Result=Pending.Get();Pending=TFuture<FMoonfallGeminiResult>();Cancelled.Reset();
 Status=Result.Status;Reply=MoveTemp(Result.Reply);
 bPendingVision=false;
 NextRequestAt=FMath::Max(NextRequestAt,FPlatformTime::Seconds()+MoonfallGeminiPolicy::Cooldown(Status));
 return true;
}
void FMoonfallGeminiClient::Cancel(){
 bPendingVision=false;
 if(Cancelled)*Cancelled=true;
 Pending=TFuture<FMoonfallGeminiResult>();Cancelled.Reset();
}
void FMoonfallGeminiClient::Timeout(){
 check(IsInGameThread());
 Cancel();Status=EMoonfallGeminiStatus::Timeout;
 NextRequestAt=FMath::Max(NextRequestAt,FPlatformTime::Seconds()+MoonfallGeminiPolicy::Cooldown(Status));
}

