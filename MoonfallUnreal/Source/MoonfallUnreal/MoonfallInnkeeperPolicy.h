#pragma once
// Shared, engine-independent hospitality decisions. No Tick or save schema.
namespace MoonfallInnkeeper {
enum class DutyState { Emergency, Storm, Caution, Breakfast, Cleaning, Supplies, Supper, Evening, Rest };
constexpr DutyState ResolveDuty(float hour,bool danger,bool storm,int regionalDanger){
 if(danger)return DutyState::Emergency;
 if(storm)return DutyState::Storm;
 if(regionalDanger>=65&&regionalDanger<=100)return DutyState::Caution;
 if(hour>=6&&hour<10)return DutyState::Breakfast;
 if(hour>=10&&hour<13)return DutyState::Cleaning;
 if(hour>=13&&hour<17)return DutyState::Supplies;
 if(hour>=17&&hour<21)return DutyState::Supper;
 if(hour>=21&&hour<24)return DutyState::Evening;
 return DutyState::Rest;
}
// Staff cues are cosmetic only, never a gameplay requirement.
enum class StaffRole { Keeper, Cook, Maid };
enum class StaffAction { None, Welcome, Serve, Inspect, Cook, Prep, Clean, Linen, SetTables };
constexpr StaffAction StaffWork(StaffRole role,DutyState duty,unsigned seed,bool available){
 if(!available||duty==DutyState::Emergency||duty==DutyState::Storm||duty==DutyState::Caution||duty==DutyState::Rest)return StaffAction::None;
 switch(role){
 case StaffRole::Keeper:
  return duty==DutyState::Breakfast||duty==DutyState::Supper?StaffAction::Serve:
    duty==DutyState::Evening?StaffAction::Welcome:StaffAction::Inspect;
 case StaffRole::Cook:
  return duty==DutyState::Breakfast||duty==DutyState::Supper||duty==DutyState::Evening?StaffAction::Cook:
    duty==DutyState::Cleaning&&seed%2u==0u?StaffAction::Clean:StaffAction::Prep;
 case StaffRole::Maid:
  if(duty==DutyState::Breakfast)return seed%2u?StaffAction::Serve:StaffAction::Linen;
  if(duty==DutyState::Cleaning)return seed%2u?StaffAction::Clean:StaffAction::Linen;
  if(duty==DutyState::Supplies)return seed%2u?StaffAction::Inspect:StaffAction::SetTables;
  if(duty==DutyState::Supper)return seed%2u?StaffAction::Serve:StaffAction::Clean;
  return seed%2u?StaffAction::Linen:StaffAction::Serve;
 }
 return StaffAction::None;
}
static_assert(StaffWork(StaffRole::Cook,DutyState::Breakfast,0,true)==StaffAction::Cook,"Kitchen duty");
static_assert(StaffWork(StaffRole::Maid,DutyState::Breakfast,0,true)==StaffAction::Linen,"Housekeeping rotation");
static_assert(StaffWork(StaffRole::Maid,DutyState::Breakfast,1,true)==StaffAction::Serve,"Breakfast service");
static_assert(StaffWork(StaffRole::Keeper,DutyState::Evening,0,true)==StaffAction::Welcome,"Greeting guests");
static_assert(StaffWork(StaffRole::Cook,DutyState::Emergency,0,true)==StaffAction::None,"Danger interrupts work cues");
static_assert(StaffWork(StaffRole::Maid,DutyState::Rest,0,true)==StaffAction::None,"Rest interrupts work cues");
static_assert(StaffWork(StaffRole::Keeper,DutyState::Supper,0,false)==StaffAction::None,"Conversation interrupts work cues");
// Low stock redirects an existing safe shift, never a rest/emergency shift.
constexpr StaffAction StockAwareWork(StaffRole Role,StaffAction Work,int Stock){
 if(Stock<0||Work==StaffAction::None)return Work;
 // During a safe kitchen shift an urgent shortage takes precedence over
 // routine cleaning; rest, danger and unavailable staff still return None.
 if(Role==StaffRole::Cook&&Stock<=2&&(Work==StaffAction::Cook||Work==StaffAction::Prep||Work==StaffAction::Clean))return StaffAction::Cook;
 if(Stock==0&&Work==StaffAction::Serve)return Role==StaffRole::Keeper?StaffAction::Inspect:StaffAction::SetTables;
 if(Stock==0&&Role==StaffRole::Keeper&&Work==StaffAction::Welcome)return StaffAction::Inspect;
 return Work;
}
static_assert(StockAwareWork(StaffRole::Keeper,StaffAction::Serve,0)==StaffAction::Inspect,"Empty pantry cannot serve");
static_assert(StockAwareWork(StaffRole::Maid,StaffAction::Serve,0)==StaffAction::SetTables,"Prepare tables while waiting");
static_assert(StockAwareWork(StaffRole::Cook,StaffAction::Prep,2)==StaffAction::Cook,"Prepare low-stock pantry");
static_assert(StockAwareWork(StaffRole::Cook,StaffAction::Clean,0)==StaffAction::Cook,"Empty pantry outranks routine kitchen cleaning");
static_assert(StockAwareWork(StaffRole::Cook,StaffAction::Clean,3)==StaffAction::Clean,"Normal kitchen cleaning preserved");
static_assert(StockAwareWork(StaffRole::Cook,StaffAction::None,0)==StaffAction::None,"Never override an unsafe shift");
static_assert(StockAwareWork(StaffRole::Keeper,StaffAction::Serve,3)==StaffAction::Serve,"Normal service");
// Check-in is separate from meal stock and player room purchases.
enum class GuestArrivalStage { Approach, Reception, Assigned };
constexpr float GuestCheckInSeconds=3.f;
constexpr GuestArrivalStage GuestArrival(bool assigned,bool atReception,float now,float started){
 if(assigned)return GuestArrivalStage::Assigned;
 if(!atReception||!(now>=0.f&&now<100000000.f))return GuestArrivalStage::Approach;
 return started>=0.f&&started<=now&&now-started>=GuestCheckInSeconds
     ?GuestArrivalStage::Assigned:GuestArrivalStage::Reception;
}
static_assert(GuestArrival(false,false,10.f,0.f)==GuestArrivalStage::Approach);
static_assert(GuestArrival(false,true,10.f,-1.f)==GuestArrivalStage::Reception);
static_assert(GuestArrival(false,true,12.f,10.f)==GuestArrivalStage::Reception);
static_assert(GuestArrival(false,true,13.f,10.f)==GuestArrivalStage::Assigned);
static_assert(GuestArrival(true,false,0.f,-1.f)==GuestArrivalStage::Assigned);
// Lodging is a noncombat routine: arrive, change out of travel clothes, rest.
enum class LodgingStage { Dressed, Changing, Relaxing, Resting };
constexpr float LodgingChangeSeconds=4.f;
constexpr float LodgingRelaxSeconds=6.f;
constexpr LodgingStage LodgingAt(bool safeAtLodging,float now,float started){
 if(!safeAtLodging||!(now>=0.f&&now<100000000.f))return LodgingStage::Dressed;
 return !(started>=0.f&&started<=now)||now-started<LodgingChangeSeconds
     ?LodgingStage::Changing:now-started<LodgingChangeSeconds+LodgingRelaxSeconds
     ?LodgingStage::Relaxing:LodgingStage::Resting;
}
static_assert(LodgingAt(true,10.f,-1.f)==LodgingStage::Changing);
static_assert(LodgingAt(true,13.f,10.f)==LodgingStage::Changing);
static_assert(LodgingAt(true,14.f,10.f)==LodgingStage::Relaxing);
static_assert(LodgingAt(true,19.f,10.f)==LodgingStage::Relaxing);
static_assert(LodgingAt(true,20.f,10.f)==LodgingStage::Resting);
static_assert(LodgingAt(false,14.f,10.f)==LodgingStage::Dressed);
static_assert(LodgingAt(true,9.f,10.f)==LodgingStage::Changing);
enum class PatronActivity { None, Meal, Drink, Socialize };
 // Finite presentation for an already accounted serving. It never grants food,
 // repeats a transaction or extends the patron's scheduled visit.
 constexpr float ServingPresentationSeconds(PatronActivity Activity){
  return Activity==PatronActivity::Meal?12.f:Activity==PatronActivity::Drink?8.f:0.f;
 }
 constexpr bool ServingPresentationActive(PatronActivity Activity,float Now,float ServedAt){
  const float Duration=ServingPresentationSeconds(Activity);
  return Duration>0.f&&ServedAt>=0.f&&Now>=ServedAt&&Now-ServedAt<Duration;
 }
 static_assert(ServingPresentationActive(PatronActivity::Meal,21.f,10.f)&&!ServingPresentationActive(PatronActivity::Meal,22.f,10.f),"Meals finish after twelve seconds");
 static_assert(ServingPresentationActive(PatronActivity::Drink,17.f,10.f)&&!ServingPresentationActive(PatronActivity::Drink,18.f,10.f),"Drinks finish after eight seconds");
 static_assert(!ServingPresentationActive(PatronActivity::Meal,9.f,10.f)&&!ServingPresentationActive(PatronActivity::Socialize,10.f,10.f),"No invalid serving presentation");
constexpr PatronActivity PatronFor(float Hour,unsigned Seed,bool Eligible,bool Safe){
 if(!Eligible||!Safe)return PatronActivity::None;
 // Stagger arrival waves so the common room does not fill at once.
 if(Hour>=7.f&&Hour<9.f&&Seed%3u==0u)return PatronActivity::Meal;
 if(Hour>=12.f&&Hour<14.f&&Seed%3u==1u)return PatronActivity::Meal;
 if(Hour>=18.f&&Hour<20.f&&Seed%3u==2u)return PatronActivity::Meal;
 if(Hour>=20.f&&Hour<22.f&&Seed%2u==0u)return PatronActivity::Drink;
 if(Hour>=20.f&&Hour<22.f)return PatronActivity::Socialize;
 return PatronActivity::None;
}
static_assert(PatronFor(7.5f,0,true,true)==PatronActivity::Meal,"Breakfast visitors");
static_assert(PatronFor(13,1,true,true)==PatronActivity::Meal,"Lunch visitors");
static_assert(PatronFor(19,2,true,true)==PatronActivity::Meal,"Supper visitors");
static_assert(PatronFor(21,2,true,true)==PatronActivity::Drink,"Evening drinks");
static_assert(PatronFor(21,1,true,true)==PatronActivity::Socialize,"Sober patrons");
static_assert(PatronFor(21,2,true,false)==PatronActivity::None,"Emergency interrupts visitors");
static_assert(PatronFor(21,2,false,true)==PatronActivity::None,"Role exclusions");
// Local evening gatherings rotate by settlement and simulated day.
enum class CommunityEvent { None, MusicNight, StoryCircle, CommunityToast, HarvestSupper };
constexpr CommunityEvent EventFor(float hour,unsigned settlementSeed,unsigned day,bool safe){
 if(!safe||!(hour>=20.f&&hour<22.f))return CommunityEvent::None;
 if((day+settlementSeed%3u)%3u==2u)return CommunityEvent::None;
 switch((day+settlementSeed/3u)%4u){
  case 1:return CommunityEvent::StoryCircle;
  case 2:return CommunityEvent::CommunityToast;
  case 3:return CommunityEvent::HarvestSupper;
  default:return CommunityEvent::MusicNight;
 }
}
constexpr const char* EventName(CommunityEvent event){
 switch(event){
  case CommunityEvent::MusicNight:return "Music Night";
  case CommunityEvent::StoryCircle:return "Story Circle";
  case CommunityEvent::CommunityToast:return "Community Toast";
  case CommunityEvent::HarvestSupper:return "Harvest Gathering";
  default:return nullptr;
 }
}
constexpr bool EventAttendance(CommunityEvent event,PatronActivity activity,bool arrived){
 return event!=CommunityEvent::None&&arrived&&(activity==PatronActivity::Drink||activity==PatronActivity::Socialize);
}
static_assert(EventFor(20,0,0,true)==CommunityEvent::MusicNight,"Opening evening");
static_assert(EventFor(21,0,1,true)==CommunityEvent::StoryCircle,"Rotating event");
static_assert(EventFor(21,0,2,true)==CommunityEvent::None,"Quiet evening");
static_assert(EventFor(22,0,0,true)==CommunityEvent::None&&EventFor(21,0,0,false)==CommunityEvent::None,"Closing and danger");
static_assert(EventAttendance(CommunityEvent::MusicNight,PatronActivity::Socialize,true),"Arrived guest");
static_assert(!EventAttendance(CommunityEvent::MusicNight,PatronActivity::Meal,true)&&!EventAttendance(CommunityEvent::MusicNight,PatronActivity::Drink,false),"No fictional attendance");
// A short inn visit uses the existing ambient actor lifetime, never a
// permanent performer or additional resident registration.
constexpr bool CanVisitInn(double distanceSquared,bool sameRegion,bool sameFloor){
 return sameRegion&&sameFloor&&distanceSquared>=0.0&&distanceSquared<=800.0*800.0;
}
static_assert(CanVisitInn(640000.0,true,true)&&!CanVisitInn(640001.0,true,true),"Bounded inn detour");
static_assert(!CanVisitInn(0.0,false,true)&&!CanVisitInn(0.0,true,false),"No province or floor jump");
// Regional traditions are flavor, not additional events or gameplay rewards.
inline constexpr const char* RegionalTraditions[6][4]={
 {"Ember Ballads","Tales of the Ash Roads","Hearthkeepers' Toast","Ashland Harvest"},
 {"Moonlit Melodies","Tales beneath the Leaves","Woodland Welcome","Moonveil Gathering"},
 {"Lantern Songs","Echoes of the Deep","Lamplighters' Toast","Deep Hearth Gathering"},
 {"Forge Songs","Tales of the Smiths","Craftworkers' Toast","Foundry Gathering"},
 {"Winter Ballads","Stories by the Fire","Snowbound Toast","Winter Hearth Gathering"},
 {"Twilight Songs","Tales of the Eclipse","Starlight Toast","Gathering beneath the Eclipse"}
};
constexpr const char* RegionalTradition(int region,CommunityEvent event){
 const int index=static_cast<int>(event)-1;
 return region>=0&&region<6&&index>=0&&index<4?RegionalTraditions[region][index]:nullptr;
}
constexpr unsigned PerformerRank(bool matchingInterest,unsigned stableId,unsigned day){
 // Daily deterministic tie-breaking, with interest preference above all ties.
 unsigned mixed=stableId^(day*2654435761u);
 mixed^=mixed>>16u; mixed*=2246822519u; mixed^=mixed>>13u;
 return (matchingInterest?0x10000u:0u)+(mixed&0xffffu);
}
static_assert(RegionalTradition(0,CommunityEvent::MusicNight)!=nullptr,"Regional music");
static_assert(RegionalTradition(6,CommunityEvent::MusicNight)==nullptr&&RegionalTradition(0,CommunityEvent::None)==nullptr,"Unknown location or event");
static_assert(PerformerRank(true,0,0)>PerformerRank(false,123,456),"Matching hobby wins");
static_assert(PerformerRank(false,123,1)!=PerformerRank(false,123,2),"Daily variation");
// An event has at most one nominated lead. Drinking patrons remain
// audience members, while sober socializers may dance or celebrate.
enum class EntertainmentRole { None, Musician, Storyteller, ToastLeader, CelebrationHost, Listening, Dancing, Toasting, Celebrating };
constexpr EntertainmentRole EntertainmentFor(CommunityEvent event,PatronActivity activity,bool arrived,bool lead,unsigned seed){
 if(!EventAttendance(event,activity,arrived))return EntertainmentRole::None;
 lead=lead&&activity==PatronActivity::Socialize;
 switch(event){
  case CommunityEvent::MusicNight:
   return lead?EntertainmentRole::Musician:activity==PatronActivity::Socialize&&seed%3u==0u?EntertainmentRole::Dancing:EntertainmentRole::Listening;
  case CommunityEvent::StoryCircle:return lead?EntertainmentRole::Storyteller:EntertainmentRole::Listening;
  case CommunityEvent::CommunityToast:return lead?EntertainmentRole::ToastLeader:EntertainmentRole::Toasting;
  case CommunityEvent::HarvestSupper:return lead?EntertainmentRole::CelebrationHost:EntertainmentRole::Celebrating;
  default:return EntertainmentRole::None;
 }
}
constexpr const char* EntertainmentName(EntertainmentRole role){
 switch(role){
  case EntertainmentRole::Musician:return "Musician";
  case EntertainmentRole::Storyteller:return "Storyteller";
  case EntertainmentRole::ToastLeader:return "Toast Leader";
  case EntertainmentRole::CelebrationHost:return "Celebration Host";
  case EntertainmentRole::Listening:return "Listening";
  case EntertainmentRole::Dancing:return "Dancing";
  case EntertainmentRole::Toasting:return "Toasting";
  case EntertainmentRole::Celebrating:return "Celebrating";
  default:return nullptr;
 }
}
static_assert(EntertainmentFor(CommunityEvent::MusicNight,PatronActivity::Socialize,true,true,0)==EntertainmentRole::Musician,"Nominated musician");
static_assert(EntertainmentFor(CommunityEvent::MusicNight,PatronActivity::Socialize,true,false,0)==EntertainmentRole::Dancing,"Sober dancing");
static_assert(EntertainmentFor(CommunityEvent::MusicNight,PatronActivity::Drink,true,false,0)==EntertainmentRole::Listening,"No dancing while carrying drinks");
static_assert(EntertainmentFor(CommunityEvent::MusicNight,PatronActivity::Drink,true,true,0)==EntertainmentRole::Listening,"Drinking patrons cannot lead");
static_assert(EntertainmentFor(CommunityEvent::StoryCircle,PatronActivity::Socialize,true,true,0)==EntertainmentRole::Storyteller,"Story lead");
static_assert(EntertainmentFor(CommunityEvent::None,PatronActivity::Socialize,true,true,0)==EntertainmentRole::None,"Quiet evening");
static_assert(EntertainmentFor(CommunityEvent::MusicNight,PatronActivity::Socialize,false,true,0)==EntertainmentRole::None,"Arrival required");
// A spill is presentation only. Check once on beginning a serving/eating
// action, or once when that action is interrupted by danger.
constexpr bool CanSpill(bool carrying,bool starting,bool interruptedByDanger,unsigned seed){
 return carrying&&(interruptedByDanger||(starting&&seed%16u==0u));
}
static_assert(CanSpill(true,true,false,16),"Occasional spill");
static_assert(!CanSpill(true,true,false,17),"Most servings remain intact");
static_assert(CanSpill(true,false,true,17),"Startled carrier can spill");
static_assert(!CanSpill(true,false,false,16),"No repeated spill on unchanged activity");
static_assert(!CanSpill(false,true,true,0),"Empty hands cannot spill");
constexpr bool IsDrink(int choice){return choice>=5&&choice<=7;}
constexpr bool IsArcaneMeal(int choice){return choice>=8&&choice<=11;}
constexpr bool IsMeal(int choice){return choice==3||IsArcaneMeal(choice);}
constexpr bool ValidService(int choice){return choice>=3&&choice<=11;}
constexpr int DrinkDuration(int choice){return choice==5?45:choice==6?75:choice==7?120:0;}
constexpr float WalkScale(int choice){return choice==5?.95f:choice==6?.9f:choice==7?.8f:1.f;}
constexpr float RegenScale(int choice){return choice==5?.9f:choice==6?.8f:choice==7?.65f:1.f;}
constexpr int Price(int choice){return choice==3?25:choice==4?80:choice==5?12:choice==6?25:choice==7?40:choice==8?45:choice==9?95:choice==10?55:choice==11?120:0;}
constexpr float HealthFraction(int choice){return choice==3?.25f:choice==4?.75f:choice==8?.15f:choice==9?.4f:choice==10?.25f:choice==11?.5f:0.f;}
constexpr float ManaFraction(int choice){return choice==3?0.f:choice==4?.5f:choice==6?.15f:choice==8?.45f:choice==9?.8f:choice==10?.2f:choice==11?.65f:0.f;}
constexpr float StaminaFraction(int choice){return choice==3?.5f:choice==4?1.f:choice==5?.15f:choice==8?.2f:choice==9?.65f:choice==10?.85f:choice==11?.75f:0.f;}
static_assert(ResolveDuty(6,false,false,0)==DutyState::Breakfast,"Breakfast shift");
static_assert(ResolveDuty(10,false,false,0)==DutyState::Cleaning,"Room cleaning");
static_assert(ResolveDuty(13,false,false,0)==DutyState::Supplies,"Pantry shift");
static_assert(ResolveDuty(17,false,false,0)==DutyState::Supper,"Supper shift");
static_assert(ResolveDuty(21,false,false,0)==DutyState::Evening,"Evening shift");
static_assert(ResolveDuty(0,false,false,0)==DutyState::Rest,"Night shift");
static_assert(ResolveDuty(18,true,true,90)==DutyState::Emergency,"Danger first");
static_assert(ResolveDuty(18,false,true,90)==DutyState::Storm,"Storm before regional warning");
static_assert(ResolveDuty(18,false,false,65)==DutyState::Caution,"Regional danger");
static_assert(IsDrink(5)&&IsDrink(6)&&IsDrink(7)&&!IsDrink(4)&&!IsDrink(8),"Drink range");
static_assert(DrinkDuration(5)<DrinkDuration(6)&&DrinkDuration(6)<DrinkDuration(7),"Distinct durations");
static_assert(WalkScale(7)<WalkScale(6)&&WalkScale(6)<WalkScale(5)&&WalkScale(0)==1.f,"Movement tradeoffs");
static_assert(RegenScale(7)<RegenScale(6)&&RegenScale(6)<RegenScale(5)&&RegenScale(0)==1.f,"Recovery tradeoffs");
static_assert(!ValidService(2)&&!ValidService(12)&&Price(3)==25&&Price(4)==80,"Service boundaries");
static_assert(IsMeal(8)&&IsMeal(9)&&!IsDrink(8)&&!IsDrink(9),"Arcane meals are sober food");
static_assert(Price(8)==45&&Price(9)==95&&ManaFraction(8)==.45f&&ManaFraction(9)==.8f,"Distinct mana recovery dishes");
static_assert(HealthFraction(3)==.25f&&ManaFraction(3)==0.f&&StaminaFraction(3)==.5f,"Ordinary meal unchanged");
constexpr int ServiceForCookRow(int row){return row>=3&&row<=6?row+5:-1;}
static_assert(ServiceForCookRow(3)==8&&ServiceForCookRow(6)==11&&ServiceForCookRow(2)==-1&&ServiceForCookRow(7)==-1,"Cook menu is food only");
constexpr int KitchenFamiliarPartsPerChef=20;
constexpr int KitchenFamiliarPartCap=40;
constexpr float KitchenAnimationInterval=1.f/30.f;
enum class KitchenStage { Prepare, Infuse, Serve };
constexpr KitchenStage KitchenStageAt(int second){
 return second<0?KitchenStage::Prepare:second%18<6?KitchenStage::Prepare:second%18<12?KitchenStage::Infuse:KitchenStage::Serve;
}
static_assert(KitchenStageAt(0)==KitchenStage::Prepare&&KitchenStageAt(6)==KitchenStage::Infuse&&KitchenStageAt(12)==KitchenStage::Serve&&KitchenStageAt(18)==KitchenStage::Prepare,"Repeating visual cooking stages");
static_assert(KitchenFamiliarPartCap==2*KitchenFamiliarPartsPerChef,"Fixed total component budget");
static_assert(KitchenAnimationInterval>0.f&&KitchenAnimationInterval<=.05f,"Bounded cosmetic animation cadence");
constexpr int KitchenChefCount(bool cooking,bool localView,double distanceSquared,int currentCount){
 if(!cooking||!localView||!(distanceSquared>=0.0)||distanceSquared>1210000.0)return 0;
 // Hysteresis prevents component churn when the observer crosses a boundary.
 return distanceSquared<=(currentCount==2?700.0*700.0:600.0*600.0)?2:1;
}
static_assert(KitchenChefCount(true,true,360000.0,0)==2&&KitchenChefCount(true,true,490000.0,2)==2&&KitchenChefCount(true,true,490000.0,1)==1,"Near team with distance hysteresis");
static_assert(KitchenChefCount(true,true,1210000.0,2)==1&&KitchenChefCount(true,true,1210001.0,2)==0&&KitchenChefCount(false,true,0.0,2)==0,"Bounded team lifetime");
constexpr double KitchenFamiliarRange=1100.0;
constexpr bool ShowKitchenFamiliar(bool cooking,bool localView,double distanceSquared){return cooking&&localView&&distanceSquared>=0.0&&distanceSquared<=KitchenFamiliarRange*KitchenFamiliarRange;}
static_assert(ShowKitchenFamiliar(true,true,1210000.0)&&!ShowKitchenFamiliar(true,true,1210001.0)&&!ShowKitchenFamiliar(false,true,0.0)&&!ShowKitchenFamiliar(true,false,0.0),"Kitchen visual distance and safety gate");
constexpr bool ArcaneKitchenWork(bool cook,StaffAction work){return cook&&work==StaffAction::Cook;}
static_assert(ArcaneKitchenWork(true,StaffAction::Cook)&&!ArcaneKitchenWork(false,StaffAction::Cook)&&!ArcaneKitchenWork(true,StaffAction::None),"Only working cooks perform magic");
constexpr int ServiceForInnRow(int row){return row>=6&&row<=9?row+2:row==3||row==4?row:-1;}
static_assert(ServiceForInnRow(6)==8&&ServiceForInnRow(7)==9&&ServiceForInnRow(8)==10&&ServiceForInnRow(9)==11&&ServiceForInnRow(5)==-1,"Existing drinks menu retained");
// One nourishment effect at a time; no multiplicative food stacking.
struct ArcaneNourishment { int Duration; float ManaRegen; float StaminaRegen; float SpellDamage; };
constexpr ArcaneNourishment Nourishment(int choice){
 switch(choice){
 case 8:return {120,1.25f,1.f,1.f};
 case 9:return {180,1.f,1.f,1.08f};
 case 10:return {120,1.f,1.20f,1.f};
 case 11:return {240,1.15f,1.15f,1.f};
 default:return {0,1.f,1.f,1.f};
 }
}
static_assert(Nourishment(8).ManaRegen==1.25f&&Nourishment(9).SpellDamage==1.08f,"Mana and spell specialties");
static_assert(Nourishment(10).StaminaRegen==1.20f&&Nourishment(11).Duration==240,"Endurance and balanced feast");
static_assert(Nourishment(-1).Duration==0&&Nourishment(12).SpellDamage==1.f,"No inactive benefit");

}
