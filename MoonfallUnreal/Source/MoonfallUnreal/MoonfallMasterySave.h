#pragma once
#include "MoonfallPersistentSave.h"
#include "MoonfallSkillMastery.h"

namespace MoonfallMasterySave {
inline bool ReadCampaign(const UMoonfallPersistentSave& Save,MoonfallSkillMastery::State& Out){
 namespace M=MoonfallSkillMastery;
 M::State Next{};
 if(Save.CampaignElementalMasteryVersion==0){
  if(!Save.CampaignElementalMasteryXP.IsEmpty())return false;
 }else{
  if(Save.CampaignElementalMasteryVersion!=1||Save.CampaignElementalMasteryXP.Num()!=6)return false;
  for(int I=0;I<6;++I)Next.ElementXP[I]=Save.CampaignElementalMasteryXP[I];
 }
 if(!M::Valid(Next))return false;
 Out=Next;return true;
}
inline bool WriteCampaign(const MoonfallSkillMastery::State& State,UMoonfallPersistentSave& Save){
 if(!MoonfallSkillMastery::Valid(State))return false;
 Save.CampaignElementalMasteryXP.Reset(6);
 for(int XP:State.ElementXP)Save.CampaignElementalMasteryXP.Add(XP);
 Save.CampaignElementalMasteryVersion=1;
 return true;
}

inline bool Read(const UMoonfallPersistentSave& Save,MoonfallSkillMastery::State& Out) {
 namespace M=MoonfallSkillMastery;
 if(Save.SkillMasteryVersion==0){
  if(!Save.SkillMasteryXP.IsEmpty()||!Save.SkillMasteryOrbWords.IsEmpty()||!Save.ElementalMasteryXP.IsEmpty())return false;
  Out=M::State{};return true;
 }
 if(Save.SkillMasteryVersion!=M::RecordVersion||Save.SkillMasteryXP.Num()!=M::SkillCount
    ||Save.SkillMasteryOrbWords.Num()!=2*M::RegionCount)return false;
 std::array<int,M::SkillCount> XP{};
 std::array<std::uint64_t,M::RegionCount> Masks{};
 for(int32 I=0;I<M::SkillCount;++I)XP[I]=Save.SkillMasteryXP[I];
 for(int32 I=0;I<M::RegionCount;++I){
  const int64 Low=Save.SkillMasteryOrbWords[2*I],High=Save.SkillMasteryOrbWords[2*I+1];
  if(Low<0||High<0||Low>0xffffffffLL||High>0xffffffffLL)return false;
  Masks[I]=static_cast<std::uint64_t>(Low)|(static_cast<std::uint64_t>(High)<<32);
 }
 M::State Next{};
 if(!M::TryRestoreRecord(Save.SkillMasteryVersion,XP,Masks,Next))return false;
 if(!Save.ElementalMasteryXP.IsEmpty()){
  if(Save.ElementalMasteryXP.Num()!=6)return false;
  for(int I=0;I<6;++I)Next.ElementXP[I]=Save.ElementalMasteryXP[I];
 }
 if(!M::Valid(Next))return false;
 Out=Next;return true;
}
inline bool Write(const MoonfallSkillMastery::State& State,UMoonfallPersistentSave& Save) {
 namespace M=MoonfallSkillMastery;
 if(!M::Valid(State))return false;
 TArray<int32> XP;
 TArray<int64> Words;
 XP.Reserve(M::SkillCount);Words.Reserve(2*M::RegionCount);
 for(int Value:State.XP)XP.Add(Value);
 for(std::uint64_t Mask:State.Collected){
  Words.Add(static_cast<int64>(Mask&0xffffffffULL));
  Words.Add(static_cast<int64>(Mask>>32));
 }
 Save.SkillMasteryVersion=M::RecordVersion;
 Save.SkillMasteryXP=MoveTemp(XP);
 Save.ElementalMasteryXP.Reset(6);
 for(int Value:State.ElementXP)Save.ElementalMasteryXP.Add(Value);
 Save.SkillMasteryOrbWords=MoveTemp(Words);
 return true;
}
}
