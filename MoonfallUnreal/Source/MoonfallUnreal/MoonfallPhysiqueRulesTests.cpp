#include "MoonfallPhysiqueRules.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include <limits>
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallPhysiqueRulesTest,"Moonfall.Character.CustomPlayerPhysique",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FMoonfallPhysiqueRulesTest::RunTest(const FString& Parameters) {
 using namespace MoonfallPhysique;
 TestEqual(TEXT("Old save starts unchanged"),Sanitize(0.f),0.f);
 TestEqual(TEXT("Invalid saved value"),Sanitize(std::numeric_limits<float>::quiet_NaN()),0.f);
 TestEqual(TEXT("No negative gain"),Advance(0.5f,-1.f),0.5f);
 TestEqual(TEXT("No infinite gain"),Advance(0.5f,std::numeric_limits<float>::infinity()),0.5f);
 TestTrue(TEXT("Workout grows gradually"),FMath::IsNearlyEqual(Advance(0.f,0.02f),0.02f));
 TestTrue(TEXT("Huge gain capped per action"),FMath::IsNearlyEqual(Advance(0.f,1000.f),0.02f));
 TestEqual(TEXT("Physique capped"),Advance(0.999f,0.02f),1.f);
 TestTrue(TEXT("Upper workout targets upper body"),Workout(0).Upper>Workout(0).Core&&Workout(0).Legs==0.f);
 TestTrue(TEXT("Leg workout targets legs"),Workout(2).Legs>Workout(2).Core&&Workout(2).Upper==0.f);
 TestTrue(TEXT("Endurance prioritizes conditioning"),Workout(3).Conditioning>Workout(3).Legs);
 TestFalse(TEXT("Invalid workout"),ValidWorkout(5));
 TestEqual(TEXT("Invalid workout gives nothing"),Workout(-1).Upper,0.f);
 TestTrue(TEXT("Legacy whole body preserved"),FMath::IsNearlyEqual(WholeBody(0.6f,0.6f,0.6f),0.6f));
 TestTrue(TEXT("Aggregate safely clamps"),FMath::IsNearlyEqual(WholeBody(5.f,-5.f,1.f),2.f/3.f));
 return true;
}
#endif
