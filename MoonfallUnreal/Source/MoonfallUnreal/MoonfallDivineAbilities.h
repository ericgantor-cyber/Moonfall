#pragma once
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <string_view>
namespace MoonfallDivineAbilities {
enum class God { None, Z, Nyra, Morvella, Dom };
enum class Shape { Radial, Lane, Cross, TwinLanes, Prison, TripleBurst, Fork };
struct Move { const char* Id; const char* Label; bool CasterCentered; float Outer; float Inner; float Windup; float Damage; Shape Geometry=Shape::Radial; };
inline constexpr God Identity(std::string_view Id) {
 return Id=="z_void_reaper"?God::Z:Id=="nyra_eclipse_queen"?God::Nyra:
  Id=="death_goddess_crimson_reaper"?God::Morvella:God::None;
}
// Catalog recognition remains separate from explicitly enabled encounters.
inline constexpr God CatalogIdentity(std::string_view Id){
 return Id=="heaven_hell_ascendant"?God::Dom:Identity(Id);
}
// Dom must be explicitly enabled by an authored encounter; the catalog
// alone never creates a live boss.
inline constexpr God EncounterIdentity(std::string_view Id,bool DomEnabled){
 return DomEnabled&&Id=="heaven_hell_ascendant"?God::Dom:Identity(Id);
}
// The whole registered pantheon recognizes one another independently of
// live encounter eligibility. Knowledge never implies allegiance or hostility.
inline constexpr bool IsKnownGod(God G){return G==God::Z||G==God::Nyra||G==God::Morvella||G==God::Dom;}
inline constexpr bool KnowsGod(God Speaker,God Other){
 return IsKnownGod(Speaker)&&IsKnownGod(Other)&&Speaker!=Other;
}
inline constexpr God RecalledGod(God Speaker,int Phase){
 if(!IsKnownGod(Speaker)||Phase<2||Phase>4)return God::None;
 int Index=Phase-2;
 for(God Other:{God::Z,God::Nyra,God::Morvella,God::Dom})
  if(KnowsGod(Speaker,Other)&&Index--==0)return Other;
 return God::None;
}
// All registered gods are relatives. Exact family roles are authored separately.
inline constexpr bool IsDivineFamily(God A,God B){return KnowsGod(A,B);}
inline constexpr const char* RecognitionLine(God Speaker,God Other){
 if(!KnowsGod(Speaker,Other))return "";
 constexpr const char* Lines[4][4]={
  {"","Nyra is my kin; she knows the void.","Morvella is family; she knows its silence.","Dom knows our family's history."},
  {"Z is my kin; he knows the eclipse.","","Morvella shares our family's history.","Dom is family; he knows its shadow."},
  {"Z knows the fate of our family.","Nyra is my kin; I remember her.","","Dom is family; he knows death's name."},
  {"Z is my kin; he knows my power.","Nyra knows our family's past.","Morvella is family; she knows my name.",""}
 };
 return Lines[static_cast<int>(Speaker)-1][static_cast<int>(Other)-1];
}
// Stable four-bit history, independent of loot, allegiance and respawns.
inline constexpr int GodBit(God G){return IsKnownGod(G)?1<<(static_cast<int>(G)-1):0;}
inline constexpr bool ValidDefeatHistory(int Mask){return Mask>=0&&Mask<=15;}
inline constexpr int RecordDefeat(int Mask,God G){
 return ValidDefeatHistory(Mask)?Mask|GodBit(G):Mask;
}
inline constexpr bool HasDefeat(int Mask,God G){
 return ValidDefeatHistory(Mask)&&(Mask&GodBit(G))!=0;
}
inline constexpr const char* DefeatReaction(God Speaker,God Other,int Mask){
 if(!KnowsGod(Speaker,Other)||!HasDefeat(Mask,Other))return "";
 constexpr const char* Lines[4][4]={
  {"","Nyra fell. Our family will never be the same.","Morvella fell. I mourn my own kin.","Dom fell. The void remembers our kin."},
  {"Z fell. Our family carries his shadow.","","Morvella fell. The moon mourns our kin.","Dom fell. Our family has lost his fire."},
  {"Z fell. Even death grieves for family.","Nyra fell. I will remember my kin.","","Dom fell. His place in our family remains."},
  {"Z fell. I could not protect my kin.","Nyra fell. Our family mourns her.","Morvella fell. Even death cannot spare our family.",""}
 };
 return Lines[static_cast<int>(Speaker)-1][static_cast<int>(Other)-1];
}
inline constexpr const char* PhaseLore(God Speaker,int Phase,int History){
 if(!ValidDefeatHistory(History))return "";
 const God Other=RecalledGod(Speaker,Phase);
 const char* Reaction=DefeatReaction(Speaker,Other,History);
 return Reaction[0]?Reaction:RecognitionLine(Speaker,Other);
}
// Four forms only for recognized divine bosses; generic bosses keep their
// separate three-phase policy. Invalid or lethal hits never trigger a form.
inline constexpr int FormCount(God G){return G==God::None?3:4;}
inline int ResolveForm(int Current,float Health,float Maximum){
 if(Current<1||Current>4||!std::isfinite(Health)||!std::isfinite(Maximum)
    ||Health<=0.f||Maximum<=0.f||Health>Maximum)return Current;
 const float Ratio=Health/Maximum;
 const int Desired=Ratio<=.25f?4:Ratio<=.50f?3:Ratio<=.75f?2:1;
 return Desired>Current?Desired:Current;
}
inline constexpr const char* FormName(God G,int Phase){
 if(Phase<1||Phase>4)return "";
 constexpr const char* Names[][4]={
  {"Void Reaper","Astral Reaper","Void Sovereign","Eternal Void God"},
  {"Eclipse Queen","Lunar Ascendant","Crimson Eclipse","Eternal Eclipse Goddess"},
  {"Crimson Reaper","Soul Harvester","Crimson Ascendant","Goddess of Final Death"},
  {"Heavenly God","Infernal God","Abyssal God","Infernal Abyssal God"}
 };
 const int I=static_cast<int>(G)-1;
 return I>=0&&I<4?Names[I][Phase-1]:"";
}
// Original Moonfall relic identities; cosmetic progression follows existing
// boss forms without granting damage, a new item, or extra phase transitions.
inline constexpr const char* RelicName(God G){
 return G==God::Z?"Nullstar Diadem":G==God::Nyra?"Eclipse Heart":
     G==God::Morvella?"Crimson Soul Reliquary":G==God::Dom?"Crown of the Rift":"";
}
inline constexpr const char* RelicStage(God G,int Phase){
 if(!IsKnownGod(G)||Phase<1||Phase>4)return "";
 return Phase==1?"Dormant":Phase==2?"Awakened":Phase==3?"Sovereign":"Unbound";
}
inline constexpr float RelicEnergy(God G,int Phase){
 if(!IsKnownGod(G)||Phase<1||Phase>4)return 0.f;
 constexpr float Levels[4][4]={
  {.18f,.38f,.68f,1.f},{.25f,.45f,.75f,1.f},
  {.12f,.35f,.70f,1.f},{.30f,.55f,.80f,1.f}
 };
 return Levels[static_cast<int>(G)-1][Phase-1];
}
// Relic surges use the existing committed signature and its resolved count.
 // No new hits, geometry, cooldown, or damage on interruption.
// Steady brightness only: no flashing, animation or new effect instances.
inline float RelicGlow(float Base,bool Active,float Extra){
 if(!std::isfinite(Base)||Base<0.f||Base>1.f)return 0.f;
 if(!Active||!std::isfinite(Extra)||Extra<=0.f)return Base;
 const float Value=Base+Extra;
 return Value>1.f?1.f:Value;
}
struct RelicSurgeProfile { bool Active; float Damage,Warning; };
inline RelicSurgeProfile RelicSurge(God G,int Phase,int Resolved,float Damage,float Warning){
 const RelicSurgeProfile Base{false,Damage,Warning};
 if(!IsKnownGod(G)||Phase<2||Phase>4||Resolved<0||Resolved>=100000||Resolved%3!=2
     ||!std::isfinite(Damage)||Damage<=0.f||Damage>2.3f
     ||!std::isfinite(Warning)||Warning<=0.f||Warning>5.f)return Base;
 constexpr float Strength[]={.08f,.06f,.09f,.10f};
 constexpr float ExtraWarning[]={.30f,.40f,.35f,.35f};
 const int I=static_cast<int>(G)-1;
 const float Bonus=Strength[I]*float(Phase-1);
 const float Boosted=Damage*(1.f+Bonus);
 const float Longer=Warning+ExtraWarning[I];
 return {true,Boosted>2.3f?2.3f:Boosted,Longer>5.f?5.f:Longer};
}
// Morvella is an adult goddess. The original Z/Nyra art is protected;
// no other identity is eligible for this optional authored body morph.
inline constexpr bool SupportsFullerBust(God G){return G==God::Morvella;}
inline bool ValidBustWeight(God G,float Weight){
 return SupportsFullerBust(G)&&std::isfinite(Weight)&&Weight>=0.f&&Weight<=1.f;
}
inline constexpr Move ZMoves[]={
 {"VoidJudgment","VOID JUDGMENT",false,300,0,1.7f,1.8f},
 {"VoidCollapse","VOID COLLAPSE",true,440,0,1.2f,1.8f},
 {"VoidRift","VOID RIFT",true,520,185,1.6f,2.05f},
 {"AbyssalCleave","ABYSSAL CLEAVE",true,600,105,1.65f,2.1f,Shape::Lane},
 {"VoidPrison","VOID PRISON",false,320,85,1.8f,2.2f,Shape::Prison},
 {"AstralExtinction","ASTRAL EXTINCTION",false,360,0,1.65f,2.f},
 {"EternalVoidCollapse","ETERNAL VOID COLLAPSE",true,450,0,1.8f,2.1f},
 {"CosmicOblivion","COSMIC OBLIVION",true,470,197.4f,2.05f,2.2f}};
inline constexpr Move NyraMoves[]={
 {"EclipsePulse","ECLIPSE PULSE",true,410,0,1.7f,1.5f},
 {"EclipseMark","ECLIPSE MARK",false,350,0,1.2f,1.5f},
 {"LunarCrown","LUNAR CROWN",true,540,235,1.65f,1.9f},
 {"AstralCross","ASTRAL CROSS",true,550,95,1.7f,2.0f,Shape::Cross},
 {"MoonfallBarrage","MOONFALL BARRAGE",false,290,125,1.75f,2.1f,Shape::TripleBurst},
 {"EternalEclipse","ETERNAL ECLIPSE",true,455,0,1.85f,2.f},
 {"CrimsonMoonMark","CRIMSON MOON MARK",false,360,0,1.7f,1.9f},
 {"EclipseApotheosis","ECLIPSE APOTHEOSIS",true,460,207,2.f,2.15f}};
inline constexpr Move MorvellaMoves[]={
 {"GraveNeedle","GRAVE NEEDLE",false,110,0,1.55f,1.3f},
 {"SoulHarvest","SOUL HARVEST",true,345,0,1.7f,1.35f},
 {"CrimsonEclipse","CRIMSON ECLIPSE",true,460,140,1.7f,1.9f},
 {"ReapersProcession","REAPER\u0027S PROCESSION",true,560,80,1.8f,2.1f,Shape::TwinLanes},
 {"DeathsVerdict","DEATH\u0027S VERDICT",true,650,75,1.85f,2.25f,Shape::Fork},
 {"FinalRequiem","FINAL REQUIEM",true,510,220,2.05f,2.15f},
 {"LastProcession","LAST PROCESSION",true,620,85,1.9f,2.2f,Shape::TwinLanes},
 {"CrimsonSepulchre","CRIMSON SEPULCHRE",false,350,90,2.1f,2.25f,Shape::Prison}};
// Dom's authored four forms retain their distinct three-attack rotations.
inline constexpr Move DomMoves[]={
 {"HolyJudgment","HOLY JUDGMENT",false,300,0,1.75f,1.35f},
 {"SeraphicNova","SERAPHIC NOVA",true,330,0,1.8f,1.4f},
 {"RadiantSpear","RADIANT SPEAR",false,240,0,1.5f,1.3f},
 {"HellfireEruption","HELLFIRE ERUPTION",true,350,0,1.6f,1.55f},
 {"BloodNova","BLOOD NOVA",false,280,0,1.65f,1.6f},
 {"InfernalCrown","INFERNAL CROWN",true,390,156,1.9f,1.65f},
 {"VoidRupture","VOID RUPTURE",false,380,0,1.5f,1.7f},
 {"GravityCollapse","GRAVITY COLLAPSE",true,340,0,1.75f,1.8f},
 {"AbyssalFlame","ABYSSAL FLAME",false,290,0,1.6f,1.85f},
 {"HellvoidCommand","HELLVOID COMMAND",true,420,0,1.6f,1.9f},
 {"SoulCataclysm","SOUL CATACLYSM",false,340,0,1.75f,2.05f},
 {"VoidflameRupture","VOIDFLAME RUPTURE",true,470,202.1f,2.05f,2.2f}};
inline constexpr Move Invalid={nullptr,nullptr,false,0,0,0,0};
inline constexpr const Move* Moves(God G) {
 return G==God::Z?ZMoves:G==God::Nyra?NyraMoves:G==God::Morvella?MorvellaMoves:G==God::Dom?DomMoves:nullptr;
}
inline constexpr int PoolCount(int Phase) { return Phase==1?1:Phase==2?3:Phase==3?5:Phase==4?8:0; }
inline constexpr int PoolCount(God G,int Phase){
 return !Moves(G)||Phase<1||Phase>4?0:G==God::Dom?3:PoolCount(Phase);
}
inline constexpr Move Select(God G,int Phase,int Resolved) {
 const auto* Pool=Moves(G);
 if(!Pool||!PoolCount(G,Phase)||Resolved<0)return Invalid;
 if(G==God::Dom)return Pool[(Phase-1)*3+Resolved%3];
 // New signature pools unlock at phases two and three. Advance only on resolution.
 const int Index=Resolved%PoolCount(Phase);
 Move M=Pool[Index];
 if(Index==0&&Phase==3&&G!=God::Morvella)M.Windup=1.2f;
 return M;
}
// A bounded shuffle bag preserves every unlocked ability, with no immediate
// repetition where the phase offers alternatives. Planning is read-only;
// an interrupted warning does not spend the selected ability.
struct Rotation { int Phase=0; unsigned Remaining=0; int Last=-1; };
inline constexpr unsigned Choices(const Rotation& R,int Phase) {
 const int Count=PoolCount(Phase);
 if(!Count)return 0;
 const unsigned All=(1u<<Count)-1u;
 unsigned Available=R.Phase==Phase?(R.Remaining&All):0u;
 if(!Available)Available=All;
 if(Count>1&&R.Last>=0&&R.Last<Count){
  const unsigned Different=Available&~(1u<<R.Last);
  if(Different)Available=Different;
 }
 return Available;
}
inline constexpr std::uint32_t Mix(std::uint32_t X) {
 X^=X>>16;X*=0x7feb352du;X^=X>>15;X*=0x846ca68bu;return X^(X>>16);
}
inline constexpr int Plan(const Rotation& R,int Phase,std::uint32_t Seed,int Resolved) {
 unsigned Available=Choices(R,Phase);
 if(!Available||Resolved<0)return -1;
 // The first resolved signature of a new form demonstrates its newly
 // unlocked ability set. Interruptions leave the same opener eligible.
 if(R.Phase!=Phase&&Phase>1){
  const unsigned Previous=(1u<<PoolCount(Phase-1))-1u;
  const unsigned NewMoves=Available&~Previous;
  if(NewMoves)Available=NewMoves;
 }
 unsigned Count=0;
 for(int I=0;I<PoolCount(Phase);++I)if(Available&(1u<<I))++Count;
 unsigned Pick=Mix(Seed^std::uint32_t(Resolved)^std::uint32_t(Phase)*0x9e3779b9u)%Count;
 for(int I=0;I<PoolCount(Phase);++I)if(Available&(1u<<I)){if(!Pick)return I;--Pick;}
 return -1;
}
inline constexpr bool Commit(Rotation& R,int Phase,int Index) {
 const int Count=PoolCount(Phase);
 if(Index<0||Index>=Count||!(Choices(R,Phase)&(1u<<Index)))return false;
 const unsigned All=(1u<<Count)-1u;
 if(R.Phase!=Phase||!(R.Remaining&All))R.Remaining=All;
 R.Phase=Phase;
 R.Remaining&=~(1u<<Index);
 R.Last=Index;
 return true;
}
// Dom owns three distinct moves per form, not a cumulative eight-move bag.
// Only resolved casts advance his authored rotation. Other gods retain
// the shared shuffle bag and newly unlocked form openers.
inline constexpr int PlanForGod(God G,const Rotation& R,int Phase,std::uint32_t Seed,int Resolved){
 if(!PoolCount(G,Phase)||Resolved<0)return -1;
 if(G!=God::Dom)return Plan(R,Phase,Seed,Resolved);
 return R.Phase==Phase&&R.Last>=0&&R.Last<3?(R.Last+1)%3:0;
}
inline constexpr bool CommitForGod(God G,Rotation& R,int Phase,int Index){
 if(!PoolCount(G,Phase))return false;
 if(G!=God::Dom)return Commit(R,Phase,Index);
 if(Index!=PlanForGod(G,R,Phase,0,0))return false;
 R={Phase,0u,Index};
 return true;
}
// Dom's original form-specific melee pressure from the realm design.
// Signatures retain their authored warning/damage and normal recovery.
struct FDomTactics {float MeleeDamage,Recovery,MinMeleeTell;};
inline constexpr FDomTactics DomTactics(int Phase){
 return Phase==1?FDomTactics{1.f,1.f,.38f}:
        Phase==2?FDomTactics{1.04f,.96f,.40f}:
        Phase==3?FDomTactics{1.08f,.92f,.42f}:
        Phase==4?FDomTactics{1.15f,.88f,.45f}:FDomTactics{1.f,1.f,0.f};
}
inline float DomMeleeDamage(int Phase,float Damage){
 if(!std::isfinite(Damage)||Damage<=0.f)return 0.f;
 return std::fmin(2.3f,Damage*DomTactics(Phase).MeleeDamage);
}
inline float DomMeleeWarning(int Phase,float Warning){
 return std::fmax(std::isfinite(Warning)?Warning:0.f,DomTactics(Phase).MinMeleeTell);
}
inline float DomRecovery(int Phase,float Recovery,bool Signature){
 if(!std::isfinite(Recovery)||Recovery<=0.f)return 1.f;
 return std::fmax(.65f,std::fmin(10.f,Recovery*(Signature?1.f:DomTactics(Phase).Recovery)));
}
// The explicitly selected Dom preview is a solo duel. A disabled roster
// stays disabled, and clients must not create a duplicate boss.
// Dom's populated approach remains connected to the dungeon road, but
// the central combat floor is reserved for the duel.
inline constexpr float DuelResidentX(float X,bool Dom){return Dom?X+3000.f:X;}
// Arena-local encounter status is not campaign defeat history. Only a
// confirmed lethal transaction can publish victory; external destruction cannot.
enum class DuelStatus { Disabled, AwaitingPlacement, Active, Defeated, Unavailable };
inline constexpr DuelStatus DuelAfterRemoval(DuelStatus Before,bool Confirmed){
 return Before==DuelStatus::Active?(Confirmed?DuelStatus::Defeated:DuelStatus::Unavailable):Before;
}
inline constexpr const char* DuelStatusLabel(DuelStatus S){
 return S==DuelStatus::AwaitingPlacement?"AWAITING CHALLENGER":S==DuelStatus::Active?"ENCOUNTER READY":
 S==DuelStatus::Defeated?"DOM DEFEATED":S==DuelStatus::Unavailable?"ENCOUNTER UNAVAILABLE":"ENCOUNTER DISABLED";
}
inline constexpr int MaxDomSpawnAttempts=6;
inline constexpr bool CanAttemptDomSpawn(int Requested,bool Authority,bool Committed,int Attempts){
 return Requested>0&&Authority&&!Committed&&Attempts>=0&&Attempts<MaxDomSpawnAttempts;
}
inline constexpr int ArenaRosterCount(int Requested,bool Dom,bool Authority){
 if(Requested<=0)return 0;
 if(Dom)return Authority?1:0;
 return Requested>12?12:Requested;
}
inline constexpr float CastRange(Move M) {
 return !M.Id?0.f:M.CasterCentered?M.Outer:750.f;
}
inline constexpr Move Find(std::string_view Id) {
 for(God G:{God::Z,God::Nyra,God::Morvella,God::Dom})
  for(int I=0;I<(G==God::Dom?12:8);++I)if(Id==Moves(G)[I].Id)return Moves(G)[I];
 return Invalid;
}
inline constexpr const char* Label(std::string_view Id) { return Find(Id).Label; }
inline constexpr const char* Evasion(Move M) {
 if(!M.Id)return nullptr;
 if(M.Geometry==Shape::Radial)return M.Inner>0?"SAFE CENTER / OUTSIDE":"MOVE CLEAR OF MARKER";
 if(M.Geometry==Shape::Prison)return "AVOID THE PRISON WALLS";
 if(M.Geometry==Shape::TripleBurst)return "MOVE BETWEEN MARKS";
 return "LEAVE MARKED LANES";
}
inline bool Hit(double DistanceSquared,float Outer,float Inner) {
 return std::isfinite(DistanceSquared)&&DistanceSquared>=0
  &&std::isfinite(Outer)&&std::isfinite(Inner)&&Outer>0&&Inner>=0&&Inner<Outer
  &&DistanceSquared<=double(Outer)*Outer&&DistanceSquared>=double(Inner)*Inner;
}
struct Rect { double X,Y,HalfX,HalfY; };
struct Footprint { Rect Boxes[4]{}; int Count=0; };
// Shared geometry for collision and warning outlines, in the locked cast frame.
inline constexpr Footprint Rectangles(Shape S,float Reach,float Width) {
 if(!(Reach>0&&Width>0&&Width<Reach))return {};
 if(S==Shape::Lane)return {{{Reach*.5,0,Reach*.5,Width},{}},1};
 if(S==Shape::Cross)return {{{0,0,Reach,Width},{0,0,Width,Reach}},2};
 if(S==Shape::TwinLanes)return {{{0,Width*2.0,Reach,Width},{0,-Width*2.0,Reach,Width}},2};
 if(S==Shape::Prison){
  const double C=Reach-Width,Half=Reach-2.0*Width;
  if(Half<=0)return {};
  return {{{C,0,Width,Reach},{-C,0,Width,Reach},{0,C,Half,Width},{0,-C,Half,Width}},4};
 }
 if(S==Shape::Fork)return {{{Reach*.5,0,Reach*.5,Width},{Reach*.5,Width*3.0,Reach*.5,Width},{Reach*.5,-Width*3.0,Reach*.5,Width}},3};
 return {};
}
struct Circle { double X,Y,Radius; };
struct CircleFootprint { Circle Discs[3]{}; int Count=0; };
inline constexpr CircleFootprint Circles(Shape S,float Reach,float Radius) {
 if(S!=Shape::TripleBurst||!(Reach>2*Radius&&Radius>0))return {};
 // The middle impact locks onto the player; flanking impacts leave two gaps.
 return {{{0,0,Radius},{0,Reach,Radius},{0,-Reach,Radius}},3};
}
inline bool HitLocal(Shape S,double X,double Y,float Outer,float Inner) {
 if(!std::isfinite(X)||!std::isfinite(Y)||!std::isfinite(Outer)||!std::isfinite(Inner))return false;
 if(S==Shape::Radial)return Hit(X*X+Y*Y,Outer,Inner);
 const auto C=Circles(S,Outer,Inner);
 for(int I=0;I<C.Count;++I){
  const auto& D=C.Discs[I];
  const double DX=X-D.X,DY=Y-D.Y;
  if(DX*DX+DY*DY<=D.Radius*D.Radius)return true;
 }
 const auto F=Rectangles(S,Outer,Inner);
 for(int I=0;I<F.Count;++I){
  const auto& B=F.Boxes[I];
  if(std::abs(X-B.X)<=B.HalfX&&std::abs(Y-B.Y)<=B.HalfY)return true;
 }
 return false;
}
}
