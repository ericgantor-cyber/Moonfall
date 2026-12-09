#pragma once
namespace MoonfallLocalAIProfile {
 enum class Mode { Balanced, Light, Rich };
 struct Budget {int Context, Output, Pairs, Bytes; const char* KeepAlive;};
 constexpr Budget For(Mode Profile,bool Vision){
  switch(Profile){
   case Mode::Light:return {4096,64,Vision?1:3,Vision?1800:3200,"0s"};
   case Mode::Rich:return {8192,192,Vision?4:6,Vision?3600:7200,"60s"};
   default:return {4096,128,Vision?3:6,Vision?2200:4800,"30s"};
  }
 }
 static_assert(For(Mode::Light,false).Output==64);
 static_assert(For(Mode::Balanced,true).Pairs==3);
 static_assert(For(Mode::Rich,true).Context==8192);
}
