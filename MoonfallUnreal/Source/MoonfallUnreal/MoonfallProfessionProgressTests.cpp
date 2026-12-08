#include "MoonfallProfessionProgress.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include <limits>

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMoonfallProfessionProgressTest,"Moonfall.Traversal.ProfessionRankProgress",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FMoonfallProfessionProgressTest::RunTest(const FString& Parameters)
{
 using namespace MoonfallProfessionProgress;
 for(int Id=0;Id<TrackCount;++Id) {
  for(int Count=-1;Count<=100;++Count) {
   const auto P=Progress(Id,Count);
   const int Rank=Id==0?MoonfallFishing::Rank(Count):MoonfallOceanGathering::GatheringRank(Count);
   TestEqual(TEXT("Display follows gameplay rank"),P.Rank,Rank);
   TestTrue(TEXT("Progress fraction bounded"),P.Fraction()>=0.f&&P.Fraction()<=1.f);
   TestTrue(TEXT("Progress counters bounded"),P.WithinRank>=0&&P.WithinRank<=P.Required);
   if(!P.Maxed()) {
    TestTrue(TEXT("Positive next rank distance"),P.Remaining>0);
    TestEqual(TEXT("Next rank threshold"),Progress(Id,FMath::Max(0,Count)+P.Remaining).Rank,P.Rank+1);
   } else TestEqual(TEXT("Max rank has no next threshold"),P.Remaining,0);
  }
  TestTrue(TEXT("Large lifetime action counts cap safely"),Progress(Id,std::numeric_limits<int>::max()).Maxed());
 }
 for(int Id=0;Id<TrackCount;++Id)for(int Found=0;Found<=10;++Found)for(int Actions=0;Actions<=100;++Actions){
  const int Step=Id==0?3:4;const int Limit=RecipeRankLimit(Found);
  const auto P=Progress(Id,Actions,Found);
  const int Expected=FMath::Min(Limit,FMath::Min(10,1+Actions/Step));
  if(P.Rank!=Expected||P.RecipeRequired!=(Limit<10&&Actions>=Limit*Step)){
   AddError(TEXT("Discovery gated rank mismatch"));return false;
  }
 }
 for(int Id=0;Id<TrackCount;++Id)for(int Found=0;Found<=10;++Found)
  for(int Actions=0;Actions<=100;++Actions)for(int Target=1;Target<=10;++Target){
   const auto Plan=PlanRank(Id,Actions,Found,Target);
   const auto Now=Progress(Id,Actions,Found);
   if(!Plan.Valid||Plan.CurrentRank!=Now.Rank||Plan.Ready()!=(Now.Rank>=Target)
     ||Progress(Id,Actions+Plan.MissingActions,Found+Plan.MissingFolios).Rank<Target
     ||Plan.RankAfterNextFolio!=Progress(Id,Actions,FMath::Min(9,Found+1)).Rank){
    AddError(TEXT("Rank plan mismatch"));return false;
   }
  }
 for(int Found=0;Found<=10;++Found)for(int Actions=0;Actions<=100;++Actions){
  const int R=Progress(3,Actions,Found).Rank;
  TestEqual(TEXT("Meal mastery follows discovered rank"),ProvisionHealPercent(R),30+5*((R-1)/3));
  TestEqual(TEXT("Tonic mastery follows discovered rank"),TonicDurationSeconds(Progress(4,Actions,Found).Rank),120+15*((R-1)/3));
 }
 for(int Id=0;Id<TrackCount;++Id)for(int Found=0;Found<=9;++Found){
  const int Step=Id==0?3:4;
  for(int Actions=0;Actions<=40;++Actions){
   const auto P=Progress(Id,Actions,Found);
   const auto Next=Progress(Id,Actions+1,Found);
   TestTrue(TEXT("Training never reduces rank"),Next.Rank>=P.Rank);
   TestTrue(TEXT("Training cannot bypass discovery"),Next.Rank<=RecipeRankLimit(Found));
   TestEqual(TEXT("Mastery follows earned rank"),MasteryGain(P.Rank,Next.Rank),MasteryTier(Next.Rank)-MasteryTier(P.Rank));
   if(Found<9){
    const auto Discovered=Progress(Id,Actions,Found+1);
    TestTrue(TEXT("One folio unlocks at most one rank"),Discovered.Rank>=P.Rank&&Discovered.Rank<=P.Rank+1);
    TestEqual(TEXT("Discovery preserves action-based ceiling"),Discovered.Rank,FMath::Min(RecipeRankLimit(Found+1),FMath::Min(MaxRank,1+Actions/Step)));
   }
   if(P.RecipeRequired)TestEqual(TEXT("Banked training needs no extra actions"),NextTrainingTarget(Id,Actions,Found),0);
  }
 }
 for(int Rank=1;Rank<=10;++Rank){
  const int Recovery=FishingSchoolRecovery(Rank);
  MoonfallFishing::FSchoolStock Stock{};
  for(int I=0;I<MoonfallFishing::SchoolCapacity;++I)TestTrue(TEXT("School catch"),Stock.Take(0,100.0,Recovery));
  TestFalse(TEXT("No early replenishment"),Stock.Available(0,100.0+Recovery-0.01));
  TestTrue(TEXT("School replenishes on mastery deadline"),Stock.Available(0,100.0+Recovery));
  int Preserved=0;
  for(int Roll=0;Roll<100;++Roll)Preserved+=int(PreserveBait(Rank,Roll));
  TestEqual(TEXT("Exact bait preservation chance"),Preserved,BaitPreservationPercent(Rank));
 }
 // Exhaustive small-batch parity across every profession and folio gate.
 for(int Id=0;Id<TrackCount;++Id)for(int Found=0;Found<=10;++Found)
  for(int Before=0;Before<=100;++Before)for(int Added=0;Added<=5;++Added){
   const auto F=ForecastActivity(Id,Before,Added,Found);
   const auto Old=Progress(Id,Before,Found),New=Progress(Id,Before+Added,Found);
   if(!F.Valid||F.Actions!=Added||F.RankBefore!=Old.Rank||F.RankAfter!=New.Rank
     ||F.ActionsToNext!=New.Remaining||F.Masteries!=MasteryGain(Old.Rank,New.Rank)
     ||F.NeedsFolio!=New.RecipeRequired||F.NewlyNeedsFolio!=NewlyBanked(Id,Before,Before+Added,Found)){
    AddError(TEXT("Activity forecast differs from committed progression"));return false;
   }
  }
 // Cross-check mastery roadmap against the existing single-rank planner.
 for(int Step=3;Step<=5;++Step)for(int Limit=1;Limit<=10;++Limit)
  for(int Actions=0;Actions<=100;++Actions){
   const auto M=MasteryRoadmap(Actions,Step,Limit);
   const int Earned=FMath::Min(10,1+Actions/Step);
   const int Rank=FMath::Min(Earned,Limit);
   const int Target=Rank==10?0:Rank<4?4:Rank<7?7:10;
   if(!M.Valid||M.CurrentRank!=Rank||M.TargetRank!=Target||M.BankedRanks!=Earned-Rank
     ||M.ActionsLeft!=FMath::Max(0,(Target-1)*Step-Actions)
     ||M.FoliosLeft!=FMath::Max(0,Target-Limit)){
    AddError(TEXT("Mastery roadmap disagrees with rank or discovery ceiling"));return false;
   }
   if(Step<5&&Target>0){
    const auto P=PlanRank(Step==3?0:3,Actions,Limit-1,Target);
    if(M.ActionsLeft!=P.MissingActions||M.FoliosLeft!=P.MissingFolios){
     AddError(TEXT("Roadmap disagrees with rank planner"));return false;
    }
   }
  }
 TestFalse(TEXT("Invalid mastery actions"),MasteryRoadmap(-1,5,10).Valid);
 TestFalse(TEXT("Invalid mastery step"),MasteryRoadmap(0,0,10).Valid);
 TestFalse(TEXT("Invalid discovery ceiling"),MasteryRoadmap(0,5,11).Valid);
 TestEqual(TEXT("Maximum actions safely capped"),MasteryRoadmap(std::numeric_limits<int>::max(),5,1).BankedRanks,9);
 // Outcome labels must never promise rank or mastery for supply-only batches.
 TestTrue(TEXT("Zero actions are supply only"),Outcome(ForecastActivity(3,12,0,3))==ActivityOutcome::SupplyOnly);
 TestTrue(TEXT("Normal progression"),Outcome(ForecastActivity(3,0,1,9))==ActivityOutcome::Progress);
 TestTrue(TEXT("Banked actions"),Outcome(ForecastActivity(3,3,1,0))==ActivityOutcome::Banked);
 TestTrue(TEXT("Rank gained"),Outcome(ForecastActivity(3,3,1,9))==ActivityOutcome::Rank);
 TestTrue(TEXT("Mastery gained"),Outcome(ForecastActivity(3,11,1,9))==ActivityOutcome::Mastery);
 TestTrue(TEXT("Maxed"),Outcome(ForecastActivity(3,36,1,9))==ActivityOutcome::Maxed);
 TestTrue(TEXT("Invalid"),Outcome(ForecastActivity(-1,0,1,9))==ActivityOutcome::Invalid);
 TestFalse(TEXT("Overflowing activity rejected"),ForecastActivity(3,std::numeric_limits<int>::max(),1,9).Valid);
 TestFalse(TEXT("Invalid track rejected"),ForecastActivity(-1,0,1,9).Valid);
 TestFalse(TEXT("Negative actions rejected"),ForecastActivity(3,0,-1,9).Valid);
 TestFalse(TEXT("Invalid discovery rejected"),ForecastActivity(3,0,1,-1).Valid);
 TestTrue(TEXT("Zero-action max counter remains valid"),ForecastActivity(3,std::numeric_limits<int>::max(),0,9).Valid);
 TestEqual(TEXT("Repeated sources cannot duplicate recipes"),ExpeditionRecipes(3,3,63),10);
 TestEqual(TEXT("Invalid discovery bits ignored"),ExpeditionRecipes(4,4,64),0);
 TestEqual(TEXT("Banked actions advance after recipe discovery"),Progress(0,27,9).Rank,10);
 TestEqual(TEXT("Invalid track does not show earned ranks"),Progress(-1,100).Rank,1);
 TestEqual(TEXT("Fish progress resets on rank-up"),Progress(0,6).WithinRank,0);
 TestEqual(TEXT("Craft progress resets on rank-up"),Progress(3,8).WithinRank,0);
 for(int General=0;General<=40;++General)for(int Specialty=0;Specialty<=40;++Specialty){
  using namespace MoonfallOceanGathering;
  const float Ordinary=SpecializedRecovery(General,Specialty,false,false);
  const float Local=SpecializedRecovery(General,Specialty,false,true);
  const float Prepared=SpecializedRecovery(General,Specialty,true,true);
  TestTrue(TEXT("Mastered region renewal bounded"),Local<=Ordinary&&Local>=30.f&&Prepared>=30.f&&Prepared<=Local);
  TestEqual(TEXT("Kit benefit matches actual renewal"),BenefitsFromKit(General,Specialty,true),Prepared<Local);
 }
 return true;
}
#endif
