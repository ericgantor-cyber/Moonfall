#pragma once
#include <cmath>
enum class EMoonfallGeminiStatus {
 Ready, MissingKey, Busy, CoolingDown, Thinking, Answered,
 Auth, Quota, Unavailable, Rejected, Timeout, InvalidReply, RuntimeOffline, ModelMissing
};
namespace MoonfallGeminiPolicy {
 // Distinct cold-start budgets; never extend the cloud request deadline.
 constexpr double RequestSeconds(bool Local,bool Vision){
  return !Local?25.0:Vision?90.0:60.0;
 }
 inline bool RequestExpired(double Now,double Started,bool Local,bool Vision){
  return !std::isfinite(Now)||!std::isfinite(Started)||Started<0.0||Now<Started||Now-Started>=RequestSeconds(Local,Vision);
 }
 constexpr EMoonfallGeminiStatus HttpStatus(unsigned Code){
  if(Code==200)return EMoonfallGeminiStatus::Answered;
  if(Code==401||Code==403)return EMoonfallGeminiStatus::Auth;
  if(Code==429)return EMoonfallGeminiStatus::Quota;
  if(Code>=500||Code==408)return EMoonfallGeminiStatus::Unavailable;
  return EMoonfallGeminiStatus::Rejected;
 }
 // The fixed loopback chat endpoint returns 404 if the model is absent or the endpoint is unsupported.
 constexpr EMoonfallGeminiStatus LocalHttpStatus(unsigned Code){
  if(Code==404)return EMoonfallGeminiStatus::ModelMissing;
  if(Code==429||Code==503)return EMoonfallGeminiStatus::Busy;
  if(Code==408||Code==504)return EMoonfallGeminiStatus::Timeout;
  return HttpStatus(Code);
 }
 constexpr double Cooldown(EMoonfallGeminiStatus S){
  switch(S){
   case EMoonfallGeminiStatus::Auth:return 30.0;
   case EMoonfallGeminiStatus::Quota:return 60.0;
   case EMoonfallGeminiStatus::RuntimeOffline:
   case EMoonfallGeminiStatus::ModelMissing:
   case EMoonfallGeminiStatus::Unavailable:
   case EMoonfallGeminiStatus::Timeout:return 10.0;
   case EMoonfallGeminiStatus::Rejected:
   case EMoonfallGeminiStatus::InvalidReply:return 5.0;
   default:return 2.0;
  }
 }
 inline bool CanStart(double Now,double Next){
  return std::isfinite(Now)&&std::isfinite(Next)&&Now>=Next;
 }
}
