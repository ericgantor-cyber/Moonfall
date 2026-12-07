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
  TestEqual(TEXT("Meal mastery follows discovered rank"),ProvisionHealPercent(R),30+3*((R-1)/3));
  TestEqual(TEXT("Tonic mastery follows discovered rank"),TonicDurationSeconds(Progress(4,Actions,Found).Rank),120+10*((R-1)/3));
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
 // Preview and actual committed counters must agree at every rank gate.
 for(int Id=0;Id<TrackCount;++Id)for(int Found=0;Found<=10;++Found)
  for(int Before=0;Before<=100;++Before)for(int Added=0;Added<=5;++Added){
   const auto F=ForecastActivity(Id,Before,Added,Found);
   const auto Old=Progress(Id,Before,Found),After=Progress(Id,Before+Added,Found);
   const auto Committed=TrainingGain(Id,Before,Before+Added,Found);
   if(!F.Valid||F.Actions!=Committed.Actions||F.RankBefore!=Old.Rank
      ||F.RankAfter!=After.Rank||F.ActionsToNext!=After.Remaining
      ||F.Masteries!=MasteryGain(Old.Rank,After.Rank)
      ||F.NeedsFolio!=Committed.DiscoveryRequired
      ||F.NewlyNeedsFolio!=NewlyBanked(Id,Before,Before+Added,Found)){
    AddError(TEXT("Activity forecast disagrees with committed profession progress"));return false;
   }
   if(Added==0&&(F.Masteries!=0||F.RankAfter!=F.RankBefore||F.NewlyNeedsFolio)){
    AddError(TEXT("Supply-only craft falsely grants progression"));return false;
   }
  }
 TestFalse(TEXT("Overflowing projected actions rejected"),ForecastActivity(0,std::numeric_limits<int>::max(),1,9).Valid);
 TestFalse(TEXT("Invalid activity track rejected"),ForecastActivity(-1,0,1,9).Valid);
 TestFalse(TEXT("Negative action count rejected"),ForecastActivity(3,0,-1,9).Valid);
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
