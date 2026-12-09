#include "MoonfallGeminiClient.h"
#include "Misc/Base64.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallGeminiContractTest,"Moonfall.Accessibility.LocalNpcAIContract",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FMoonfallGeminiContractTest::RunTest(const FString& Parameters){
 FString Payload,Reply;

 TestTrue(TEXT("Local assistant reply accepted"),FMoonfallGeminiClient::ParseLocalReply(TEXT("{\"done\":true,\"message\":{\"role\":\"assistant\",\"content\":\"Hello, traveler.\"}}"),Reply));
 TestEqual(TEXT("Local visible reply"),Reply,FString(TEXT("Hello, traveler.")));
 TestFalse(TEXT("Local incomplete reply rejected"),FMoonfallGeminiClient::ParseLocalReply(TEXT("{\"done\":false,\"message\":{\"role\":\"assistant\",\"content\":\"Partial\"}}"),Reply));
 TestTrue(TEXT("Local failure clears stale reply"),Reply.IsEmpty());
 TestFalse(TEXT("Local wrong role rejected"),FMoonfallGeminiClient::ParseLocalReply(TEXT("{\"done\":true,\"message\":{\"role\":\"user\",\"content\":\"Invalid\"}}"),Reply));
 TestFalse(TEXT("Local empty answer rejected"),FMoonfallGeminiClient::ParseLocalReply(TEXT("{\"done\":true,\"message\":{\"role\":\"assistant\",\"content\":\" \"}}"),Reply));
 TestFalse(TEXT("Local malformed JSON rejected"),FMoonfallGeminiClient::ParseLocalReply(TEXT("{"),Reply));
 TestTrue(TEXT("Local oversized answer bounded"),FMoonfallGeminiClient::ParseLocalReply(TEXT("{\"done\":true,\"message\":{\"role\":\"assistant\",\"content\":\"")+FString::ChrN(600,'x')+TEXT("\"}}"),Reply));
 TestEqual(TEXT("Local reply limit"),Reply.Len(),512);

 TArray<FMoonfallGeminiTurn> History;
 for(int32 I=0;I<10;++I)History.Add({FString::Printf(TEXT("Question %d"),I),FString::Printf(TEXT("Answer %d"),I)});
 TestTrue(TEXT("Local text payload"),FMoonfallGeminiClient::BuildLocalPayload(TEXT("NPC"),TEXT("Hello"),History,Payload));
 TSharedPtr<FJsonObject> Root;
 TestTrue(TEXT("Valid local JSON"),FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Payload),Root)&&Root.IsValid());
 if(Root.IsValid()){
  const TArray<TSharedPtr<FJsonValue>>* Messages=nullptr;
  TestTrue(TEXT("Message history exists"),Root->TryGetArrayField(TEXT("messages"),Messages)&&Messages!=nullptr);
  if(Messages){
   TestEqual(TEXT("Six pairs plus system and current message"),Messages->Num(),14);
   if(Messages->Num()==14)TestEqual(TEXT("Old history omitted"),(*Messages)[1]->AsObject()->GetStringField(TEXT("content")),FString(TEXT("Question 4")));
  }
 }
 TestFalse(TEXT("No stale local image"),Payload.Contains(TEXT("images")));
 using Mode=MoonfallLocalAIProfile::Mode;
 for(const auto Profile:{Mode::Light,Mode::Rich}){
  TestTrue(TEXT("Profile payload"),FMoonfallGeminiClient::BuildLocalPayload(TEXT("NPC"),TEXT("Hello"),History,Payload,{},Profile));
  Root.Reset();
  if(FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Payload),Root)&&Root.IsValid()){
   const auto Options=Root->GetObjectField(TEXT("options"));
   TestEqual(TEXT("Profile context"),int32(Options->GetNumberField(TEXT("num_ctx"))),Profile==Mode::Light?4096:8192);
   TestEqual(TEXT("Profile output"),int32(Options->GetNumberField(TEXT("num_predict"))),Profile==Mode::Light?64:192);
   TestEqual(TEXT("Profile history"),Root->GetArrayField(TEXT("messages")).Num(),Profile==Mode::Light?8:14);
  }else AddError(TEXT("Profile JSON failed"));
 }
 TArray<uint8> Jpeg={0xff,0xd8,0xff,0xd9};
 TestTrue(TEXT("Local scene payload"),FMoonfallGeminiClient::BuildLocalPayload(TEXT("NPC"),TEXT("Look around"),History,Payload,Jpeg));
 TestTrue(TEXT("Local image attached"),Payload.Contains(TEXT("images"))&&Payload.Contains(FBase64::Encode(Jpeg)));
 TestFalse(TEXT("No cloud envelope"),Payload.Contains(TEXT("inlineData")));
 Root.Reset();
 TestTrue(TEXT("Vision JSON valid"),FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Payload),Root)&&Root.IsValid());
 if(Root.IsValid()){
  const auto& Messages=Root->GetArrayField(TEXT("messages"));
  TestEqual(TEXT("Vision reserves context with three pairs"),Messages.Num(),8);
  if(Messages.Num()==8)TestEqual(TEXT("Vision retains latest turns"),Messages[1]->AsObject()->GetStringField(TEXT("content")),FString(TEXT("Question 7")));
 }
 TArray<FMoonfallGeminiTurn> Large;
 for(int32 I=0;I<6;++I)Large.Add({FString::ChrN(512,'a'),FString::ChrN(512,'b')});
 TestTrue(TEXT("Long history fits by dropping older pairs"),FMoonfallGeminiClient::BuildLocalPayload(FString::ChrN(1000,'s'),TEXT("Question"),Large,Payload));
 Root.Reset();
 if(FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Payload),Root)&&Root.IsValid())
  TestEqual(TEXT("Three complete long pairs"),Root->GetArrayField(TEXT("messages")).Num(),8);
 else AddError(TEXT("Long history JSON failed"));
 TestTrue(TEXT("Fresh facts preserved despite history budget"),Payload.Contains(FString::ChrN(1000,'s')));

 const TArray<uint8> BadJpeg={0,1,2,3};
 TestFalse(TEXT("Reject malformed local image"),FMoonfallGeminiClient::BuildLocalPayload(TEXT("NPC"),TEXT("Look"),History,Payload,BadJpeg));
 TestTrue(TEXT("Invalid payload cleared"),Payload.IsEmpty());
 TestFalse(TEXT("Reject oversize question"),FMoonfallGeminiClient::BuildLocalPayload(TEXT("NPC"),FString::ChrN(513,'x'),History,Payload));
 TestFalse(TEXT("Reject empty question"),FMoonfallGeminiClient::BuildLocalPayload(TEXT("NPC"),TEXT(" "),History,Payload));
 TestEqual(TEXT("Cloud deadline unchanged"),MoonfallGeminiPolicy::RequestSeconds(false,false),25.0);
 TestEqual(TEXT("Local text deadline"),MoonfallGeminiPolicy::RequestSeconds(true,false),60.0);
 TestEqual(TEXT("Local vision deadline"),MoonfallGeminiPolicy::RequestSeconds(true,true),90.0);
 TestFalse(TEXT("Cold local model still waiting"),MoonfallGeminiPolicy::RequestExpired(69.9,10.0,true,false));
 TestTrue(TEXT("Local text deadline reached"),MoonfallGeminiPolicy::RequestExpired(70.0,10.0,true,false));
 TestFalse(TEXT("Local vision still waiting"),MoonfallGeminiPolicy::RequestExpired(99.9,10.0,true,true));
 TestTrue(TEXT("Local vision deadline reached"),MoonfallGeminiPolicy::RequestExpired(100.0,10.0,true,true));
 TestTrue(TEXT("Clock reversal rejected"),MoonfallGeminiPolicy::RequestExpired(9.0,10.0,true,true));
 TestTrue(TEXT("Cloud vision deadline unchanged"),MoonfallGeminiPolicy::RequestExpired(35.0,10.0,false,true));
 using S=EMoonfallGeminiStatus;
 TestTrue(TEXT("Success"),MoonfallGeminiPolicy::HttpStatus(200)==S::Answered);
 TestTrue(TEXT("Unauthorized"),MoonfallGeminiPolicy::HttpStatus(401)==S::Auth);
 TestTrue(TEXT("Forbidden"),MoonfallGeminiPolicy::HttpStatus(403)==S::Auth);
 TestTrue(TEXT("Rate limit"),MoonfallGeminiPolicy::HttpStatus(429)==S::Quota);
 TestTrue(TEXT("Unavailable"),MoonfallGeminiPolicy::HttpStatus(503)==S::Unavailable);
 TestTrue(TEXT("Bad request"),MoonfallGeminiPolicy::HttpStatus(400)==S::Rejected);
 TestEqual(TEXT("Quota backoff"),MoonfallGeminiPolicy::Cooldown(S::Quota),60.0);
 TestEqual(TEXT("Timeout backoff"),MoonfallGeminiPolicy::Cooldown(S::Timeout),10.0);
 TestFalse(TEXT("No early retry"),MoonfallGeminiPolicy::CanStart(9.9,10.0));
 TestTrue(TEXT("Retry at deadline"),MoonfallGeminiPolicy::CanStart(10.0,10.0));
 return true;
}
#endif
