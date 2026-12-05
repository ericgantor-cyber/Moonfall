#pragma once
// Three independent district investigations culminate in a shared revelation.
// Stable bit positions: clue, guard defeated, testimony, per district.
namespace MoonfallDamnationDistrictQuest {
enum class Evidence { Clue, Guard, Testimony };
constexpr int ValidMask=511;
constexpr bool Valid(int mask){
 if(mask<0||mask>ValidMask)return false;
 for(int i=0;i<3;++i){
  const int bits=(mask>>(i*3))&7;
  if((bits&2)&&!(bits&1))return false;
  if((bits&4)&&((bits&3)!=3))return false;
 }
 return true;
}
constexpr int Bit(int district,Evidence e){
 return district>=0&&district<3&&int(e)>=0&&int(e)<=2?1<<(district*3+int(e)):0;
}
constexpr bool Has(int mask,int district,Evidence e){return Valid(mask)&&(mask&Bit(district,e))!=0;}
constexpr int Advance(int mask,int district,Evidence e){
 const int bit=Bit(district,e);
 if(!Valid(mask)||!bit||(mask&bit))return -1;
 const int next=mask|bit;
 return Valid(next)?next:-1;
}
constexpr int Completed(int mask){
 if(!Valid(mask))return 0;
 int n=0;for(int i=0;i<3;++i)if(Has(mask,i,Evidence::Testimony))++n;return n;
}
constexpr bool Active(int mask){return Valid(mask)&&mask!=0&&Completed(mask)<3;}
// Independent, additive treasure ledger; existing evidence bit positions stay stable.
constexpr bool ValidTreasures(int mask,int evidence){
 if(mask<0||mask>7||!Valid(evidence))return false;
 for(int i=0;i<3;++i)if((mask&(1<<i))&&!Has(evidence,i,Evidence::Testimony))return false;
 return true;
}
constexpr int ClaimTreasure(int mask,int evidence,int district){
 if(district<0||district>=3||!ValidTreasures(mask,evidence)||(mask&(1<<district))||
    !Has(evidence,district,Evidence::Testimony))return -1;
 return mask|(1<<district);
}
struct Reliquary {const char* Name;const char* Hint;const char* Lore;float X,Y;};
inline constexpr Reliquary Reliquaries[]={
 {"Chapel of the Broken Halo","Look beyond the southern wall of the Ashen Citadel.","A fragment of Dom's first halo rests beneath the ruined altar.",-5500,-10600},
 {"Vault of the First Oath","Seek the narrow passage south of the Abyssal Archive.","The original oath names mercy, not conquest, as the price of the crown.",5500,-10600},
 {"Sepulchre of the Crown","Search the southernmost ruins of the Crown of Exiles.","Two broken crowns lie beneath a single throne; their union foretells Dom's final form.",0,-15600}
};
constexpr int TreasureReward=100;
struct Site {const char* Keeper;const char* Witness;const char* Clue;const char* Secret;const char* Title;float KX,KY,WX,WY,GX,GY;};
inline constexpr Site Sites[]={
 {"Ashen Castellan","Exiled Standard-Bearer","The citadel's guard conceals the truth of Dom's first fall. Defeat it, then find the exiled standard-bearer.","The heavenly crown was broken before Dom descended. Seek the Abyssal Archive for the missing record.","The Broken Standard",-4200,-6400,-7300,-5600,-5800,-7400},
 {"Abyssal Curator","Silent Archivist","Defeat the archive sentinel, then seek the silent archivist among the eastern stacks.","The abyss preserved the fragments of Dom's oath. The exiles know who carried them to the throne.","The Forbidden Record",4200,-6400,7400,-5200,5800,-7400},
 {"Crown Chronicler","Uncrowned Witness","Defeat the crown's guardian and speak to the uncrowned witness in the southern ruins.","The infernal and abyssal crowns were forged from the same broken oath. Their union gave Dom his final form.","The Crown's Secret",0,-10500,2200,-13500,0,-12300}
};
}
