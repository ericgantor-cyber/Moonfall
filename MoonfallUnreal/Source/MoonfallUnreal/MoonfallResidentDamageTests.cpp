// Native resident-damage tests use an isolated transient world, unlike dungeon schema tests.
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "MoonfallWorldNPC.h"
#include "Engine/World.h"
#include "Engine/DamageEvents.h"
#include "Misc/ScopeExit.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallProtectedResidentDamageTest,
 "Moonfall.World.ProtectedResidentDamage",
 EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FMoonfallProtectedResidentDamageTest::RunTest(const FString& Parameters)
{
 // Isolated transient world, no campaign map, saved progress or player slot.
 UWorld* World=UWorld::CreateWorld(EWorldType::Game,false);
 if(!TestNotNull(TEXT("Create isolated damage test world"),World))return false;
 ON_SCOPE_EXIT { World->DestroyWorld(false); };
 FActorSpawnParameters Spawn;
 Spawn.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
 AMoonfallWorldNPC* NPC=World->SpawnActor<AMoonfallWorldNPC>(
    AMoonfallWorldNPC::StaticClass(),FVector::ZeroVector,FRotator::ZeroRotator,Spawn);
 if(!TestNotNull(TEXT("Spawn resident fixture"),NPC))return false;
 NPC->SetCanBeDamaged(true);
 NPC->ResidentId=NAME_None;
 NPC->bEssentialQuestGiver=false;
 const FDamageEvent Generic;
 const FPointDamageEvent Point;
 const FRadialDamageEvent Radial;
 for(const TCHAR* Role:{TEXT("Merchant"),TEXT("Blacksmith"),TEXT("Innkeeper"),TEXT("Cook"),TEXT("Maid"),TEXT("QuestGiver")}){
  NPC->SocialRole=FName(Role);
  TestTrue(FString::Printf(TEXT("%s protected"),Role),NPC->IsProtectedResident());
  TestEqual(TEXT("Generic damage blocked"),NPC->TakeDamage(25.f,Generic,nullptr,nullptr),0.f);
  TestEqual(TEXT("Point damage blocked"),NPC->TakeDamage(25.f,Point,nullptr,nullptr),0.f);
  TestEqual(TEXT("Radial damage blocked"),NPC->TakeDamage(25.f,Radial,nullptr,nullptr),0.f);
 }
 for(const TCHAR* Role:{TEXT("Citizen"),TEXT("Guard"),TEXT("Scout"),TEXT("Tinker")}){
  NPC->SocialRole=FName(Role);
  TestFalse(FString::Printf(TEXT("Ordinary %s not protected"),Role),NPC->IsProtectedResident());
  TestEqual(TEXT("Ordinary generic damage delegates to Actor"),NPC->TakeDamage(25.f,Generic,nullptr,nullptr),25.f);
 }
 NPC->SocialRole=FName(TEXT("Citizen"));
 NPC->bEssentialQuestGiver=true;
 TestTrue(TEXT("Authored quest flag protects citizen"),NPC->IsProtectedResident());
 TestEqual(TEXT("Authored quest giver immune"),NPC->TakeDamage(25.f,Generic,nullptr,nullptr),0.f);
 NPC->bEssentialQuestGiver=false;
 NPC->ResidentId=FName(TEXT("Anvilkeeper"));
 TestTrue(TEXT("Catalog quest ID protects independently of role"),NPC->IsProtectedResident());
 TestEqual(TEXT("Catalog quest resident immune"),NPC->TakeDamage(25.f,Generic,nullptr,nullptr),0.f);
 NPC->ResidentId=NAME_None;
 TestFalse(TEXT("Removing all protection restores ordinary classification"),NPC->IsProtectedResident());
 TestEqual(TEXT("Ordinary damage restored"),NPC->TakeDamage(25.f,Generic,nullptr,nullptr),25.f);
 return !HasAnyErrors();
}

#endif
