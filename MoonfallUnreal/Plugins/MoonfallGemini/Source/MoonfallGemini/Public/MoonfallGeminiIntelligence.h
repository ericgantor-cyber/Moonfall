#pragma once
#include <cmath>
namespace MoonfallGeminiIntelligence {
 constexpr unsigned HistoryTurns=8;
 enum class EModel { Fast, Advanced };
 // Complex and multimodal questions receive stronger reasoning without
 // upgrading every short conversational exchange or retrying paid calls.
 constexpr EModel SelectModel(unsigned QuestionLength,unsigned PriorTurns,bool Audio,bool Image,bool Divine){
  return Audio||Image||Divine||QuestionLength>=120||PriorTurns>=3?EModel::Advanced:EModel::Fast;
 }
 // Avoid the unavailable model on subsequent user-initiated turns.
 constexpr double ModelCooldown(unsigned HttpCode){return HttpCode==404?300.0:HttpCode>=500&&HttpCode<=599?60.0:0.0;}
 constexpr EModel AvailableModel(EModel Preferred,bool bAdvancedReady){return bAdvancedReady?Preferred:EModel::Fast;}
 constexpr unsigned OutputBudget(EModel Model){return Model==EModel::Advanced?1024:256;}
 constexpr double SpeechCooldown(unsigned ConsecutiveFailures){
  return ConsecutiveFailures==0?0.0:ConsecutiveFailures==1?15.0:ConsecutiveFailures==2?30.0:60.0;
 }
 constexpr unsigned FailureCount(unsigned Old){return Old>=3?3:Old+1;}
 // A provider-specific audio failure must not disable text conversations.
 inline bool SpeechReady(double Now,double Until){return std::isfinite(Now)&&std::isfinite(Until)&&Now>=Until;}
}
