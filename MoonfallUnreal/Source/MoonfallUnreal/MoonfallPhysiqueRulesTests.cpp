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
 TestTrue(TEXT("Gradual initial growth"),FMath::IsNearlyEqual(Advance(0.f,0.02f),0.02f));
 TestTrue(TEXT("Huge gain capped per action"),FMath::IsNearlyEqual(Advance(0.f,1000.f),0.02f));
 TestEqual(TEXT("Physique capped"),Advance(0.999f,0.02f),1.f);
 TestTrue(TEXT("Advanced growth slows"),Advance(0.8f,0.01f)-0.8f<Advance(0.f,0.01f));
 TestEqual(TEXT("Idle movement gives nothing"),Movement(0).Conditioning,0.f);
 TestTrue(TEXT("Input-aligned movement qualifies"),HasAlignedMovement(100,0,0,1,0,0));
 TestTrue(TEXT("Intentional diving qualifies"),HasAlignedMovement(0,0,-100,0,0,-1));
 TestFalse(TEXT("Opposing forced motion rejected"),HasAlignedMovement(-100,0,0,1,0,0));
 TestFalse(TEXT("Perpendicular motion rejected"),HasAlignedMovement(0,100,0,1,0,0));
 TestFalse(TEXT("No input rejected"),HasAlignedMovement(100,0,0,0,0,0));
 TestFalse(TEXT("Stationary threshold rejected"),HasAlignedMovement(40,0,0,1,0,0));
 TestEqual(TEXT("Invalid movement gives nothing"),Movement(42).Legs,0.f);
 TestTrue(TEXT("Sprint exceeds walking"),Movement(2).Legs>Movement(1).Legs);
 TestTrue(TEXT("Swimming develops whole body"),Movement(3).Upper>0.f&&Movement(3).Core>0.f&&Movement(3).Legs>0.f);
 TestTrue(TEXT("Melee prioritizes upper body"),Melee(false).Upper>Melee(false).Legs);
 TestTrue(TEXT("Higher tier exertion"),Melee(true).Upper>Melee(false).Upper);
 TestTrue(TEXT("Legacy whole body preserved"),FMath::IsNearlyEqual(WholeBody(0.6f,0.6f,0.6f),0.6f));
 TestTrue(TEXT("Aggregate safely clamps"),FMath::IsNearlyEqual(WholeBody(5.f,-5.f,1.f),2.f/3.f));
 TestEqual(TEXT("Subpercent changes share visual key"),VisualKey(0.001f,0.f,0.f,0.f),VisualKey(0.009f,0.f,0.f,0.f));
 TestTrue(TEXT("Independent regional key"),VisualKey(0.1f,0.f,0.f,0.f)!=VisualKey(0.f,0.1f,0.f,0.f));
 TestEqual(TEXT("Max key"),VisualKey(1.f,1.f,1.f,1.f),104060400);
 TestTrue(TEXT("Whole body fallback with incomplete regions"),UseWholeBody(false,true));
 TestFalse(TEXT("Full region set overrides whole"),UseWholeBody(true,true));
 TestFalse(TEXT("Partial regions work without whole target"),UseWholeBody(false,false));
 float Seconds=0.f;
 TestFalse(TEXT("Hitch cannot grant full second"),AccumulateMovement(Seconds,10.f));
 TestFalse(TEXT("Invalid delta no reward"),AccumulateMovement(Seconds,std::numeric_limits<float>::quiet_NaN()));
 TestFalse(TEXT("Half second"),AccumulateMovement(Seconds,0.25f));
 TestFalse(TEXT("Three quarters"),AccumulateMovement(Seconds,0.25f));
 TestTrue(TEXT("One active second"),AccumulateMovement(Seconds,0.25f));
 TestEqual(TEXT("No residual time after full second"),Seconds,0.f);
 TestFalse(TEXT("No repeated armor scan before interval"),VisualRefreshDue(4.5f,NextVisualRefresh(4.f)));
 TestTrue(TEXT("Refresh late armor at interval"),VisualRefreshDue(5.f,NextVisualRefresh(4.f)));
 TestTrue(TEXT("Recover visual refresh after clock reset"),VisualRefreshDue(1.f,NextVisualRefresh(20.f)));
 TestFalse(TEXT("Invalid current time suppresses scan"),VisualRefreshDue(std::numeric_limits<float>::quiet_NaN(),5.f));
 const float First=BlendVisual(0.f,1.f,0.1f);
 TestTrue(TEXT("Visual growth starts smoothly"),First>0.f&&First<1.f);
 TestTrue(TEXT("Blend never overshoots"),BlendVisual(First,1.f,0.25f)<=1.f);
 TestTrue(TEXT("Blend supports restoring lower target"),BlendVisual(1.f,0.f,0.1f)<1.f);
 TestEqual(TEXT("Invalid blend time leaves visual stable"),BlendVisual(0.4f,1.f,std::numeric_limits<float>::quiet_NaN()),0.4f);
 TestEqual(TEXT("Tiny residual snaps to target"),BlendVisual(0.99995f,1.f,0.1f),1.f);
 float Visible=0.f;
 for(int32 I=0;I<100;++I)Visible=BlendVisual(Visible,0.8f,0.1f);
 TestEqual(TEXT("Visible growth converges exactly to earned value"),Visible,0.8f);
 return true;
}
#endif
