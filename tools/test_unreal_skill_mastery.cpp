#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallSkillMastery.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallCharacterPresentation.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallFirstlightTutorial.h"
#include "../MoonfallUnreal/Source/MoonfallUnreal/MoonfallSpellBook.h"
#include <cassert>
#include <limits>
#ifdef NDEBUG
#error Tests require assertions
#endif
namespace M=MoonfallSkillMastery;
int main(){
 namespace Sage=MoonfallFirstlightTutorial;
 static_assert(Sage::CanPresentSage(false,true));
 static_assert(!Sage::CanPresentSage(true,true));
 static_assert(!Sage::CanPresentSage(false,false));
 static_assert(!Sage::CanPresentSage(true,false));
 namespace C=MoonfallCharacterPresentation;
 for(int W=280;W<=3840;W+=8)for(int H=280;H<=2160;H+=16)
  for(int Flags=0;Flags<4;++Flags){
   const auto L=C::Resolve(float(W),float(H),(Flags&1)!=0,(Flags&2)!=0);
   if(L.MainWidth==0){assert(W<304||H<304);continue;}
   assert(L.Left>=12.f&&L.Left+L.MainWidth<=W-12.f+.001f);
   if(L.MasteryWidth>0){
    assert(L.MasteryX>=12.f&&L.MasteryX+L.MasteryWidth<=L.Left-12.f+.001f);
    assert(L.MasteryHeight<=L.MainHeight);
   }
   if(L.PortraitWidth>0){
    assert(L.PortraitX>=0.f&&L.PortraitHeight<=L.MainHeight);
    assert(L.PortraitX+L.PortraitWidth<=(L.MasteryWidth>0?L.MasteryX:L.Left)-12.f+.001f);
   }
  }
 const auto ViewLayout=C::Resolve(1920,1080,true,true);
 for(int I=0;I<5;++I){
  const auto B=C::ViewButton(ViewLayout,I);
  assert(C::HitView(ViewLayout,B.X+B.W/2,B.Y+B.H/2)==static_cast<C::ViewAction>(I+1));
 }
 assert(C::HitView(ViewLayout,0,0)==C::ViewAction::None);
 C::View V{};
 for(int I=0;I<100;++I)V=C::Apply(V,C::ViewAction::ZoomIn);
 assert(V.Zoom==2&&C::DistanceScale(V)>0.0);
 for(int I=0;I<100;++I)V=C::Apply(V,C::ViewAction::RotateLeft);
 assert(V.Angle>=-6&&V.Angle<=5);
 V=C::Apply(V,C::ViewAction::Reset);assert(V.Angle==0&&V.Zoom==0);
 assert(C::Resolve(1920,1080,true,true).PortraitWidth>0);
 assert(C::Resolve(1366,768,true,true).MasteryWidth>0);
 assert(C::Resolve(800,600,true,true).PortraitWidth==0);
 assert(C::Resolve(std::numeric_limits<float>::quiet_NaN(),600,true,true).MainWidth==0);
 M::State S{},Out{};
 assert(M::Valid(S)&&M::RankFor(S,M::Skill::Agility)==0);
 assert(M::Rank(-1)==-1&&M::Rank(M::MaxXP+1)==-1);
 static_assert(M::MaxRank==10);
 // Moon Sage learns only from valid confirmed primary hit observations.
 M::SageLearning Learning{};
 assert(M::SageFavorite(Learning)==-1);
 assert(!M::SageObserve(Learning,3,10.f,true));
 assert(!M::SageObserve(Learning,-1,10.f,true));
 assert(!M::SageObserve(Learning,6,10.f,true));
 assert(!M::SageObserve(Learning,0,0.f,true));
 assert(!M::SageObserve(Learning,0,std::numeric_limits<float>::quiet_NaN(),true));
 for(int I=0;I<3;++I)assert(M::SageObserve(Learning,0,10.f,I==2));
 assert(M::SageFavorite(Learning)==0&&Learning.Victories[0]==1);
 for(int I=0;I<3;++I)assert(M::SageObserve(Learning,1,10.f,false));
 assert(M::SageFavorite(Learning)==-1);
 for(int I=0;I<4096;++I)assert(M::SageObserve(Learning,4,10.f,I%4==0));
 assert(M::SageFavorite(Learning)==4&&M::SageLearningValid(Learning));
 int SampleTotal=0;
 for(int H:Learning.Hits)SampleTotal+=H;
 assert(SampleTotal<=M::SageObservationCap);
 Learning.Victories[4]=Learning.Hits[4]+1;
 assert(!M::SageLearningValid(Learning)&&M::SageFavorite(Learning)==-1);
 assert(!M::SageObserve(Learning,4,10.f,true));

 // Research cannot unlock unseen attacks, ordinary enemies, or duplicate candidates.
 M::SageLearning Research{};
 for(int R=0;R<12;++R)for(int Threat=0;Threat<3;++Threat){
  assert(!M::SageDiscoverAbilities(Research,R,Threat,1));
  for(int P=0;P<9;++P){
   assert(M::SageObserveAttack(Research,R,Threat,P));
   assert(M::SageDiscoverAbilities(Research,R,Threat,1<<P)==(Threat>0));
   assert(!M::SageDiscoverAbilities(Research,R,Threat,1<<P));
   assert(M::SageKnownCandidates(Research,R,Threat)==(Threat>0?P+1:0));
   assert(M::SageLearningValid(Research));
  }
 }
 assert(M::SageCandidateCount(Research)==216);
 const auto FullJournal=M::SageJournalFor(Research);
 assert(FullJournal.Valid&&FullJournal.StudiedClasses==36&&FullJournal.RecordedPatterns==324);
 assert(FullJournal.EliteStudies==12&&FullJournal.BossStudies==12&&FullJournal.ResearchNotes==216);
 assert(FullJournal.Reactions==0);
 const auto EmptyJournal=M::SageJournalFor(M::SageLearning{});
 assert(EmptyJournal.Valid&&EmptyJournal.RecordedPatterns==0&&EmptyJournal.ResearchNotes==0);
 const auto EmptyArchive=M::SageArchiveFor(M::SageLearning{});
 assert(EmptyArchive.Rank==1&&EmptyArchive.Knowledge==0&&EmptyArchive.Next==5);
 const auto CompleteArchive=M::SageArchiveFor(Research);
 assert(CompleteArchive.Rank==10&&CompleteArchive.Knowledge==756&&CompleteArchive.Next==0);
 M::SageLearning ArchiveMemory{};
 int LastRank=1,LastKnowledge=0;
 for(int Race=0;Race<12;++Race)for(int Threat=0;Threat<3;++Threat)for(int Pattern=0;Pattern<9;++Pattern){
  assert(M::SageObserveAttack(ArchiveMemory,Race,Threat,Pattern));
  if(Threat>0)assert(M::SageDiscoverAbilities(ArchiveMemory,Race,Threat,1<<Pattern));
  const auto A=M::SageArchiveFor(ArchiveMemory);
  assert(A.Rank>=LastRank&&A.Rank<=10&&A.Knowledge>LastKnowledge);
  assert(A.Rank==10?A.Next==0:A.Next>0);
  assert(M::SageObserveAttack(ArchiveMemory,Race,Threat,Pattern));
  assert(M::SageArchiveFor(ArchiveMemory).Knowledge==A.Knowledge);
  LastRank=A.Rank;LastKnowledge=A.Knowledge;
 }
 assert(LastRank==10);
 ArchiveMemory.AttackPatterns[0]=512;
 assert(M::SageArchiveFor(ArchiveMemory).Rank==0);
 M::SageLearning JournalMemory{};
 assert(M::SageObserveAttack(JournalMemory,0,2,3));
 assert(M::SageObserveAttack(JournalMemory,0,2,3));
 assert(M::SageDiscoverAbilities(JournalMemory,0,2,8));
 assert(M::SageObserve(JournalMemory,0,12.f,false,1));
 for(int I=0;I<4096;++I)assert(M::SageObserve(JournalMemory,4,10.f,false));
 const auto AgedJournal=M::SageJournalFor(JournalMemory);
 assert(AgedJournal.Valid&&AgedJournal.StudiedClasses==1&&AgedJournal.RecordedPatterns==1);
 assert(AgedJournal.ResearchNotes==1&&AgedJournal.BossStudies==1&&AgedJournal.Reactions==1);
 JournalMemory.AttackPatterns[2]=512;
 assert(!M::SageObserveAttack(JournalMemory,0,2,0));
 assert(JournalMemory.AttackPatterns[2]==512);
 assert(!M::SageJournalFor(JournalMemory).Valid);
 assert(!M::SageDiscoverAbilities(Research,-1,2,1));
 assert(!M::SageDiscoverAbilities(Research,0,2,512));
 M::SageLearning PartialResearch{};
 assert(M::SageObserveAttack(PartialResearch,0,2,1));
 assert(!M::SageDiscoverAbilities(PartialResearch,0,2,3));
 assert(M::SageCandidateCount(PartialResearch)==0);
 assert(M::SageDiscoverAbilities(PartialResearch,0,2,2));
 assert(M::SageKnownCandidates(PartialResearch,0,2)==1);
 PartialResearch.AbilityCandidates[2]=4;
 assert(!M::SageLearningValid(PartialResearch));
 assert(M::SageKnownCandidates(PartialResearch,0,2)==0);
 assert(!M::SageDiscoverAbilities(PartialResearch,0,2,2));

 // Sage grants knowledge, never automatic combat effects. Player intent is one-shot.
 namespace B=MoonfallSpellBook;
 using Technique=M::ResearchTechnique;
 static_assert(static_cast<int>(B::ReactionId::ThermalShock)==1);
 static_assert(static_cast<int>(B::ReactionId::Firestorm)==3);
 static_assert(static_cast<int>(B::ReactionId::WildGrowth)==6);
 // A confirmed victory is independent of sword or spell finishing blows.
 M::SageLearning VictoryMemory{};
 assert(!M::SageRecordVictory(VictoryMemory,0,2));
 assert(M::SageObserveAttack(VictoryMemory,0,2,4));
 assert(M::SageObserveAttack(VictoryMemory,0,2,7));
 assert(M::SageRecordVictory(VictoryMemory,0,2));
 assert(!M::SageRecordVictory(VictoryMemory,0,2));
 assert(M::SageKnownCandidates(VictoryMemory,0,2)==2);
 assert(M::SageTechniqueResearch(VictoryMemory).BossPatterns==2);
 assert(M::SageObserveAttack(VictoryMemory,1,1,2));
 assert(M::SageRecordVictory(VictoryMemory,1,1));
 assert(M::SageTechniqueResearch(VictoryMemory).BossPatterns==2);
 assert(!M::SageRecordVictory(VictoryMemory,1,0)&&!M::SageRecordVictory(VictoryMemory,12,2));
 assert(M::SageObserveAttack(VictoryMemory,0,2,8));
 assert(M::SageRecordVictory(VictoryMemory,0,2));
 assert(M::SageKnownCandidates(VictoryMemory,0,2)==3);
 const auto Evidence=M::SageTechniqueResearch(Research);
 assert(Evidence.BossClasses==12&&Evidence.BossPatterns==108);
 M::State RestoredMastery{};
 for(int& XP:RestoredMastery.ElementXP)XP=M::MaxXP;
 M::SageLearning RestoredMemory=Research;
 RestoredMemory.DiscoveredReactions=126u;
 for(int Id=1;Id<=6;++Id){
  const int School=B::TechniqueSchool(Id);
  const unsigned Mask=B::TechniqueMaskFor(School,RestoredMastery,30,RestoredMemory);
  assert((Mask&(1u<<Id))!=0u);
  assert(B::RestorableTechnique(Id,School,Mask)==Id);
  assert(B::TechniqueMaskFor(School,M::State{},30,RestoredMemory)==0u);
  assert(B::TechniqueMaskFor(School,RestoredMastery,0,RestoredMemory)==0u);
 }
 // A fully researched reaction is listed only under its designated casting school.
 for(int School=-1;School<=6;++School){
  unsigned Expected=0u;
  for(int Id=1;Id<=6;++Id)if(B::TechniqueSchool(Id)==School)Expected|=1u<<Id;
  const unsigned Mask=B::TechniqueMaskFor(School,RestoredMastery,30,RestoredMemory);
  assert(Mask==Expected);
  for(int Id=1;Id<=6;++Id)
   assert(B::RestorableTechnique(Id,School,Mask)==(B::TechniqueSchool(Id)==School?Id:0));
 }
 RestoredMastery.ElementXP[0]=-1;
 assert(B::TechniqueMaskFor(1,RestoredMastery,30,RestoredMemory)==0u);
 for(int R=0;R<=7;++R)for(int A=0;A<=11;++A)for(int D=0;D<=11;++D)for(int Bosses=0;Bosses<=31;++Bosses){
  const bool Ready=A>=8&&A<=10&&D>=8&&D<=10&&Bosses>=10&&Bosses<=30;
  const bool Advanced=A>=9&&D>=9&&Bosses>=15;
  const auto Expected=!Ready?Technique::None:R==1?Technique::GlacialRupture:R==3?Technique::AshenSeal:R==6?Technique::VerdantFrost:
   R==2&&Advanced?Technique::ThunderSeal:R==4&&Advanced?Technique::CinderWinter:R==5&&Advanced?Technique::Nullbind:Technique::None;
  assert(M::TechniqueFor(R,A,D,Bosses,Evidence,126u)==Expected);
  const auto Progress=M::TechniqueProgressFor(R,A,D,Bosses,Evidence,126u);
  assert(Progress.Complete()==(Expected!=Technique::None));
  assert(Progress.Completed()>=0&&Progress.Completed()<=6);
  if(Progress.Complete())assert(Progress.Completed()==6);
 }
 assert(M::TechniqueFor(1,8,8,10,{1,8},2u)==Technique::None);
 assert(M::TechniqueFor(1,8,8,10,{2,7},2u)==Technique::None);
 assert(M::TechniqueFor(1,8,8,10,{2,8},0u)==Technique::None);
 const auto Partial=M::TechniqueProgressFor(2,8,7,11,{2,8},0u);
 assert(Partial.Valid&&!Partial.Discovered&&Partial.RankA==1&&Partial.RankB==2&&Partial.Bosses==4&&Partial.Classes==1&&Partial.Patterns==4&&Partial.Completed()==0);
 assert(!M::TechniqueProgressFor(0,8,8,10,{2,8},126u).Valid);
 assert(!M::TechniqueProgressFor(1,8,8,10,{0,1},126u).Valid);
 assert(!M::TechniqueProgressFor(1,8,8,10,{2,8},128u).Valid);
 assert(M::TechniqueProgressFor(1,8,8,10,{2,8},0u).Completed()==5);
 M::SageLoadout Loadout{};
 assert(!Loadout.Matches(0,1,true));
 assert(!Loadout.Equip(0,1,0u)&&!Loadout.Equip(2,1,2u));
 assert(Loadout.Equip(0,1,2u)&&Loadout.Matches(0,1,true));
 assert(!Loadout.Matches(1,1,true)&&!Loadout.Matches(0,1,false)&&!Loadout.Matches(0,2,true));
 assert(Loadout.Equip(1,6,64u)&&Loadout.Matches(1,6,true));
 assert(Loadout.Equip(0,0,0u)&&!Loadout.Matches(0,1,true));
 Loadout.Clear();assert(!Loadout.Matches(1,6,true));
 // Exhaustively verify rejected equipment requests leave both hands untouched.
 for(int Hand=-1;Hand<=2;++Hand)for(int Id=-1;Id<=7;++Id)for(unsigned Mask=0;Mask<=128u;++Mask){
  M::SageLoadout Candidate{};
  assert(Candidate.Equip(0,1,2u)&&Candidate.Equip(1,6,64u));
  const bool Valid=Hand>=0&&Hand<=1&&Id>=0&&Id<=6&&(Mask&~126u)==0u&&(Id==0||(Mask&(1u<<Id))!=0u);
  assert(Candidate.Equip(Hand,Id,Mask)==Valid);
  assert(Candidate.Reaction[0]==(Valid&&Hand==0?Id:1));
  assert(Candidate.Reaction[1]==(Valid&&Hand==1?Id:6));
 }
 assert(M::TechniqueFor(2,9,9,15,{2,12},4u)==Technique::None);
 assert(M::TechniqueFor(2,9,9,15,{3,11},4u)==Technique::None);
 assert(M::TechniqueFor(2,9,9,15,{3,12},4u)==Technique::ThunderSeal);
 for(int Id=1;Id<=6;++Id){
  assert(B::EntryReaction(Id+5)==Id&&B::EntrySchool(Id+5)==B::TechniqueSchool(Id));
  assert(B::IsValid(B::TechniqueSchool(Id)));
  assert(B::IsValid(B::TechniquePartner(Id)));
  assert(static_cast<int>(B::ReactionPair(B::TechniqueSchool(Id),B::TechniquePartner(Id)))==Id);
  bool Pair=false;for(int Other=0;Other<6;++Other)if(static_cast<int>(B::ReactionPair(B::TechniqueSchool(Id),Other))==Id)Pair=true;
  assert(Pair);
 }
 assert(!B::IsBookEntry(-1)&&!B::IsBookEntry(12));
 // Tagged legacy defaults, corrupt IDs, mismatched schools and unearned
 // variants must restore ordinary spells rather than activate an effect.
 for(int Id=-1;Id<=8;++Id)for(int School=-1;School<=6;++School)for(unsigned Mask=0;Mask<=128u;++Mask){
  const bool Valid=Id>=1&&Id<=6&&B::TechniqueSchool(Id)==School&&(Mask&~126u)==0u&&(Mask&(1u<<Id))!=0u;
  assert(B::RestorableTechnique(Id,School,Mask)==(Valid?Id:0));
 }
 // Previously earned Frost echo/evolution effects must not reset slow
 // to the untrained default when combined with rank-ten mastery.
 for(int Rank=0;Rank<=10;++Rank)for(float Echo:{0.f,0.05f})for(float Evolution:{0.f,0.025f,0.05f}){
  B::FDebuffs Chill{};
  Chill.ChillUntil=5.f;Chill.ChillSlow=B::CombinedFrostSlow(Rank,Echo,Evolution);
  assert(Chill.ChillSlow>=0.20f&&Chill.ChillSlow<=B::MaxEarnedChill);
  assert(std::fabs(B::ChillScale(Chill,2.f,true)-(1.f-Chill.ChillSlow))<0.00001f);
  assert(std::fabs(B::ChillScale(Chill,4.99f,true)-(1.f-Chill.ChillSlow))<0.00001f);
  // Reject impossible future deadlines, expired effects and ineligible targets.
  assert(B::ChillScale(Chill,1.f,true)==1.f&&B::ChillScale(Chill,5.f,true)==1.f);
  assert(B::ChillScale(Chill,2.f,false)==1.f);
 }
 assert(std::fabs(B::CombinedFrostSlow(10,.05f,.05f)-.40f)<.00001f);
 assert(B::CombinedFrostSlow(10,100.f,-100.f)==B::FrostMasterySlow(10));
 B::FDebuffs CorruptChill{};CorruptChill.ChillUntil=5.f;CorruptChill.ChillSlow=100.f;
 assert(std::fabs(B::ChillScale(CorruptChill,2.f,true)-.80f)<.00001f);
 assert(B::ChillScale(CorruptChill,1.f,true)==1.f);
 B::FDebuffs D{};
 assert(!B::ApplyResearchTechnique(Technique::GlacialRupture,D,0.f,false));
 assert(B::ApplyResearchTechnique(Technique::GlacialRupture,D,0.f,true));
 assert(!B::ApplyResearchTechnique(Technique::GlacialRupture,D,1.f,true));
 assert(B::ApplyResearchTechnique(Technique::AshenSeal,D,7.f,true)&&D.WeakenUntil==10.f);
 assert(B::ApplyResearchTechnique(Technique::VerdantFrost,D,8.f,true)&&D.ChillUntil==11.f);
 assert(B::ApplyResearchTechnique(Technique::ThunderSeal,D,9.f,true)&&D.WeakenUntil==12.f);
 assert(B::ApplyResearchTechnique(Technique::CinderWinter,D,10.f,true)&&D.ChillUntil==13.f);
 assert(B::ApplyResearchTechnique(Technique::Nullbind,D,11.f,true)&&D.ChillUntil==14.f&&D.WeakenUntil==14.f);
 assert(!B::ApplyResearchTechnique(Technique::Nullbind,D,12.f,false)&&D.WeakenUntil==14.f);
 for(int W=280;W<=1920;W+=20){
  const auto L=B::Layout(float(W),720.f,true);
  if(B::TechniqueWidth(L)>=70.f){
   assert(B::Hit(L,B::TechniqueX(L)+1.f,L.TabY+1.f,true)==B::TechniquePage);
   assert(B::Hit(L,L.TabX+1.f,L.TabY+1.f,true)==B::Tab);
  }
 }

 // Archive progress is bounded, deterministic and uses the current rank interval.
 for(int Rank=1;Rank<10;++Rank){
  const int Start=M::SageArchiveThresholds[Rank-1],End=M::SageArchiveThresholds[Rank];
  assert(M::SageArchiveFraction({Rank,Start,End-Start})==0.f);
  assert(M::SageArchiveFraction({Rank,End,0})==1.f);
  for(int K=Start;K<End;++K)assert(M::SageArchiveFraction({Rank,K,End-K})>=0.f&&M::SageArchiveFraction({Rank,K,End-K})<1.f);
 }
 assert(M::SageArchiveFraction({10,200,0})==1.f&&M::SageArchiveFraction({0,0,0})==0.f);
 for(int Entry=-1;Entry<=12;++Entry)for(unsigned Mask=0;Mask<=128u;++Mask){
  const bool Expected=Entry>=0&&Entry<12&&(Entry<6||((Mask&~126u)==0u&&(Mask&(1u<<(Entry-5)))!=0u));
  assert(B::CanEquipEntry(Entry,Mask)==Expected);
 }
 // Mastery screen uses identical geometry for rendering and input.
 for(int W=320;W<=1920;W+=40)for(int H=360;H<=1080;H+=40){
  const auto L=B::Layout(float(W),float(H),true,true);
  for(int Id=1;Id<=6;++Id){
   const auto N=B::MasteryNode(L,Id);
   if(B::MasteryGrid(L)){
    const auto Hub=B::MasteryCenter(L);
    assert(N.X+N.W<=Hub.X||Hub.X+Hub.W<=N.X||N.Y+N.H<=Hub.Y||Hub.Y+Hub.H<=N.Y);
    for(int Other=1;Other<Id;++Other){
     const auto Q=B::MasteryNode(L,Other);
     assert(N.X+N.W<=Q.X||Q.X+Q.W<=N.X||N.Y+N.H<=Q.Y||Q.Y+Q.H<=N.Y);
    }
   }
   assert(N.W>0&&N.H>0&&N.X>=L.RowX&&N.X+N.W<=L.RowX+L.RowWidth+0.01f);
   assert(N.Y>=L.RowY&&N.Y+N.H<=L.DetailsY);
   assert(B::Hit(L,N.X+N.W*.5f,N.Y+N.H*.5f,true,true)==Id-1);
   if(B::MasteryGrid(L))assert(B::MasteryHitNode(L,N.X-1.f,N.Y+N.H*.5f)==Id);
  }
 }
 for(int Branch=0;Branch<3;++Branch){
  assert(B::MasteryBranch(B::MasteryInner(Branch))==Branch);
  assert(B::MasteryBranch(B::MasteryOuter(Branch))==Branch);
  assert(B::MasteryTier(B::MasteryInner(Branch))==1&&B::MasteryTier(B::MasteryOuter(Branch))==2);
 }
 for(unsigned Mask=0;Mask<128u;++Mask){
  if(Mask&1u){assert(B::MasteryLearnedCount(Mask)==0);continue;}
  int Sum=0;for(int Branch=0;Branch<3;++Branch)Sum+=B::MasteryBranchLearned(Branch,Mask);
  assert(Sum==B::MasteryLearnedCount(Mask)&&Sum<=6);
 }
 for(int Id=1;Id<=6;++Id)for(int Rank=1;Rank<=10;++Rank){
  assert(B::MasteryRevealed(Id,Rank,true));
  assert(B::MasteryRevealed(Id,Rank,false)==(B::MasteryTier(Id)==1||Rank>=5));
 }
 assert(B::MasteryHitNode(B::Layout(1280,800,true),-1.f,-1.f)==0);
 assert(B::StepMasterySelection(6,1)==8);
 assert(B::StepMasterySelection(8,1)==11);
 assert(B::StepMasterySelection(11,1)==7);
 assert(B::StepMasterySelection(7,1)==9);
 assert(B::StepMasterySelection(9,1)==10);
 assert(B::StepMasterySelection(10,1)==10);
 assert(B::StepMasterySelection(6,-1)==5);
 // Exact Moon Sage guidance must agree with every valid XP and target rank.
 for(int XP=0;XP<=M::MaxXP;++XP)for(int Target=0;Target<=M::MaxRank;++Target){
  const int Expected=M::RankThresholds[Target]>XP?M::RankThresholds[Target]-XP:0;
  assert(M::SageXPRemaining(XP,Target)==Expected);
 }
 assert(M::SageXPRemaining(-1,3)==-1);
 assert(M::SageXPRemaining(M::MaxXP+1,3)==-1);
 assert(M::SageXPRemaining(0,-1)==-1);
 assert(M::SageXPRemaining(0,M::MaxRank+1)==-1);

 // Synthesis has no mutation, no extra XP, and no uncapped stacking.
 for(int School=0;School<6;++School){
  const int Partner=M::SynthesisPartner(School);
  assert(Partner!=School&&M::SynthesisPartner(Partner)==School);
  for(int A=0;A<=10;++A)for(int B=0;B<=10;++B)for(int Bosses=0;Bosses<=30;++Bosses){
   const auto P=M::Synthesis(School,A,B,Bosses);
   const int Expected=A>=10&&B>=10&&Bosses>=15?3:A>=6&&B>=6&&Bosses>=5?2:A>=3&&B>=3&&Bosses>=1?1:0;
   assert(P.Tier==Expected&&P.BonusBps==Expected*100);
   assert(M::Synthesis(Partner,B,A,Bosses).Tier==Expected);
  }
 }
 assert(M::Synthesis(-1,10,10,30).BonusBps==0);
 assert(M::Synthesis(0,-1,10,30).BonusBps==0);
 assert(M::Synthesis(0,10,11,30).BonusBps==0);
 assert(M::Synthesis(0,10,10,31).BonusBps==0);
 int Regions=0;
 for(int School=0;School<6;++School){
  const int Zone=M::EchoRegion(School);
  assert(Zone>=0&&Zone<6&&!(Regions&(1<<Zone)));
  Regions|=1<<Zone;
  for(int Victories=0;Victories<=5;++Victories){
   const auto E=M::BossEcho(School,Victories);
   const int Tier=Victories==5?3:Victories>=3?2:Victories>=1?1:0;
   assert(E.Tier==Tier&&E.BonusBps==Tier*50);
   for(int Rank=0;Rank<=10;++Rank)for(int Fusion=0;Fusion<=300;Fusion+=100)
    assert(M::CombinedElementBonusBps(Rank,Fusion,E.BonusBps)==Rank*50+Fusion+Tier*50);
  }
 }
 assert(Regions==63);
 assert(M::BossEcho(-1,5).BonusBps==0&&M::BossEcho(0,6).BonusBps==0&&M::BossEcho(0,-1).BonusBps==0);
 assert(M::CombinedElementBonusBps(10,300,150)==950);
 for(int School=-1;School<=6;++School)for(int Rank=-1;Rank<=11;++Rank)for(int Bosses=-1;Bosses<=6;++Bosses){
  const auto E=M::EvolvedEcho(School,Rank,Bosses);
  const bool Active=School>=0&&School<6&&Rank>=5&&Rank<=10&&Bosses==5;
  assert(E.Periodic==(Active&&(School==0||School==5)?1.10f:1.f));
  assert(E.ExtraSlow==(Active&&School==1?0.05f:0.f));
  assert(E.Healing==(Active&&School==3?1.05f:1.f));
  assert(E.Splash==(Active&&School==4?1.10f:1.f));
  assert(E.PenetrationBps==(Active&&School==2?200:0));
 }
 assert(M::EchoPenetration(-1500,200)==-1500);
 assert(M::EchoPenetration(125,200)==0);
 assert(M::EchoPenetration(3000,200)==2800);
 assert(M::EchoPenetration(3000,201)==3000);
 for(int School=0;School<6;++School)for(int A=0;A<=10;++A)for(int B=0;B<=10;++B)
 for(int R=0;R<=5;++R)for(int P=0;P<=5;++P)for(int T=0;T<=30;++T){
  const auto E=M::AnalyzeEvolution(School,A,B,R,P,T);
  if(T<R+P){assert(!E.Valid&&!E.Hidden&&!E.Ultimate);continue;}
  assert(E.Valid);
  assert(E.Hidden==(A>=7&&B>=3&&R>=3));
  assert(E.Ultimate==(A==10&&B==10&&R==5&&P==5&&T==30));
  assert(E.Ultimate?E.Goal==M::SageGoal::Complete:E.Remaining>0);
  const auto F=M::EvolutionFor(School,E);
  assert(F.Periodic>=1.f&&F.Periodic<=1.1f&&F.Healing>=1.f&&F.Healing<=1.06f);
  assert(F.Slow>=0.f&&F.Slow<=0.05f&&F.Penetration>=0&&F.Penetration<=200);
  assert(F.Splash>=1.f&&F.Splash<=1.1f);
 }
 assert(!M::AnalyzeEvolution(0,11,10,5,5,30).Valid);
 assert(!M::AnalyzeEvolution(6,10,10,5,5,30).Valid);
 assert(M::TotalEchoPenetration(3000,200,200)==2600);
 assert(M::TotalEchoPenetration(50,200,100)==0);
 assert(M::TotalEchoPenetration(-1500,200,200)==-1500);
 assert(M::CombinedElementBonusBps(-1,300,150)==0&&M::CombinedElementBonusBps(10,301,150)==0);
 for(int R=0;R<=M::MaxRank;++R){
  assert(M::Rank(M::RankThresholds[static_cast<std::size_t>(R)])==R);
  if(R>0)assert(M::Rank(M::RankThresholds[static_cast<std::size_t>(R)]-1)==R-1);
 }
 for(int I=0;I<M::SkillCount;++I){
  const auto A=static_cast<M::Action>(I);
  assert(M::TryAward(S,A,true,Out));
  for(int J=0;J<M::SkillCount;++J)
   assert(Out.XP[static_cast<std::size_t>(J)]==(I==J?M::Reward(A):0));
 }
 // Profile projection agrees with earned rank thresholds and bounded passives.
 for(int K=0;K<M::SkillCount;++K){
  const auto Skill=static_cast<M::Skill>(K);
  for(int R=0;R<=M::MaxRank;++R){
   const auto P=M::ProfileFor(Skill,M::RankThresholds[R]);
   assert(P.Rank==R&&P.RankXP==0&&P.CurrentBps<=P.NextBps);
   if(R<M::MaxRank){
    assert(P.RequiredXP==M::RankThresholds[R+1]-M::RankThresholds[R]);
    const auto Near=M::ProfileFor(Skill,M::RankThresholds[R+1]-1);
    assert(Near.Rank==R&&Near.RankXP==P.RequiredXP-1);
   }else assert(P.RequiredXP==0&&P.NextBps==P.CurrentBps);
  }
 }
 assert(M::ProfileFor(M::Skill::Agility,-1).Rank==-1);
 assert(M::ProfileFor(M::Skill::Agility,M::MaxXP+1).Rank==-1);
 assert(M::ProfileFor(M::Skill::Count,0).Rank==-1);
 const auto Previous=Out;
 assert(!M::TryAward(S,M::Action::MeleeVictory,false,Out));
 assert(!M::TryAward(S,static_cast<M::Action>(-1),true,Out));
 assert(Out.XP==Previous.XP&&Out.Collected==Previous.Collected);
 assert(M::TryCollect(S,0,63,M::Orb::Agility,true,S));
 assert(M::XPFor(S,M::Skill::Agility)==60&&M::IsCollected(S,0,63));
 assert(!M::TryCollect(S,0,63,M::Orb::Hidden,true,S));
 assert(M::TryCollect(S,7,63,M::Orb::Hidden,true,S));
 for(int I=0;I<M::SkillCount;++I)
  assert(S.XP[static_cast<std::size_t>(I)]==(I==static_cast<int>(M::Skill::Agility)?85:25));
 const auto Collected=S;
 for(int I:{-1,64,std::numeric_limits<int>::max()})
  assert(!M::TryCollect(S,0,I,M::Orb::Agility,true,S));
 assert(!M::TryCollect(S,8,0,M::Orb::Hidden,true,S));
 assert(!M::TryCollect(S,0,0,static_cast<M::Orb>(9),true,S));
 assert(!M::TryCollect(S,0,0,M::Orb::Hidden,false,S));
 assert(S.XP==Collected.XP&&S.Collected==Collected.Collected);
 S.XP.fill(M::MaxXP-1);
 assert(M::TryCollect(S,0,0,M::Orb::Hidden,true,S));
 for(int XP:S.XP)assert(XP==M::MaxXP);
 assert(!M::TryAward(S,M::Action::MeleeVictory,true,S));
 assert(M::TryCollect(S,0,1,M::Orb::Hidden,true,S));
 assert(M::IsCollected(S,0,1));
 S.XP[0]=std::numeric_limits<int>::max();
 assert(!M::TryCollect(S,0,2,M::Orb::Hidden,true,S));
 assert(!M::TryAward(S,M::Action::MeleeVictory,true,S));
 assert(!M::IsCollected(S,0,2));
 // Record restoration is atomic, with exact lengths and range checks.
 M::State Restored{};
 const std::array<int,6> SavedXP{{0,650,1800,300,650,300}};
 const std::array<std::uint64_t,8> SavedOrbs{{1,0,0,0,0,0,0,std::uint64_t{1}<<63}};
 assert(M::TryRestoreRecord(1,SavedXP,SavedOrbs,Restored));
 assert(Restored.XP==SavedXP&&Restored.Collected==SavedOrbs);
 assert(M::HasUnlock(Restored,M::Unlock::Vault));
 assert(M::HasUnlock(Restored,M::Unlock::AdvancedClimb));
 assert(M::HasUnlock(Restored,M::Unlock::PerfectGuard));
 assert(M::HasUnlock(Restored,M::Unlock::HeavyFollowup));
 assert(M::HasUnlock(Restored,M::Unlock::ArcaneChain));
 assert(M::HasUnlock(Restored,M::Unlock::EfficientCraft));
 assert(!M::HasUnlock(Restored,static_cast<M::Unlock>(99)));
 assert(!M::TryRestoreRecord(2,SavedXP,SavedOrbs,Restored));
 assert(!M::TryRestoreRecord(0,SavedXP,SavedOrbs,Restored));
 auto BadXP=SavedXP;BadXP[2]=-1;
 assert(!M::TryRestoreRecord(1,BadXP,SavedOrbs,Restored));
 assert(!M::TryRestoreRecord(1,std::array<int,5>{},SavedOrbs,Restored));
 assert(!M::TryRestoreRecord(1,SavedXP,std::array<std::uint64_t,7>{},Restored));
 assert(Restored.XP==SavedXP&&Restored.Collected==SavedOrbs);
 assert(M::TryRestoreRecord(0,std::array<int,0>{},std::array<std::uint64_t,0>{},Restored));
 assert(M::RankFor(Restored,M::Skill::Agility)==0&&!M::HasUnlock(Restored,M::Unlock::Vault));
 for(auto Bits:Restored.Collected)assert(Bits==0);
 // Stable route identities, bounded region capacity and exactly one hidden
 // collectible per enabled route; no random IDs or overlapping coordinates.
 int Hidden=0;
 for(int I=0;I<M::WorldRouteCount;++I){
  const auto P=M::RoutePlacement(I);
  assert(M::ValidOrbID(P.Region,P.Index)&&P.Index<M::RouteOrbsPerRegion);
  if(P.Kind==M::Orb::Hidden)++Hidden;
  for(int J=0;J<I;++J){
   const auto Q=M::RoutePlacement(J);
   assert(P.Region!=Q.Region||P.Index!=Q.Index);
   assert(P.X!=Q.X||P.Y!=Q.Y);
  }
  if(P.Region<6)assert(P.Y>=-2950&&P.Y<=-2050);
 }
 assert(Hidden==21);
 assert(M::WorldRouteCount==84);
 assert(!M::ValidOrbID(M::RoutePlacement(-1).Region,0));
 assert(!M::ValidOrbID(M::RoutePlacement(M::WorldRouteCount).Region,0));
 M::State Travel{};
 assert(M::JumpBonusBps(Travel)==0);
 Travel.XP[static_cast<int>(M::Skill::Agility)]=100;
 assert(M::JumpBonusBps(Travel)==600);
 Travel.XP[static_cast<int>(M::Skill::Agility)]=650;
 assert(M::JumpBonusBps(Travel)==1800);
 Travel.XP[static_cast<int>(M::Skill::Agility)]=1800;
 assert(M::JumpBonusBps(Travel)==2500);
 Travel.XP[static_cast<int>(M::Skill::Agility)]=M::MaxXP;
 assert(M::RankFor(Travel,M::Skill::Agility)==10&&M::JumpBonusBps(Travel)==4000);
 int PreviousBonus=0;
 for(int R=0;R<=M::MaxRank;++R){
  Travel.XP[static_cast<int>(M::Skill::Agility)]=M::RankThresholds[R];
  const int Bonus=M::JumpBonusBps(Travel);
  assert(Bonus>=PreviousBonus&&Bonus<=4000);
  PreviousBonus=Bonus;
 }
 Travel.XP[0]=-1;
 assert(M::JumpBonusBps(Travel)==0);
 M::State Rewards{};
 assert(M::TryAward(Rewards,M::Action::MeleeVictory,true,Rewards,M::Challenge::Boss));
 assert(M::XPFor(Rewards,M::Skill::Swordsmanship)==48);
 assert(M::TryAward(Rewards,M::Action::HeavyVictory,true,Rewards,M::Challenge::Elite));
 assert(M::XPFor(Rewards,M::Skill::Strength)==24);
 const auto Snapshot=Rewards;
 assert(!M::TryAward(Rewards,M::Action::CompletedCraft,true,Rewards,M::Challenge::Boss));
 assert(!M::TryAward(Rewards,M::Action::SpellVictory,true,Rewards,static_cast<M::Challenge>(99)));
 assert(Rewards.XP==Snapshot.XP);
 Rewards.XP.fill(M::MaxXP);
 const int Caps[]={1000,1000,4000,1500,2000,1500};
 for(int K=0;K<M::SkillCount;++K){
  const auto Skill=static_cast<M::Skill>(K);
  assert(M::PassiveBonusBps(Rewards,Skill)==Caps[K]);
  int PreviousRankBonus=0;
  for(int R=0;R<=M::MaxRank;++R){
   Rewards.XP[K]=M::RankThresholds[R];
   const int Bonus=M::PassiveBonusBps(Rewards,Skill);
   assert(Bonus>=PreviousRankBonus&&Bonus<=Caps[K]);PreviousRankBonus=Bonus;
  }
 }
 Rewards.XP[0]=-1;
 assert(M::PassiveBonusBps(Rewards,M::Skill::Strength)==0);
 // Stable old indices, three trails per region and exactly-once rewards.
 assert(M::RoutePlacement(0).Region==0&&M::RoutePlacement(0).Index==0&&M::RoutePlacement(0).X==-18875);
 assert(M::RoutePlacement(27).Region==6&&M::RoutePlacement(27).Index==3);
 assert(M::RoutePlacement(28).Region==0&&M::RoutePlacement(28).Index==4);
 M::State Trail{};
 // The generic ledger retains its reserved IDs, but the authored route
 // transaction must not grant rewards for those IDs.
 const auto UntouchedTrail=Trail;
 assert(!M::TryCollectWithTrailReward(Trail,-1,0,M::Orb::Agility,true,Trail));
 assert(!M::TryCollectWithTrailReward(Trail,0,-1,M::Orb::Agility,true,Trail));
 assert(!M::TryCollectWithTrailReward(Trail,0,M::RouteOrbsPerRegion,M::Orb::Agility,true,Trail));
 assert(!M::TryCollectWithTrailReward(Trail,M::RouteRegions,0,M::Orb::Agility,true,Trail));
 assert(!M::TryCollectWithTrailReward(Trail,0,63,M::Orb::Hidden,true,Trail));
 assert(Trail.XP==UntouchedTrail.XP&&Trail.Collected==UntouchedTrail.Collected);
 assert(!M::TryCollectWithTrailReward(Trail,0,0,M::Orb::Hidden,true,Trail));
 for(int I=0;I<4;++I){
  assert(M::TryCollectWithTrailReward(Trail,0,I,I==3?M::Orb::Hidden:M::Orb::Agility,true,Trail));
  assert(M::RegionOrbCount(Trail,0)==I+1);
  assert(M::CompletedTrails(Trail,0)==(I==3?1:0));
 }
 assert(M::XPFor(Trail,M::Skill::Agility)==285);
 assert(M::XPFor(Trail,M::Skill::Swordsmanship)==45);
 assert(!M::TryCollectWithTrailReward(Trail,0,3,M::Orb::Hidden,true,Trail));
 assert(M::XPFor(Trail,M::Skill::Agility)==285);
 assert(M::RegionOrbCount(Trail,7)==-1);
 M::State Full{};
 Full.XP.fill(M::MaxXP-1);
 for(int I=0;I<4;++I)assert(M::TryCollectWithTrailReward(Full,6,I,I==3?M::Orb::Hidden:M::Orb::Agility,true,Full));
 for(int XP:Full.XP)assert(XP==M::MaxXP);
 // Province completion is derived from the same persisted identities.
 M::State Explorer{};
 for(int Region=0;Region<M::RouteRegions;++Region){
  for(int Index=0;Index<M::RouteOrbsPerRegion;++Index){
   assert(M::TryCollectWithTrailReward(Explorer,Region,Index,
       Index%M::OrbsPerTrail==3?M::Orb::Hidden:M::Orb::Agility,true,Explorer));
   assert(M::ProvinceCompleted(Explorer,Region)==(Index==M::RouteOrbsPerRegion-1));
  }
  const auto CompletedProvince=Explorer;
  assert(!M::TryCollectWithTrailReward(Explorer,Region,11,M::Orb::Hidden,true,Explorer));
  assert(Explorer.XP==CompletedProvince.XP&&Explorer.Collected==CompletedProvince.Collected);
 }
 // Collection order must not change total rewards or completion identity.
 M::State Reverse{};
 for(int Region=M::RouteRegions-1;Region>=0;--Region)
  for(int Index=M::RouteOrbsPerRegion-1;Index>=0;--Index)
   assert(M::TryCollectWithTrailReward(Reverse,Region,Index,
       Index%M::OrbsPerTrail==3?M::Orb::Hidden:M::Orb::Agility,true,Reverse));
 assert(Reverse.XP==Explorer.XP&&Reverse.Collected==Explorer.Collected);
 // Restore midway through a province and finish in a different order.
 M::State PartialProvince{};
 for(int Index=0;Index<8;++Index)
  assert(M::TryCollectWithTrailReward(PartialProvince,2,Index,
      Index%M::OrbsPerTrail==3?M::Orb::Hidden:M::Orb::Agility,true,PartialProvince));
 M::State Resumed{};
 assert(M::TryRestoreRecord(M::RecordVersion,PartialProvince.XP,PartialProvince.Collected,Resumed));
 assert(M::CompletedTrails(Resumed,2)==2&&!M::ProvinceCompleted(Resumed,2));
 assert(!M::TryCollectWithTrailReward(Resumed,2,3,M::Orb::Hidden,true,Resumed));
 assert(Resumed.XP==PartialProvince.XP&&Resumed.Collected==PartialProvince.Collected);
 for(int Index=11;Index>=8;--Index)
  assert(M::TryCollectWithTrailReward(Resumed,2,Index,
      Index%M::OrbsPerTrail==3?M::Orb::Hidden:M::Orb::Agility,true,Resumed));
 M::State Reference{};
 for(int Index=0;Index<12;++Index)
  assert(M::TryCollectWithTrailReward(Reference,2,Index,
      Index%M::OrbsPerTrail==3?M::Orb::Hidden:M::Orb::Agility,true,Reference));
 assert(M::ProvinceCompleted(Resumed,2)&&M::CompletedTrails(Resumed,2)==3);
 assert(Resumed.XP==Reference.XP&&Resumed.Collected==Reference.Collected);
 assert(M::RankFor(Explorer,M::Skill::Agility)==M::MaxRank);
 assert(M::XPFor(Explorer,M::Skill::Arcane)==1365);
 assert(!M::ProvinceCompleted(Explorer,-1)&&!M::ProvinceCompleted(Explorer,7));
 return 0;
}
