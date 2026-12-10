#pragma once
#include <cmath>
// Engine-free presentation policy. Never author gameplay or save state here.
namespace MoonfallLunarRuntime {
constexpr int AmbientGapForStage(int Stage){
 return Stage==1?90:Stage==2?60:Stage==3?40:0;
}
inline bool AmbientAttemptReady(int Stage,int Gap,float Now,float Last){
 if(AmbientGapForStage(Stage)==0||Gap!=AmbientGapForStage(Stage)
    ||!std::isfinite(Now)||Now<0.f)return false;
 // A new clock epoch can restart ambience. Invalid historic time is not
 // allowed to permanently mute an otherwise valid world.
 return !std::isfinite(Last)||Last<0.f||Now<Last||Now-Last>=float(Gap);
}
constexpr float AmbientGain(int Stage){
 return Stage==1?.16f:Stage==2?.20f:Stage==3?.24f:0.f;
}
constexpr int SceneryStageCount(int Stage){
 // Eight landmark clusters, four alternating groves, two roadside trails.
 return Stage==1?12:Stage==2?30:Stage==3?44:0;
}
constexpr int SceneryBudget=6*SceneryStageCount(3);
static_assert(AmbientGapForStage(1)==90&&AmbientGapForStage(2)==60&&AmbientGapForStage(3)==40);
static_assert(AmbientGapForStage(0)==0&&AmbientGapForStage(4)==0);
static_assert(AmbientGain(1)<AmbientGain(2)&&AmbientGain(2)<AmbientGain(3));
static_assert(SceneryStageCount(0)==0&&SceneryStageCount(1)==12&&SceneryStageCount(2)==30);
static_assert(SceneryBudget==264&&SceneryStageCount(-1)==0&&SceneryStageCount(4)==0);
}
