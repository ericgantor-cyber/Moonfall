#pragma once
// Optional tutorial is event-driven. Its five-bit completion mask is saved
// by the hero's existing world transaction. No modal progression lock,
// actor search, or keyboard/controller remapping.
namespace MoonfallFirstlightTutorial {
enum class EAction : unsigned char {
 DiscoverShrine = 0, SpeakToGuide = 1, SwingSword = 2,
 PerformDodge = 3, OpenSpellbook = 4, Complete = 5
};
inline constexpr unsigned Total = 5u;
// Sage is a passive observer. Tutorial and research presentation is silent
// during combat; it does not grant or activate combat effects.
constexpr bool CanPresentSage(bool InCombat,bool Alive){return Alive&&!InCombat;}
// Independent permanent advanced lessons; introductory completion stays unchanged.
enum class EAdvanced : unsigned { SpellHit, Reaction, Inventory, Equipment, Talent, Travel, Boss, Count };
inline constexpr unsigned AdvancedMask=(1u<<static_cast<unsigned>(EAdvanced::Count))-1u;
constexpr unsigned AdvancedBit(EAdvanced A){return static_cast<unsigned>(A)<static_cast<unsigned>(EAdvanced::Count)?1u<<static_cast<unsigned>(A):0u;}
// Intelligence is earned from permanent milestones, not decaying habit counters.
enum class ESageStage : unsigned { MoonSage=1, Awakened, Oracle, Wisdom, Sovereign };
constexpr unsigned LessonCount(unsigned Mask){
 unsigned Count=0;
 for(unsigned I=0;I<static_cast<unsigned>(EAdvanced::Count);++I)if(Mask&(1u<<I))++Count;
 return Count;
}
constexpr ESageStage SageStage(unsigned Lessons,int Bosses,int MasteredSchools){
 if((Lessons&~AdvancedMask)!=0u||Bosses<0||Bosses>30||MasteredSchools<0||MasteredSchools>6)return ESageStage::MoonSage;
 const unsigned Count=LessonCount(Lessons);
 const bool Spell=(Lessons&AdvancedBit(EAdvanced::SpellHit))!=0;
 const bool Reaction=(Lessons&AdvancedBit(EAdvanced::Reaction))!=0;
 if(!Spell||Count<3)return ESageStage::MoonSage;
 if(!Reaction||Bosses<1||Count<4)return ESageStage::Awakened;
 if(Bosses<10||MasteredSchools<2||Count<5)return ESageStage::Oracle;
 if(Bosses<30||MasteredSchools<6||Count<6)return ESageStage::Wisdom;
 return ESageStage::Sovereign;
}
constexpr const char* SageStageName(ESageStage Stage){
 switch(Stage){
  case ESageStage::Awakened:return "AWAKENED SAGE";
  case ESageStage::Oracle:return "LUNAR ORACLE";
  case ESageStage::Wisdom:return "CELESTIAL WISDOM";
  case ESageStage::Sovereign:return "SOVEREIGN INTELLIGENCE";
  default:return "MOON SAGE";
 }
}
struct FSageNext {unsigned Lessons;int Bosses;int Mastered;bool Spell;bool Reaction;};
constexpr FSageNext SageNext(ESageStage Stage){
 switch(Stage){
  case ESageStage::MoonSage:return {3,0,0,true,false};
  case ESageStage::Awakened:return {4,1,0,true,true};
  case ESageStage::Oracle:return {5,10,2,true,true};
  case ESageStage::Wisdom:return {6,30,6,true,true};
  default:return {0,0,0,false,false};
 }
}
constexpr const char* SageVoice(ESageStage Stage){
 switch(Stage){
  case ESageStage::Awakened:return "I recognize your habits. We are learning together.";
  case ESageStage::Oracle:return "Patterns are emerging. I have recorded our observations.";
  case ESageStage::Wisdom:return "Your mastery opens possibilities we have not yet explored.";
  case ESageStage::Sovereign:return "Our knowledge is vast. The choice remains yours.";
  default:return "I am here to guide you. Let us learn together.";
 }
}
// Contextual text is deterministic and read-only. No dialogue can spend
// resources, issue combat commands or claim that a milestone was earned.
constexpr const char* SageContextVoice(ESageStage Stage,unsigned Lessons,int Bosses,int Mastered,bool HasFavorite,bool HasReaction){
 if((Lessons&~AdvancedMask)!=0u||Bosses<0||Bosses>30||Mastered<0||Mastered>6)return SageVoice(Stage);
 if(Stage==ESageStage::Sovereign)return "You have mastered every school. Your next path is yours to choose.";
 if(Mastered>=2&&Stage==ESageStage::Wisdom)return "Multiple schools mastered. New research has become possible.";
 if(Bosses>0&&Stage==ESageStage::Oracle)return "Your victories have revealed elemental echoes.";
 if(HasReaction)return "I have observed your preferred reaction.";
 if(HasFavorite)return "I recognize your preferred element.";
 if(!(Lessons&AdvancedBit(EAdvanced::SpellHit)))return "No spell observations recorded yet.";
 if(!(Lessons&AdvancedBit(EAdvanced::Reaction)))return "Elemental reactions remain unstudied. I will record confirmed observations.";
 return SageVoice(Stage);
}
// More personal reflections remain historical and non-directive. No combat
// commands, predictions, recommendations, rewards or synthesized voice claims.
constexpr const char* SageArchiveVoice(int Rank){
 switch(Rank){
  case 1:return "My first memories are fragments. I will preserve what you discover.";
  case 2:return "I remember more than I did yesterday.";
  case 3:return "Our archive is taking shape, one observation at a time.";
  case 4:return "I can distinguish old discoveries from recent experiences.";
  case 5:return "Your journey is becoming a history of its own.";
  case 6:return "The world is vast. I have much more to learn.";
  case 7:return "I keep the record; the victories belong to you.";
  case 8:return "Knowledge grows without rewriting the past.";
  case 9:return "I remember how far you have traveled.";
  case 10:return "I am your archive, not your blade. Your choices remain yours.";
  default:return "My archive is unavailable.";
 }
}
struct FProgress {
 unsigned Mask = 0u;
 bool Mark(EAction Action) noexcept {
  const unsigned Index = static_cast<unsigned>(Action);
  if (Index >= Total) return false;
  const unsigned Bit = 1u << Index;
  const bool IsNew = (Mask & Bit) == 0u;
  Mask |= Bit;
  return IsNew;
 }
 bool Has(EAction Action) const noexcept {
  const unsigned Index = static_cast<unsigned>(Action);
  return Index < Total && (Mask & (1u << Index)) != 0u;
 }
 unsigned Count() const noexcept {
  unsigned Counted = 0u;
  for (unsigned i = 0u; i < Total; ++i)
   if ((Mask & (1u << i)) != 0u) ++Counted;
  return Counted;
 }
 EAction Next() const noexcept {
  for (unsigned i = 0u; i < Total; ++i)
   if ((Mask & (1u << i)) == 0u) return static_cast<EAction>(i);
  return EAction::Complete;
 }
 bool Finished() const noexcept { return Next() == EAction::Complete; }
};
} // namespace MoonfallFirstlightTutorial
