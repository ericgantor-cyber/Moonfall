// Standalone C++17 regression. From repo root:
// c++ -std=c++17 -Wall -Wextra -Werror -pedantic MoonfallUnreal/Tests/LunarPolicyRegression.cpp -o lunar-policy-test
// ./lunar-policy-test
#include "../Source/MoonfallUnreal/MoonfallLivingSimulation.h"
#include "../Source/MoonfallUnreal/MoonfallPackTactics.h"
#include "../Source/MoonfallUnreal/MoonfallQuestXP.h"
#include "../Source/MoonfallUnreal/MoonfallRoadLandmarks.h"
#include <cmath>
#include <limits>
#include <set>
#include <string>
#include <iostream>
#define REQUIRE(x) do { if(!(x)){std::cerr<<"FAIL line "<<__LINE__<<": "<<#x<<'\n';return 1;} } while(false)
int main(){
 using namespace MoonfallLivingSimulation;
 using namespace MoonfallPackTactics;
 using namespace MoonfallQuestXP;
 int poses=0,rewards=0,rarity=0,progression=0;
 std::set<std::string> keys;
 for(int r=0;r<6;r++){
  int prev=LunarCorruption(r,0);
  for(int v=1;v<=5;v++){
   int c=LunarCorruption(r,v);
   REQUIRE(c>=0&&c<prev&&LunarMutationStage(c)<=LunarMutationStage(prev));
   prev=c;++progression;
  }
  REQUIRE(prev==0);
  for(int s=1;s<=3;s++){
   const auto bonus=NamedLunarBonus(s);
   REQUIRE(bonus.Health>0&&bonus.Health<=8&&bonus.Damage>0&&bonus.Damage<=.75f);
   if(s>1){
    REQUIRE(bonus.Health>NamedLunarBonus(s-1).Health);
    REQUIRE(bonus.Damage>NamedLunarBonus(s-1).Damage);
   }
   int count=0,period=s==1?8:s==2?5:3;
   for(int p=0;p<period*5;p+=5){
    count+=NamedLunarHorror(r,p,s,false);
    REQUIRE(!NamedLunarHorror(r,p,s,true));++rarity;
   }
   REQUIRE(count==1);
  }
 }
 for(int k=6;k<=11;k++){
  REQUIRE(LunarSignatureRecovery(k)>0&&LunarSignatureRecovery(k)<=.65f);
  REQUIRE(keys.insert(LunarSignatureAudioKey(k)).second);
  for(int t=0;t<=100;t++){
   const float x=t/100.f;
   const auto p=LunarSignaturePose(k,x,1,false),q=LunarSignaturePose(k,x,1,true);
   REQUIRE(std::abs(p.Pitch)<=16&&std::abs(p.Yaw)<=14&&std::abs(p.Roll)<=13);
   REQUIRE(q.Pitch==0&&q.Yaw==0&&q.Roll==0);
   if(t==0||t==100)REQUIRE(p.Pitch==0&&p.Yaw==0&&p.Roll==0);
   ++poses;
  }
  REQUIRE(LunarSignaturePose(k,std::numeric_limits<float>::quiet_NaN(),1,false).Pitch==0);
 }
 for(int l=-1;l<=101;l++)for(int e=0;e<=1;e++)for(int b=0;b<=1;b++)for(int n=0;n<=1;n++){
  const int base=EnemyReward(l,e,b),got=LunarEnemyReward(l,e,b,n);
  REQUIRE(got==base+((n&&!e&&!b)?(base+2)/4:0));
  REQUIRE(got>=0);++rewards;
 }
 REQUIRE(NamedLunarBonus(-1).Health==0&&NamedLunarBonus(0).Damage==0&&NamedLunarBonus(4).Health==0);
 // Exhaustive sequence/stage/eligibility cross-check of staged signatures.
 for(int r=-1;r<=6;++r)for(int seq=-1;seq<=60;++seq)
  for(int s=-1;s<=4;++s)for(int eligible=0;eligible<=1;++eligible){
   const auto base=LunarSignature(r,seq,eligible);
   const auto staged=StagedLunarSignature(r,seq,eligible,s);
   if(s<1||s>3||base.Kind==0){REQUIRE(staged.Kind==0);continue;}
   REQUIRE(staged.Kind==base.Kind&&LunarSignatureMatchesRegion(staged.Kind,r));
   REQUIRE(staged.Windup>=base.Windup&&staged.Range==base.Range);
   REQUIRE(staged.Damage>=1.f&&staged.Damage<=2.1f);
   if(s==1)REQUIRE(staged.Damage<=base.Damage);
   if(s==2)REQUIRE(staged.Damage==base.Damage);
   if(s==3)REQUIRE(staged.Damage>=base.Damage);
  }
 // Verify every valid/invalid stage and all tag combinations.
 for(int k=-1;k<=12;++k)for(int s=-1;s<=4;++s){
  const float actual=StagedLunarRecovery(k,s);
  const bool valid=k>=6&&k<=11&&s>=1&&s<=3;
  if(valid){
   REQUIRE(std::abs(actual-LunarSignatureRecovery(k)-(s==3?.15f:0.f))<=1e-6f);
   REQUIRE(actual<=.81f);
  }else REQUIRE(actual==0.f);
 }
 const int expectedStages[]={0,1,0,2,0,3,0,0};
 for(int mask=0;mask<8;++mask)
  REQUIRE(LunarStageFromTags(mask&1,mask&2,mask&4)==expectedStages[mask]);
 // Named personalities stay individual and never override explicit tuning.
 for(int request=-1;request<=3;++request)for(int eligible=0;eligible<=1;++eligible)
  for(int region=-1;region<=6;++region)for(int stage=0;stage<=4;++stage)
   for(int night=0;night<=1;++night){
    const int got=NamedLunarPersonality(request,eligible,region,stage,night);
    if(request!=-1||!eligible||region<0||region>=6||!ValidCommittedLunarStage(stage))
     REQUIRE(got==request);
    else {
     const int expected=region==1||region==2?3:region==4||(region==3&&night)?2:1;
     REQUIRE(got==expected);
    }
   }
 // Cross-product ecology regression, including malformed inputs and
 // unverified campaign state. Keep conflict-driven foes ordinary.
 int profiles=0,clues=0;
 const int minutes[]={-1,0,359,360,1199,1200,1439,1440};
 const int dangers[]={-1,0,64,65,100,101};
 for(int r=-1;r<=6;++r)for(int v=-1;v<=6;++v)
  for(int m:minutes)for(int w=-1;w<=6;++w)for(int d:dangers){
   const auto weather=static_cast<EWeather>(w);
   const bool valid=r>=0&&r<6&&v>=0&&v<=5&&m>=0&&m<1440&&w>=0&&w<=5&&d>=0&&d<=100;
   const bool night=(m>=0&&m<360)||(m>=1200&&m<1440);
   const bool active=valid&&v<5&&w!=3&&w!=4;
   for(int conflict=0;conflict<2;++conflict)for(int ready=0;ready<2;++ready){
    const auto p=RoadEncounterMonsterProfile(r,m,weather,d,v,conflict,ready);
    const bool lunar=active&&!conflict&&ready;
    REQUIRE(p.LunarTouched==lunar&&p.Nocturnal==(lunar&&night));
    if(!lunar)REQUIRE(p.Health==35.f&&p.Damage==4.f&&p.LunarStage==0);
    else REQUIRE(p.LunarStage>=1&&p.LunarStage<=3&&p.Health<=55.f&&p.Damage<=6.f);
    ++profiles;
   }
   for(int e=0;e<5;++e){
    const int clue=LunarTrailClue(r,v,m,weather,d,static_cast<EEvent>(e));
    REQUIRE((clue>0)==(active&&night&&(e==0||e==1)));
    REQUIRE(clue>=0&&clue<=3);
    ++clues;
   }
  }
 REQUIRE(profiles==98304&&clues==122880);
 REQUIRE(LunarSignatureRecovery(-1)==0&&LunarSignatureRecovery(12)==0);
 // Verify stage cleanup and road shoulder positions, including bad indices.
 for(int stage=-10;stage<=10;++stage){
  const int count=MoonfallRoadLandmarks::LunarTrailParts(stage);
  REQUIRE(count==(stage>=1&&stage<=3?stage+1:0));
 }
 for(int site=-2;site<=3;++site)for(int part=-2;part<=5;++part){
  const auto mark=MoonfallRoadLandmarks::LunarTrailMark(site,part);
  const bool valid=site>=0&&site<2&&part>=0&&part<4;
  if(!valid){REQUIRE(mark.Length==0.f);continue;}
  REQUIRE(mark.Length>0.f&&mark.Length<=.24f);
  REQUIRE(std::abs(mark.Y+2500.f)>=280.f&&std::abs(mark.Y+2500.f)<=430.f);
  REQUIRE(std::abs(mark.X)<=3000.f);
 }
 REQUIRE(MoonfallRoadLandmarks::LunarTrailBudget==48);
 REQUIRE(MoonfallRoadLandmarks::LunarSceneryBudget==264);
 std::cout<<"PASS: "<<poses<<" poses; "<<rewards<<" rewards; "<<rarity<<" rarity checks; "<<progression<<" guardian transitions; six unique audio keys\n";
 return 0;
}
