#pragma once
#include <cstdint>
namespace MoonfallMoney {
 using Coins=std::int64_t;
 constexpr Coins CopperPerSilver=100, CopperPerGold=10000;
 constexpr Coins MaxCoins=999999999999LL;
 constexpr bool Valid(Coins Value) { return Value>=0&&Value<=MaxCoins; }
 struct FWallet {
  Coins Copper=0;
  constexpr Coins Gold() const {return Copper/CopperPerGold;}
  constexpr Coins Silver() const {return Copper%CopperPerGold/CopperPerSilver;}
  constexpr Coins LooseCopper() const {return Copper%CopperPerSilver;}
  constexpr bool Credit(Coins Amount) {
   if(!Valid(Copper)||Amount<=0||Amount>MaxCoins-Copper)return false;
   Copper+=Amount;return true;
  }
  constexpr bool Debit(Coins Amount) {
   if(!Valid(Copper)||Amount<=0||Amount>Copper)return false;
   Copper-=Amount;return true;
  }
 };
 // Deliberately bounded vendor buyback value for one canonical equipment copy.
 // Historical V1 formula is immutable; future balance changes use a new revision.
 constexpr int CurrentSalePriceVersion=1;
 constexpr Coins GearSalePriceV1(int Tier,int Rarity,int Trait) {
  return Tier<1||Tier>25||Rarity<0||Rarity>5||Trait<0||Trait>3||(Rarity==0&&Trait!=0)
   ?0:Coins(25+Tier*15)*(Rarity+1)+Trait*10;
 }
 constexpr Coins HistoricalSalePrice(int Version,int Tier,int Rarity,int Trait) {
  return Version==1?GearSalePriceV1(Tier,Rarity,Trait):0;
 }
 constexpr Coins GearSalePrice(int Tier,int Rarity,int Trait) {
  return HistoricalSalePrice(CurrentSalePriceVersion,Tier,Rarity,Trait);
 }
 constexpr bool ValidHistoricalSale(int Version,int Tier,int Rarity,int Trait,Coins Price) {
  return Price>0&&Valid(Price)&&Price==HistoricalSalePrice(Version,Tier,Rarity,Trait);
 }
 constexpr int VendorTier(int Level) {return Level<1||Level>100?0:1+(Level-1)/5;}
 constexpr Coins GearPurchasePrice(int Tier,int Rarity,int Trait) {return 3*GearSalePrice(Tier,Rarity,Trait);}
 // Faction standing changes purchase prices only; even maximum discounts
 // remain well above resale. The quote is snapshotted when entering trade.
 constexpr int ReputationPricePercent(int Standing) {
  return Standing<-100||Standing>100?100:Standing>=80?80:Standing>=40?90:Standing<=-40?120:Standing<0?110:100;
 }
 constexpr Coins FactionPurchasePrice(int Tier,int Rarity,int Trait,int Standing) {
  const Coins Base=GearPurchasePrice(Tier,Rarity,Trait);
  return (Base*ReputationPricePercent(Standing)+99)/100;
 }
 // Apply a second bounded percentage only to newly purchased stock.
 // Historical sale and buyback prices are deliberately untouched.
 constexpr int RegimePricePercent(int Ending){return Ending==1?90:Ending==2?110:100;}
 constexpr Coins RegimePurchasePrice(Coins FactionQuote,int Ending){
  if(!Valid(FactionQuote)||FactionQuote<=0)return 0;
  const Coins Price=(FactionQuote*RegimePricePercent(Ending)+99)/100;
  return Valid(Price)?Price:0;
 }
 static_assert(RegimePurchasePrice(100,1)==90&&RegimePurchasePrice(100,2)==110);
 static_assert(RegimePurchasePrice(101,1)==91&&RegimePurchasePrice(101,3)==101);
 static_assert(RegimePurchasePrice(100,0)==100&&RegimePurchasePrice(100,99)==100);
 static_assert(RegimePurchasePrice(MaxCoins,2)==0&&RegimePurchasePrice(-1,1)==0);
 // Minimum faction and regime discounts still exceed the sale value.
 static_assert(RegimePurchasePrice(FactionPurchasePrice(1,0,0,100),1)>GearSalePrice(1,0,0));
 // Six bounded provincial ledgers record actual paid Dominion levies.
 // No passive tax generation or deduction beyond the confirmed stock quote.
 constexpr int TreasuryRegions=6;
 constexpr bool ValidTreasury(Coins balance,int ending){
  return Valid(balance)&&(balance==0||ending==2);
 }
 constexpr Coins StockLevy(Coins factionQuote,int ending){
  const Coins price=RegimePurchasePrice(factionQuote,ending);
  return ending==2&&price>factionQuote&&factionQuote>0?price-factionQuote:0;
 }
 constexpr Coins TreasuryCredit(Coins balance,Coins levy){
  if(!Valid(balance)||!Valid(levy))return 0;
  return levy>MaxCoins-balance?MaxCoins-balance:levy;
 }
 static_assert(StockLevy(101,2)==11&&StockLevy(101,1)==0&&StockLevy(101,3)==0);
 static_assert(TreasuryCredit(MaxCoins-3,10)==3&&TreasuryCredit(0,10)==10);
 static_assert(ValidTreasury(0,0)&&!ValidTreasury(1,1)&&ValidTreasury(1,2));
 // One funded public-works milestone per confirmed levy transaction.
 constexpr int MaxDevelopmentRank=3;
 constexpr bool ValidDevelopment(int rank,int ending){
  return rank>=0&&rank<=MaxDevelopmentRank&&(rank==0||ending==2);
 }
 constexpr Coins DevelopmentCost(int rank){
  return rank==0?1000:rank==1?2500:rank==2?5000:0;
 }
 struct FDevelopment { Coins Reserve; int Rank; };
 constexpr FDevelopment InvestDevelopment(Coins reserve,int rank){
  const Coins cost=DevelopmentCost(rank);
  return Valid(reserve)&&ValidDevelopment(rank,2)&&cost>0&&reserve>=cost
    ?FDevelopment{reserve-cost,rank+1}:FDevelopment{reserve,rank};
 }
 constexpr int DevelopmentWelfare(int rank,int ending){
  return ValidDevelopment(rank,ending)?rank:0;
 }
 static_assert(InvestDevelopment(999,0).Rank==0);
 static_assert(InvestDevelopment(1000,0).Reserve==0&&InvestDevelopment(1000,0).Rank==1);
 static_assert(InvestDevelopment(8000,2).Reserve==3000&&InvestDevelopment(8000,2).Rank==3);
 static_assert(InvestDevelopment(8000,3).Reserve==8000&&InvestDevelopment(8000,3).Rank==3);
 static_assert(DevelopmentWelfare(3,2)==3&&DevelopmentWelfare(3,1)==0);
 // Apply the earned privilege before regime levy so the treasury receives
 // exactly the incremental levy on the discounted stock price.
 constexpr Coins DiplomaticStockPrice(Coins base,int discount){
  if(!Valid(base)||base<=0||discount<0||discount>5)return 0;
  return (base*(100-discount)+99)/100;
 }
 static_assert(DiplomaticStockPrice(100,5)==95&&DiplomaticStockPrice(101,2)==99);
 static_assert(DiplomaticStockPrice(100,6)==0);
 static_assert(StockLevy(DiplomaticStockPrice(100,5),2)==10);
 static_assert(RegimePurchasePrice(DiplomaticStockPrice(FactionPurchasePrice(1,0,0,100),5),1)>GearSalePrice(1,0,0));
 // Shortage premium is rounded to copper before diplomatic and regime prices.
 constexpr Coins SupplyStockPrice(Coins base,int percent){
  if(!Valid(base)||base<=0||(percent!=100&&percent!=105&&percent!=110))return 0;
  const Coins quote=(base*percent+99)/100;
  return Valid(quote)?quote:0;
 }
 static_assert(SupplyStockPrice(100,105)==105&&SupplyStockPrice(101,110)==112);
 static_assert(SupplyStockPrice(MaxCoins,110)==0&&SupplyStockPrice(100,99)==0);
 // One authoritative quote for the HUD, confirmation, debit and levy ledger.
 struct FMarketQuote { Coins Base=0; Coins Price=0; Coins Levy=0; };
 constexpr FMarketQuote MarketQuote(int tier,int rarity,int trait,int standing,int supply,int privilege,int ending){
  const Coins base=DiplomaticStockPrice(SupplyStockPrice(FactionPurchasePrice(tier,rarity,trait,standing),supply),privilege);
  const Coins price=RegimePurchasePrice(base,ending);
  if(price<=0)return {};
  return {base,price,ending==2?price-base:0};
 }
 constexpr bool MarketPricesSafe(){
  for(int tier=1;tier<=25;++tier)
   for(int rarity=0;rarity<=5;++rarity)
    for(int trait=0;trait<=3;++trait){
     const Coins sale=GearSalePrice(tier,rarity,trait);
     if(sale==0)continue;
     // Maximum discounts, and maximum surcharge/levy.
     const auto low=MarketQuote(tier,rarity,trait,100,100,5,1);
     const auto high=MarketQuote(tier,rarity,trait,-100,110,0,2);
     if(low.Price<=sale||low.Levy!=0||high.Price<high.Base||high.Levy!=high.Price-high.Base)return false;
    }
  return true;
 }
 static_assert(MarketPricesSafe(),"Market discounts must never create a vendor arbitrage");
 static_assert(MarketQuote(0,0,0,0,100,0,2).Price==0);
 static_assert(MarketQuote(1,0,0,0,99,0,2).Price==0);
 static_assert(MarketQuote(1,0,0,0,100,6,2).Price==0);
 // Authored faction specialties: Ashen weapons, Stone armor, Wanderer rings.
 constexpr int SpecialtySlot(int Faction) {return Faction==1?0:Faction==2?1:Faction==3?8:2;}
 constexpr int SpecialtyRarity(int Level,int Standing) {
  return Level<1||Level>100||Standing<-100||Standing>100?0:Level>=25&&Standing>=40?2:Level>=5?1:0;
 }
 // Liberation restores access to better local craftsmanship. Keep the
 // existing level and reputation gates and never change the vendor tier.
 constexpr int RegionalSpecialtyRarity(int level,int standing,int victories,int danger){
  const int base=SpecialtyRarity(level,standing);
  if(victories<0||victories>5||danger<0||danger>=35)return base;
  if(victories==5&&level>=40&&standing>=60)return 3;
  if(victories>=3&&level>=25&&standing>=25)return 2;
  return base;
 }
 static_assert(RegionalSpecialtyRarity(40,60,5,34)==3,"Liberated region epic specialty");
 static_assert(RegionalSpecialtyRarity(40,60,5,35)==2,"Scarcity prevents upgraded stock");
 static_assert(RegionalSpecialtyRarity(25,25,3,20)==2,"Regional rare stock");
 static_assert(RegionalSpecialtyRarity(20,60,5,20)==1,"Level gates retained");
 static_assert(RegionalSpecialtyRarity(40,-10,5,20)==1,"Reputation gates retained");
 // A calm, recovered province supplies more efficient reforge/ascension materials.
 constexpr int RegionalCraftCost(int cost,int victories,int danger){
  if(cost<=0||cost>1000000)return cost;
  if(victories<3||victories>5||danger<0||danger>=35)return cost;
  const int percent=victories==5?10:5;
  return cost-cost*percent/100;
 }
 static_assert(RegionalCraftCost(100,3,34)==95&&RegionalCraftCost(100,5,34)==90,"Regional craft savings");
 static_assert(RegionalCraftCost(100,5,35)==100&&RegionalCraftCost(1,5,0)==1,"Scarcity and minimum costs");
 constexpr int SpecialtyTrait(int Faction) {return Faction==1?1:Faction==2?2:3;}
 // One specialty per faction every 30 real-world minutes, including across saves.
 constexpr int StockGroups=4;
 constexpr Coins RestockSeconds=1800, MaxUtc=253402300799LL;
 constexpr bool ValidRestock(Coins Deadline){return Deadline>=0&&Deadline<=MaxUtc;}
 constexpr bool SpecialtyAvailable(Coins Now,Coins Deadline){
  return Now>0&&Now<=MaxUtc-RestockSeconds&&ValidRestock(Deadline)&&Now>=Deadline;
 }
 constexpr Coins NextRestock(Coins Now,Coins Deadline){
  return SpecialtyAvailable(Now,Deadline)?Now+RestockSeconds:0;
 }
 // Bounded, newest-first session history; each record represents one sold copy.
 struct FBuybackEntry {int Code=0; Coins Price=0; int PriceVersion=CurrentSalePriceVersion;};
 struct FBuybackHistory {
  static constexpr int Capacity=12;
  FBuybackEntry Entries[Capacity]{};
  int Count=0;
  constexpr bool ValidCount() const {return Count>=0&&Count<=Capacity;}
  constexpr FBuybackEntry Get(int Index) const {return ValidCount()&&Index>=0&&Index<Count?Entries[Index]:FBuybackEntry{};}
  constexpr bool Push(int Code,Coins Price,int Version=CurrentSalePriceVersion) {
   if(Code<=0||Price<=0||!Valid(Price)||Version!=1||!ValidCount())return false;
   if(Count<Capacity)++Count;
   for(int I=Count-1;I>0;--I)Entries[I]=Entries[I-1];
   Entries[0]={Code,Price,Version};return true;
  }
  constexpr bool Remove(int Index) {
   if(!ValidCount()||Index<0||Index>=Count)return false;
   for(int I=Index;I+1<Count;++I)Entries[I]=Entries[I+1];
   Entries[--Count]={};return true;
  }
  constexpr int Browse(int Index,int Direction) const {
   if(!ValidCount()||Count==0)return 0;
   if(Index<0||Index>=Count)Index=0;
   return (Index+(Direction<0?-1:Direction>0?1:0)+Count)%Count;
  }
 };
 // Confirm only the identical quote and bag revision the player reviewed.
 struct FTradeIntent {
  int Mode=-1, Code=0, Index=-1;
  Coins Price=0;
  std::uint32_t Revision=0;
  constexpr bool Matches(const FTradeIntent& Other) const {
   return Mode>=0&&Mode<=2&&Code>0&&Index>=0&&Price>0&&Valid(Price)&&Revision!=0
    &&Mode==Other.Mode&&Code==Other.Code&&Index==Other.Index&&Price==Other.Price&&Revision==Other.Revision;
  }
 };
 constexpr int TradeMode(int Mode) {return Mode>=0&&Mode<=2?(Mode+1)%3:0;}
 // Contracts award coins even at the level cap; never block quest progress
 // merely because a valid wallet has reached its currency ceiling.
 constexpr Coins ContractReward(int Cost,int Level) {
  return Cost<1||Cost>30||Level<1||Level>100?0:Coins(75)+Cost*20+Level*5;
 }
 constexpr Coins BoundedRewardCredit(Coins Reward,Coins Balance) {
  if(!Valid(Balance)||Reward<=0||!Valid(Reward))return 0;
  const Coins Room=MaxCoins-Balance;
  return Reward<Room?Reward:Room;
 }
 constexpr Coins ContractCredit(int Cost,int Level,Coins Balance) {
  return BoundedRewardCredit(ContractReward(Cost,Level),Balance);
 }
 // Bag progression: preserve oversized legacy bags but prohibit new additions
 // until they fit. The original 10,000-entry serialization ceiling remains.
 constexpr int BagStart=100,BagMax=500,BagStep=50,VaultMax=1000;
 constexpr bool VaultHasRoom(int Count) {return Count>=0&&Count<VaultMax;}
 // Page browsing is clamped, never wraps across the entire storage bank.
 constexpr int VaultPageSize=25;
 constexpr int VaultPageSelection(int Index,int Count,int Direction) {
  if(Count<=0)return 0;
  const int Last=Count-1;
  const int Current=Index<0?0:Index>Last?Last:Index;
  if(Direction<0)return Current<VaultPageSize?0:Current-VaultPageSize;
  if(Direction>0)return Last-Current<VaultPageSize?Last:Current+VaultPageSize;
  return Current;
 }
 constexpr bool ValidBagCapacity(int Capacity) {
  return Capacity>=BagStart&&Capacity<=BagMax&&(Capacity-BagStart)%BagStep==0;
 }
 constexpr bool BagHasRoom(int Count,int Capacity) {
  return Count>=0&&ValidBagCapacity(Capacity)&&Count<Capacity;
 }
 // Presentation-only status follows actual bag admission rules. Legacy
 // oversized bags remain intact, but cannot accept new items.
 enum class BagSpace { Normal, NearFull, Full, OverCapacity, Invalid };
 constexpr BagSpace BagSpaceStatus(int Count,int Capacity) {
  if(Count<0||!ValidBagCapacity(Capacity))return BagSpace::Invalid;
  if(Count>Capacity)return BagSpace::OverCapacity;
  if(Count==Capacity)return BagSpace::Full;
  return Count>=Capacity-Capacity/10?BagSpace::NearFull:BagSpace::Normal;
 }
 constexpr Coins BagUpgradePrice(int Capacity) {
  return ValidBagCapacity(Capacity)&&Capacity<BagMax?1000+1500*((Capacity-BagStart)/BagStep):0;
 }
 constexpr Coins EnemyReward(int Level,bool Elite,bool Boss) {
  // Preserve early income and elite/boss premiums. Taper routine late-game
  // farming so vendor purchases and harder encounters retain value.
  if(Level<1||Level>100)return 0;
  const int Earned=Level-1;
  if(Boss)return 1200+Coins(Earned)*25;
  if(Elite)return 350+Coins(Earned)*20;
  const int Early=Earned<39?Earned:39;
  return 100+Coins(Early)*15+Coins(Earned-Early)*8;
 }
}
