#include "MoonfallGeminiClient.h"
#include "MoonfallGeminiMedia.h"
#include "Misc/Base64.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallGeminiContractTest,"Moonfall.Accessibility.GeminiTextContract",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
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

 // Synthetic fixtures only; never read or mutate actual credentials in tests.
 TestTrue(TEXT("Valid opaque key format"),FMoonfallGeminiClient::IsCredentialFormatValid(FString::ChrN(32,'x')));
 TestFalse(TEXT("Empty key rejected"),FMoonfallGeminiClient::IsCredentialFormatValid(FString()));
 TestFalse(TEXT("Short key rejected"),FMoonfallGeminiClient::IsCredentialFormatValid(TEXT("short")));
 TestFalse(TEXT("Oversized key rejected"),FMoonfallGeminiClient::IsCredentialFormatValid(FString::ChrN(257,'x')));
 TestFalse(TEXT("Header injection rejected"),FMoonfallGeminiClient::IsCredentialFormatValid(FString::ChrN(32,'x')+TEXT("\r\n")));
 TestFalse(TEXT("Whitespace rejected"),FMoonfallGeminiClient::IsCredentialFormatValid(FString::ChrN(32,'x')+TEXT(" ")));
 TArray<FMoonfallGeminiTurn> History;
 for(int32 I=0;I<10;++I){
  FMoonfallGeminiTurn Turn;
  Turn.Question=FString::Printf(TEXT("Question %d"),I);
  Turn.Reply=FString::Printf(TEXT("Answer %d"),I);
  History.Add(MoveTemp(Turn));
 }
 TestTrue(TEXT("Valid payload"),FMoonfallGeminiClient::BuildPayload(TEXT("You are Nyra."),TEXT("Tell me a story."),History,Payload));
 TSharedPtr<FJsonObject> Root;
 TestTrue(TEXT("Valid JSON"),FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Payload),Root)&&Root.IsValid());
 if(Root.IsValid()){
  const TArray<TSharedPtr<FJsonValue>>* Contents=nullptr;
  TestTrue(TEXT("Contents exist"),Root->TryGetArrayField(TEXT("contents"),Contents)&&Contents!=nullptr);
  if(Contents){
   TestEqual(TEXT("Eight prior pairs plus current question"),Contents->Num(),17);
   if(Contents->Num()==17){
    TestEqual(TEXT("User role"),(*Contents)[0]->AsObject()->GetStringField(TEXT("role")),FString(TEXT("user")));
    TestEqual(TEXT("Model role"),(*Contents)[1]->AsObject()->GetStringField(TEXT("role")),FString(TEXT("model")));
   }
  }
  TestFalse(TEXT("No tools"),Root->HasField(TEXT("tools")));
  TestFalse(TEXT("No audio"),Payload.Contains(TEXT("inlineData")));
 }
 TestTrue(TEXT("Advanced thinking for contextual request"),Payload.Contains(TEXT("low")));
 TestTrue(TEXT("Short fast request"),FMoonfallGeminiClient::BuildPayload(TEXT("NPC"),TEXT("Hello"),{},Payload));
 TestTrue(TEXT("Fast thinking level"),Payload.Contains(TEXT("minimal")));
 TestTrue(TEXT("Force fast during advanced outage"),FMoonfallGeminiClient::BuildPayload(TEXT("NPC"),TEXT("Question"),History,Payload,{},{},true,true));
 TestTrue(TEXT("Fallback thinking matches selected model"),Payload.Contains(TEXT("minimal")));
 TestFalse(TEXT("Reject oversize question"),FMoonfallGeminiClient::BuildPayload(TEXT("NPC"),FString::ChrN(513,'x'),History,Payload));
 TestFalse(TEXT("Reject empty question"),FMoonfallGeminiClient::BuildPayload(TEXT("NPC"),TEXT(" "),History,Payload));
 TestTrue(TEXT("Extract visible response"),FMoonfallGeminiClient::ParseReply(TEXT("{\"candidates\":[{\"finishReason\":\"STOP\",\"content\":{\"parts\":[{\"thought\":true,\"text\":\"private\"},{\"text\":\"Hello, traveler.\"}]}}]}"),Reply));
 TestEqual(TEXT("Thought omitted"),Reply,FString(TEXT("Hello, traveler.")));
 TestFalse(TEXT("Reject blocked"),FMoonfallGeminiClient::ParseReply(TEXT("{\"candidates\":[{\"finishReason\":\"SAFETY\",\"content\":{\"parts\":[{\"text\":\"no\"}]}}]}"),Reply));
 TestFalse(TEXT("Reject malformed"),FMoonfallGeminiClient::ParseReply(TEXT("not JSON"),Reply));
 TestFalse(TEXT("Reject oversized"),FMoonfallGeminiClient::ParseReply(FString::ChrN(65537,'x'),Reply));
 using namespace MoonfallGeminiMedia;
 uint8 Head[WavHeaderBytes]{};
 TestTrue(TEXT("Valid PCM WAV header"),Header(Head,3200));
 TArray<uint8> Wav;Wav.Append(Head,WavHeaderBytes);Wav.AddZeroed(3200);
 TArray<uint8> Jpeg={0xff,0xd8,0xff,0xd9};
 TestTrue(TEXT("Local scene payload"),FMoonfallGeminiClient::BuildLocalPayload(TEXT("NPC"),TEXT("Look around"),History,Payload,Jpeg));
 TestTrue(TEXT("Local image attached"),Payload.Contains(TEXT("images"))&&Payload.Contains(FBase64::Encode(Jpeg)));
 TestFalse(TEXT("No cloud media envelope"),Payload.Contains(TEXT("inlineData")));
 TestTrue(TEXT("Local text payload"),FMoonfallGeminiClient::BuildLocalPayload(TEXT("NPC"),TEXT("Hello"),History,Payload));
 TestFalse(TEXT("No stale local image"),Payload.Contains(TEXT("images")));
 const TArray<uint8> BadJpeg={0,1,2,3};
 TestFalse(TEXT("Reject malformed local image"),FMoonfallGeminiClient::BuildLocalPayload(TEXT("NPC"),TEXT("Look"),History,Payload,BadJpeg));
 TestTrue(TEXT("Invalid local payload cleared"),Payload.IsEmpty());
 TestTrue(TEXT("Multimodal request"),FMoonfallGeminiClient::BuildPayload(TEXT("NPC"),TEXT("Look around"),History,Payload,Wav,Jpeg));
 TestTrue(TEXT("Audio attached"),Payload.Contains(TEXT("audio/wav")));
 TestTrue(TEXT("Scene attached"),Payload.Contains(TEXT("image/jpeg")));
 Wav[0]=0;
 TestFalse(TEXT("Reject malformed WAV"),FMoonfallGeminiClient::BuildPayload(TEXT("NPC"),TEXT("Question"),History,Payload,Wav,{}));
 Jpeg[0]=0;
 TestFalse(TEXT("Reject malformed image"),FMoonfallGeminiClient::BuildPayload(TEXT("NPC"),TEXT("Question"),History,Payload,{},Jpeg));
 TestTrue(TEXT("Text fallback"),FMoonfallGeminiClient::BuildPayload(TEXT("NPC"),TEXT("Question"),History,Payload));
 TestFalse(TEXT("No stale media"),Payload.Contains(TEXT("inlineData")));
 TestTrue(TEXT("Speech request"),FMoonfallGeminiClient::BuildSpeechPayload(TEXT("Welcome, traveler."),2,6,Payload));
 TestTrue(TEXT("Stable Kore voice"),Payload.Contains(TEXT("Kore")));
 TestTrue(TEXT("Warm acting"),Payload.Contains(TEXT("warm and friendly")));
 TestTrue(TEXT("Raw PCM"),Payload.Contains(TEXT("audio/l16")));
 TestTrue(TEXT("Current TTS model"),Payload.Contains(TEXT("gemini-3.8-flash-lite-tts")));
 TestFalse(TEXT("Reject empty speech"),FMoonfallGeminiClient::BuildSpeechPayload(TEXT(" "),0,0,Payload));
 TArray<uint8> Samples;Samples.AddZeroed(4800);
 const FString Encoded=FBase64::Encode(Samples);
 const FString SpeechJson=TEXT("{\"status\":\"completed\",\"steps\":[{\"type\":\"model_output\",\"content\":[{\"type\":\"audio\",\"mime_type\":\"audio/l16\",\"data\":\"")+Encoded+TEXT("\"}]}]}");
 TArray<uint8> Decoded;
 TestTrue(TEXT("Decode PCM response"),FMoonfallGeminiClient::ParseSpeech(SpeechJson,Decoded));
 TestEqual(TEXT("Exact decoded size"),Decoded.Num(),4800);
 const FString DoubleAudio=TEXT("{\"status\":\"completed\",\"steps\":[{\"type\":\"model_output\",\"content\":[{\"type\":\"audio\",\"mime_type\":\"audio/l16\",\"data\":\"")+Encoded+TEXT("\"},{\"type\":\"audio\",\"mime_type\":\"audio/l16\",\"data\":\"")+Encoded+TEXT("\"}]}]}");
 TestFalse(TEXT("Reject ambiguous multiple speech parts"),FMoonfallGeminiClient::ParseSpeech(DoubleAudio,Decoded));
 TestTrue(TEXT("No partial speech survives rejection"),Decoded.IsEmpty());

 TestFalse(TEXT("Reject incomplete response"),FMoonfallGeminiClient::ParseSpeech(TEXT("{\"status\":\"failed\"}"),Decoded));
 TestTrue(TEXT("Clear stale speech"),Decoded.IsEmpty());
 TestFalse(TEXT("Reject non PCM"),FMoonfallGeminiClient::ParseSpeech(TEXT("{\"status\":\"completed\",\"steps\":[{\"type\":\"model_output\",\"content\":[{\"type\":\"audio\",\"mime_type\":\"audio/wav\",\"data\":\"AAAA\"}]}]}"),Decoded));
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
