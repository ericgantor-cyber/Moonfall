#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallAttackOutcome.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallImpactFeedback.h"
#include <cassert>
#include <iostream>
#include <limits>
#include <initializer_list>
#include <string_view>
using namespace MoonfallAttackOutcome;

static_assert(Classify(false, false, false, 0.f)==EResult::Miss);
static_assert(Classify(false, true, false, 50.f)==EResult::Miss);
static_assert(Classify(true, true, false, 50.f)==EResult::Parry);
static_assert(Classify(true, false, true, 50.f)==EResult::Dodge);
static_assert(Classify(true, false, false, 25.f)==EResult::Hit);
static_assert(Classify(true, false, false, 0.f)==EResult::Guard);
static_assert(!MayPlayHitSound(EResult::Miss));
static_assert(!MayPlayHitSound(EResult::Dodge));
static_assert(!MayPlayHitSound(EResult::Parry));
static_assert(!MayPlayHitSound(EResult::Guard));
static_assert(MayPlayHitSound(EResult::Hit));
static_assert(MayPlayParrySound(EResult::Parry));
static_assert(!MayPlayParrySound(EResult::Hit));

static_assert(std::string_view(PresentationName(EResult::Hit))=="Hit");
static_assert(std::string_view(PresentationName(EResult::Parry))=="Parry");
static_assert(std::string_view(PresentationName(EResult::Dodge))=="Dodge");
static_assert(std::string_view(PresentationName(EResult::Guard))=="NoDamage");
static_assert(std::string_view(PresentationName(EResult::Miss))=="Miss");
static_assert(std::string_view(PresentationName(EResult::Cover))=="Cover");
static_assert(!MayPlayHitSound(EResult::Cover)&&!MayPlayParrySound(EResult::Cover));
static_assert(UnreachedOutcome(true,true)==EResult::Cover);
static_assert(UnreachedOutcome(false,true)==EResult::Miss);
static_assert(UnreachedOutcome(false,false)==EResult::Miss);
static_assert(UnreachedOutcome(true,false)==EResult::Miss);

static_assert(MoonfallImpactFeedback::RelicContactScale(true,true,false)==1.25f);
static_assert(MoonfallImpactFeedback::RelicContactScale(true,false,true)==1.12f);
static_assert(MoonfallImpactFeedback::RelicContactScale(true,false,false)==1.f);
static_assert(MoonfallImpactFeedback::RelicContactScale(false,true,true)==1.f);
static_assert(std::string_view(MoonfallImpactFeedback::RelicProfileName(1))=="Z");
static_assert(std::string_view(MoonfallImpactFeedback::RelicProfileName(2))=="Nyra");
static_assert(std::string_view(MoonfallImpactFeedback::RelicProfileName(3))=="Morvella");
static_assert(std::string_view(MoonfallImpactFeedback::RelicProfileName(4))=="Dom");
static_assert(MoonfallImpactFeedback::RelicProfileName(0)[0]=='\0');
static_assert(MoonfallImpactFeedback::RelicProfileName(-1)[0]=='\0');
static_assert(MoonfallImpactFeedback::RelicProfileName(5)[0]=='\0');
int main(){
 for(int Profile=-1000;Profile<=1000;++Profile)
  assert((MoonfallImpactFeedback::RelicProfileName(Profile)[0]!='\0')==(Profile>=1&&Profile<=4));
 for(bool Relic:{false,true})for(bool Hit:{false,true})for(bool Defended:{false,true})for(bool Variant:{false,true}){
  using namespace MoonfallImpactFeedback;
  const auto Pitch=RelicFallbackPitch(Relic,Hit,Defended,Variant);
  assert(UseRelicContactAudio(Relic,Hit,Defended)==(Relic&&(Hit||Defended)));
  assert(Pitch>=.92f&&Pitch<=1.f);
  if(!Relic||Variant||(!Hit&&!Defended))assert(Pitch==1.f);
  else assert(Pitch==(Hit?.92f:.96f));
 }

 for(bool Relic:{false,true})for(bool Hit:{false,true})for(bool Defended:{false,true}){
  const float Scale=MoonfallImpactFeedback::RelicContactScale(Relic,Hit,Defended);
  assert(Scale>=1.f&&Scale<=1.25f);
  if(!Relic||(!Hit&&!Defended))assert(Scale==1.f);
 }
 using G=EGuardCue;
 for(float Blocked:{-1.f,0.f,1.f,100.f,std::numeric_limits<float>::infinity(),std::numeric_limits<float>::quiet_NaN()})
  for(int Flags=0;Flags<4;++Flags){
   const bool Perfect=Flags&1,Broke=Flags&2;
   const auto Actual=GuardCue(Blocked,Perfect,Broke);
   const auto Expected=Broke?G::Break:!Perfect&&std::isfinite(Blocked)&&Blocked>0.f?G::Block:G::None;
   assert(Actual==Expected);
   assert((GuardCueName(Actual)[0]=='\0')==(Actual==G::None));
  }
 assert(MayPlayExecutionImpactSound(.08f,0.f));
 assert(!MayPlayExecutionImpactSound(.03f,0.f));
 assert(MayPlayExecutionImpactSound(0.f,10.f));
 assert(!MayPlayExecutionImpactSound(-1.f,0.f));
 assert(!MayPlayExecutionImpactSound(std::numeric_limits<float>::quiet_NaN(),0.f));
 assert(ValidImpactAudio(.75f,1.f));
 assert(!ValidImpactAudio(0.f,1.f));
 assert(!ValidImpactAudio(1.f,0.f));
 assert(!ValidImpactAudio(std::numeric_limits<float>::infinity(),1.f));
 assert(!ValidImpactAudio(1.f,std::numeric_limits<float>::quiet_NaN()));
 assert(MayPlayImpactSound(0.f,-100.f));
 assert(!MayPlayImpactSound(.05f,0.f));
 assert(MayPlayImpactSound(ImpactSoundGap,0.f));
 assert(MayPlayImpactSound(.5f,1.f));
 assert(!MayPlayImpactSound(-1.f,0.f));
 assert(!MayPlayImpactSound(std::numeric_limits<float>::infinity(),0.f));
 assert(MayPlayImpactSound(1.f,std::numeric_limits<float>::quiet_NaN()));
 // A miss cannot monopolize the normal important-outcome cadence.
 assert(MayPlayPrioritizedImpactSound(0.f,-100.f,-100.f,false));
 assert(!MayPlayPrioritizedImpactSound(.03f,0.f,-100.f,true));
 assert(MayPlayPrioritizedImpactSound(.08f,0.f,-100.f,true));
 assert(!MayPlayPrioritizedImpactSound(.10f,.08f,.08f,true));
 assert(!MayPlayPrioritizedImpactSound(.20f,.08f,.08f,false));
 assert(MayPlayPrioritizedImpactSound(.21f,.08f,.08f,true));
 assert(MayPlayPrioritizedImpactSound(.50f,.21f,.21f,false));
 assert(!MayPlayPrioritizedImpactSound(.51f,.50f,.21f,true));
 assert(MayPlayPrioritizedImpactSound(.57f,.50f,.21f,true));
 assert(MayPlayPrioritizedImpactSound(0.f,20.f,19.f,true));
 assert(!MayPlayPrioritizedImpactSound(-1.f,0.f,0.f,true));
 assert(!MayPlayPrioritizedImpactSound(std::numeric_limits<float>::quiet_NaN(),0.f,0.f,false));
 assert(FiniteHealthLoss(12.5f)==12.5f);
 assert(FiniteHealthLoss(0.f)==0.f);
 assert(FiniteHealthLoss(-1.f)==0.f);
 assert(FiniteHealthLoss(std::numeric_limits<float>::quiet_NaN())==0.f);
 assert(FiniteHealthLoss(std::numeric_limits<float>::infinity())==0.f);
 assert(FiniteHealthLoss(-std::numeric_limits<float>::infinity())==0.f);
 long checked=0;
 for (int mask=0;mask<8;++mask) {
  const bool reached=(mask&1)!=0, parried=(mask&2)!=0, dodged=(mask&4)!=0;
  for (int step=0;step<10001;++step) {
   const float hpLost=step>0 ? (step-1)*0.01f : 0.f;
   const EResult actual=Classify(reached,parried,dodged,hpLost);
   const EResult expected=!reached ? EResult::Miss
     : parried ? EResult::Parry : dodged ? EResult::Dodge
     : hpLost>0.f ? EResult::Hit : EResult::Guard;
   assert(actual==expected);
   assert(MayPlayHitSound(actual)==(actual==EResult::Hit));
   assert(MayPlayParrySound(actual)==(actual==EResult::Parry));
   if (!reached || parried || dodged) assert(actual!=EResult::Hit);
   ++checked;
  }
 }
 std::cout<<"Moonfall attack outcomes: "<<checked
          <<" contact/defense/HP and sound-gating combinations PASS\n";
 return 0;
}
